#include "TestFramework.hpp"

#include "../EditorCore/SynthEditorCore.hpp"
#include "../EngineCore/BankSelect.hpp"
#include "../EngineCore/MidiLearn.hpp"

#include <filesystem>
#include <fstream>

using namespace oxo;
using namespace oxo::s2;
namespace fs = std::filesystem;

namespace {
void WriteFile(const fs::path &p, const std::string &text) { std::ofstream(p, std::ios::binary) << text; }

fs::path FreshDir(const char *name) {
    const fs::path root = fs::temp_directory_path() / name;
    fs::remove_all(root);
    fs::create_directories(root);
    return root;
}
} // namespace

namespace oxo {
// The engine core tests link without the platform's Trash implementation
// (LinuxTrash.cpp / the mac .mm); the bank select tests never trash.
bool MoveToTrash(const std::filesystem::path &) { return false; }
}

// The audio side's MIDI bank select (CC 0 = MSB, CC 32 = LSB): the
// accumulator, the index (msb << 7) | lsb, and the CC numbers.
OXO_TEST(BankSelectAccumulates) {
    BankSelect b;
    OXO_EXPECT(!b.Complete());
    OXO_EXPECT_EQ(b.Index(), -1);
    b.SetMSB(5);
    OXO_EXPECT(!b.Complete());
    OXO_EXPECT_EQ(b.Index(), -1);
    b.SetLSB(3);
    OXO_EXPECT(b.Complete());
    OXO_EXPECT_EQ(b.Index(), (5 << 7) | 3);
    // an LSB without an MSB selects with MSB 0
    BankSelect c;
    c.SetLSB(7);
    OXO_EXPECT(c.Complete());
    OXO_EXPECT_EQ(c.Index(), 7);
    c.SetMSB(1);
    OXO_EXPECT_EQ(c.Index(), (1 << 7) | 7);
}

OXO_TEST(BankSelectCCNumbers) {
    OXO_EXPECT(IsBankSelectCC(kBankSelectMsbCc));
    OXO_EXPECT(IsBankSelectCC(kBankSelectLsbCc));
    OXO_EXPECT(!IsBankSelectCC(1));
    OXO_EXPECT(!IsBankSelectCC(64));
    OXO_EXPECT(!IsBankSelectCC(0xE0));
}

// CC 0 / CC 32 are bank select, never MIDI learn; 1..119 except 32, and
// not 120..127.
OXO_TEST(IsLearnableCCExcludesBankSelect) {
    OXO_EXPECT(!IsLearnableCC(0));
    OXO_EXPECT(IsLearnableCC(1));
    OXO_EXPECT(IsLearnableCC(31));
    OXO_EXPECT(!IsLearnableCC(32));
    OXO_EXPECT(IsLearnableCC(33));
    OXO_EXPECT(IsLearnableCC(119));
    OXO_EXPECT(!IsLearnableCC(120));
    OXO_EXPECT(!IsLearnableCC(127));
}

// The UI side: BankSelect(index) switches the current bank to the one at
// `index` (0-based); the current program becomes none in it.
class DummyCore final : public SynthEditorCore {
public:
    int32_t NativeValue(int id) override { (void)id; return 0; }
    void BeginEdit(int id) override { (void)id; }
    void PerformEdit(int id, int32_t value) override { (void)id; (void)value; }
    void EndEdit(int id) override { (void)id; }
    int32_t MidiCC(int id) override { (void)id; return 0; }
    void SetMidiCC(int id, int32_t cc) override { (void)id; (void)cc; }
    int32_t LastCC() override { return 0; }
    uint64_t VoiceStates() override { return 0; }
    void AllNotesOff() override {}
};

OXO_TEST(BankSelectSwitchesTheCurrentBank) {
    const fs::path root = FreshDir("oxo_s2_bankselect_test");
    fs::create_directories(root / "A");
    fs::create_directories(root / "B");
    WriteFile(root / "A" / "001.sy1", "A\nver=112\n");
    WriteFile(root / "B" / "001.sy1", "B\nver=112\n");
    DummyCore core;
    core.ConfigureLibrary(root);
    core.Library().Rescan();
    std::vector<std::string> names;
    for (const auto &b : core.Library().Library().Banks()) names.push_back(b.name);
    int aIndex = -1, bIndex = -1;
    for (size_t i = 0; i < names.size(); ++i) {
        if (names[i] == std::string("A")) aIndex = int(i);
        if (names[i] == std::string("B")) bIndex = int(i);
    }
    OXO_EXPECT(aIndex >= 0);
    OXO_EXPECT(bIndex >= 0);
    // out of range: no bank
    OXO_EXPECT(!core.BankSelect(1000));
    OXO_EXPECT_EQ(core.Program().slot, -1);
    // the B bank becomes the current bank; the current program becomes none
    OXO_EXPECT(core.BankSelect(bIndex));
    OXO_EXPECT_EQ(core.Program().bank, std::string("B"));
    OXO_EXPECT_EQ(core.Program().slot, -1);
    // a recorded select is adopted on the poll
    core.SetBankSelect(aIndex);
    core.PollBankSelect();
    OXO_EXPECT_EQ(core.Program().bank, std::string("A"));
    OXO_EXPECT_EQ(core.Program().slot, -1);
    fs::remove_all(root);
}
