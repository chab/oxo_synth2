#pragma once

// MIDI 1.0 Bank Select: two Control Change messages, any channel,
// https://midi.org/midi-1-0-detailed-specification ("Bank Select MSB" =
// CC number 0, "Bank Select LSB" = CC number 32). CC 0 / CC 32 are never
// MIDI learn (IsLearnableCC excludes them). The 14-bit select
// (msb << 7) | lsb is the bank index (0-based) of the library; the spec
// sends MSB then LSB.

namespace oxo::s2 {

inline constexpr int kBankSelectMsbCc = 0;
inline constexpr int kBankSelectLsbCc = 32;

// The accumulated select (an unset byte = -1).
struct BankSelect {
    int msb = -1, lsb = -1;
    void SetMSB(int value) { msb = value & 127; }
    void SetLSB(int value) { lsb = value & 127; }
    // The spec sends MSB then LSB: the select is complete once the LSB
    // is set (an MSB without an LSB selects nothing).
    bool Complete() const { return lsb >= 0; }
    // The bank index (0-based), or -1 while incomplete.
    int Index() const { return Complete() ? ((msb >= 0 ? msb : 0) << 7) | lsb : -1; }
};

inline bool IsBankSelectCC(int cc) { return cc == kBankSelectMsbCc || cc == kBankSelectLsbCc; }

} // namespace oxo::s2
