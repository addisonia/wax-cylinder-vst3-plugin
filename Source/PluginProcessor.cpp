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

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"era", 1}, "Cylinder Era",
        juce::StringArray{"1888 Brown Wax", "1902 Gold Moulded", "1912 Blue Amberol", "1926 Pre-Vinyl"},
        1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wax", 1}, "Wax Meter",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 68.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wobble", 1}, "Wobble",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 22.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"horn", 1}, "Horn",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 65.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wear", 1}, "Wear",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 45.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"output", 1}, "Output",
        juce::NormalisableRange<float>(-18.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"motorNoise", 1}, "Continuous Spin Noise", false));

    return {params.begin(), params.end()};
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
    const int maxSamples = static_cast<int>(reader->sampleRate * 180.0);
    const int numSamples = static_cast<int>(juce::jmin<juce::int64>(reader->lengthInSamples, maxSamples));

    juce::AudioBuffer<float> tempBuffer(numChannels, numSamples);
    reader->read(&tempBuffer, 0, numSamples, 0, true, numChannels > 1);

    {
        const juce::SpinLock::ScopedLockType lock(testAudioLock);
        testAudioBuffer = std::move(tempBuffer);
        testAudioSampleRate = reader->sampleRate;
        testAudioPlayhead = 0.0;
        loadedTestAudioName = file.getFileName();
    }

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
    noiseGenerators.resize(numChannels);
    for (size_t ch = 0; ch < numChannels; ++ch)
        noiseGenerators[ch].reset(0x51A7C3E1u + static_cast<uint32_t>(ch) * 0x9E3779B9u);

    dryBuffer.setSize(static_cast<int>(numChannels), safeBlock * 2, false, true, true);

    eraHPF.prepare(spec);
    eraLPF1.prepare(spec);
    eraLPF2.prepare(spec);
    hornPeak1.prepare(spec);
    hornPeak2.prepare(spec);

    lastEraIdx = -1;
    lastWaxNorm = lastHornNorm = lastWearNorm = -1.0f;

    smoothedWax.reset(sampleRate, 0.025);
    smoothedWax.setCurrentAndTargetValue(apvts.getRawParameterValue("wax")->load() / 100.0f);

    smoothedWobble.reset(sampleRate, 0.035);
    smoothedWobble.setCurrentAndTargetValue(apvts.getRawParameterValue("wobble")->load() / 100.0f);

    smoothedTugDelayMs.reset(sampleRate, 0.14);
    smoothedTugDelayMs.setCurrentAndTargetValue(0.0f);

    smoothedOutputGain.reset(sampleRate, 0.02);
    smoothedOutputGain.setCurrentAndTargetValue(
        juce::Decibels::decibelsToGain(apvts.getRawParameterValue("output")->load()));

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

    // Narrower bandwidth as Wax Meter and Wear rise
    const float effHP = juce::jlimit(25.0f, maxSafeFreq * 0.25f,
                                     45.0f + (era.hpFreq - 45.0f) * (0.35f + 0.65f * waxNorm));
    const float wearDull = 1.0f - wearNorm * 0.26f;
    const float effLP = juce::jlimit(500.0f, maxSafeFreq,
                                     (era.lpFreq * wearDull) * (1.55f - 0.55f * waxNorm));

    const float hornScale = (0.15f + 1.15f * hornNorm) * (0.25f + 0.75f * waxNorm);

    *eraHPF.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(
        currentSampleRate, effHP, 0.75f);
    *eraLPF1.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(
        currentSampleRate, effLP, 0.78f);
    *eraLPF2.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(
        currentSampleRate, juce::jmin(maxSafeFreq, effLP * 1.15f), 0.707f);

    *hornPeak1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        currentSampleRate,
        juce::jmin(maxSafeFreq, era.hornFreq1),
        era.hornQ1,
        juce::Decibels::decibelsToGain(era.hornGain1Db * hornScale));

    *hornPeak2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        currentSampleRate,
        juce::jmin(maxSafeFreq, era.hornFreq2),
        era.hornQ2,
        juce::Decibels::decibelsToGain(era.hornGain2Db * hornScale));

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

    // Standalone Audio Test Player (WAV / MP3 / FLAC / AIFF)
    if (isStandalone() && testAudioLoaded.load())
    {
        buffer.clear();
        if (testAudioPlaying.load())
        {
            const juce::SpinLock::ScopedTryLockType lock(testAudioLock);
            if (lock.isLocked() && testAudioBuffer.getNumSamples() > 1)
            {
                const int srcSamples = testAudioBuffer.getNumSamples();
                const int srcChannels = testAudioBuffer.getNumChannels();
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
        }
    }

    // Read Parameters
    const int eraIdx = juce::jlimit(0, 3,
                                    static_cast<int>(std::lround(apvts.getRawParameterValue("era")->load())));
    const float waxNorm = apvts.getRawParameterValue("wax")->load() / 100.0f;
    const float wobbleNorm = apvts.getRawParameterValue("wobble")->load() / 100.0f;
    const float hornNorm = apvts.getRawParameterValue("horn")->load() / 100.0f;
    const float wearNorm = apvts.getRawParameterValue("wear")->load() / 100.0f;
    const float outDb = apvts.getRawParameterValue("output")->load();
    const bool motorOn = apvts.getRawParameterValue("motorNoise")->load() > 0.5f;

    const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(eraIdx)];
    updateFilters(eraIdx, waxNorm, hornNorm, wearNorm);

    smoothedWax.setTargetValue(waxNorm);
    smoothedWobble.setTargetValue(wobbleNorm);
    smoothedTugDelayMs.setTargetValue(tugStressTarget.load() * 36.0f);
    smoothedOutputGain.setTargetValue(juce::Decibels::decibelsToGain(outDb));

    // Save dry signal for smooth Wax Meter blend
    const bool canBlendDry = (numSamples <= dryBuffer.getNumSamples());
    if (canBlendDry)
    {
        for (int ch = 0; ch < totalNumOutputChannels && ch < dryBuffer.getNumChannels(); ++ch)
            dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);
    }

    // Pre-calculate per-sample rates
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double wowInc = (twoPi * static_cast<double>(era.wowRateHz)) / currentSampleRate;
    const double flutterInc = (twoPi * 9.35) / currentSampleRate;
    const float msToSamples = static_cast<float>(currentSampleRate * 0.001);

    const float actAtt = 1.0f - std::exp(-1.0f / (0.015f * static_cast<float>(currentSampleRate)));
    const float actRel = 1.0f - std::exp(-1.0f / (0.650f * static_cast<float>(currentSampleRate)));

    // Stage 1: Mono Collapse + Wow/Flutter/Tug-Drag Pitch Modulation + Surface Noise Injection
    for (int s = 0; s < numSamples; ++s)
    {
        const float wAmt = smoothedWax.getNextValue();
        const float wobAmt = smoothedWobble.getNextValue();
        const float tugMs = smoothedTugDelayMs.getNextValue();

        // Update slow random belt-slip drift
        driftSeed ^= driftSeed << 13;
        driftSeed ^= driftSeed >> 17;
        driftSeed ^= driftSeed << 5;
        const float randStep = static_cast<float>(static_cast<int32_t>(driftSeed)) * (1.0f / 2147483648.0f);
        driftState = 0.9992f * driftState + 0.0008f * randStep;

        // Eccentric cylinder wow + gear flutter + physical tug flywheel drag
        const float wowWave = static_cast<float>(std::sin(wowPhase) + 0.25 * std::sin(wowPhase * 2.0 + 0.7));
        const float flutWave = static_cast<float>(std::sin(flutterPhase) * 0.7 + std::sin(flutterPhase * 1.41) * 0.3);

        const float wobbleScale = (0.08f + wobAmt * 2.35f) * (0.25f + 0.75f * wAmt);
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

        // Track input activity for gentle noise gating when "Continuous Spin Noise" is off
        float monoIn = 0.0f;
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            monoIn += buffer.getSample(ch, s);
        monoIn /= static_cast<float>(juce::jmax(1, totalNumOutputChannels));

        const float absIn = std::abs(monoIn);
        inputActivityEnv += (absIn > inputActivityEnv ? actAtt : actRel) * (absIn - inputActivityEnv);
        const float noiseGateMult = motorOn ? 1.0f : juce::jlimit(0.0f, 1.0f, inputActivityEnv * 45.0f);

        // Authentic progressive mono folding as Wax Meter increases
        const float monoMix = juce::jlimit(0.0f, 1.0f, wAmt * 1.15f);

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const auto chIdx = static_cast<size_t>(ch);
            float x = buffer.getSample(ch, s);
            x = x * (1.0f - monoMix) + monoIn * monoMix;

            // Pitch wobble & tug drag
            if (chIdx < pitchDelays.size())
                x = pitchDelays[chIdx].pushAndRead(x, delaySamples);

            // Mechanical sapphire-stylus & soft-wax saturation + high-frequency groove wear
            const float drive = 1.0f + (era.drive - 1.0f) * (0.35f + 0.95f * wAmt) + wearNorm * 1.1f;
            const float bias = 0.14f * wAmt;
            x = std::tanh(x * drive + bias) - std::tanh(bias);
            if (chIdx < dcBlockers.size())
                x = dcBlockers[chIdx].process(x);

            // Subtle wax groove slew damping on loud transients
            if (chIdx < grooveSlewState.size())
            {
                const float slewCoeff = juce::jlimit(0.12f, 1.0f, 1.0f - (wearNorm * wAmt * 0.55f));
                grooveSlewState[chIdx] += slewCoeff * (x - grooveSlewState[chIdx]);
                x = grooveSlewState[chIdx];
            }

            // Inject procedural wax hiss, crackle, pops, and mandrel seam rumble BEFORE the horn
            if (chIdx < noiseGenerators.size() && wAmt > 0.005f)
            {
                const float artifact = noiseGenerators[chIdx].process(
                    currentSampleRate, era, wAmt, wearNorm, wobAmt, static_cast<float>(wowPhase));
                x += artifact * noiseGateMult;
            }

            buffer.setSample(ch, s, x);
        }
    }

    // Stage 2: Acoustic Brass Horn & Wax Bandwidth Filter Bank
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    eraHPF.process(context);
    hornPeak1.process(context);
    hornPeak2.process(context);
    eraLPF1.process(context);
    eraLPF2.process(context);

    // Stage 3: Wax Meter Wet/Dry Blend + Output Gain + Live Telemetry
    const float wetMix = juce::jlimit(0.0f, 1.0f, std::pow(waxNorm, 0.72f));
    const float dryMix = 1.0f - wetMix;
    float blockPeak = 0.0f;

    for (int s = 0; s < numSamples; ++s)
    {
        const float outGain = smoothedOutputGain.getNextValue();
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            float wet = buffer.getSample(ch, s) * 0.92f;
            if (canBlendDry && ch < dryBuffer.getNumChannels())
                wet = dryBuffer.getSample(ch, s) * dryMix + wet * wetMix;

            const float out = std::tanh(wet * outGain);
            buffer.setSample(ch, s, out);
            blockPeak = juce::jmax(blockPeak, std::abs(out));
        }
    }

    // Update atomic telemetry for GUI animation (60 FPS)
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