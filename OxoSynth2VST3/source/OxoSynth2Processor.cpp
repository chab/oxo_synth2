#include "OxoSynth2Processor.h"

#include "OxoSynth2CIDs.h"
#include "EditorCore/State.hpp"
#include "EditorCore/Storage.hpp"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

using namespace Steinberg;

namespace oxo {

OxoSynth2Processor::OxoSynth2Processor() {
    setControllerClass(kOxoSynth2ControllerUID);
    const s2::MidiLearnTable learned = storage::LoadMidiLearn();
    programChangeOn_ = storage::LoadProgramChange();
    mtsEsp_.SetEnabled(storage::LoadMtsEsp());
    // A fresh instance plays the library's first patch (Synth1: program 001
    // of the first bank); a session's setState replaces it.
    s2::Sy1Patch patch;
    patch.name = name_;
    s2::FirstProgram(storage::LibraryRoot(), storage::FactoryRoot(), patch, program_);
    name_ = patch.name;
    color_ = patch.color;
    for (int i = 0; i < s2::kParamCount; ++i) values_[i] = patch.values[i];
    for (int i = 0; i < s2::kMidiLearnCount; ++i) learnCc_[i] = learned[i];
    updateLearnedCcMask(learned);
    pending_ = true;
    inputs_.reserve(4096);
    // Worker starts lazily in setActive(true) so host plugin scanning never
    // spawns a thread or walks the library folder.
}

bool OxoSynth2Processor::needsLibrary() const {
    return programChangeOn_.load(std::memory_order_relaxed) ||
           learnCc_[s2::kPrevPatchLearnId].load(std::memory_order_relaxed) != 0 ||
           learnCc_[s2::kNextPatchLearnId].load(std::memory_order_relaxed) != 0;
}

void OxoSynth2Processor::syncLibrary() {
    if (!active_ || !needsLibrary()) {
        libLoader_.SetActive(false, {}, {});
        return;
    }
    libLoader_.SetActive(true, storage::LibraryRoot(), storage::FactoryRoot(),
                         [this](const std::vector<s2::BankDirEntry> &dirs) { onDirsReady(dirs); });
}

int OxoSynth2Processor::currentProgramsBank(const s2::ProgramBankValues *cur) const {
    if (!cur) return -1;
    const uint64_t r = resolvedProgramsBank_.load(std::memory_order_acquire);
    if (uint32_t(r >> 32) == cur->seq) return int32_t(uint32_t(r));
    return cur->bankIndex;
}

void OxoSynth2Processor::onDirsReady(const std::vector<s2::BankDirEntry> &dirs) {
    // Resolve `programs_`'s bank token to its current index in `dirs` (handles
    // headless setState before setActive(true), and rescans that shift banks).
    s2::LibraryProgram prog;
    uint32_t bankSeq = 0;
    std::string bankToken;
    bool hasBankToken = false;
    {
        std::lock_guard<std::mutex> lock(nameMutex_);
        prog = program_;
        bankSeq = programsBankSeq_;
        bankToken = programsBankToken_;
        hasBankToken = hasProgramsBankToken_;
    }
    if (hasBankToken && bankSeq != 0) {
        int32_t idx = -1;
        for (size_t i = 0; i < dirs.size(); ++i) {
            if (dirs[i].token == bankToken) {
                idx = int32_t(i);
                break;
            }
        }
        uint64_t prev = resolvedProgramsBank_.load(std::memory_order_acquire);
        while (uint32_t(prev >> 32) <= bankSeq &&
               !resolvedProgramsBank_.compare_exchange_weak(prev, s2::PackResolvedBank(bankSeq, idx),
                                                            std::memory_order_acq_rel)) {}
    }
    // If no UI has sent a position yet (headless startup), seed position from
    // our restored/startup program_ using the folder-only bank index.
    const s2::ProgramPosition cur = s2::UnpackProgramPosition(programPosition_.load(std::memory_order_acquire));
    if (cur.bank >= 0 || prog.slot < 0) return;
    for (size_t i = 0; i < dirs.size(); ++i) {
        if (dirs[i].token == prog.bank) {
            uint64_t expected = s2::PackProgramPosition(-1, -1);
            if (programPosition_.compare_exchange_strong(expected, s2::PackProgramPosition(int(i), prog.slot),
                                                         std::memory_order_acq_rel)) {
                posEpoch_.fetch_add(1, std::memory_order_acq_rel);
            }
            break;
        }
    }
}

void OxoSynth2Processor::updateLearnedCcMask(const s2::MidiLearnTable &table) {
    uint64_t lo = 0, hi = 0;
    s2::BuildLearnedCcMask(table, lo, hi);
    learnedCcMask_[0].store(lo, std::memory_order_release);
    learnedCcMask_[1].store(hi, std::memory_order_release);
}

tresult PLUGIN_API OxoSynth2Processor::initialize(FUnknown *context) {
    tresult result = AudioEffect::initialize(context);
    if (result != kResultOk) return result;
    addAudioOutput(STR16("Stereo Out"), Vst::SpeakerArr::kStereo);
    addEventInput(STR16("MIDI In"), 16);
    return kResultOk;
}

tresult PLUGIN_API OxoSynth2Processor::setActive(TBool state) {
    active_ = state != 0;
    if (!active_) {
        synth_.Reset();
        bankSelect_.Reset();
        lastCcValue_.fill(0);
        ++audioSwitchGen_;
        libLoader_.SetActive(false, {}, {});
    } else if (needsLibrary()) {
        syncLibrary();
    }
    return AudioEffect::setActive(state);
}

// The editor renamed / loaded a patch: keep the name for the state chunk.
tresult PLUGIN_API OxoSynth2Processor::notify(Vst::IMessage *message) {
    if (message && strcmp(message->getMessageID(), "OxoPatchName") == 0) {
        const void *data = nullptr;
        uint32 size = 0;
        if (message->getAttributes() && message->getAttributes()->getBinary("name", data, size) == kResultOk) {
            std::lock_guard<std::mutex> lock(nameMutex_);
            name_.assign(static_cast<const char *>(data), size);
        }
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoAllNotesOff") == 0) {
        panic_ = true; // the audio thread owns synth_
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoPatchLoad") == 0) {
        clearDelay_ = true; // sent before the load's parameter edits
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoProgram") == 0) {
        const void *data = nullptr;
        uint32 size = 0;
        int64 slot = -1;
        if (Vst::IAttributeList *attributes = message->getAttributes()) {
            if (attributes->getBinary("bank", data, size) != kResultOk) size = 0;
            attributes->getInt("slot", slot);
        }
        std::lock_guard<std::mutex> lock(nameMutex_);
        program_ = {size ? std::string(static_cast<const char *>(data), size) : std::string(), int(slot)};
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoTheme") == 0) {
        const void *data = nullptr;
        uint32 size = 0;
        if (!message->getAttributes() || message->getAttributes()->getBinary("theme", data, size) != kResultOk) size = 0;
        std::lock_guard<std::mutex> lock(nameMutex_);
        theme_ = size ? std::string(static_cast<const char *>(data), size) : std::string();
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoEditorZoom") == 0) {
        int64 zoom = 0;
        if (message->getAttributes() && message->getAttributes()->getInt("zoom", zoom) == kResultOk && zoom >= 0 &&
            zoom <= 0x7fffffff) {
            std::lock_guard<std::mutex> lock(nameMutex_);
            editorZoom_ = uint32_t(zoom);
        }
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoProgramBank") == 0) {
        const void *data = nullptr;
        uint32 size = 0;
        if (message->getAttributes() && message->getAttributes()->getBinary("values", data, size) == kResultOk &&
            size == sizeof(s2::ProgramBankValues)) {
            auto bank = std::make_unique<s2::ProgramBankValues>();
            std::memcpy(bank.get(), data, size);
            const void *tokData = nullptr;
            uint32 tokSize = 0;
            const bool hasTok = message->getAttributes()->getBinary("token", tokData, tokSize) == kResultOk;
            std::string tok;
            if (hasTok && tokData && tokSize > 0) tok.assign(static_cast<const char *>(tokData), tokSize);
            uint32_t seq = 0;
            {
                std::lock_guard<std::mutex> lock(nameMutex_);
                seq = ++programsBankSeq_;
                if (seq == 0) seq = ++programsBankSeq_;
                programsBankToken_ = tok;
                hasProgramsBankToken_ = hasTok;
            }
            bank->seq = seq;
            int32_t resolved = bank->bankIndex;
            if (resolved < 0 && hasTok)
                resolved = s2::BankTokenCache::Shared().Find(storage::LibraryRoot(), storage::FactoryRoot(), tok);
            if (resolved >= 0) resolvedProgramsBank_.store(s2::PackResolvedBank(seq, resolved), std::memory_order_release);
            programs_.Publish(std::move(bank));
        }
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoProgramPosition") == 0) {
        int64 bank = -2, slot = -1, resetBank = 0;
        if (message->getAttributes()) {
            if (message->getAttributes()->getInt("bank", bank) != kResultOk) bank = -2;
            if (message->getAttributes()->getInt("slot", slot) != kResultOk) slot = -1;
            message->getAttributes()->getInt("resetBank", resetBank);
        }
        if (bank >= -1) {
            programPosition_.store(s2::PackProgramPosition(std::clamp(int(bank), -1, 16383),
                                                           std::clamp(int(slot), -1, s2::kBankSlots - 1)),
                                   std::memory_order_release);
            posEpoch_.fetch_add(1, std::memory_order_acq_rel);
        }
        if (resetBank != 0) clearBankSelect_.store(true, std::memory_order_release);
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoLibraryChanged") == 0) {
        syncLibrary();
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoMtsEsp") == 0) {
        int64 on = 0;
        if (message->getAttributes() && message->getAttributes()->getInt("on", on) == kResultOk)
            mtsEsp_.SetEnabled(on != 0);
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoProgramChangeOn") == 0) {
        int64 on = 0;
        if (message->getAttributes() && message->getAttributes()->getInt("on", on) == kResultOk) {
            programChangeOn_ = on != 0;
            if (!on) clearBankSelect_.store(true, std::memory_order_release);
            if (!needsLibrary()) libLoader_.SetActive(false, {}, {});
        }
        return kResultOk;
    }
    if (message && strcmp(message->getMessageID(), "OxoMidiLearn") == 0) {
        const void *data = nullptr;
        uint32 size = 0;
        if (message->getAttributes() && message->getAttributes()->getBinary("cc", data, size) == kResultOk &&
            size == sizeof(int32_t) * s2::kMidiLearnCount) {
            const auto *cc = static_cast<const int32_t *>(data);
            s2::MidiLearnTable table{};
            for (int i = 0; i < s2::kMidiLearnCount; ++i) {
                learnCc_[i] = cc[i];
                table[size_t(i)] = cc[i];
            }
            updateLearnedCcMask(table);
            if (!needsLibrary()) libLoader_.SetActive(false, {}, {});
        }
        return kResultOk;
    }
    return AudioEffect::notify(message);
}

tresult PLUGIN_API OxoSynth2Processor::getState(IBStream *state) {
    if (!state) return kResultFalse;
    vst3::PluginState st;
    {
        std::lock_guard<std::mutex> lock(nameMutex_);
        st.patch.name = name_;
        st.patch.color = color_;
        st.program = program_;
        st.theme = theme_;
        st.editorZoom = editorZoom_;
        st.otherSession = otherSession_;
    }
    st.mtsEsp = mtsEsp_.Enabled();
    for (int i = 0; i < s2::kParamCount; ++i) st.patch.values[i] = values_[i].load();
    st.volume = volume_.load();
    std::vector<uint8_t> blob = vst3::EncodeState(st);
    int32 written = 0;
    return state->write(blob.data(), int32(blob.size()), &written);
}

tresult PLUGIN_API OxoSynth2Processor::setState(IBStream *state) {
    if (!state) return kResultFalse;
    std::vector<uint8_t> blob;
    uint8_t chunk[4096];
    for (int32 read = 0; state->read(chunk, sizeof chunk, &read) == kResultOk && read > 0;)
        blob.insert(blob.end(), chunk, chunk + read);
    vst3::PluginState st;
    if (!vst3::DecodeState(blob.data(), blob.size(), st, /*readMtsEsp=*/true)) return kResultFalse;
    volume_ = st.volume;
    {
        std::lock_guard<std::mutex> lock(nameMutex_);
        name_ = st.patch.name;
        color_ = st.patch.color;
        program_ = st.program;
        theme_ = st.theme;
        editorZoom_ = st.editorZoom;
        otherSession_ = st.otherSession;
    }
    mtsEsp_.SetEnabled(st.mtsEsp);
    for (int i = 0; i < s2::kParamCount; ++i) values_[i] = st.patch.values[i];
    programPosition_.store(s2::PackProgramPosition(-1, -1), std::memory_order_release);
    posEpoch_.fetch_add(1, std::memory_order_acq_rel);
    clearBankSelect_.store(true, std::memory_order_release);
    clearDelay_ = true;
    pending_ = true;
    if (active_ && needsLibrary()) libLoader_.Invalidate();
    return kResultOk;
}

tresult PLUGIN_API OxoSynth2Processor::canProcessSampleSize(int32 symbolicSampleSize) {
    return symbolicSampleSize == Vst::kSample32 ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API OxoSynth2Processor::setupProcessing(Vst::ProcessSetup &setup) {
    synth_.SetSampleRate(setup.sampleRate);
    return AudioEffect::setupProcessing(setup);
}

namespace {
void AddOutputPoint(Vst::IParameterChanges *out, Vst::ParamID id, int32 offset, double value) {
    if (!out) return;
    int32 index = 0;
    if (Vst::IParamValueQueue *queue = out->addParameterData(id, index)) queue->addPoint(offset, value, index);
}
} // namespace

void OxoSynth2Processor::applyParameter(Vst::ParamID id, double normalized, int32 offset,
                                        Vst::IParameterChanges *out) {
    if (id < s2::kParamCount) {
        const int32_t v = s2::FromNormalized(int(id), normalized);
        synth_.SetParam(int(id), v);
        values_[id] = v;
    } else if (id == Vst::ParamID(s2::kVolumeParamId)) {
        volume_ = s2::FromNormalized(s2::kVolumeParamId, normalized);
        synth_.SetVolume(volume_.load());
    } else if (id == kPitchBendParamId) {
        synth_.PitchBend(std::clamp(int(std::lround(normalized * 16383.0)), 0, 16383));
    } else if (id == kProgramParamId) {
        if (programChangeOn_.load(std::memory_order_relaxed))
            applyProgram(std::clamp(int(std::lround(normalized * 127.0)), 0, 127), offset, out);
    } else if (id == kAfterTouchParamId) {
        synth_.ChannelPressure(std::clamp(int(std::lround(normalized * 127.0)), 0, 127));
    } else if (id >= kCcParamIdBase && id < kCcParamIdBase + 128) {
        const int cc = int(id - kCcParamIdBase);
        const int v = std::clamp(int(std::lround(normalized * 127.0)), 0, 127);
        synth_.ControlChange(cc, v);
        if (s2::IsBankSelectCC(cc)) { // MIDI 1.0 Bank Select (CC 0 MSB / CC 32 LSB)
            if (programChangeOn_.load(std::memory_order_relaxed)) {
                if (cc == s2::kBankSelectMsbCc) bankSelect_.SetMSB(v);
                else bankSelect_.SetLSB(v);
                if (currentProgramsBank(programs_.Current()) != bankSelect_.Index())
                    libLoader_.RequestPreloadBank(bankSelect_.Index());
            }
            return;
        }
        const bool rising = s2::IsRisingEdge(lastCcValue_[size_t(cc)], v);
        lastCcValue_[size_t(cc)] = uint8_t(v);
        if (learnedCcMask_[size_t(cc >> 6)].load(std::memory_order_relaxed) & (uint64_t(1) << (cc & 63))) {
            for (int p = 0; p < s2::kMidiLearnCount; ++p) {
                if (learnCc_[p].load(std::memory_order_relaxed) != cc) continue;
                if (s2::IsLearnableAction(p)) {
                    if (rising) applyLibraryStep(p == s2::kNextPatchLearnId ? 1 : -1);
                    continue;
                }
                const int32_t native = s2::ScaledValueForCC(p, v);
                if (p == s2::kVolumeParamId) {
                    if (native == volume_.load(std::memory_order_relaxed)) continue;
                    volume_ = native;
                    synth_.SetVolume(native);
                    AddOutputPoint(out, Vst::ParamID(p), offset, s2::ToNormalized(p, native));
                    continue;
                }
                if (native == values_[p].load(std::memory_order_relaxed)) continue;
                synth_.SetParam(p, native);
                values_[p] = native;
                AddOutputPoint(out, Vst::ParamID(p), offset, s2::ToNormalized(p, native));
            }
        }
        ccCounter_ = (ccCounter_ + 1) & 0x1FFF;
        AddOutputPoint(out, kLastCcParamId, offset, double((ccCounter_ << 7) | uint32_t(cc)) / kLastCcTokenScale);
    }
}

void OxoSynth2Processor::reportPatch(const s2::PatchValues &v, int32 offset, Vst::IParameterChanges *out) {
    for (int p = 0; p < s2::kParamCount; ++p) {
        const int32_t native = v[size_t(p)];
        if (native == values_[size_t(p)].exchange(native, std::memory_order_relaxed)) continue;
        AddOutputPoint(out, Vst::ParamID(p), offset, s2::ToNormalized(p, native));
    }
}

// A MIDI program change: if MIDI Bank Select is active, switch sample-accurately
// when that bank is already preloaded, otherwise ask the background loader to
// read just the 1 target .sy1 file (then preload that bank); standalone PC
// switches sample-accurately within the current bank (`programs_`).
void OxoSynth2Processor::applyProgram(int program, int32 offset, Vst::IParameterChanges *out) {
    if (bankSelect_.Active()) {
        const int targetBank = bankSelect_.Index();
        if (targetBank < 0 || targetBank >= s2::kCurrentBankToken) return;
        const auto *pb = libLoader_.Preloaded();
        const auto *cur = programs_.Current();
        const s2::ProgramBankValues *bankValues = nullptr;
        if (pb && pb->bank == targetBank) bankValues = &pb->values;
        else if (cur && currentProgramsBank(cur) == targetBank) bankValues = cur;
        if (bankValues) {
            const s2::PatchValues *v = s2::SwitchProgram(synth_, bankValues, program);
            if (!v) return; // empty slot or out-of-range bank: never fall back
            ++audioSwitchGen_;
            reportPatch(*v, offset, out);
            programPosition_.store(s2::PackProgramPosition(targetBank, program), std::memory_order_release);
            posEpoch_.fetch_add(1, std::memory_order_acq_rel);
            const uint64_t token = s2::PackLibrarySwitchToken(s2::NextLibrarySwitchCounter(navCounter_), targetBank, program);
            AddOutputPoint(out, kPatchNavTokenParamId, offset, double(token) / kPatchNavTokenScale);
            return;
        }
        libLoader_.RequestLoadProgram(targetBank, program, ++audioSwitchGen_);
        return;
    }
    const s2::PatchValues *v = s2::SwitchProgram(synth_, programs_.Current(), program);
    if (!v) return;
    ++audioSwitchGen_;
    reportPatch(*v, offset, out);
    // Route same-bank PC through the same kPatchNavTokenParamId stream (bank =
    // kCurrentBankToken) so rapid same-bank / cross-bank switches stay ordered.
    const uint64_t token =
        s2::PackLibrarySwitchToken(s2::NextLibrarySwitchCounter(navCounter_), s2::kCurrentBankToken, program);
    AddOutputPoint(out, kPatchNavTokenParamId, offset, double(token) / kPatchNavTokenScale);
    // Program changes stay inside the current bank: the position's slot follows.
    const s2::ProgramPosition pos = s2::UnpackProgramPosition(programPosition_.load(std::memory_order_relaxed));
    programPosition_.store(s2::PackProgramPosition(pos.bank, program), std::memory_order_release);
    posEpoch_.fetch_add(1, std::memory_order_acq_rel);
}

// A learned previous / next patch action: request a 1-file on-demand step from
// the background loader (independent of the Program change preference).
void OxoSynth2Processor::applyLibraryStep(int direction) {
    bankSelect_.Reset();
    const s2::ProgramPosition pos = s2::UnpackProgramPosition(programPosition_.load(std::memory_order_acquire));
    libLoader_.RequestStep(direction, pos.bank, pos.slot, ++audioSwitchGen_,
                           posEpoch_.load(std::memory_order_acquire));
}

// Pick up an on-demand patch loaded by the background worker (same-tick Bank
// Select + PC, or learned prev/next) if no newer switch superseded it.
void OxoSynth2Processor::applyLoadedPatch(Vst::IParameterChanges *out) {
    const auto *lp = libLoader_.Loaded();
    if (!lp || lp->seq == appliedPatchSeq_) return;
    appliedPatchSeq_ = lp->seq;
    if (lp->reqGen != audioSwitchGen_ || lp->bank < 0 || lp->bank >= s2::kCurrentBankToken) return;
    const s2::PatchValues *v = s2::SwitchProgramValues(synth_, &lp->values);
    if (!v) return;
    reportPatch(*v, 0, out);
    if (lp->resetBankSelect) bankSelect_.Reset();
    programPosition_.store(s2::PackProgramPosition(lp->bank, lp->slot), std::memory_order_release);
    const uint64_t token = s2::PackLibrarySwitchToken(s2::NextLibrarySwitchCounter(navCounter_), lp->bank, lp->slot);
    AddOutputPoint(out, kPatchNavTokenParamId, 0, double(token) / kPatchNavTokenScale);
}

tresult PLUGIN_API OxoSynth2Processor::process(Vst::ProcessData &data) {
    const MtsEspClient::Block tuningBlock(mtsEsp_);
    const bool tuningConnected = tuningBlock.Connected();
    if (tuningConnected != mtsEspConnected_) {
        mtsEspConnected_ = tuningConnected;
        synth_.SetNoteTuning(tuningConnected ? &mtsEsp_ : nullptr,
                             tuningConnected ? MtsEspClient::Pitch : nullptr);
        if (!tuningConnected) synth_.ResetVoiceTuning();
    }
    using Point = TimedInput;
    if (panic_.exchange(false)) synth_.Panic();
    if (clearBankSelect_.exchange(false, std::memory_order_acquire)) {
        bankSelect_.Reset();
        ++audioSwitchGen_;
    }
    if (clearDelay_.exchange(false)) { // a patch load, before its parameter edits
        synth_.ClearDelay();
        synth_.BeginPatchChange();
        ++audioSwitchGen_;
    }
    if (pending_.exchange(false)) {
        for (int i = 0; i < s2::kParamCount; ++i) synth_.SetParam(i, values_[i].load());
        synth_.SetVolume(volume_.load());
        ++audioSwitchGen_;
    }
    applyLoadedPatch(data.outputParameterChanges);
    if (const Vst::ProcessContext *ctx = data.processContext) {
        const bool playing = (ctx->state & Vst::ProcessContext::kPlaying) != 0;
        synth_.SetTransport((ctx->state & Vst::ProcessContext::kTempoValid) ? ctx->tempo : 120.0,
                            (ctx->state & Vst::ProcessContext::kProjectTimeMusicValid) ? ctx->projectTimeMusic : 0.0,
                            playing);
    }

    // Sample-accurate: parameter points and MIDI events merged by offset.
    std::vector<Point> &points = inputs_;
    points.clear();
    if (Vst::IParameterChanges *changes = data.inputParameterChanges) {
        for (int32 i = 0; i < changes->getParameterCount(); ++i) {
            Vst::IParamValueQueue *queue = changes->getParameterData(i);
            if (!queue) continue;
            for (int32 p = 0; p < queue->getPointCount(); ++p) {
                int32 offset = 0;
                Vst::ParamValue value = 0;
                if (queue->getPoint(p, offset, value) == kResultOk)
                    points.push_back({offset, 0, queue->getParameterId(), value, {}});
            }
        }
    }
    if (Vst::IEventList *events = data.inputEvents) {
        for (int32 i = 0; i < events->getEventCount(); ++i) {
            Vst::Event e{};
            if (events->getEvent(i, e) == kResultOk) points.push_back({e.sampleOffset, 1, 0, 0, e});
        }
    }
    // At equal sample offsets, enforce MIDI 1.0 order: Bank Select MSB (CC 0)
    // -> LSB (CC 32) -> Program Change -> other CCs / host parameter automation
    // -> Note events, so bar-1 automation after a Program Change is preserved.
    auto orderRank = [](const Point &p) -> int {
        if (p.kind != 0) return 4;
        if (p.id == kCcParamIdBase + s2::kBankSelectMsbCc) return 0;
        if (p.id == kCcParamIdBase + s2::kBankSelectLsbCc) return 1;
        if (p.id == kProgramParamId) return 2;
        return 3;
    };
    std::stable_sort(points.begin(), points.end(), [&](const Point &a, const Point &b) {
        if (a.offset != b.offset) return a.offset < b.offset;
        return orderRank(a) < orderRank(b);
    });

    if (data.numOutputs < 1 || data.outputs[0].numChannels < 2) {
        for (const Point &p : points)
            if (p.kind == 0) applyParameter(p.id, p.value, p.offset, data.outputParameterChanges);
        return kResultOk;
    }
    synth_.BeginBlock(data.numSamples);
    float *left = data.outputs[0].channelBuffers32[0];
    float *right = data.outputs[0].channelBuffers32[1];
    int32 pos = 0;
    for (const Point &p : points) {
        const bool note = p.kind == 1 && (p.event.type == Vst::Event::kNoteOnEvent || p.event.type == Vst::Event::kNoteOffEvent);
        const int32 at = std::clamp(note ? int32(s2::NoteEventOffset(p.offset)) : p.offset, pos, data.numSamples);
        if (at > pos) {
            synth_.Render(left + pos, right + pos, at - pos);
            pos = at;
        }
        if (p.kind == 0) {
            applyParameter(p.id, p.value, at, data.outputParameterChanges);
        } else if (p.event.type == Vst::Event::kNoteOnEvent) {
            const auto &note = p.event.noteOn;
            synth_.NoteOn(note.pitch, std::clamp(int(std::lround(note.velocity * 127.f)), 1, 127), note.channel);
        } else if (p.event.type == Vst::Event::kNoteOffEvent) {
            synth_.NoteOff(p.event.noteOff.pitch, p.event.noteOff.channel);
        }
    }
    if (pos < data.numSamples) synth_.Render(left + pos, right + pos, data.numSamples - pos);
    const uint64_t voices = synth_.VoiceStates();
    for (int w = 0; w < kVoiceStateParamCount; ++w) {
        const uint64_t word = voices >> (16 * w) & 0xFFFF;
        if (word != (sentVoices_ >> (16 * w) & 0xFFFF))
            AddOutputPoint(data.outputParameterChanges, kVoiceStateParamIdBase + Vst::ParamID(w), 0,
                           double(word) / kVoiceStateScale);
    }
    sentVoices_ = voices;
    data.outputs[0].silenceFlags = 0;
    return kResultOk;
}

} // namespace oxo
