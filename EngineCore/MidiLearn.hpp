#pragma once

// MIDI learn (Oxo Simple's model): a PLUGIN-GLOBAL table target -> CC
// number (0 = unassigned; CC 0 / Bank Select and the channel mode messages
// 120..127 can't be learned, `IsLearnableCC`). Not part of
// the patch, shared by every instance, nothing mapped by default (hosts replay
// controller state on session load, a factory mapping would silently reset
// parameters). One CC may drive several targets. CC values are absolute
// and scale linearly onto the parameter's full native range.
// Targets are the 99 patch parameters (0..98), the master volume (99) and
// two action targets: previous / next library patch (100 / 101; rising CC
// edge only, independent of the program change preference).
// Persisted as a flat JSON object {"<param/action key>": cc, ...} (keys =
// ParamInfo::key / LearnKey, stable).

#include "Params.hpp"

#include <array>
#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>

namespace oxo::s2 {

// MIDI learn targets after the 99 patch parameters: the master volume
// (kVolumeParamId = 99) and two patch navigation actions.
inline constexpr int kPrevPatchLearnId = kVolumeParamId + 1; // 100
inline constexpr int kNextPatchLearnId = kVolumeParamId + 2; // 101
inline constexpr int kMidiLearnCount = kNextPatchLearnId + 1; // 102

using MidiLearnTable = std::array<int, kMidiLearnCount>;

// A host parameter target (the 99 patch params + master volume); the hidden
// ctrl src / assign words (-1..65535) are not.
inline constexpr bool IsLearnableValue(int id) {
    if (id == kVolumeParamId) return true;
    return id >= 0 && id < kParamCount && kParams[id].max - kParams[id].min <= 4096;
}

// Action targets: previous / next library patch.
inline constexpr bool IsLearnableAction(int id) { return id == kPrevPatchLearnId || id == kNextPatchLearnId; }

// Every MIDI-learnable target (host parameters and actions).
inline constexpr bool IsLearnable(int id) { return IsLearnableValue(id) || IsLearnableAction(id); }

// CC 1..119 except CC 32 (Bank Select LSB; CC 0 is Bank Select MSB). 120..127
// are channel mode messages (All Sound Off, Reset All Controllers, All Notes
// Off...) that hosts send by themselves on stop / panic / loop jumps: learned,
// the armed control took the transport's All Notes Off (CC 123) when Live stopped.
inline constexpr bool IsLearnableCC(int cc) { return cc >= 1 && cc <= 119 && cc != 32; }

// 128-bit mask of CCs currently assigned to at least one learn target, so the
// audio thread skips the 102-target scan on unlearned CCs.
inline void BuildLearnedCcMask(const MidiLearnTable &table, uint64_t &lo, uint64_t &hi) {
    lo = 0;
    hi = 0;
    for (int id = 0; id < kMidiLearnCount; ++id) {
        const int cc = table[size_t(id)];
        if (!IsLearnable(id) || !IsLearnableCC(cc)) continue;
        if (cc < 64) lo |= uint64_t(1) << cc;
        else hi |= uint64_t(1) << (cc - 64);
    }
}

// MIDI buttons usually send 127 on press and 0 on release: an action fires
// only on the way up, so holding the button never retriggers.
inline constexpr bool IsRisingEdge(int previous, int value) { return previous < 64 && value >= 64; }

// JSON key / editor-facing name of a learn target.
inline constexpr const char *LearnKey(int id) {
    if (id == kVolumeParamId) return kVolumeParam.key;
    if (id == kPrevPatchLearnId) return "prev_patch";
    if (id == kNextPatchLearnId) return "next_patch";
    return id >= 0 && id < kParamCount ? kParams[id].key : nullptr;
}
inline constexpr const char *LearnName(int id) {
    if (id == kPrevPatchLearnId) return "previous patch";
    if (id == kNextPatchLearnId) return "next patch";
    if (id == kVolumeParamId) return kVolumeParam.name;
    return id >= 0 && id < kParamCount ? kParams[id].name : "";
}

// Absolute pickup: 0..127 -> [min..max], linear, rounded to nearest.
inline int32_t ScaledValueForCC(int id, int cc7) {
    if (!IsLearnableValue(id)) return 0;
    const ParamInfo &p = Info(id);
    const long v = cc7 < 0 ? 0 : cc7 > 127 ? 127 : cc7;
    return p.min + int32_t((v * (long(p.max) - p.min) + 63) / 127);
}

inline std::string EncodeMidiLearn(const MidiLearnTable &cc) {
    std::string out = "{";
    bool first = true;
    for (int i = 0; i < kMidiLearnCount; ++i) {
        if (!IsLearnable(i) || !IsLearnableCC(cc[i])) continue;
        out += first ? "\n" : ",\n";
        out += "  \"" + std::string(LearnKey(i)) + "\": " + std::to_string(cc[i]);
        first = false;
    }
    out += first ? "}\n" : "\n}\n";
    return out;
}

// Tolerant: unknown keys / bad values are skipped.
inline MidiLearnTable DecodeMidiLearn(std::string_view text) {
    MidiLearnTable cc{};
    size_t pos = 0;
    while ((pos = text.find('"', pos)) != std::string_view::npos) {
        const size_t end = text.find('"', pos + 1);
        if (end == std::string_view::npos) break;
        const std::string_view key = text.substr(pos + 1, end - pos - 1);
        size_t q = text.find(':', end);
        pos = end + 1;
        if (q == std::string_view::npos) break;
        ++q;
        while (q < text.size() && std::isspace(static_cast<unsigned char>(text[q]))) ++q;
        int value = 0, digits = 0;
        while (q < text.size() && std::isdigit(static_cast<unsigned char>(text[q])) && digits < 4)
            value = value * 10 + (text[q++] - '0'), ++digits;
        if (!digits || !IsLearnableCC(value)) continue;
        for (int i = 0; i < kMidiLearnCount; ++i) {
            const char *k = LearnKey(i);
            if (IsLearnable(i) && k && key == k) cc[size_t(i)] = value;
        }
    }
    return cc;
}

} // namespace oxo::s2
