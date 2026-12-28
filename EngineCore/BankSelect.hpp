#pragma once

#include <algorithm>

// MIDI 1.0 Bank Select (MIDI 1.0 Detailed Specification, "BANK SELECT"):
// CC 0 (00H) = Bank Select MSB, CC 32 (20H) = Bank Select LSB, any channel.
// Together they form a 14-bit bank index (msb << 7) | lsb (0..16383, matching
// MIDI's Bank 1..16384; Synth2 addresses library banks 0..16382, reserving
// 16383 as kCurrentBankToken). Per the spec:
//   - A new MSB resets the LSB to 0 (14-bit controller rule; MSB-only senders
//     get coarse bank changes, MSB+LSB pairs set the full 14-bit value, and
//     LSB-only senders keep the last MSB, 0 initially).
//   - Bank Select alone never changes the sound or program: the receiver
//     remembers the bank number for the following Program Change, and
//     subsequent singular Program Changes stay in that bank until a new Bank
//     Select or a UI bank/program load.
// CC 0 and CC 32 are never MIDI-learnable (MidiLearn.hpp `IsLearnableCC`).

namespace oxo::s2 {

inline constexpr int kBankSelectMsbCc = 0;
inline constexpr int kBankSelectLsbCc = 32;

inline constexpr bool IsBankSelectCC(int cc) { return cc == kBankSelectMsbCc || cc == kBankSelectLsbCc; }

struct BankSelect {
    int msb = 0, lsb = 0;
    bool active = false;

    void SetMSB(int value) {
        msb = std::clamp(value, 0, 127);
        lsb = 0;
        active = true;
    }
    void SetLSB(int value) {
        lsb = std::clamp(value, 0, 127);
        active = true;
    }
    void Reset() {
        msb = 0;
        lsb = 0;
        active = false;
    }
    bool Active() const { return active; }
    // 0-based 14-bit bank index (0..16383), or -1 if no bank select is active.
    int Index() const { return active ? ((msb << 7) | lsb) : -1; }
};

} // namespace oxo::s2
