#pragma once

// Editor services shared by every wrapper (mac VST3 controller, iPad AUv3
// instance): patch name / serial, patch files, the bank library and the C
// hooks handed to the SwiftUI editor. A wrapper subclasses it and provides
// parameter access + MIDI learn storage. UI thread only.

#include "EngineCore/InitPatch.hpp"
#include "EngineCore/MidiLearn.hpp"
#include "EngineCore/ParamFormat.hpp"
#include "EngineCore/PatchLibrary.hpp"
#include "EngineCore/ProgramChange.hpp"
#include "EditorCore/OxoSynth2Bridge.h"
#include "EditorCore/Storage.hpp"
#include "EditorCore/Trash.hpp"

#if defined(_WIN32)
#include "Windows_Build/Source/WindowsPresetIndex.hpp"
#include "Windows_Build/Source/WindowsStorage.hpp"
#endif

#include <algorithm>
#include <fstream>
#include <string>

namespace oxo {

class SynthEditorCore {
public:
    virtual ~SynthEditorCore() = default;

    // ---- provided by the wrapper ----
    virtual int32_t NativeValue(int id) = 0;
    virtual void BeginEdit(int id) = 0;
    virtual void PerformEdit(int id, int32_t value) = 0; // host-visible, inside Begin/End
    virtual void EndEdit(int id) = 0;
    virtual void PatchLoading() {}                        // before a load's edits: the DSP empties its delay, fades the switch
    virtual void GroupEdit(bool /*begin*/) {}             // a load's 99 edits = one host undo step where supported
    virtual void PatchNameChanged(const std::string &) {} // e.g. tell the processor
    virtual void ProgramChanged(const s2::LibraryProgram &) {} // ditto (the state chunk keeps it)
    virtual void ThemeChanged(const std::string &) {}           // ditto
    virtual void EditorZoomChanged(int32_t) {}                  // ditto
    virtual int32_t MidiCC(int id) = 0;
    virtual void SetMidiCC(int id, int32_t cc) = 0;
    virtual int32_t LastCC() = 0;
    virtual uint64_t VoiceStates() = 0; // s2::Synth::VoiceStates as last seen by the UI side
    virtual void AllNotesOff() = 0;     // menu: s2::Synth::Panic on the audio side
    // MIDI program change (EngineCore/ProgramChange.hpp): the current bank's
    // values + bank token for the DSP, false = not delivered (retried by ResendProgramBank).
    virtual bool ProgramBankChanged(const s2::ProgramBankValues &, const std::string & /*bankToken*/) { return true; }
    virtual void PollProgramChange() {} // wrappers hearing of the DSP's switch by polling (AUv3)
    // Notify the DSP when on-demand library loading (MIDI Bank Select + Program
    // Change, or learned previous / next patch) should refresh its folder index
    // or deactivate. Position syncs via ProgramPositionChanged.
    virtual void ProgramLibraryRefresh() {}
    virtual void ProgramPositionChanged(const s2::ProgramPosition &, bool /*resetBankSelect*/) {}
    // Menu > Program change (storage::LoadProgramChange): the DSP plays or
    // ignores program changes; the setter also saves the preference.
    virtual bool ProgramChangeOn() { return false; }
    virtual void SetProgramChangeOn(bool) {}
    virtual int32_t MtsEsp() const { return -1; } // desktop only
    virtual void SetMtsEsp(bool) {}

    // ---- shared ----
    // `factory` = the read-only factory bank in the plugin bundle, `build` =
    // the plugin's CFBundleVersion (starter banks: once per build).
    void ConfigureLibrary(const std::filesystem::path &root, const std::filesystem::path &factory = {},
                          const std::string &build = {}) {
        library_.Configure(root, factory, build);
        library_.SetTrash(MoveToTrash);
#if defined(_WIN32)
        // Restore the bank index (in the settings folder) at once; the
        // background rescan of every editor / browser open replaces it.
        std::vector<s2::PatchBank> cached;
        if (winindex::Load(storage::win::Chosen().data,root,factory,cached)) {
            library_.AdoptIndex(std::move(cached));
            savedIndexRevision_ = library_.Revision();
        }
#endif
    }
    s2::PatchManager &Library() { return library_; }

    const std::string &PatchName() const { return patchName_; }
    int32_t PatchSerial() const { return serial_; }

    void SetPatchName(const std::string &name) {
        patchName_ = name;
        PatchNameChanged(name);
    }

    // Host / session restore: the wrapper already holds the values.
    void RestoredPatch(const std::string &name, const std::string &color, const s2::LibraryProgram &program = {}) {
        patchName_ = name;
        patchColor_ = color;
        program_ = program;
        ++serial_;
        SyncProgramBank(/*resetBankSelect=*/true);
    }

    // On-demand library loader for the DSP (MIDI Bank Select + Program Change,
    // and learned previous / next patch): active only while Program change is
    // enabled or an action target is learned (0 threads, 0 disk I/O otherwise).
    bool NeedsProgramLibrary() {
        return ProgramChangeOn() || MidiCC(s2::kPrevPatchLearnId) != 0 || MidiCC(s2::kNextPatchLearnId) != 0;
    }
    void SyncProgramLibrary() {
        if (!NeedsProgramLibrary()) {
            if (libSentMapped_) {
                libSentMapped_ = false;
                libSentRevision_ = -1;
                ProgramLibraryRefresh();
            }
            return;
        }
        const int rev = library_.Revision();
        if (libSentMapped_ && rev == libSentRevision_) return;
        libSentMapped_ = true;
        libSentRevision_ = rev;
        ProgramLibraryRefresh();
        SyncProgramPosition(true);
    }
    void ResendProgramLibrary() { // e.g. the DSP just became reachable
        libSentMapped_ = false;
        libSentRevision_ = -1;
        SyncProgramLibrary();
    }

    // ---- MIDI program change: 0..127 = slot 001..128 of the current bank,
    // the last library program's (Init / a patch file keep it). The DSP
    // switches by itself from the values handed over here; the UI side
    // follows through AdoptProgramChange.
    // Re-reads the bank when it or the library changed.
    void SyncProgramBank(bool resetBankSelect = false, bool notifyPosition = true) {
        if (program_.slot >= 0) pcBank_ = program_.bank, pcKnown_ = true;
        if (ProgramChangeOn() && pcKnown_) {
            const int32_t bankIdx = ResolveProgramBankIndex();
            const bool needRead = !(pcRead_ == pcBank_ && pcRevision_ == library_.Revision());
            if (needRead) {
                pcPatches_ = s2::ReadProgramBank(library_.Root(), library_.Factory(), pcBank_);
                pcRead_ = pcBank_, pcRevision_ = library_.Revision();
                pcSent_ = false;
            }
            if (!pcSent_ || pcSentBankIndex_ != bankIdx) {
                pcSent_ = ProgramBankChanged(pcPatches_.Values(bankIdx), pcBank_);
                if (pcSent_) pcSentBankIndex_ = bankIdx;
            }
        }
        if (libSentMapped_ && library_.Revision() != libSentRevision_) SyncProgramLibrary();
        SyncProgramPosition(/*force=*/resetBankSelect, resetBankSelect, notifyPosition);
    }
    void ResendProgramBank() { // e.g. the DSP just became reachable
        pcSent_ = false;
        SyncProgramBank();
    }
    // The DSP switched to `slot` of the current bank (the parameters hold
    // its values already): name, LCD, session program. Do not echo position
    // back to the DSP (it already owns its position after a DSP switch).
    void AdoptProgramChange(int slot) {
        if (!pcKnown_ || slot < 0 || slot >= s2::kBankSlots || !pcPatches_.present[size_t(slot)]) return;
        const s2::Sy1Patch &p = pcPatches_.patches[size_t(slot)];
        patchColor_ = p.color;
        SetPatchName(p.name);
        SetProgram({pcRead_, slot}, /*resetBankSelect=*/false, /*notifyPosition=*/false);
        ++serial_;
    }
    // The DSP switched to `slot` of library bank `bank` (MIDI Bank Select +
    // Program Change, or a learned previous / next patch action): the
    // parameters hold its values already, follow with name, LCD, session
    // program and the current program-change bank.
    void AdoptLibraryProgram(int bank, int slot) {
        if (bank < 0 || slot < 0 || slot >= s2::kBankSlots) return;
        s2::Sy1Patch p;
        std::string bankToken;
        if (library_.Revision() > 0) {
            int resolved = bank;
            // If a rescan shifted bank indices while this switch token was in
            // flight, remap through the worker's bank token so we never adopt a
            // neighbouring bank's name.
            if (const std::string token = s2::BankTokenCache::Shared().Token(library_.Root(), library_.Factory(), bank);
                !token.empty()) {
                const int mapped = s2::FindProgramBank(library_.Library(), library_.Root(), token);
                if (mapped >= 0) resolved = mapped;
            }
            if (!library_.Load(resolved, slot, p)) return;
            bankToken = ProgramBank(size_t(resolved));
        } else {
            // Editor was never opened: do NOT run EnsureScanned() / ExpandZips()
            // or ScanBankDirs() on the host's UI thread — resolve the single
            // folder from the worker's BankTokenCache and read only the one
            // target .sy1 file.
            s2::BankDirEntry entry;
            if (!s2::BankTokenCache::Shared().Entry(library_.Root(), library_.Factory(), bank, entry)) return;
            const auto files = s2::ScanBankSlotFiles(entry.dir);
            std::string text;
            if (files[size_t(slot)].empty() || !s2::ReadTextFile(files[size_t(slot)], text)) return;
            p = s2::ParseSy1(text);
            p.name = s2::LegacyToUtf8(p.name);
            bankToken = entry.token;
        }
        patchColor_ = p.color;
        SetPatchName(p.name);
        SetProgram({bankToken, slot}, /*resetBankSelect=*/false, /*notifyPosition=*/false);
        ++serial_;
    }
    const s2::ProgramBankPatches &CurrentProgramBank() const { return pcPatches_; }

    // The library program the sound came from (LCD "NNN:name" + bank line,
    // browser selection), none after Init / a patch file.
    const s2::LibraryProgram &Program() const { return program_; }

    // This instance's panel palette (opaque text owned by the editor, ""
    // = never set): session state, untouched by patch loads. Restore it
    // BEFORE RestoredPatch, whose serial bump makes an open editor re-read it.
    const std::string &Theme() const { return theme_; }
    void RestoredTheme(const std::string &theme) { theme_ = theme; }
    // This instance's editor size (OxoSynth2Hooks.editorZoom): session
    // state like the theme, 0 = never set.
    int32_t EditorZoom() const { return editorZoom_; }
    void RestoredEditorZoom(int32_t zoom) { editorZoom_ = std::max<int32_t>(zoom, 0); }

    // A fresh instance (no session state): the first patch of the library
    // (Synth1 starts on program 001 of its first bank). False = empty library.
    bool StartupProgram(s2::Sy1Patch &patch, s2::LibraryProgram &where) const {
        return s2::FirstProgram(library_.Root(), library_.Factory(), patch, where);
    }

    s2::Sy1Patch CurrentPatch() {
        s2::Sy1Patch p;
        p.name = patchName_;
        p.color = patchColor_;
        for (int i = 0; i < s2::kParamCount; ++i) p.values[i] = NativeValue(i);
        return p;
    }

    // A patch load = one host-visible edit per parameter (reaches the DSP,
    // undoable in hosts that record parameter edits).
    void ApplyPatch(const s2::Sy1Patch &patch) {
        PatchLoading();
        GroupEdit(true);
        for (int i = 0; i < s2::kParamCount; ++i) {
            BeginEdit(i);
            PerformEdit(i, s2::ClampValue(i, patch.values[i]));
            EndEdit(i);
        }
        GroupEdit(false);
        patchColor_ = patch.color;
        SetPatchName(patch.name);
        SetProgram({});
        ++serial_;
    }

    bool LoadPatchFile(const std::string &path) {
        std::string text;
        if (!s2::ReadTextFile(path, text)) return false;
        s2::Sy1Patch patch = s2::ParseSy1(text);
        patch.name = s2::LegacyToUtf8(patch.name);
        ApplyPatch(patch);
        return true;
    }
    bool SavePatchFile(const std::string &path) {
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f << s2::WriteSy1(CurrentPatch());
        return bool(f);
    }
    bool LoadLibraryPatch(int bank, int slot) {
        s2::Sy1Patch p;
        if (!library_.Load(bank, slot, p)) return false;
        ApplyPatch(p);
        SetProgram({ProgramBank(size_t(bank)), slot});
        return true;
    }
    // Browser drag and drop (move / swap within a bank); the loaded program
    // follows its patch.
    bool MovePatch(int bank, int from, int to) {
        library_.EnsureScanned();
        const auto &banks = library_.Library().Banks();
        if (bank < 0 || size_t(bank) >= banks.size()) return false;
        const std::string rel = ProgramBank(size_t(bank));
        if (!library_.Move(bank, from, to)) return false;
        if (program_.slot >= 0 && program_.bank == rel && (program_.slot == from || program_.slot == to))
            SetProgram({rel, program_.slot == from ? to : from});
        else
            SyncProgramLibrary();
        return true;
    }

    // Browser > Delete bank (PatchManager::DeleteBank); the sound playing
    // stays, but no longer points into the deleted bank.
    s2::DeleteResult DeleteBank(int bank) {
        library_.EnsureScanned();
        if (bank < 0 || size_t(bank) >= library_.Library().Banks().size()) return s2::kDeleteFailed;
        const std::string rel = ProgramBank(size_t(bank));
        const s2::DeleteResult ok = library_.DeleteBank(bank);
        if (program_.slot >= 0 && program_.bank == rel) SetProgram({});
        return ok;
    }

    // Synth1 "write": the current sound, renamed, into a bank slot.
    bool WriteLibraryPatch(int bank, int slot, const std::string &name) {
        s2::Sy1Patch p = CurrentPatch();
        if (!name.empty()) p.name = name;
        if (!library_.Write(bank, slot, p)) return false;
        if (p.name != patchName_) SetPatchName(p.name);
        SetProgram({ProgramBank(size_t(bank)), slot});
        ++serial_;
        return true;
    }

    OxoSynth2Hooks MakeHooks() {
        OxoSynth2Hooks h{};
        h.ctx = this;
        h.getValue = [](void *c, int32_t id) { return id >= 0 && id <= s2::kVolumeParamId ? C(c)->NativeValue(id) : 0; };
        h.beginEdit = [](void *c, int32_t id) { C(c)->BeginEdit(id); };
        h.setValue = [](void *c, int32_t id, int32_t v) {
            if (id >= 0 && id <= s2::kVolumeParamId) C(c)->PerformEdit(id, s2::ClampValue(id, v));
        };
        h.endEdit = [](void *c, int32_t id) { C(c)->EndEdit(id); };
        h.paramInfo = [](void *, int32_t id, int32_t *mn, int32_t *mx, int32_t *df) {
            const s2::ParamInfo &p = s2::Info(id);
            *mn = p.min, *mx = p.max; // def = the double-click target
            *df = id == s2::kVolumeParamId ? p.def : s2::kInitPatchValues[size_t(std::clamp<int>(id, 0, s2::kParamCount - 1))];
        };
        h.paramName = [](void *, int32_t id) { return s2::LearnName(id); };
        h.displayName = [](void *c, int32_t id) {
            if (s2::IsLearnableAction(id)) return s2::LearnName(id);
            return s2::DisplayName(id, C(c)->NativeValue(s2::kEffectType));
        };
        h.formatValue = [](void *c, int32_t id, int32_t v) {
            const int sync = s2::TempoSyncSwitch(id);
            return C(c)->Keep(s2::FormatParam(id, v, sync >= 0 && C(c)->NativeValue(sync),
                                              C(c)->NativeValue(s2::kEffectType)));
        };
        h.patchName = [](void *c) {
            C(c)->PollProgramChange();
            return C(c)->patchName_.c_str();
        };
        h.setPatchName = [](void *c, const char *n) { C(c)->SetPatchName(n ? n : ""); };
        h.patchSerial = [](void *c) {
            C(c)->PollProgramChange();
            return C(c)->serial_;
        };
        h.patchText = [](void *c) { return C(c)->Keep(s2::WriteSy1(C(c)->CurrentPatch())); };
        h.loadPatchFile = [](void *c, const char *p) { return int32_t(p && C(c)->LoadPatchFile(p)); };
        h.savePatchFile = [](void *c, const char *p) { return int32_t(p && C(c)->SavePatchFile(p)); };
        h.libraryJSON = [](void *c) {
            C(c)->json_ = C(c)->library_.Json();
            return C(c)->json_.c_str();
        };
        h.rescanLibrary = [](void *c) { C(c)->library_.Rescan(); };
        h.startLibraryScan = [](void *c) { C(c)->library_.StartRescan(); };
        h.libraryRevision = [](void *c) {
            auto* editor = C(c);
            editor->library_.PollRescan();
#if defined(_WIN32)
            const int revision = editor->library_.Revision();
            if (revision > 0 && revision != editor->savedIndexRevision_) {
                // Writes, imports and explicit refreshes update the index.
                // Even when cache writing fails, don't retry every 50ms.
                editor->savedIndexRevision_ = revision;
                winindex::Save(storage::win::Chosen().data,
                               editor->library_.Root(),editor->library_.Factory(),
                               editor->library_.Library().Banks());
            }
#endif
            editor->SyncProgramBank(); // a write / move / rescan may have changed the current bank
            editor->SyncProgramLibrary(); // and the on-demand folder index (off the UI thread)
            return int32_t(editor->library_.Revision());
        };
        h.libraryScanning = [](void *c) { return int32_t(C(c)->library_.Scanning()); };
        h.libraryNotice = [](void *c) { return C(c)->Keep(C(c)->library_.TakeNotice()); };
        h.libraryRoot = [](void *c) { return C(c)->Keep(C(c)->library_.Root().string()); };
        h.loadLibraryPatch = [](void *c, int32_t b, int32_t s) { return int32_t(C(c)->LoadLibraryPatch(b, s)); };
        h.writeLibraryPatch = [](void *c, int32_t b, int32_t s, const char *n) {
            return int32_t(C(c)->WriteLibraryPatch(b, s, n ? n : ""));
        };
        h.slotPath = [](void *c, int32_t b, int32_t s) { return C(c)->Keep(C(c)->library_.SlotFile(b, s)); };
        h.newBank = [](void *c, const char *n) { return int32_t(C(c)->library_.NewBank(n ? n : "")); };
        h.movePatch = [](void *c, int32_t b, int32_t from, int32_t to) { return int32_t(C(c)->MovePatch(b, from, to)); };
        h.copyPatch = [](void *c, int32_t b, int32_t s, int32_t to) {
            SynthEditorCore *e = C(c);
            const int32_t slot = int32_t(e->library_.Copy(b, s, to));
            if (slot >= 0) e->SyncProgramLibrary();
            return slot;
        };
        h.deleteBank = [](void *c, int32_t b) { return int32_t(C(c)->DeleteBank(b)); };
        h.exportBank = [](void *c, int32_t b, const char *d) {
            return C(c)->Keep(d ? C(c)->library_.ExportBank(b, d) : std::string());
        };
        h.importItems = [](void *c, const char *p) { return C(c)->Keep(C(c)->library_.Import(p ? p : "")); };
        h.midiCC = [](void *c, int32_t id) { return C(c)->MidiCC(id); };
        h.setMidiCC = [](void *c, int32_t id, int32_t cc) { C(c)->SetMidiCC(id, cc); };
        h.lastCC = [](void *c) { return C(c)->LastCC(); };
        h.voiceStates = [](void *c) { return C(c)->VoiceStates(); };
        h.allNotesOff = [](void *c) { C(c)->AllNotesOff(); };
        h.loadedProgram = [](void *c, int32_t *bank, int32_t *slot) {
            C(c)->PollProgramChange();
            const s2::LibraryProgram &p = C(c)->program_;
            *bank = *slot = -1;
            if (p.slot < 0) return;
            C(c)->library_.EnsureScanned();
            *bank = s2::FindProgramBank(C(c)->library_.Library(), C(c)->library_.Root(), p.bank);
            if (*bank >= 0) *slot = p.slot;
        };
        h.initializePatch = [](void *c) { C(c)->ApplyPatch(s2::InitPatch()); };
        h.themeText = [](void *c) { return C(c)->theme_.c_str(); };
        h.setThemeText = [](void *c, const char *t) {
            const std::string theme = t ? t : "";
            if (theme == C(c)->theme_) return;
            C(c)->theme_ = theme;
            C(c)->ThemeChanged(theme);
        };
        h.programChange = [](void *c) { return int32_t(C(c)->ProgramChangeOn()); };
        h.setProgramChange = [](void *c, int32_t on) { C(c)->SetProgramChangeOn(on != 0); };
        h.invertWheel = [](void *) { return int32_t(storage::InvertWheel()); };
        h.setInvertWheel = [](void *, int32_t on) { storage::SetInvertWheel(on != 0); };
        h.editorZoom = [](void *c) { return C(c)->editorZoom_; };
        h.setEditorZoom = [](void *c, int32_t zoom) {
            zoom = std::max<int32_t>(zoom, 0);
            if (zoom == C(c)->editorZoom_) return;
            C(c)->editorZoom_ = zoom;
            C(c)->EditorZoomChanged(zoom);
        };
        h.mtsEsp = [](void *c) { return C(c)->MtsEsp(); };
        h.setMtsEsp = [](void *c, int32_t on) { C(c)->SetMtsEsp(on != 0); };
        return h;
    }

protected:
    std::string ProgramBank(size_t bank) const { return s2::ProgramBank(library_.Library(), library_.Root(), bank); }

#if defined(_WIN32)
    int savedIndexRevision_ = 0;
#endif
    std::string patchName_ = "Init";
    std::string patchColor_ = "default";
    int32_t serial_ = 0;
    s2::PatchManager library_;
    s2::LibraryProgram program_;
    std::string theme_;
    int32_t editorZoom_ = 0;

private:
    void SetProgram(const s2::LibraryProgram &p, bool resetBankSelect = true, bool notifyPosition = true) {
        const bool same = (p == program_);
        if (!same) {
            program_ = p;
            ProgramChanged(p);
        }
        if (!same || resetBankSelect) SyncProgramBank(resetBankSelect, notifyPosition);
    }
    // The DSP's current library position (bank index + slot) for learned
    // previous / next patch actions (and optional Bank Select reset on UI
    // program loads). Never triggers a synchronous UI-thread scan on cold
    // start: if the UI has not scanned yet, the DSP seeds position from its
    // folder index once built.
    void SyncProgramPosition(bool force = false, bool resetBankSelect = false, bool notify = true) {
        if (library_.Revision() == 0) {
            // UI has not scanned yet: keep whatever position the DSP's
            // OnDirsReady seeded from program_, only forward bank-select reset.
            if (notify && resetBankSelect) ProgramPositionChanged({-2, -2}, true);
            return;
        }
        s2::ProgramPosition pos;
        if (program_.slot >= 0) {
            pos.bank = s2::FindProgramBank(library_.Library(), library_.Root(), program_.bank);
            pos.slot = pos.bank >= 0 ? program_.slot : -1;
        } else if (pcKnown_) {
            pos.bank = s2::FindProgramBank(library_.Library(), library_.Root(), pcBank_);
            pos.slot = -1;
        }
        if (!force && !resetBankSelect && pos == position_) return;
        position_ = pos;
        if (notify) ProgramPositionChanged(pos, resetBankSelect);
    }
    int32_t ResolveProgramBankIndex() const {
        if (library_.Revision() > 0)
            return s2::FindProgramBank(library_.Library(), library_.Root(), pcBank_);
        const int cached = s2::BankTokenCache::Shared().Find(library_.Root(), library_.Factory(), pcBank_);
        if (cached >= 0) return cached;
        if (pcBank_ == s2::kFactoryProgramBank && !library_.Factory().empty()) return 0;
        return -1;
    }
    // The program change bank (see SyncProgramBank): pcBank_ = the current
    // one, pcRead_ / pcRevision_ = what pcPatches_ holds.
    bool pcKnown_ = false, pcSent_ = false;
    std::string pcBank_, pcRead_;
    int pcRevision_ = -1;
    int32_t pcSentBankIndex_ = -1;
    s2::ProgramBankPatches pcPatches_;
    // The previous / next patch snapshot (see SyncProgramLibrary) and the
    // position last handed to the DSP.
    bool libSentMapped_ = false;
    int libSentRevision_ = -1;
    s2::ProgramPosition position_;
    static SynthEditorCore *C(void *ctx) { return static_cast<SynthEditorCore *>(ctx); }
    const char *Keep(std::string s) {
        scratch_ = std::move(s);
        return scratch_.c_str();
    }
    std::string scratch_, json_;
};

} // namespace oxo
