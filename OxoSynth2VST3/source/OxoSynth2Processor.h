#pragma once

#include "MtsEspClient.hpp"
#include "EngineCore/BankSelect.hpp"
#include "EngineCore/MidiLearn.hpp"
#include "EngineCore/PatchLibrary.hpp"
#include "EngineCore/ProgramChange.hpp"
#include "EngineCore/Sy1Codec.hpp"
#include "EngineCore/Synth.hpp"
#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

namespace oxo {

// Instrument: MIDI event in, stereo out. Parameters 0..98 drive the engine's
// native values; the hidden proxies carry CC / pitch bend.
class OxoSynth2Processor : public Steinberg::Vst::AudioEffect {
public:
    OxoSynth2Processor();

    static Steinberg::FUnknown *createInstance(void *) {
        return (Steinberg::Vst::IAudioProcessor *)new OxoSynth2Processor();
    }

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown *context) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API notify(Steinberg::Vst::IMessage *message) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream *state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream *state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 symbolicSampleSize) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup &setup) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData &data) SMTG_OVERRIDE;

private:
    struct TimedInput {
        Steinberg::int32 offset;
        int kind; // 0 = parameter, 1 = event
        Steinberg::Vst::ParamID id;
        double value;
        Steinberg::Vst::Event event;
    };

    void applyParameter(Steinberg::Vst::ParamID id, double normalized, Steinberg::int32 offset,
                        Steinberg::Vst::IParameterChanges *out);
    void applyProgram(int program, Steinberg::int32 offset, Steinberg::Vst::IParameterChanges *out);
    void applyLibraryStep(int direction);
    void applyLoadedPatch(Steinberg::Vst::IParameterChanges *out);
    void reportPatch(const s2::PatchValues &v, Steinberg::int32 offset, Steinberg::Vst::IParameterChanges *out);
    void updateLearnedCcMask(const s2::MidiLearnTable &table);
    bool needsLibrary() const;
    void syncLibrary();
    void onDirsReady(const std::vector<s2::BankDirEntry> &dirs);
    int currentProgramsBank(const s2::ProgramBankValues *cur) const;

    std::vector<TimedInput> inputs_; // reserved once, reused per block
    // MIDI learn table (params / volume / prev / next patch -> CC, 0 = none),
    // plugin-global: loaded from disk, updated by the controller's
    // "OxoMidiLearn" message. A learned CC drives the parameter here and
    // reports it as an output parameter change so the controller / host
    // follow; an action target steps on its rising edge.
    std::array<std::atomic<int>, s2::kMidiLearnCount> learnCc_;
    std::array<std::atomic<uint64_t>, 2> learnedCcMask_{}; // 128-bit mask of learned CCs
    std::array<uint8_t, 128> lastCcValue_{}; // previous value per CC (action rising edges)
    uint32_t ccCounter_ = 0;
    // MIDI program change: the current bank's values ("OxoProgramBank" from
    // the controller); all program switches report on kPatchNavTokenParamId.
    s2::ProgramMailbox programs_;
    // Worker-resolved bank index for `programs_` (packed (seq << 32) | idx),
    // updated by onDirsReady so headless restores and rescans stay sample-accurate.
    std::atomic<uint64_t> resolvedProgramsBank_{s2::PackResolvedBank(0, -1)};
    uint32_t programsBankSeq_ = 0;    // guarded by nameMutex_
    std::string programsBankToken_;   // guarded by nameMutex_
    bool hasProgramsBankToken_ = false; // guarded by nameMutex_
    // Cross-bank switches (MIDI Bank Select + Program Change, learned prev /
    // next patch): on-demand background loader (constant ~51 KB preloaded bank).
    std::atomic<uint64_t> programPosition_{s2::PackProgramPosition(-1, -1)};
    std::atomic<uint32_t> posEpoch_{0}; // bumped on every non-step position change
    bool active_ = false;           // setActive(true): defer worker spawn past plugin scanning
    uint32_t navCounter_ = 0;       // audio thread only (1..7 via NextLibrarySwitchCounter)
    uint32_t audioSwitchGen_ = 0;   // audio thread only (cancels stale async loads)
    uint64_t appliedPatchSeq_ = 0;  // audio thread only
    std::atomic<bool> programChangeOn_{false}; // menu > Program change ("OxoProgramChangeOn", settings.json)
    s2::BankSelect bankSelect_{}; // audio thread only (MIDI 1.0 CC 0 MSB / CC 32 LSB)
    std::atomic<bool> clearBankSelect_{false}; // UI bank/program load or programChange off -> reset bankSelect_
    uint64_t sentVoices_ = 0; // last voice activity reported (kVoiceStateParamIdBase)
    s2::Synth synth_;
    MtsEspClient mtsEsp_;
    bool mtsEspConnected_ = false; // audio thread only
    // Lock-free mirror of the patch for getState/setState (UI thread); the
    // audio thread owns synth_ and picks a restored patch up via pending_.
    std::array<std::atomic<int32_t>, s2::kParamCount> values_;
    std::atomic<int32_t> volume_{s2::kVolumeParam.def}; // master volume, state chunk only (not the patch)
    std::atomic<bool> pending_{false};
    std::atomic<bool> panic_{false}; // menu > All notes off (controller message), done in process()
    std::atomic<bool> clearDelay_{false}; // a patch load ("OxoPatchLoad", setState), done in process()
    std::mutex nameMutex_;
    std::string name_ = "Init";
    std::string color_ = "default";
    s2::LibraryProgram program_; // the LCD's library program, kept in the state chunk (nameMutex_)
    std::string theme_;          // the editor's palette of this instance, ditto
    uint32_t editorZoom_ = 0;    // the editor's size of this instance, ditto ("OxoEditorZoom")
    std::string otherSession_;   // a later version's session lines, written back as read
    // Declared last so its destructor joins the worker before nameMutex_ / program_.
    s2::OnDemandLibraryLoader libLoader_;
};

} // namespace oxo
