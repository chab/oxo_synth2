#include "TestFramework.hpp"

#include "../EngineCore/BankSelect.hpp"

using namespace oxo::s2;

OXO_TEST(BankSelectConstants) {
    OXO_EXPECT(IsBankSelectCC(kBankSelectMsbCc));
    OXO_EXPECT(IsBankSelectCC(kBankSelectLsbCc));
    OXO_EXPECT(!IsBankSelectCC(1));
    OXO_EXPECT(!IsBankSelectCC(31));
    OXO_EXPECT(!IsBankSelectCC(33));
    OXO_EXPECT_EQ(kBankSelectMsbCc, 0);
    OXO_EXPECT_EQ(kBankSelectLsbCc, 32);
}

OXO_TEST(BankSelectMidi10Latching) {
    BankSelect bs;
    OXO_EXPECT(!bs.Active());
    OXO_EXPECT_EQ(bs.Index(), -1);

    // MSB alone activates with LSB = 0 (MIDI 1.0 MSB-only controllers)
    bs.SetMSB(2);
    OXO_EXPECT(bs.Active());
    OXO_EXPECT_EQ(bs.Index(), 2 << 7);

    // LSB refines the latched MSB
    bs.SetLSB(5);
    OXO_EXPECT(bs.Active());
    OXO_EXPECT_EQ(bs.Index(), (2 << 7) | 5);

    // Per MIDI 1.0 14-bit controller rule, a new MSB resets LSB to 0
    bs.SetMSB(0);
    OXO_EXPECT_EQ(bs.Index(), 0);
    bs.SetLSB(5);
    OXO_EXPECT_EQ(bs.Index(), 5);

    // Full 14-bit range (0..16383) and 7-bit clamping
    bs.SetMSB(127);
    bs.SetLSB(127);
    OXO_EXPECT_EQ(bs.Index(), 16383);
    bs.SetMSB(200);
    bs.SetLSB(-3);
    OXO_EXPECT_EQ(bs.Index(), (127 << 7) | 0);

    // Reset clears latched state (UI bank switch / Program change off)
    bs.Reset();
    OXO_EXPECT(!bs.Active());
    OXO_EXPECT_EQ(bs.Index(), -1);

    // LSB alone activates with MSB = 0 (LSB-only controllers / 0..127 banks)
    bs.SetLSB(3);
    OXO_EXPECT(bs.Active());
    OXO_EXPECT_EQ(bs.Index(), 3);
}
