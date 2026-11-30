#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

WaxCylinderAudioProcessor::WaxCylinderAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout WaxCylinderAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    const auto &brownEra = WaxDSP::getEraProfiles()[0];

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"era", 1}, "Cylinder Era",
        juce::StringArray{"1888 Brown Wax", "1902 Gold Moulded", "1912 Blue Amberol", "1926 Pre-Vinyl"},
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wax", 1}, "Wax Meter",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), brownEra.defaultWax,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wobble", 1}, "Wobble",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), brownEra.defaultWobble,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"horn", 1}, "Horn",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), brownEra.defaultHorn,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wear", 1}, "Wear",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), brownEra.defaultWear,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mold", 1}, "Mold",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), brownEra.defaultMold,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // Bottom Footer I/O, Mix & Master Volume
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"inputGain", 1}, "Input",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"dryLevel", 1}, "Dry",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wetLevel", 1}, "Wet",
        juce::NormalisableRange<float>(-60.0f, 12.0f, 0.1f, 1.8f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"masterVol", 1}, "Volume",
        juce::NormalisableRange<float>(-60.0f, 6.0f, 0.1f, 1.6f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"motorNoise", 1}, "Spin Noise", false));

    return {params.begin(), params.end()};
}

void WaxCylinderAudioProcessor::resetCurrentEraParameters()
{
    setTugStress(0.0f);

    const int eraIdx = juce::jlimit(0, 3,
                                    static_cast<int>(std::lround(apvts.getRawParameterValue("era")->load())));
    const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(eraIdx)];

    auto setParam = [this](const char *paramID, float plainValue)
    {
        if (auto *param = apvts.getParameter(paramID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(plainValue));
            param->endChangeGesture();
        }
    };

    // Preserves active cylinder era and IN / DRY / WET / VOL levels
    setParam("wax", era.defaultWax);
    setParam("wobble", era.defaultWobble);
    setParam("horn", era.defaultHorn);
    setParam("wear", era.defaultWear);
    setParam("mold", era.defaultMold);
}

juce::File WaxCylinderAudioProcessor::getTestAudioPrefsFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("WaxCylinder_last_test_audio.txt");
}

bool WaxCylinderAudioProcessor::loadTestAudioFile(const juce::File &file)
{
    if (!file.existsAsFile())
        return false;

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int numChannels = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));
    const int maxSamples = static_cast<int>(reader->sampleRate * 900.0);
    const int numSamples = static_cast<int>(juce::jmin<juce::int64>(reader->lengthInSamples, maxSamples));

    juce::AudioBuffer<float> tempBuffer(numChannels, numSamples);
    reader->read(&tempBuffer, 0, numSamples, 0, true, numChannels > 1);

    const double durationSec = static_cast<double>(numSamples) / juce::jmax(1.0, reader->sampleRate);

    {
        const juce::SpinLock::ScopedLockType lock(testAudioLock);
        testAudioBuffer = std::move(tempBuffer);
        testAudioSampleRate = reader->sampleRate;
        testAudioPlayhead = 0.0;
        loadedTestAudioName = file.getFileName();
    }

    testAudioPosNorm.store(0.0);
    testAudioDurationSec.store(durationSec);
    pendingSeekNormalized.store(-1.0);
    testAudioLoaded.store(true);
    getTestAudioPrefsFile().replaceWithText(file.getFullPathName());
    return true;
}

bool WaxCylinderAudioProcessor::tryAutoLoadLastTestAudio()
{
    if (!isStandalone() || hasAttemptedAutoLoad)
        return testAudioLoaded.load();

    hasAttemptedAutoLoad = true;
    const auto prefsFile = getTestAudioPrefsFile();
    if (prefsFile.existsAsFile())
    {
        const auto savedPath = prefsFile.loadFileAsString().trim();
        if (savedPath.isNotEmpty())
            return loadTestAudioFile(juce::File(savedPath));
    }
    return false;
}

juce::String WaxCylinderAudioProcessor::getLoadedTestAudioName() const
{
    const juce::SpinLock::ScopedLockType lock(testAudioLock);
    return loadedTestAudioName;
}

void WaxCylinderAudioProcessor::seekTestAudioNormalized(double normalizedPos) noexcept
{
    const double clamped = juce::jlimit(0.0, 0.9999, normalizedPos);
    pendingSeekNormalized.store(clamped);
    testAudioPosNorm.store(clamped);
}

bool WaxCylinderAudioProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainOut != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void WaxCylinderAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const auto numChannels = static_cast<juce::uint32>(juce::jmax(1, getTotalNumOutputChannels()));
    const int safeBlock = juce::jmax(64, samplesPerBlock);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(safeBlock);
    spec.numChannels = numChannels;

    pitchDelays.resize(numChannels);
    for (auto &d : pitchDelays)
        d.prepare(sampleRate, 0.14);

    dcBlockers.assign(numChannels, WaxDSP::DCBlocker{});
    grooveSlewState.assign(numChannels, 0.0f);
    moldVeilLP.assign(numChannels, 0.0f);
    noiseGenerators.resize(numChannels);
    for (size_t ch = 0; ch < numChannels; ++ch)
        noiseGenerators[ch].reset(0x51A7C3E1u + static_cast<uint32_t>(ch) * 0x9E3779B9u);

    dryBuffer.setSize(static_cast<int>(numChannels), safeBlock * 2, false, true, true);

    eraHPF1.prepare(spec);
    eraHPF2.prepare(spec);
    eraLPF1.prepare(spec);
    eraLPF2.prepare(spec);
    hornPeak1.prepare(spec);
    hornPeak2.prepare(spec);
    waxChunkPeak.prepare(spec);

    lastEraIdx = -1;
    lastWaxNorm = lastHornNorm = lastWearNorm = -1.0f;

    smoothedWax.reset(sampleRate, 0.025);
    smoothedWax.setCurrentAndTargetValue(apvts.getRawParameterValue("wax")->load() / 100.0f);

    smoothedWobble.reset(sampleRate, 0.035);
    smoothedWobble.setCurrentAndTargetValue(apvts.getRawParameterValue("wobble")->load() / 100.0f);

    smoothedMold.reset(sampleRate, 0.035);
    smoothedMold.setCurrentAndTargetValue(apvts.getRawParameterValue("mold")->load() / 100.0f);

    smoothedTugDelayMs.reset(sampleRate, 0.14);
    smoothedTugDelayMs.setCurrentAndTargetValue(0.0f);

    smoothedInputGain.reset(sampleRate, 0.02);
    smoothedInputGain.setCurrentAndTargetValue(
        juce::Decibels::decibelsToGain(apvts.getRawParameterValue("inputGain")->load()));

    smoothedDryGain.reset(sampleRate, 0.02);
    smoothedDryGain.setCurrentAndTargetValue(apvts.getRawParameterValue("dryLevel")->load() / 100.0f);

    smoothedWetGain.reset(sampleRate, 0.02);
    const float initWetDb = apvts.getRawParameterValue("wetLevel")->load();
    smoothedWetGain.setCurrentAndTargetValue(initWetDb <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain(initWetDb));

    smoothedMasterVol.reset(sampleRate, 0.02);
    const float initVolDb = apvts.getRawParameterValue("masterVol")->load();
    smoothedMasterVol.setCurrentAndTargetValue(initVolDb <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain(initVolDb));

    wowPhase = 0.0;
    flutterPhase = 0.0;
    driftState = 0.0f;
    inputActivityEnv = 0.0f;
}

void WaxCylinderAudioProcessor::releaseResources()
{
    for (auto &d : pitchDelays)
        d.reset();
}

void WaxCylinderAudioProcessor::updateFilters(int eraIdx, float waxNorm, float hornNorm, float wearNorm)
{
    if (eraIdx == lastEraIdx && std::abs(waxNorm - lastWaxNorm) < 0.002f && std::abs(hornNorm - lastHornNorm) < 0.002f && std::abs(wearNorm - lastWearNorm) < 0.002f)
    {
        return;
    }

    const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(eraIdx)];
    const float maxSafeFreq = static_cast<float>(currentSampleRate * 0.44);

    // 4th-order (-24 dB/oct) Butterworth acoustic horn cutoff: eliminates modern sub-bass across ALL eras
    const float effHP = juce::jlimit(40.0f, maxSafeFreq * 0.25f, era.hpFreq);
    const float wearDull = 1.0f - wearNorm * 0.24f;
    // +30% extended max-end wax dulling for CHUNKY warmth
    const float waxDull = 1.12f - waxNorm * 0.36f;
    const float effLP = juce::jlimit(500.0f, maxSafeFreq, era.lpFreq * wearDull * waxDull);

    // +75% wider Horn range (from subtle 0.15x up to huge 2.20x concert-horn bark with sharper resonant Q)
    const float hornScale = 0.15f + 2.05f * hornNorm;
    const float hornQBoost = 1.0f + 0.38f * hornNorm;

    *eraHPF1.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(
        currentSampleRate, effHP, 0.5412f);
    *eraHPF2.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(
        currentSampleRate, effHP, 1.3066f);

    *eraLPF1.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(
        currentSampleRate, effLP, 0.5412f);
    *eraLPF2.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(
        currentSampleRate, effLP, 1.3066f);

    *hornPeak1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        currentSampleRate,
        juce::jmin(maxSafeFreq, era.hornFreq1),
        era.hornQ1 * hornQBoost,
        juce::Decibels::decibelsToGain(era.hornGain1Db * hornScale));

    *hornPeak2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        currentSampleRate,
        juce::jmin(maxSafeFreq, era.hornFreq2),
        era.hornQ2 * hornQBoost,
        juce::Decibels::decibelsToGain(era.hornGain2Db * hornScale));

    // +30% extended Wax Meter "CHUNKY" low-mid body thickness resonance (520 Hz — above bass cutoff)
    const float waxExp = waxNorm + 0.32f * waxNorm * waxNorm;
    *waxChunkPeak.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        currentSampleRate,
        juce::jmin(maxSafeFreq, 520.0f),
        1.15f,
        juce::Decibels::decibelsToGain(waxExp * 4.4f));

    lastEraIdx = eraIdx;
    lastWaxNorm = waxNorm;
    lastHornNorm = hornNorm;
    lastWearNorm = wearNorm;
}

void WaxCylinderAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    const auto numSamples = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    // Standalone Audio Test Player + Timeline Scrubbing
    if (isStandalone() && testAudioLoaded.load())
    {
        buffer.clear();
        const juce::SpinLock::ScopedTryLockType lock(testAudioLock);
        if (lock.isLocked() && testAudioBuffer.getNumSamples() > 1)
        {
            const int srcSamples = testAudioBuffer.getNumSamples();
            const int srcChannels = testAudioBuffer.getNumChannels();

            const double reqSeek = pendingSeekNormalized.exchange(-1.0);
            if (reqSeek >= 0.0)
                testAudioPlayhead = juce::jlimit(0.0, static_cast<double>(srcSamples - 1),
                                                 reqSeek * static_cast<double>(srcSamples));

            if (testAudioPlaying.load())
            {
                const double ratio = testAudioSampleRate / currentSampleRate;

                for (int s = 0; s < numSamples; ++s)
                {
                    const int idx0 = static_cast<int>(testAudioPlayhead) % srcSamples;
                    const int idx1 = (idx0 + 1) % srcSamples;
                    const float frac = static_cast<float>(testAudioPlayhead - std::floor(testAudioPlayhead));

                    for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                    {
                        const int srcCh = ch % srcChannels;
                        const float y0 = testAudioBuffer.getSample(srcCh, idx0);
                        const float y1 = testAudioBuffer.getSample(srcCh, idx1);
                        buffer.setSample(ch, s, y0 + frac * (y1 - y0));
                    }

                    testAudioPlayhead += ratio;
                    if (testAudioPlayhead >= static_cast<double>(srcSamples))
                        testAudioPlayhead -= static_cast<double>(srcSamples);
                }
            }

            testAudioPosNorm.store(testAudioPlayhead / static_cast<double>(srcSamples));
        }
    }

    const int eraIdx = juce::jlimit(0, 3,
                                    static_cast<int>(std::lround(apvts.getRawParameterValue("era")->load())));
    const float waxNorm = apvts.getRawParameterValue("wax")->load() / 100.0f;
    const float wobbleNorm = apvts.getRawParameterValue("wobble")->load() / 100.0f;
    const float hornNorm = apvts.getRawParameterValue("horn")->load() / 100.0f;
    const float wearNorm = apvts.getRawParameterValue("wear")->load() / 100.0f;
    const float moldNorm = apvts.getRawParameterValue("mold")->load() / 100.0f;
    const float inDb = apvts.getRawParameterValue("inputGain")->load();
    const float dryNorm = apvts.getRawParameterValue("dryLevel")->load() / 100.0f;
    const float wetDb = apvts.getRawParameterValue("wetLevel")->load();
    const float masterVolDb = apvts.getRawParameterValue("masterVol")->load();
    const bool motorOn = apvts.getRawParameterValue("motorNoise")->load() > 0.5f;

    const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(eraIdx)];
    updateFilters(eraIdx, waxNorm, hornNorm, wearNorm);

    smoothedWax.setTargetValue(waxNorm);
    smoothedWobble.setTargetValue(wobbleNorm);
    smoothedMold.setTargetValue(moldNorm);
    smoothedTugDelayMs.setTargetValue(tugStressTarget.load() * 36.0f);
    smoothedInputGain.setTargetValue(juce::Decibels::decibelsToGain(inDb));
    smoothedDryGain.setTargetValue(dryNorm);
    smoothedWetGain.setTargetValue(wetDb <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain(wetDb));
    smoothedMasterVol.setTargetValue(masterVolDb <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain(masterVolDb));

    const bool canBlendDry = (numSamples <= dryBuffer.getNumSamples());
    if (canBlendDry)
    {
        for (int ch = 0; ch < totalNumOutputChannels && ch < dryBuffer.getNumChannels(); ++ch)
            dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }

    const double twoPi = juce::MathConstants<double>::twoPi;
    const double wowInc = (twoPi * static_cast<double>(era.wowRateHz)) / currentSampleRate;
    const double flutterInc = (twoPi * 9.35) / currentSampleRate;
    const float msToSamples = static_cast<float>(currentSampleRate * 0.001);

    const float actAtt = 1.0f - std::exp(-1.0f / (0.015f * static_cast<float>(currentSampleRate)));
    const float actRel = 1.0f - std::exp(-1.0f / (0.650f * static_cast<float>(currentSampleRate)));

    for (int s = 0; s < numSamples; ++s)
    {
        const float inGain = smoothedInputGain.getNextValue();
        const float wAmt = smoothedWax.getNextValue();
        const float wExp = wAmt + 0.32f * wAmt * wAmt; // +32% extended top end for CHUNKY wax
        const float wobAmt = smoothedWobble.getNextValue();
        const float mldAmt = smoothedMold.getNextValue();
        const float tugMs = smoothedTugDelayMs.getNextValue();

        driftSeed ^= driftSeed << 13;
        driftSeed ^= driftSeed >> 17;
        driftSeed ^= driftSeed << 5;
        const float randStep = static_cast<float>(static_cast<int32_t>(driftSeed)) * (1.0f / 2147483648.0f);
        driftState = 0.9992f * driftState + 0.0008f * randStep;

        const float wowWave = static_cast<float>(std::sin(wowPhase) + 0.25 * std::sin(wowPhase * 2.0 + 0.7));
        const float flutWave = static_cast<float>(std::sin(flutterPhase) * 0.7 + std::sin(flutterPhase * 1.41) * 0.3);

        const float wobbleScale = 0.08f + wobAmt * 2.35f;
        const float wowMs = era.baseWowDepthMs * wobbleScale * wowWave;
        const float flutterMs = era.baseFlutterDepthMs * wobbleScale * flutWave;
        const float driftMs = driftState * (4.5f * wobAmt);

        const float baseDelayMs = 18.0f;
        const float totalDelayMs = juce::jlimit(1.0f, 115.0f, baseDelayMs + wowMs + flutterMs + driftMs + tugMs);
        const float delaySamples = totalDelayMs * msToSamples;

        wowPhase += wowInc;
        if (wowPhase >= twoPi)
            wowPhase -= twoPi;
        flutterPhase += flutterInc;
        if (flutterPhase >= twoPi)
            flutterPhase -= twoPi;

        float monoIn = 0.0f;
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            monoIn += buffer.getSample(ch, s) * inGain;
        monoIn /= static_cast<float>(juce::jmax(1, totalNumOutputChannels));

        const float absIn = std::abs(monoIn);
        inputActivityEnv += (absIn > inputActivityEnv ? actAtt : actRel) * (absIn - inputActivityEnv);
        const float noiseGateMult = motorOn ? 1.0f : juce::jlimit(0.0f, 1.0f, inputActivityEnv * 45.0f);

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const auto chIdx = static_cast<size_t>(ch);
            float x = monoIn;

            if (chIdx < pitchDelays.size())
                x = pitchDelays[chIdx].pushAndRead(x, delaySamples);

            // Extended Wax Meter ("CLEAN" -> "CHUNKY") stylus saturation & asymmetric warmth
            const float drive = 1.0f + (era.drive - 1.0f) * (0.20f + 1.45f * wExp) + wearNorm * 0.45f;
            const float bias = 0.28f * wExp;
            x = std::tanh(x * drive + bias) - std::tanh(bias);
            if (chIdx < dcBlockers.size())
                x = dcBlockers[chIdx].process(x);

            // Extended chunky wax groove slew damping on loud transients
            if (chIdx < grooveSlewState.size())
            {
                const float slewCoeff = juce::jlimit(0.06f, 1.0f, 1.0f - (wAmt * 0.78f + wearNorm * 0.14f));
                grooveSlewState[chIdx] += slewCoeff * (x - grooveSlewState[chIdx]);
                x = grooveSlewState[chIdx];
            }

            WaxDSP::NoiseOutput noiseOut;
            if (chIdx < noiseGenerators.size())
            {
                noiseOut = noiseGenerators[chIdx].process(
                    currentSampleRate, era, wAmt, wearNorm, mldAmt, wobAmt, static_cast<float>(wowPhase));
            }

            if (mldAmt > 0.005f && chIdx < moldVeilLP.size())
            {
                const float grooveFuzz = noiseOut.moldGrit * (std::abs(x) * 0.52f) * mldAmt;
                x = std::tanh((x + grooveFuzz) * (1.0f + mldAmt * 0.35f));

                const float veilCoeff = juce::jlimit(0.22f, 0.92f, 0.88f - noiseOut.moldVeil * 0.55f);
                moldVeilLP[chIdx] += veilCoeff * (x - moldVeilLP[chIdx]);
                const float veilBlend = mldAmt * 0.42f;
                x = x * (1.0f - veilBlend) + moldVeilLP[chIdx] * veilBlend;
            }

            x += noiseOut.audio * noiseGateMult;

            buffer.setSample(ch, s, x);
        }
    }

    // Stage 2: 24 dB/oct Mechanical Horn Cutoff, Wax Chunk Body & Resonant Brass Horn
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    eraHPF1.process(context);
    eraHPF2.process(context);
    waxChunkPeak.process(context);
    hornPeak1.process(context);
    hornPeak2.process(context);
    eraLPF1.process(context);
    eraLPF2.process(context);

    // Stage 3: Smooth Horn-Peak Gain Compensation + Independent DRY / WET Mix + Master VOL
    const float wetCompGain = 0.92f / (1.0f + hornNorm * 0.58f);
    float blockPeak = 0.0f;

    for (int s = 0; s < numSamples; ++s)
    {
        const float dryGain = smoothedDryGain.getNextValue();
        const float wetGain = smoothedWetGain.getNextValue();
        const float masterVol = smoothedMasterVol.getNextValue();

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const float wet = buffer.getSample(ch, s) * wetCompGain * wetGain;
            const float dry = (canBlendDry && ch < dryBuffer.getNumChannels())
                                  ? (dryBuffer.getSample(ch, s) * dryGain)
                                  : 0.0f;

            const float out = std::tanh(dry + wet) * masterVol;
            buffer.setSample(ch, s, out);
            blockPeak = juce::jmax(blockPeak, std::abs(out));
        }
    }

    const float prevMeter = meterAudioLevel.load();
    meterAudioLevel.store(blockPeak > prevMeter ? blockPeak : prevMeter * 0.88f);
    mandrelPhaseOut.store(static_cast<float>(wowPhase));
}

juce::AudioProcessorEditor *WaxCylinderAudioProcessor::createEditor()
{
    return new WaxCylinderAudioProcessorEditor(*this);
}

void WaxCylinderAudioProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void WaxCylinderAudioProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new WaxCylinderAudioProcessor();
}