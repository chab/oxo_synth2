#pragma once

// MIDI program change: program 0..127 = slot 001..128 of the CURRENT bank
// (the bank of the last library program loaded; Init / a patch file keep
// it). The UI side reads that bank (ReadProgramBank) and hands its values to
// the audio thread (ProgramMailbox), which switches at the event's offset by
// itself (editor closed too) and reports the slot back; the UI side then
// follows (name, LCD, session program).

#include "PatchLibrary.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace oxo::s2 {

// What the audio thread needs: each slot's values (clamped), plain data.
struct ProgramBankValues {
    std::array<uint8_t, kBankSlots> present{};
    std::array<PatchValues, kBankSlots> values{};
};

// The UI side's copy: the patches (names for the LCD / host program list).
struct ProgramBankPatches {
    std::array<bool, kBankSlots> present{};
    std::array<Sy1Patch, kBankSlots> patches;

    ProgramBankValues Values() const {
        ProgramBankValues v;
        for (size_t s = 0; s < size_t(kBankSlots); ++s) v.present[s] = present[s], v.values[s] = patches[s].values;
        return v;
    }
};

// `bank` = a LibraryProgram::bank token (kFactoryProgramBank or a folder
// relative to `root`). A missing / unreadable bank = every slot empty.
inline ProgramBankPatches ReadProgramBank(const std::filesystem::path &root, const std::filesystem::path &factory,
                                   const std::string &bank) {
    ProgramBankPatches out;
    PatchLibrary lib;
    if (bank == kFactoryProgramBank) lib.ScanBank(factory);
    else if (!root.empty()) lib.ScanBank(BankAbsolute(root, bank));
    if (lib.Banks().empty()) return out;
    for (size_t s = 0; s < size_t(kBankSlots); ++s) {
        Sy1Patch &p = out.patches[s];
        if (!lib.Load(0, s, p)) continue;
        for (int i = 0; i < kParamCount; ++i) p.values[size_t(i)] = ClampValue(i, p.values[size_t(i)]);
        out.present[s] = true;
    }
    return out;
}

// One writer thread hands objects to the audio thread: no lock, no
// allocation or free on the audio side. The writer frees what the audio
// thread let go of (and a published object it never picked up).
template <class T> class RtMailbox {
public:
    RtMailbox() = default;
    RtMailbox(const RtMailbox &) = delete;
    RtMailbox &operator=(const RtMailbox &) = delete;
    ~RtMailbox() {
        delete next_.load();
        delete retired_.load();
        delete current_;
    }

    // Writer (one thread at a time, never the audio thread).
    void Publish(std::unique_ptr<T> object) {
        delete next_.exchange(object.release(), std::memory_order_acq_rel);
        delete retired_.exchange(nullptr, std::memory_order_acquire);
    }

    // Audio thread: the latest object published (nullptr = none yet). A new
    // one waits while the previous one is still to be freed by the writer
    // (which the next Publish does first thing after handing it over).
    const T *Current() {
        if (next_.load(std::memory_order_relaxed) && !retired_.load(std::memory_order_acquire))
            if (T *n = next_.exchange(nullptr, std::memory_order_acquire)) {
                retired_.store(current_, std::memory_order_release);
                current_ = n;
            }
        return current_;
    }

private:
    std::atomic<T *> next_{nullptr}, retired_{nullptr};
    T *current_ = nullptr; // audio thread only
};

using ProgramMailbox = RtMailbox<ProgramBankValues>;

// Every library patch in browser order (banks in list order, slots 0..127),
// values clamped. The UI publishes this when a previous / next patch action
// is learned; the audio thread steps through it on a learned CC's rising edge.
struct ProgramLibraryEntry {
    int32_t bank = -1; // library bank index
    int32_t slot = -1;
    PatchValues values{};
};
struct ProgramLibraryValues {
    std::vector<ProgramLibraryEntry> entries;
};
using ProgramLibraryMailbox = RtMailbox<ProgramLibraryValues>;

inline ProgramLibraryValues ReadProgramLibrary(const PatchLibrary &lib) {
    ProgramLibraryValues out;
    const auto &banks = lib.Banks();
    for (size_t b = 0; b < banks.size(); ++b) {
        for (int s = 0; s < kBankSlots; ++s) {
            if (banks[b].slots[size_t(s)].Empty()) continue;
            Sy1Patch patch;
            if (!lib.Load(b, size_t(s), patch)) continue;
            ProgramLibraryEntry e;
            e.bank = int32_t(b);
            e.slot = s;
            for (int i = 0; i < kParamCount; ++i) e.values[size_t(i)] = ClampValue(i, patch.values[size_t(i)]);
            out.entries.push_back(e);
        }
    }
    return out;
}

// Next / previous present patch from (bank, slot), wrapping at the ends.
// Mirrors SynthModel.step / DesktopEditor::stepPatch: skip empty slots, roll
// into neighbouring banks. bank < 0 = no current bank (first / last entry);
// bank >= 0 with slot < 0 (Init / a patch file, but the bank is still
// current) starts at that bank's first / last patch. Returns an index into
// entries, -1 = none.
inline int StepProgramIndex(const ProgramLibraryValues &lib, int bank, int slot, int direction) {
    const auto &e = lib.entries;
    if (e.empty() || direction == 0) return -1;
    if (bank < 0) return direction > 0 ? 0 : int(e.size()) - 1;
    if (direction > 0) {
        const auto it = std::lower_bound(e.begin(), e.end(), std::pair<int, int>{bank, slot},
                                         [](const ProgramLibraryEntry &x, const std::pair<int, int> &k) {
                                             if (k.second < 0) return x.bank < k.first;
                                             return x.bank < k.first || (x.bank == k.first && x.slot <= k.second);
                                         });
        return it != e.end() ? int(it - e.begin()) : 0;
    }
    const auto it = std::lower_bound(e.begin(), e.end(), std::pair<int, int>{bank, slot},
                                     [](const ProgramLibraryEntry &x, const std::pair<int, int> &k) {
                                         if (k.second < 0) return x.bank <= k.first;
                                         return x.bank < k.first || (x.bank == k.first && x.slot < k.second);
                                     });
    return it != e.begin() ? int((it - e.begin()) - 1) : int(e.size()) - 1;
}

// Current library program position for the audio thread (UI -> DSP):
// bank = library bank index, -1 = none; slot -1 = no library program loaded
// (the bank stays the current one after Init / a patch file).
struct ProgramPosition {
    int32_t bank = -1;
    int32_t slot = -1;
    bool operator==(const ProgramPosition &) const = default;
};
inline uint64_t PackProgramPosition(int bank, int slot) {
    return (uint64_t(uint32_t(bank)) << 32) | uint64_t(uint32_t(slot));
}
inline ProgramPosition UnpackProgramPosition(uint64_t p) {
    return {int32_t(uint32_t(p >> 32)), int32_t(uint32_t(p))};
}

// Audio thread -> UI result of a cross-bank library switch:
// counter (3 bits, 1..7, never 0) << 21 | bank (14 bits, 0..16383) << 7 | slot (7 bits).
// 24 bits total so the value survives hosts that store normalized parameters
// as IEEE-754 float (24-bit mantissa), e.g. Carla, and never collides with
// an uninitialized 0.0 parameter value.
inline uint32_t NextLibrarySwitchCounter(uint32_t &counter) {
    counter = (counter % 7u) + 1u;
    return counter;
}
inline uint64_t PackLibrarySwitchToken(uint32_t counter, int bank, int slot) {
    return (uint64_t(counter & 7u) << 21) | (uint64_t(uint32_t(bank) & 0x3FFFu) << 7) |
           uint64_t(uint32_t(slot) & 127u);
}
struct LibrarySwitchToken {
    uint32_t counter = 0;
    int32_t bank = -1;
    int32_t slot = -1;
};
inline LibrarySwitchToken UnpackLibrarySwitchToken(uint64_t token) {
    return {uint32_t((token >> 21) & 7u), int32_t((token >> 7) & 0x3FFFu), int32_t(token & 127u)};
}

// Flat binary for the VST3 message carrying ProgramLibraryValues.
inline std::vector<uint8_t> EncodeProgramLibrary(const ProgramLibraryValues &lib) {
    constexpr size_t kEntrySize = 2 * sizeof(int32_t) + sizeof(PatchValues);
    std::vector<uint8_t> out(4 + lib.entries.size() * kEntrySize);
    const uint32_t count = uint32_t(lib.entries.size());
    std::memcpy(out.data(), &count, sizeof count);
    uint8_t *p = out.data() + 4;
    for (const ProgramLibraryEntry &e : lib.entries) {
        const int32_t fields[2] = {e.bank, e.slot};
        std::memcpy(p, fields, sizeof fields);
        p += sizeof fields;
        std::memcpy(p, e.values.data(), sizeof(PatchValues));
        p += sizeof(PatchValues);
    }
    return out;
}
inline bool DecodeProgramLibrary(const uint8_t *data, size_t size, ProgramLibraryValues &out) {
    out.entries.clear();
    constexpr size_t kEntrySize = 2 * sizeof(int32_t) + sizeof(PatchValues);
    if (!data || size < 4) return false;
    uint32_t count = 0;
    std::memcpy(&count, data, sizeof count);
    if (size - 4 < size_t(count) * kEntrySize) return false;
    out.entries.resize(size_t(count));
    const uint8_t *p = data + 4;
    for (ProgramLibraryEntry &e : out.entries) {
        int32_t fields[2];
        std::memcpy(fields, p, sizeof fields);
        p += sizeof fields;
        e.bank = fields[0];
        e.slot = fields[1];
        std::memcpy(e.values.data(), p, sizeof(PatchValues));
        p += sizeof(PatchValues);
    }
    return true;
}

// Audio thread: `synth` switches to `values` like a browser load (the delay
// empties, the patch lands at silence, notes keep playing).
template <class SynthT> const PatchValues *SwitchProgramValues(SynthT &synth, const PatchValues *values) {
    if (!values) return nullptr;
    synth.ClearDelay();
    synth.BeginPatchChange();
    synth.SetPatch(*values);
    return values;
}

// Audio thread: `synth` switches to `program` of `bank` like a browser load
// (the delay empties, the patch lands at silence, notes keep playing).
// Returns the values now playing, nullptr = no such patch (ignored).
template <class SynthT> const PatchValues *SwitchProgram(SynthT &synth, const ProgramBankValues *bank, int program) {
    if (!bank || program < 0 || program >= kBankSlots || !bank->present[size_t(program)]) return nullptr;
    return SwitchProgramValues(synth, &bank->values[size_t(program)]);
}

// "NNN:name" (the LCD's form), for a host's program list.
inline std::string ProgramLabel(const ProgramBankPatches &bank, int slot) {
    char n[16]; // room for any int: GCC's -Wformat-truncation cannot see slot's range
    std::snprintf(n, sizeof n, "%03d:", slot + 1);
    return n + (bank.present[size_t(slot)] ? bank.patches[size_t(slot)].name : std::string("----"));
}

} // namespace oxo::s2
