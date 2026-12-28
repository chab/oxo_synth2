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

// StepBankDirs walks library folders on demand without opening .sy1 files,
// skipping empty slots, rolling banks, wrapping, and handling Init (slot -1).
// Also checks ProgramPosition and 24-bit float-exact LibrarySwitchToken packing.
OXO_TEST(StepBankDirsAndTokenPacking) {
    const fs::path root = FreshDir("oxo_s2_program_library_root");
    const fs::path factory = FreshDir("oxo_s2_program_library_factory");
    fs::create_directories(root / "A");
    fs::create_directories(root / "B");
    WriteFile(root / "A" / "001.sy1", "A1\nver=112\n19,1\n");
    WriteFile(root / "A" / "003.sy1", "A3\nver=112\n19,3\n");
    WriteFile(root / "B" / "002.sy1", "B2\nver=112\n19,2\n");
    WriteFile(factory / "001.sy1", "INIT\nver=112\n");

    const auto dirs = ScanBankDirs(root, factory);
    OXO_EXPECT_EQ(int(dirs.size()), 3); // factory, A, B
    const auto step = [&](int b, int s, int delta) -> std::pair<int, int> {
        int ob = -1, os = -1;
        std::string f;
        return StepBankDirs(dirs, b, s, delta, ob, os, f) ? std::pair<int, int>{ob, os} : std::pair<int, int>{-1, -1};
    };
    OXO_EXPECT(step(0, 0, 1) == std::pair(1, 0));   // factory 001 -> A 001
    OXO_EXPECT(step(0, 0, -1) == std::pair(2, 1));  // -> last (B 002)
    OXO_EXPECT(step(1, 0, 1) == std::pair(1, 2));   // A 001 -> A 003 (slot 002 empty)
    OXO_EXPECT(step(1, 2, 1) == std::pair(2, 1));   // A 003 -> B 002
    OXO_EXPECT(step(2, 1, 1) == std::pair(0, 0));   // B 002 -> factory 001
    OXO_EXPECT(step(2, 1, -1) == std::pair(1, 2));  // B 002 -> A 003
    OXO_EXPECT(step(1, 1, 1) == std::pair(1, 2));   // empty slot: next present
    OXO_EXPECT(step(1, 1, -1) == std::pair(1, 0));  // empty slot: previous present
    OXO_EXPECT(step(1, -1, 1) == std::pair(1, 0));  // Init in A: A's first
    OXO_EXPECT(step(1, -1, -1) == std::pair(1, 2)); // Init in A: A's last
    OXO_EXPECT(step(-1, -1, 1) == std::pair(0, 0)); // none: first
    OXO_EXPECT(step(-1, -1, -1) == std::pair(2, 1)); // none: last
    OXO_EXPECT(step(0, 0, 0) == std::pair(-1, -1)); // zero delta
    std::vector<BankDirEntry> emptyDirs;
    int ob = -1, os = -1;
    std::string of;
    OXO_EXPECT(!StepBankDirs(emptyDirs, -1, -1, 1, ob, os, of));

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

// SwitchProgramValues switches the engine like a browser load (fade + clear delay).
OXO_TEST(SwitchProgramValuesSwitchesTheEngine) {
    Synth synth;
    synth.SetSampleRate(48000);
    PatchValues a = synth.Values(), b = synth.Values();
    a[kFilterFreq] = 12;
    b[kFilterFreq] = 88;
    const PatchValues *v = SwitchProgramValues(synth, &a);
    OXO_EXPECT(v == &a && synth.PatchChanging());
    std::vector<float> l(48000), r(48000);
    synth.Render(l.data(), r.data(), 48000);
    OXO_EXPECT_EQ(synth.Param(kFilterFreq), 12);
    v = SwitchProgramValues(synth, &b);
    OXO_EXPECT(v == &b && synth.PatchChanging());
    synth.Render(l.data(), r.data(), 48000);
    OXO_EXPECT_EQ(synth.Param(kFilterFreq), 88);
    OXO_EXPECT(SwitchProgramValues(synth, nullptr) == nullptr);
}

// OnDemandLibraryLoader: folder-only NaturalLess ScanBankDirs, Bank Select
// single-bank preload (~51 KB), 1-file on-demand LoadProgram & Step, stale
// bank token remapping via BankTokenCache, Invalidate on same-size/same-mtime
// swaps, clean SetActive(false) shutdown, and 24-bit float kCurrentBankToken.
OXO_TEST(OnDemandLibraryLoaderPreloadStepAndCancel) {
    namespace fs = std::filesystem;
    const fs::path base = fs::temp_directory_path() / "oxo_s2_ondemand_test";
    std::error_code ec;
    fs::remove_all(base, ec);
    const fs::path root = base / "Synth2";
    const fs::path factory = base / "Factory";
    fs::create_directories(root / "Bank 2");
    fs::create_directories(root / "Bank 10");
    fs::create_directories(root / "Empty");
    fs::create_directories(factory);
    const auto writePatch = [](const fs::path &p, const char *name, int cutoff) {
        std::ofstream f(p);
        f << name << "\nver=112\n26," << cutoff << "\n";
    };
    writePatch(factory / "001.sy1", "Fact", 30);
    writePatch(root / "Bank 2" / "001.sy1", "Two", 44);
    writePatch(root / "Bank 10" / "003.sy1", "Ten", 77);

    // Folder-only scan matches NaturalLess order without opening .sy1 files.
    const auto dirs = ScanBankDirs(root, factory);
    OXO_EXPECT_EQ(dirs.size(), size_t(4));
    OXO_EXPECT_EQ(dirs[0].token, std::string(kFactoryProgramBank));
    OXO_EXPECT_EQ(dirs[1].token, std::string("Bank 2"));
    OXO_EXPECT_EQ(dirs[2].token, std::string("Bank 10"));
    OXO_EXPECT_EQ(dirs[3].token, std::string("Empty"));

    // StepBankDirs skips Empty and wraps cleanly in both directions.
    int ob = -1, os = -1;
    std::string of;
    OXO_EXPECT(StepBankDirs(dirs, 0, 0, 1, ob, os, of) && ob == 1 && os == 0);
    OXO_EXPECT(StepBankDirs(dirs, 1, 0, 1, ob, os, of) && ob == 2 && os == 2);
    OXO_EXPECT(StepBankDirs(dirs, 2, 2, 1, ob, os, of) && ob == 0 && os == 0); // skips Empty, wraps
    OXO_EXPECT(StepBankDirs(dirs, 0, 0, -1, ob, os, of) && ob == 2 && os == 2);

    OnDemandLibraryLoader loader;
    std::atomic<bool> dirsReady{false};
    loader.SetActive(true, root, factory, [&](const std::vector<BankDirEntry> &d) {
        if (d.size() == 4) dirsReady.store(true, std::memory_order_release);
    });
    for (int i = 0; i < 400 && !dirsReady.load(std::memory_order_acquire); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    OXO_EXPECT(dirsReady.load());

    // Rapid consecutive RequestStep presses with the same posEpoch chain cleanly
    // (worker advances from its last stepped patch even before the audio thread
    // updates curBank/curSlot).
    loader.RequestStep(1, 0, 0, 99, 7);
    const OnDemandLibraryLoader::LoadedPatch *lp1 = nullptr;
    for (int i = 0; i < 400; ++i) {
        lp1 = loader.Loaded();
        if (lp1 && lp1->reqGen == 99) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    OXO_EXPECT(lp1 && lp1->bank == 1 && lp1->slot == 0);
    // Second press STILL passing old (0, 0) with same posEpoch=7 -> chains to (2, 2)!
    loader.RequestStep(1, 0, 0, 100, 7);
    const OnDemandLibraryLoader::LoadedPatch *lp2 = nullptr;
    for (int i = 0; i < 400; ++i) {
        lp2 = loader.Loaded();
        if (lp2 && lp2->reqGen == 100) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    OXO_EXPECT(lp2 && lp2->bank == 2 && lp2->slot == 2 && lp2->values[26] == 77);
    // External switch bumps posEpoch=8 -> resets origin to passed (0, 0) -> steps to (1, 0).
    loader.RequestStep(1, 0, 0, 101, 8);
    const OnDemandLibraryLoader::LoadedPatch *lp3 = nullptr;
    for (int i = 0; i < 400; ++i) {
        lp3 = loader.Loaded();
        if (lp3 && lp3->reqGen == 101) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    OXO_EXPECT(lp3 && lp3->bank == 1 && lp3->slot == 0);

    // Preload 1 bank (Bank 10 = index 2) -> sample-accurate fast path ready.
    loader.RequestPreloadBank(2);
    const OnDemandLibraryLoader::PreloadedBank *pb = nullptr;
    for (int i = 0; i < 400; ++i) {
        pb = loader.Preloaded();
        if (pb && pb->bank == 2) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    OXO_EXPECT(pb && pb->bank == 2 && pb->values.present[2] && !pb->values.present[0] &&
               pb->values.values[2][26] == 77);

    // On-demand 1-file LoadProgram (Bank 2 = index 1, slot 0).
    loader.RequestLoadProgram(1, 0, /*reqGen=*/7);
    const OnDemandLibraryLoader::LoadedPatch *lp = nullptr;
    for (int i = 0; i < 400; ++i) {
        lp = loader.Loaded();
        if (lp && lp->reqGen == 7) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    OXO_EXPECT(lp && lp->reqGen == 7 && lp->bank == 1 && lp->slot == 0 && !lp->resetBankSelect &&
               lp->values[26] == 44);

    // On-demand 1-file learned Step (+1 from (1, 0) -> (2, 2)).
    loader.RequestStep(1, 1, 0, /*reqGen=*/8);
    for (int i = 0; i < 400; ++i) {
        lp = loader.Loaded();
        if (lp && lp->reqGen == 8) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    OXO_EXPECT(lp && lp->reqGen == 8 && lp->bank == 2 && lp->slot == 2 && lp->resetBankSelect &&
               lp->values[26] == 77);

    // Stale bank index remap via BankTokenCache after inserting "Bank 5".
    const std::string tokBefore = BankTokenCache::Shared().Token(root, factory, 2);
    OXO_EXPECT_EQ(tokBefore, std::string("Bank 10"));
    fs::create_directories(root / "Bank 5");
    writePatch(root / "Bank 5" / "001.sy1", "Five", 55);
    PatchLibrary rescanned;
    rescanned.Scan(root, factory);
    OXO_EXPECT_EQ(FindProgramBank(rescanned, root, tokBefore), 3);

    // Same-size, same-mtime overwrite + Invalidate reloads fresh patch values.
    fs::remove_all(root / "Bank 5", ec);
    const fs::path fTwo = root / "Bank 2" / "001.sy1";
    const auto oldTime = fs::last_write_time(fTwo);
    writePatch(fTwo, "Tw2", 12); // exact same length as "Two" + "44"
    fs::last_write_time(fTwo, oldTime);
    loader.Invalidate();
    for (int i = 0; i < 400; ++i) {
        pb = loader.Preloaded();
        if (!pb || pb->bank == -1) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    loader.RequestLoadProgram(1, 0, /*reqGen=*/9);
    for (int i = 0; i < 400; ++i) {
        lp = loader.Loaded();
        if (lp && lp->reqGen == 9) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    OXO_EXPECT(lp && lp->reqGen == 9 && lp->values[26] == 12);

    // Out-of-range bank publishes an empty PreloadedBank (no fallback).
    loader.RequestPreloadBank(99);
    for (int i = 0; i < 400; ++i) {
        pb = loader.Preloaded();
        if (pb && pb->bank == 99) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    OXO_EXPECT(pb && pb->bank == 99 && !pb->values.present[0]);

    // Deactivating joins worker and clears preloaded bank.
    loader.SetActive(false, {}, {});
    pb = loader.Preloaded();
    OXO_EXPECT(!pb || pb->bank == -1);

    // Rapid activate/deactivate stress: must never deadlock between SetActive(false) join and Run().
    for (int i = 0; i < 64; ++i) {
        loader.SetActive(true, root, factory);
        loader.SetActive(false, {}, {});
    }

    // Unified token: kCurrentBankToken sentinel round-trips through 24-bit float.
    uint32_t ctr = 0;
    const uint64_t sameTok = PackLibrarySwitchToken(NextLibrarySwitchCounter(ctr), kCurrentBankToken, 42);
    const LibrarySwitchToken unpacked = UnpackLibrarySwitchToken(
        uint64_t(std::llround(double(float(double(sameTok) / double(1 << 24))) * double(1 << 24))));
    OXO_EXPECT(unpacked.counter == 1 && unpacked.bank == kCurrentBankToken && unpacked.slot == 42);

    fs::remove_all(base, ec);
}
