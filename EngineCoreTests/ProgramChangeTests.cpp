#include "TestFramework.hpp"

#include "../EngineCore/ProgramChange.hpp"
#include "../EngineCore/Synth.hpp"

#include <cmath>
#include <vector>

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

// The current bank as the browser shows it: numbered files on their slot,
// the others in the free slots; values clamped; the factory token; a bank
// that is gone = no programs.
OXO_TEST(ProgramBankReadsTheBrowserSlots) {
    const fs::path root = FreshDir("oxo_s2_program_bank_test");
    const fs::path factory = FreshDir("oxo_s2_program_bank_factory");
    fs::create_directories(root / "Sets" / "A");
    WriteFile(root / "Sets" / "A" / "003.sy1", "Third\nver=112\n19,10\n");
    WriteFile(root / "Sets" / "A" / "Named.sy1", "Named\nver=112\n19,999\n");
    WriteFile(root / "Loose.sy1", "Loose\nver=112\n");
    WriteFile(factory / "001.sy1", "INIT\nver=112\n");

    const ProgramBankPatches a = ReadProgramBank(root, factory, "Sets/A");
    OXO_EXPECT(a.present[0] && a.present[2] && !a.present[1] && !a.present[3]);
    OXO_EXPECT(a.patches[0].name == "Named" && a.patches[2].name == "Third");
    OXO_EXPECT_EQ(a.patches[2].values[19], 10);
    OXO_EXPECT_EQ(a.patches[0].values[19], Info(19).max);
    OXO_EXPECT(ProgramLabel(a, 2) == "003:Third" && ProgramLabel(a, 1) == "002:----");
    const ProgramBankValues v = a.Values();
    OXO_EXPECT(v.present[2] && !v.present[1] && v.values[2][19] == 10);

    const ProgramBankPatches r = ReadProgramBank(root, factory, ""); // the root's loose patches
    OXO_EXPECT(r.present[0] && r.patches[0].name == "Loose" && !r.present[1]);
    const ProgramBankPatches f = ReadProgramBank(root, factory, kFactoryProgramBank);
    OXO_EXPECT(f.present[0] && f.patches[0].name == "INIT");
    const ProgramBankPatches gone = ReadProgramBank(root, factory, "Missing");
    OXO_EXPECT(std::none_of(gone.present.begin(), gone.present.end(), [](bool b) { return b; }));
    const ProgramBankPatches noFactory = ReadProgramBank(root, {}, kFactoryProgramBank);
    OXO_EXPECT(!noFactory.present[0]);
}

// The audio side sees the latest object published; older ones are freed by
// the writer, never by the reader.
OXO_TEST(RtMailboxHandsTheLatestObject) {
    RtMailbox<int> box;
    OXO_EXPECT(box.Current() == nullptr);
    box.Publish(std::make_unique<int>(1));
    OXO_EXPECT(box.Current() && *box.Current() == 1);
    box.Publish(std::make_unique<int>(2));
    box.Publish(std::make_unique<int>(3)); // 2 never reached the reader
    OXO_EXPECT(*box.Current() == 3);
    OXO_EXPECT(*box.Current() == 3);
    box.Publish(std::make_unique<int>(4)); // frees 1, which the reader retired
    OXO_EXPECT(*box.Current() == 4);
}

// A program change switches the engine like a browser load (after the
// switch's fade); an empty slot or no bank changes nothing.
OXO_TEST(ProgramChangeSwitchesTheEngine) {
    Synth synth;
    synth.SetSampleRate(48000);
    auto bank = std::make_unique<ProgramBankValues>();
    bank->present[5] = 1;
    bank->values[5] = synth.Values();
    bank->values[5][kFilterFreq] = 17;
    OXO_EXPECT(SwitchProgram(synth, nullptr, 5) == nullptr);
    OXO_EXPECT(SwitchProgram(synth, bank.get(), 4) == nullptr);
    OXO_EXPECT(SwitchProgram(synth, bank.get(), 128) == nullptr);
    OXO_EXPECT(!synth.PatchChanging());
    const PatchValues *v = SwitchProgram(synth, bank.get(), 5);
    OXO_EXPECT(v == &bank->values[5] && synth.PatchChanging());
    std::vector<float> l(48000), r(48000);
    synth.Render(l.data(), r.data(), 48000);
    OXO_EXPECT(!synth.PatchChanging());
    OXO_EXPECT_EQ(synth.Param(kFilterFreq), 17);
}

// Every library patch in browser order (banks in list order, slots 0..127),
// values clamped; stepping skips empty slots, rolls banks and wraps.
OXO_TEST(ProgramLibrarySnapshotAndStepping) {
    const fs::path root = FreshDir("oxo_s2_program_library_root");
    const fs::path factory = FreshDir("oxo_s2_program_library_factory");
    fs::create_directories(root / "A");
    fs::create_directories(root / "B");
    WriteFile(root / "A" / "001.sy1", "A1\nver=112\n19,1\n");
    WriteFile(root / "A" / "003.sy1", "A3\nver=112\n19,3\n");
    WriteFile(root / "B" / "002.sy1", "B2\nver=112\n19,2\n");
    WriteFile(factory / "001.sy1", "INIT\nver=112\n");

    PatchLibrary lib;
    lib.Scan(root, factory);
    OXO_EXPECT_EQ(int(lib.Banks().size()), 3); // factory, A, B
    const ProgramLibraryValues all = ReadProgramLibrary(lib);
    OXO_EXPECT_EQ(int(all.entries.size()), 4);
    OXO_EXPECT_EQ(all.entries[0].bank, 0);
    OXO_EXPECT_EQ(all.entries[0].slot, 0);
    OXO_EXPECT_EQ(all.entries[1].bank, 1);
    OXO_EXPECT_EQ(all.entries[1].slot, 0);
    OXO_EXPECT_EQ(all.entries[1].values[19], 1);
    OXO_EXPECT_EQ(all.entries[2].bank, 1);
    OXO_EXPECT_EQ(all.entries[2].slot, 2);
    OXO_EXPECT_EQ(all.entries[3].bank, 2);
    OXO_EXPECT_EQ(all.entries[3].slot, 1);

    // Next / previous from each place, wrapping and skipping empty slots.
    OXO_EXPECT_EQ(StepProgramIndex(all, 0, 0, 1), 1);  // factory 001 -> A 001
    OXO_EXPECT_EQ(StepProgramIndex(all, 0, 0, -1), 3); // -> last (B 002)
    OXO_EXPECT_EQ(StepProgramIndex(all, 1, 0, 1), 2);  // A 001 -> A 003 (slot 002 empty)
    OXO_EXPECT_EQ(StepProgramIndex(all, 1, 2, 1), 3);  // A 003 -> B 002
    OXO_EXPECT_EQ(StepProgramIndex(all, 2, 1, 1), 0);  // B 002 -> factory 001
    OXO_EXPECT_EQ(StepProgramIndex(all, 2, 1, -1), 2); // B 002 -> A 003
    OXO_EXPECT_EQ(StepProgramIndex(all, 1, 1, 1), 2);  // empty slot: next present
    OXO_EXPECT_EQ(StepProgramIndex(all, 1, 1, -1), 1); // empty slot: previous present
    // No current library program: bank stays known after Init / patch file.
    OXO_EXPECT_EQ(StepProgramIndex(all, 1, -1, 1), 1);  // A's first (A 001)
    OXO_EXPECT_EQ(StepProgramIndex(all, 1, -1, -1), 2); // A's last (A 003)
    OXO_EXPECT_EQ(StepProgramIndex(all, 2, -1, 1), 3);  // B's first
    OXO_EXPECT_EQ(StepProgramIndex(all, 2, -1, -1), 3); // B's last
    OXO_EXPECT_EQ(StepProgramIndex(all, -1, -1, 1), 0); // none: first
    OXO_EXPECT_EQ(StepProgramIndex(all, -1, -1, -1), 3); // none: last
    OXO_EXPECT_EQ(StepProgramIndex(all, 0, 0, 0), -1);  // no direction
    const ProgramLibraryValues empty;
    OXO_EXPECT_EQ(StepProgramIndex(empty, -1, -1, 1), -1);

    // Binary message round trip and position / token packing.
    const std::vector<uint8_t> blob = EncodeProgramLibrary(all);
    ProgramLibraryValues decoded;
    OXO_EXPECT(DecodeProgramLibrary(blob.data(), blob.size(), decoded));
    OXO_EXPECT_EQ(decoded.entries.size(), all.entries.size());
    OXO_EXPECT(decoded.entries[2].bank == 1 && decoded.entries[2].slot == 2 &&
               decoded.entries[2].values[19] == 3);
    OXO_EXPECT(!DecodeProgramLibrary(blob.data(), blob.size() - 1, decoded)); // truncated
    OXO_EXPECT(!DecodeProgramLibrary(nullptr, 0, decoded));

    const ProgramPosition pos = UnpackProgramPosition(PackProgramPosition(12345, 127));
    OXO_EXPECT(pos.bank == 12345 && pos.slot == 127);
    const ProgramPosition none = UnpackProgramPosition(PackProgramPosition(-1, -1));
    OXO_EXPECT(none.bank == -1 && none.slot == -1);
    uint32_t navCounter = 0;
    for (int i = 0; i < 16; ++i) {
        const uint32_t c = NextLibrarySwitchCounter(navCounter);
        OXO_EXPECT(c >= 1 && c <= 7); // never 0 (0 = uninitialized parameter)
    }
    const LibrarySwitchToken t = UnpackLibrarySwitchToken(PackLibrarySwitchToken(3, 12345, 101));
    OXO_EXPECT(t.counter == 3 && t.bank == 12345 && t.slot == 101);
    // Exact through a float normalized parameter (24-bit token).
    const uint64_t token = PackLibrarySwitchToken(7, 16383, 127);
    OXO_EXPECT_EQ(token, (uint64_t(1) << 24) - 1);
    const float normalized = float(token) / float(1 << 24);
    OXO_EXPECT_EQ(uint64_t(std::llround(double(normalized) * double(1 << 24))), token);
}

// A learned previous / next step switches the engine like a program change.
OXO_TEST(ProgramLibraryStepSwitchesTheEngine) {
    Synth synth;
    synth.SetSampleRate(48000);
    ProgramLibraryValues lib;
    ProgramLibraryEntry a;
    a.bank = 0;
    a.slot = 1;
    a.values = synth.Values();
    a.values[kFilterFreq] = 12;
    ProgramLibraryEntry b;
    b.bank = 1;
    b.slot = 0;
    b.values = synth.Values();
    b.values[kFilterFreq] = 88;
    lib.entries = {a, b};
    const int ia = StepProgramIndex(lib, -1, -1, 1);
    OXO_EXPECT_EQ(ia, 0);
    const PatchValues *v = SwitchProgramValues(synth, &lib.entries[size_t(ia)].values);
    OXO_EXPECT(v == &lib.entries[0].values && synth.PatchChanging());
    std::vector<float> l(48000), r(48000);
    synth.Render(l.data(), r.data(), 48000);
    OXO_EXPECT_EQ(synth.Param(kFilterFreq), 12);
    const int ib = StepProgramIndex(lib, a.bank, a.slot, 1);
    OXO_EXPECT_EQ(ib, 1);
    v = SwitchProgramValues(synth, &lib.entries[size_t(ib)].values);
    OXO_EXPECT(v == &lib.entries[1].values && synth.PatchChanging());
    synth.Render(l.data(), r.data(), 48000);
    OXO_EXPECT_EQ(synth.Param(kFilterFreq), 88);
    OXO_EXPECT_EQ(StepProgramIndex(lib, b.bank, b.slot, 1), 0); // wraps
    OXO_EXPECT(SwitchProgramValues(synth, nullptr) == nullptr);
}
