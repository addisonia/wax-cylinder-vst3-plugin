#pragma once

#include "WaxDSP.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <memory>
#include <vector>

class WaxCylinderAudioProcessor : public juce::AudioProcessor
{
public:
    WaxCylinderAudioProcessor();
    ~WaxCylinderAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.15; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    // Reset tone/mechanical knobs to realistic defaults for the CURRENT era (keeps era & IN/DRY/WET/VOL)
    void resetCurrentEraParameters();

    // Interactive GUI <-> DSP real-time telemetry
    void setTugStress(float stress01) noexcept { tugStressTarget.store(juce::jlimit(0.0f, 1.0f, stress01)); }
    float getMeterLevel() const noexcept { return meterAudioLevel.load(); }
    float getMandrelPhase() const noexcept { return mandrelPhaseOut.load(); }

    // Standalone Audio Test Player + Timeline Scrubbing (inactive inside VST3)
    bool isStandalone() const noexcept { return wrapperType == wrapperType_Standalone; }
    bool loadTestAudioFile(const juce::File &file);
    bool tryAutoLoadLastTestAudio();
    void setTestAudioPlaying(bool shouldPlay) noexcept { testAudioPlaying.store(shouldPlay); }
    bool isTestAudioPlaying() const noexcept { return testAudioPlaying.load(); }
    bool hasTestAudioLoaded() const noexcept { return testAudioLoaded.load(); }
    juce::String getLoadedTestAudioName() const;
    void seekTestAudioNormalized(double normalizedPos) noexcept;
    double getTestAudioPositionNormalized() const noexcept { return testAudioPosNorm.load(); }
    double getTestAudioDurationSeconds() const noexcept { return testAudioDurationSec.load(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    using FilterDuplicator = juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>>;

    static juce::File getTestAudioPrefsFile();
    void updateFilters(int eraIdx, float waxNorm, float hornNorm, float wearNorm);

    double currentSampleRate = 44100.0;

    std::vector<WaxDSP::FractionalDelayLine> pitchDelays;
    double wowPhase = 0.0;
    double flutterPhase = 0.0;
    float driftState = 0.0f;
    uint32_t driftSeed = 0x91827364u;

    std::vector<WaxDSP::DCBlocker> dcBlockers;
    std::vector<float> grooveSlewState;
    std::vector<float> moldVeilLP;
    std::vector<WaxDSP::WaxNoiseGenerator> noiseGenerators;
    float inputActivityEnv = 0.0f;

    juce::AudioBuffer<float> dryBuffer;

    // 4th-order (-24 dB/oct) Mechanical Horn HPF & LPF + Brass Horn Resonances + Wax Body
    FilterDuplicator eraHPF1;
    FilterDuplicator eraHPF2;
    FilterDuplicator eraLPF1;
    FilterDuplicator eraLPF2;
    FilterDuplicator hornPeak1;
    FilterDuplicator hornPeak2;
    FilterDuplicator waxChunkPeak;

    int lastEraIdx = -1;
    float lastWaxNorm = -1.0f;
    float lastHornNorm = -1.0f;
    float lastWearNorm = -1.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedWax;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedWobble;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedMold;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedTugDelayMs;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedInputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDryGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedWetGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedMasterVol;

    std::atomic<float> tugStressTarget{0.0f};
    std::atomic<float> meterAudioLevel{0.0f};
    std::atomic<float> mandrelPhaseOut{0.0f};

    mutable juce::SpinLock testAudioLock;
    juce::AudioBuffer<float> testAudioBuffer;
    double testAudioSampleRate = 44100.0;
    double testAudioPlayhead = 0.0;
    juce::String loadedTestAudioName;
    std::atomic<bool> testAudioLoaded{false};
    std::atomic<bool> testAudioPlaying{false};
    std::atomic<double> testAudioPosNorm{0.0};
    std::atomic<double> testAudioDurationSec{0.0};
    std::atomic<double> pendingSeekNormalized{-1.0};
    bool hasAttemptedAutoLoad = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaxCylinderAudioProcessor)
};