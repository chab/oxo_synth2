#include "TestFramework.hpp"

#include "../EngineCore/MidiLearn.hpp"

using namespace oxo::s2;

OXO_TEST(MidiLearnScalesOverFullRange) {
    OXO_EXPECT_EQ(ScaledValueForCC(kFilterFreq, 0), 0);
    OXO_EXPECT_EQ(ScaledValueForCC(kFilterFreq, 127), 127);
    OXO_EXPECT_EQ(ScaledValueForCC(kFilterFreq, 64), 64);
    OXO_EXPECT_EQ(ScaledValueForCC(kOscKeyShift, 0), -24);
    OXO_EXPECT_EQ(ScaledValueForCC(kOscKeyShift, 127), 24);
    OXO_EXPECT_EQ(ScaledValueForCC(kArpOn, 63), 0); // switches flip at 64
    OXO_EXPECT_EQ(ScaledValueForCC(kArpOn, 64), 1);
    OXO_EXPECT_EQ(ScaledValueForCC(kLfo1Dest, 0), 1);
    OXO_EXPECT_EQ(ScaledValueForCC(kLfo1Dest, 127), 7);
}

OXO_TEST(MidiLearnHiddenWordsNotLearnable) {
    OXO_EXPECT(!IsLearnable(kCtrlSrc1));
    OXO_EXPECT(!IsLearnable(kCtrlAssign2));
    OXO_EXPECT(IsLearnable(kPolyphony));
    OXO_EXPECT(IsLearnable(kFilterFreq));
}

OXO_TEST(MidiLearnRoundTrip) {
    MidiLearnTable t{};
    t[kFilterFreq] = 74;
    t[kFilterRes] = 71;
    t[kAmpRelease] = 74; // one CC, several params
    t[kCtrlSrc1] = 5;    // not learnable: dropped
    const MidiLearnTable back = DecodeMidiLearn(EncodeMidiLearn(t));
    OXO_EXPECT_EQ(back[kFilterFreq], 74);
    OXO_EXPECT_EQ(back[kFilterRes], 71);
    OXO_EXPECT_EQ(back[kAmpRelease], 74);
    OXO_EXPECT_EQ(back[kCtrlSrc1], 0);
    OXO_EXPECT_EQ(DecodeMidiLearn(EncodeMidiLearn(MidiLearnTable{}))[kFilterFreq], 0);
    OXO_EXPECT_EQ(DecodeMidiLearn("{\"bogus\": 3, \"filter_freq\": 300, \"pan\":10}")[kPan], 10);
    OXO_EXPECT_EQ(DecodeMidiLearn("{\"filter_freq\": 300}")[kFilterFreq], 0);
}

// Channel mode messages (120..127) and Bank Select (CC 0 MSB, CC 32 LSB) are
// never learned.
OXO_TEST(MidiLearnSkipsChannelModeMessages) {
    OXO_EXPECT(!IsLearnableCC(0));
    OXO_EXPECT(IsLearnableCC(1));
    OXO_EXPECT(IsLearnableCC(31));
    OXO_EXPECT(!IsLearnableCC(32));
    OXO_EXPECT(IsLearnableCC(33));
    OXO_EXPECT(IsLearnableCC(119));
    OXO_EXPECT(!IsLearnableCC(120));
    OXO_EXPECT(!IsLearnableCC(123));
    OXO_EXPECT(!IsLearnableCC(127));
    MidiLearnTable t{};
    t[kFilterFreq] = 123;
    t[kFilterRes] = 119;
    t[kVolumeParamId] = 32;
    const MidiLearnTable back = DecodeMidiLearn(EncodeMidiLearn(t));
    OXO_EXPECT_EQ(back[kFilterFreq], 0);
    OXO_EXPECT_EQ(back[kFilterRes], 119);
    OXO_EXPECT_EQ(back[kVolumeParamId], 0);
    OXO_EXPECT_EQ(DecodeMidiLearn("{\"filter_freq\": 123, \"volume\": 32}")[kVolumeParamId], 0);
}

// Master volume (99) and previous / next patch actions (100 / 101) share the
// learn table with the 99 patch parameters.
OXO_TEST(MidiLearnVolumeAndPatchActions) {
    OXO_EXPECT_EQ(kPrevPatchLearnId, 100);
    OXO_EXPECT_EQ(kNextPatchLearnId, 101);
    OXO_EXPECT_EQ(kMidiLearnCount, 102);
    OXO_EXPECT(IsLearnableValue(kVolumeParamId));
    OXO_EXPECT(IsLearnableAction(kPrevPatchLearnId) && IsLearnableAction(kNextPatchLearnId));
    OXO_EXPECT(IsLearnable(kVolumeParamId) && IsLearnable(kPrevPatchLearnId) && IsLearnable(kNextPatchLearnId));
    OXO_EXPECT(!IsLearnable(-1) && !IsLearnable(kMidiLearnCount));
    OXO_EXPECT(!IsLearnableValue(kPrevPatchLearnId) && !IsLearnableValue(kNextPatchLearnId));
    OXO_EXPECT(IsLearnable(kVolumeParamId) && IsLearnable(kPolyphony) && !IsLearnable(kCtrlSrc1));
    OXO_EXPECT(ScaledValueForCC(kVolumeParamId, 0) == 0);
    OXO_EXPECT(ScaledValueForCC(kVolumeParamId, 64) == 64);
    OXO_EXPECT(ScaledValueForCC(kVolumeParamId, 127) == 127);
    OXO_EXPECT(ScaledValueForCC(kPrevPatchLearnId, 127) == 0); // actions are not scaled values

    MidiLearnTable t{};
    t[kVolumeParamId] = 7;
    t[kPrevPatchLearnId] = 20;
    t[kNextPatchLearnId] = 21;
    t[kFilterFreq] = 74;
    const std::string json = EncodeMidiLearn(t);
    OXO_EXPECT(json.find("\"volume\": 7") != std::string::npos);
    OXO_EXPECT(json.find("\"prev_patch\": 20") != std::string::npos);
    OXO_EXPECT(json.find("\"next_patch\": 21") != std::string::npos);
    const MidiLearnTable back = DecodeMidiLearn(json);
    OXO_EXPECT_EQ(back[kVolumeParamId], 7);
    OXO_EXPECT_EQ(back[kPrevPatchLearnId], 20);
    OXO_EXPECT_EQ(back[kNextPatchLearnId], 21);
    OXO_EXPECT_EQ(back[kFilterFreq], 74);
    uint64_t lo = 0, hi = 0;
    BuildLearnedCcMask(back, lo, hi);
    OXO_EXPECT((lo & (uint64_t(1) << 7)) != 0);
    OXO_EXPECT((lo & (uint64_t(1) << 20)) != 0);
    OXO_EXPECT((lo & (uint64_t(1) << 21)) != 0);
    OXO_EXPECT((hi & (uint64_t(1) << (74 - 64))) != 0);
    OXO_EXPECT((lo & (uint64_t(1) << 5)) == 0);
    const MidiLearnTable parsed = DecodeMidiLearn("{\"prev_patch\": 33, \"next_patch\": 120, \"volume\": 6}");
    OXO_EXPECT_EQ(parsed[kPrevPatchLearnId], 33);
    OXO_EXPECT_EQ(parsed[kNextPatchLearnId], 0); // 120 is a channel mode message
    OXO_EXPECT_EQ(parsed[kVolumeParamId], 6);
    OXO_EXPECT(std::string(LearnKey(kVolumeParamId)) == "volume");
    OXO_EXPECT(std::string(LearnKey(kPrevPatchLearnId)) == "prev_patch");
    OXO_EXPECT(std::string(LearnKey(kNextPatchLearnId)) == "next_patch");
    OXO_EXPECT(std::string(LearnName(kVolumeParamId)) == "volume");
    OXO_EXPECT(std::string(LearnName(kPrevPatchLearnId)) == "previous patch");
    OXO_EXPECT(std::string(LearnName(kNextPatchLearnId)) == "next patch");
}

// Patch navigation buttons fire once per press (the release / a held
// controller value never retriggers).
OXO_TEST(MidiLearnRisingEdge) {
    OXO_EXPECT(IsRisingEdge(0, 64));
    OXO_EXPECT(IsRisingEdge(0, 127));
    OXO_EXPECT(IsRisingEdge(63, 64));
    OXO_EXPECT(!IsRisingEdge(64, 127)); // held down
    OXO_EXPECT(!IsRisingEdge(127, 127));
    OXO_EXPECT(!IsRisingEdge(127, 0)); // release
    OXO_EXPECT(!IsRisingEdge(0, 63));
    OXO_EXPECT(IsRisingEdge(0, 64)); // next press fires again
}
