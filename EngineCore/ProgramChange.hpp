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
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#if defined(__APPLE__)
#include <mach/mach_init.h>
#include <mach/semaphore.h>
#include <mach/task.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <semaphore.h>
#endif

namespace oxo::s2 {

// What the audio thread needs: each slot's values (clamped), plain data.
struct ProgramBankValues {
    int32_t bankIndex = -1; // library bank index matching ScanBankDirs / PatchLibrary (-1 = unknown)
    uint32_t seq = 0;       // DSP-assigned publish sequence (pairs with resolvedProgramsBank_)
    std::array<uint8_t, kBankSlots> present{};
    std::array<PatchValues, kBankSlots> values{};
};

inline uint64_t PackResolvedBank(uint32_t seq, int32_t bankIndex) {
    return (uint64_t(seq) << 32) | uint64_t(uint32_t(bankIndex));
}

// The UI side's copy: the patches (names for the LCD / host program list).
struct ProgramBankPatches {
    std::array<bool, kBankSlots> present{};
    std::array<Sy1Patch, kBankSlots> patches;

    ProgramBankValues Values(int32_t bankIndex = -1) const {
        ProgramBankValues v;
        v.bankIndex = bankIndex;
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

// Parse and clamp a single .sy1 patch file from disk.
inline bool LoadPatchFileValues(const std::filesystem::path &file, PatchValues &out) {
    std::string text;
    if (file.empty() || !ReadTextFile(file, text)) return false;
    const Sy1Patch patch = ParseSy1(text);
    for (int i = 0; i < kParamCount; ++i) out[size_t(i)] = ClampValue(i, patch.values[size_t(i)]);
    return true;
}

// Read only a single bank folder's .sy1 files (~51 KB) from disk, checking
// an optional cooperative `stop` flag between files.
inline ProgramBankValues ReadBankDirValues(const std::filesystem::path &dir,
                                           const std::atomic<bool> *stop = nullptr) {
    ProgramBankValues out;
    const auto files = ScanBankSlotFiles(dir);
    for (int s = 0; s < kBankSlots; ++s) {
        if (stop && stop->load(std::memory_order_acquire)) break;
        if (files[size_t(s)].empty()) continue;
        if (LoadPatchFileValues(files[size_t(s)], out.values[size_t(s)])) out.present[size_t(s)] = true;
    }
    return out;
}

// Walk `delta` occupied patch slots forward (> 0) or backward (< 0) across
// `dirs`, listing only the folder(s) actually touched (zero .sy1 files opened).
inline bool StepBankDirs(const std::vector<BankDirEntry> &dirs, int curBank, int curSlot, int delta, int &outBank,
                         int &outSlot, std::string &outFile) {
    if (dirs.empty() || delta == 0) return false;
    const int n = int(dirs.size());
    const int step = delta > 0 ? 1 : -1;
    int remaining = delta > 0 ? delta : -delta;

    int b = curBank, s = curSlot;
    if (b < 0 || b >= n) {
        b = step > 0 ? 0 : n - 1;
        s = step > 0 ? -1 : kBankSlots;
    } else if (s < 0 || s >= kBankSlots) {
        s = step > 0 ? -1 : kBankSlots;
    }

    int cachedBank = -1;
    std::array<std::string, kBankSlots> slots{};
    const auto loadSlots = [&](int bank) {
        if (bank == cachedBank) return;
        slots = ScanBankSlotFiles(dirs[size_t(bank)].dir);
        cachedBank = bank;
    };

    int emptyBanks = 0;
    while (remaining > 0) {
        loadSlots(b);
        bool foundInBank = false;
        for (int p = s + step; p >= 0 && p < kBankSlots; p += step) {
            if (slots[size_t(p)].empty()) continue;
            s = p;
            --remaining;
            foundInBank = true;
            emptyBanks = 0;
            if (remaining == 0) {
                outBank = b;
                outSlot = s;
                outFile = slots[size_t(s)];
                return true;
            }
        }
        if (!foundInBank) {
            if (++emptyBanks > n) return false; // every bank is empty
            b = (b + step + n) % n;
            s = step > 0 ? -1 : kBankSlots;
        }
    }
    return false;
}

// Lock-free audio-thread -> worker wake signal (0% CPU when idle, no mutex on
// the audio thread). Coalesces repeated signals via `notified_`.
class RtSignal {
public:
    RtSignal() {
#if defined(__APPLE__)
        semaphore_create(mach_task_self(), &sem_, SYNC_POLICY_FIFO, 0);
#elif defined(_WIN32)
        ev_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
#else
        sem_init(&sem_, 0, 0);
#endif
    }
    RtSignal(const RtSignal &) = delete;
    RtSignal &operator=(const RtSignal &) = delete;
    ~RtSignal() {
#if defined(__APPLE__)
        semaphore_destroy(mach_task_self(), sem_);
#elif defined(_WIN32)
        if (ev_) CloseHandle(ev_);
#else
        sem_destroy(&sem_);
#endif
    }

    // Audio-thread safe: wait-free fast path, single kernel wake on transition.
    void Signal() {
        if (!notified_.exchange(true, std::memory_order_acq_rel)) {
#if defined(__APPLE__)
            semaphore_signal(sem_);
#elif defined(_WIN32)
            if (ev_) SetEvent(ev_);
#else
            sem_post(&sem_);
#endif
        }
    }

    // Worker thread only.
    void Wait() {
        for (;;) {
            if (notified_.exchange(false, std::memory_order_acq_rel)) return;
#if defined(__APPLE__)
            semaphore_wait(sem_);
#elif defined(_WIN32)
            if (ev_) WaitForSingleObject(ev_, INFINITE);
#else
            while (sem_wait(&sem_) == -1 && errno == EINTR) {}
#endif
        }
    }

private:
    std::atomic<bool> notified_{false};
#if defined(__APPLE__)
    semaphore_t sem_{};
#elif defined(_WIN32)
    HANDLE ev_ = nullptr;
#else
    sem_t sem_{};
#endif
};

// Process-wide cache (~5 KB) of the worker's latest folder-only bank list for
// (root, factory), used by headless AdoptLibraryProgram() to resolve a bank
// folder without scanning on the UI thread, and by scanned UIs to map a worker
// bank index to its token when the UI rescanned ahead of the worker.
class BankTokenCache {
public:
    static BankTokenCache &Shared() {
        static BankTokenCache cache;
        return cache;
    }

    void Update(const std::filesystem::path &root, const std::filesystem::path &factory,
                const std::vector<BankDirEntry> &dirs) {
        const std::string key = MakeKey(root, factory);
        std::lock_guard<std::mutex> lock(mu_);
        key_ = key;
        dirs_ = dirs;
    }

    std::string Token(const std::filesystem::path &root, const std::filesystem::path &factory, int bank) {
        BankDirEntry e;
        return Entry(root, factory, bank, e) ? e.token : std::string{};
    }

    bool Entry(const std::filesystem::path &root, const std::filesystem::path &factory, int bank, BankDirEntry &out) {
        if (bank < 0) return false;
        const std::string key = MakeKey(root, factory);
        std::lock_guard<std::mutex> lock(mu_);
        if (key != key_ || size_t(bank) >= dirs_.size()) return false;
        out = dirs_[size_t(bank)];
        return true;
    }

    int Find(const std::filesystem::path &root, const std::filesystem::path &factory, const std::string &token) {
        if (token.empty()) return -1;
        const std::string key = MakeKey(root, factory);
        std::lock_guard<std::mutex> lock(mu_);
        if (key != key_) return -1;
        for (size_t i = 0; i < dirs_.size(); ++i)
            if (dirs_[i].token == token) return int(i);
        return -1;
    }

private:
    static std::string MakeKey(const std::filesystem::path &root, const std::filesystem::path &factory) {
        return root.string() + '\n' + factory.string();
    }

    std::mutex mu_;
    std::string key_;
    std::vector<BankDirEntry> dirs_;
};

// On-demand background bank/patch loader for MIDI Bank Select + Program Change
// and learned previous / next patch:
// - Holds ZERO whole-library .sy1 snapshots in RAM (constant ~51 KB for the
//   single preloaded Bank Select bank + ~12 KB folder list, even on 50,000+
//   patch libraries).
// - Starts lazily only while Program change is on or prev/next is learned, and
//   joins cleanly when deactivated or destroyed (safe on Windows DLL unload).
// - Bank Select (CC 0 / CC 32) triggers background preload of ONLY that 1 bank
//   (~51 KB) so subsequent Program Changes in that bank are sample-accurate.
// - Same-tick Bank Select + PC loads ONLY the 1 target .sy1 file first (<1 ms)
//   for immediate next-block delivery, then finishes preloading that 1 bank.
// - Learned prev/next steps across folder listings and loads ONLY 1 .sy1 file.
// Declare this member LAST so its destructor joins the worker before any other
// member referenced by onDirsReady.
class OnDemandLibraryLoader {
public:
    struct PreloadedBank {
        int32_t bank = -1; // >= 0: preloaded Bank Select index (invalid bank -> present all false)
        ProgramBankValues values{};
    };
    struct LoadedPatch {
        uint64_t seq = 0; // monotonic > 0
        uint32_t reqGen = 0; // audio-thread switch generation for stale cancellation
        int32_t bank = -1;
        int32_t slot = -1;
        bool resetBankSelect = false; // true for learned prev/next, false for Bank Select + PC
        PatchValues values{};
    };

    OnDemandLibraryLoader() = default;
    OnDemandLibraryLoader(const OnDemandLibraryLoader &) = delete;
    OnDemandLibraryLoader &operator=(const OnDemandLibraryLoader &) = delete;
    ~OnDemandLibraryLoader() { Stop(); }

    // UI / notify thread only.
    void SetActive(bool active, std::filesystem::path root, std::filesystem::path factory,
                   std::function<void(const std::vector<BankDirEntry> &)> onDirsReady = nullptr) {
        std::lock_guard<std::mutex> lock(ctrlMu_);
        if (!active) {
            StopLocked();
            preloadedBank_.Publish(std::make_unique<PreloadedBank>());
            return;
        }
        {
            std::lock_guard<std::mutex> cfgLock(cfgMu_);
            root_ = std::move(root);
            factory_ = std::move(factory);
            onDirsReady_ = std::move(onDirsReady);
        }
        dirsDirty_.store(true, std::memory_order_release);
        if (!worker_.joinable()) {
            stop_.store(false, std::memory_order_release);
            worker_ = std::thread([this] { Run(); });
        }
        signal_.Signal();
    }

    // UI / notify thread only: library folders or patches changed on disk.
    void Invalidate() {
        std::lock_guard<std::mutex> lock(ctrlMu_);
        if (!worker_.joinable()) return;
        dirsDirty_.store(true, std::memory_order_release);
        signal_.Signal();
    }

    void Stop() {
        std::lock_guard<std::mutex> lock(ctrlMu_);
        StopLocked();
    }

    // ---- audio thread only (100% lock-free, allocation-free) ----
    const PreloadedBank *Preloaded() { return preloadedBank_.Current(); }
    const LoadedPatch *Loaded() { return loadedPatch_.Current(); }

    void RequestPreloadBank(int bank) {
        if (bank < 0 || bank >= 16383) return;
        reqPreloadBank_.store(bank, std::memory_order_release);
        signal_.Signal();
    }

    void RequestLoadProgram(int bank, int slot, uint32_t reqGen) {
        if (bank < 0 || bank >= 16383 || slot < 0 || slot >= kBankSlots) return;
        reqStepDelta_.store(0, std::memory_order_relaxed);
        loadReqSeq_ = (loadReqSeq_ % 2047u) + 1u;
        const uint64_t packed = (uint64_t(reqGen) << 32) | (uint64_t(uint32_t(bank) & 0x3FFFu) << 18) |
                                (uint64_t(uint32_t(slot) & 127u) << 11) | uint64_t(loadReqSeq_);
        reqLoadProgram_.store(packed, std::memory_order_release);
        reqPreloadBank_.store(bank, std::memory_order_release);
        signal_.Signal();
    }

    void RequestStep(int direction, int curBank, int curSlot, uint32_t reqGen, uint32_t posEpoch = 0) {
        if (direction == 0) return;
        reqLoadProgram_.store(0, std::memory_order_relaxed);
        const uint64_t pos = (uint64_t(uint32_t(curBank)) << 32) | uint64_t(uint32_t(curSlot));
        reqStepFrom_.store(pos, std::memory_order_relaxed);
        reqStepEpoch_.store(posEpoch, std::memory_order_relaxed);
        reqStepGen_.store(reqGen, std::memory_order_relaxed);
        reqStepDelta_.fetch_add(direction > 0 ? 1 : -1, std::memory_order_acq_rel);
        signal_.Signal();
    }

private:
    void StopLocked() {
        stop_.store(true, std::memory_order_release);
        signal_.Signal();
        if (worker_.joinable()) worker_.join();
    }

    void Run() {
        std::vector<BankDirEntry> dirs;
        int loadedBank = -1;
        uint64_t lastLoadPacked = 0;
        uint64_t patchSeq = 0;
        // Worker-side chained step cursor: rapid consecutive prev/next presses
        // continue from the last stepped patch even before the audio thread
        // applies it, until an external switch bumps `posEpoch` or dirs reload.
        int lastStepBank = -1, lastStepSlot = -1;
        uint32_t lastStepEpoch = 0;
        bool hasLastStep = false;

        for (;;) {
            if (stop_.load(std::memory_order_acquire)) return;

            bool didWork = false;
            if (dirsDirty_.exchange(false, std::memory_order_acq_rel)) {
                didWork = true;
                std::filesystem::path root, factory;
                std::function<void(const std::vector<BankDirEntry> &)> cb;
                {
                    std::lock_guard<std::mutex> cfgLock(cfgMu_);
                    root = root_;
                    factory = factory_;
                    cb = onDirsReady_;
                }
                dirs = ScanBankDirs(root, factory, &stop_);
                if (stop_.load(std::memory_order_acquire)) return;
                BankTokenCache::Shared().Update(root, factory, dirs);
                loadedBank = -1;
                hasLastStep = false;
                preloadedBank_.Publish(std::make_unique<PreloadedBank>());
                if (cb && !stop_.load(std::memory_order_acquire)) cb(dirs);
            }

            // 1. Highest priority: on-demand Bank Select + PC (1 file first!).
            const uint64_t loadPacked = reqLoadProgram_.load(std::memory_order_acquire);
            if (loadPacked != 0 && loadPacked != lastLoadPacked) {
                didWork = true;
                lastLoadPacked = loadPacked;
                hasLastStep = false;
                const uint32_t reqGen = uint32_t(loadPacked >> 32);
                const int bank = int((loadPacked >> 18) & 0x3FFFu);
                const int slot = int((loadPacked >> 11) & 127u);
                if (bank >= 0 && size_t(bank) < dirs.size()) {
                    const auto files = ScanBankSlotFiles(dirs[size_t(bank)].dir);
                    PatchValues vals{};
                    if (!files[size_t(slot)].empty() && LoadPatchFileValues(files[size_t(slot)], vals)) {
                        auto lp = std::make_unique<LoadedPatch>();
                        lp->seq = ++patchSeq;
                        lp->reqGen = reqGen;
                        lp->bank = bank;
                        lp->slot = slot;
                        lp->resetBankSelect = false;
                        lp->values = vals;
                        loadedPatch_.Publish(std::move(lp));
                    }
                } else {
                    // Out-of-range bank: publish empty PreloadedBank for this index
                    // so subsequent PCs on it hit the fast path with no fallback.
                    auto pb = std::make_unique<PreloadedBank>();
                    pb->bank = bank;
                    preloadedBank_.Publish(std::move(pb));
                    loadedBank = bank;
                }
            }

            // 2. Learned previous / next patch (1 file only!).
            const int delta = reqStepDelta_.exchange(0, std::memory_order_acq_rel);
            if (delta != 0) {
                didWork = true;
                const uint64_t from = reqStepFrom_.load(std::memory_order_relaxed);
                const uint32_t epoch = reqStepEpoch_.load(std::memory_order_relaxed);
                const uint32_t reqGen = reqStepGen_.load(std::memory_order_relaxed);
                const int curBank = (hasLastStep && epoch == lastStepEpoch) ? lastStepBank : int32_t(uint32_t(from >> 32));
                const int curSlot = (hasLastStep && epoch == lastStepEpoch) ? lastStepSlot : int32_t(uint32_t(from));
                int outBank = -1, outSlot = -1;
                std::string outFile;
                PatchValues vals{};
                if (StepBankDirs(dirs, curBank, curSlot, delta, outBank, outSlot, outFile) &&
                    outBank >= 0 && outBank < 16383 && LoadPatchFileValues(outFile, vals)) {
                    lastStepBank = outBank;
                    lastStepSlot = outSlot;
                    lastStepEpoch = epoch;
                    hasLastStep = true;
                    auto lp = std::make_unique<LoadedPatch>();
                    lp->seq = ++patchSeq;
                    lp->reqGen = reqGen;
                    lp->bank = outBank;
                    lp->slot = outSlot;
                    lp->resetBankSelect = true;
                    lp->values = vals;
                    loadedPatch_.Publish(std::move(lp));
                }
            }

            // 3. Background Bank Select preload (only 1 bank = <=128 files = ~51 KB).
            const int targetBank = reqPreloadBank_.exchange(-1, std::memory_order_acq_rel);
            if (targetBank >= 0 && targetBank != loadedBank) {
                didWork = true;
                auto pb = std::make_unique<PreloadedBank>();
                pb->bank = targetBank;
                if (size_t(targetBank) < dirs.size())
                    pb->values = ReadBankDirValues(dirs[size_t(targetBank)].dir, &stop_);
                if (stop_.load(std::memory_order_acquire)) return;
                preloadedBank_.Publish(std::move(pb));
                loadedBank = targetBank;
            }

            if (!didWork) signal_.Wait();
        }
    }

    RtMailbox<PreloadedBank> preloadedBank_;
    RtMailbox<LoadedPatch> loadedPatch_;
    RtSignal signal_;

    std::atomic<bool> stop_{false};
    std::atomic<bool> dirsDirty_{true};
    std::atomic<int32_t> reqPreloadBank_{-1};
    std::atomic<uint64_t> reqLoadProgram_{0};
    std::atomic<int32_t> reqStepDelta_{0};
    std::atomic<uint64_t> reqStepFrom_{0};
    std::atomic<uint32_t> reqStepEpoch_{0};
    std::atomic<uint32_t> reqStepGen_{0};
    uint32_t loadReqSeq_ = 0; // audio thread only

    std::mutex ctrlMu_;
    std::mutex cfgMu_; // leaf lock for root_/factory_/onDirsReady_; never held across worker_.join()
    std::filesystem::path root_, factory_;
    std::function<void(const std::vector<BankDirEntry> &)> onDirsReady_;
    std::thread worker_;
};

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

// Audio thread -> UI result of any program switch (same-bank PC, Bank Select
// + PC, or learned prev/next):
// counter (3 bits, 1..7, never 0) << 21 | bank (14 bits, 0..16383) << 7 | slot (7 bits).
// Routing every switch through one token prevents dual-token ordering races.
// `kCurrentBankToken` (16383) means same-bank Program Change (AdoptProgramChange);
// 0..16382 are cross-bank library indices (AdoptLibraryProgram).
// 24 bits total so the value survives hosts that store normalized parameters
// as IEEE-754 float (24-bit mantissa), e.g. Carla, and never collides with
// an uninitialized 0.0 parameter value.
inline constexpr int kCurrentBankToken = 0x3FFF;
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
