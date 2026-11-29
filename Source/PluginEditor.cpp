#include "PluginEditor.h"
#include <cmath>

VintageBrassLookAndFeel::VintageBrassLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff0dec0));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff231710));
    setColour(juce::ToggleButton::textColourId, juce::Colour(0xffdfc79d));
    setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffe8b954));
    setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(0xff66523a));
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff362418));
    setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffa85a1c));
    setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff3e1c0));
    setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));
}

void VintageBrassLookAndFeel::drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height,
                                               float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                               juce::Slider &)
{
    const float radius = static_cast<float>(juce::jmin(width / 2, height / 2)) - 6.0f;
    const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float rx = centreX - radius;
    const float ry = centreY - radius;
    const float rw = radius * 2.0f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Outer recessed track
    juce::Path bgArc;
    bgArc.addCentredArc(centreX, centreY, radius + 3.0f, radius + 3.0f, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff3b291a));
    g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Glowing brass value arc
    juce::Path valArc;
    valArc.addCentredArc(centreX, centreY, radius + 3.0f, radius + 3.0f, 0.0f,
                         rotaryStartAngle, angle, true);
    g.setColour(juce::Colour(0xffe5b352));
    g.strokePath(valArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knurled antique brass knob cap
    juce::ColourGradient knobGrad(
        juce::Colour(0xff5c4328), rx, ry,
        juce::Colour(0xff1c130d), rx + rw, ry + rw, false);
    g.setGradientFill(knobGrad);
    g.fillEllipse(rx, ry, rw, rw);

    g.setColour(juce::Colour(0xffc99c4a));
    g.drawEllipse(rx, ry, rw, rw, 1.8f);

    // Ivory pointer line
    juce::Path pointer;
    const float pointerLength = radius * 0.62f;
    pointer.addRoundedRectangle(-1.5f, -radius + 4.0f, 3.0f, pointerLength, 1.2f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

    g.setColour(juce::Colour(0xfff6e7c8));
    g.fillPath(pointer);
}

WaxCylinderAudioProcessorEditor::WaxCylinderAudioProcessorEditor(WaxCylinderAudioProcessor &p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&brassLookAndFeel);

    // 1. Interactive Phonograph Player
    addAndMakeVisible(phonograph);

    // 2. Four Clickable Era Wax Cylinders
    for (int i = 0; i < 4; ++i)
    {
        eraButtons[static_cast<size_t>(i)] = std::make_unique<CylinderIconButton>(i);
        auto *btn = eraButtons[static_cast<size_t>(i)].get();
        addAndMakeVisible(btn);
        btn->onSelect = [this](int idx)
        {
            if (eraAtt)
                eraAtt->setValueAsCompleteGesture(static_cast<float>(idx));
        };
    }

    // 3. Antique Brass Wax Meter
    addAndMakeVisible(waxMeter);

    // 4. Secondary Brass Knobs & Motor Switch
    configureKnob(hornSlider, hornLabel, "HORN");
    configureKnob(wearSlider, wearLabel, "WEAR");
    configureKnob(wobbleSlider, wobbleLabel, "WOBBLE");
    configureKnob(outputSlider, outputLabel, "OUTPUT");
    addAndMakeVisible(motorNoiseToggle);

    // 5. Wire APVTS Parameter Attachments
    auto &apvts = audioProcessor.apvts;

    if (auto *eraParam = apvts.getParameter("era"))
    {
        eraAtt = std::make_unique<juce::ParameterAttachment>(
            *eraParam,
            [this](float val)
            { updateEraSelection(static_cast<int>(std::lround(val))); },
            nullptr);
        eraAtt->sendInitialUpdate();
    }

    if (auto *waxParam = apvts.getParameter("wax"))
    {
        waxMeterAtt = std::make_unique<juce::ParameterAttachment>(
            *waxParam,
            [this](float val)
            {
                waxMeter.setWaxValue(val);
                phonograph.setWaxPercent(val);
            },
            nullptr);
        waxMeterAtt->sendInitialUpdate();

        waxMeter.onGestureBegin = [this]
        { if (waxMeterAtt) waxMeterAtt->beginGesture(); };
        waxMeter.onValueChanged = [this](float v)
        { if (waxMeterAtt) waxMeterAtt->setValueAsPartOfGesture (v); };
        waxMeter.onGestureEnd = [this]
        { if (waxMeterAtt) waxMeterAtt->endGesture(); };
    }

    if (auto *wobParam = apvts.getParameter("wobble"))
    {
        wobbleTugAtt = std::make_unique<juce::ParameterAttachment>(
            *wobParam,
            [this](float val)
            { phonograph.setWobblePercent(val); },
            nullptr);
        wobbleTugAtt->sendInitialUpdate();

        phonograph.onWobbleGestureBegin = [this]
        { if (wobbleTugAtt) wobbleTugAtt->beginGesture(); };
        phonograph.onWobbleChanged = [this](float v)
        { if (wobbleTugAtt) wobbleTugAtt->setValueAsPartOfGesture (v); };
        phonograph.onWobbleGestureEnd = [this]
        { if (wobbleTugAtt) wobbleTugAtt->endGesture(); };
        phonograph.onTugStressChanged = [this](float s)
        { audioProcessor.setTugStress(s); };
    }

    hornAtt = std::make_unique<SliderAttachment>(apvts, "horn", hornSlider);
    wearAtt = std::make_unique<SliderAttachment>(apvts, "wear", wearSlider);
    wobbleKnobAtt = std::make_unique<SliderAttachment>(apvts, "wobble", wobbleSlider);
    outputAtt = std::make_unique<SliderAttachment>(apvts, "output", outputSlider);
    motorNoiseAtt = std::make_unique<ButtonAttachment>(apvts, "motorNoise", motorNoiseToggle);

    // 6. Standalone Audio Looper Bar (hidden in DAW VST3)
    if (audioProcessor.isStandalone())
    {
        audioProcessor.tryAutoLoadLastTestAudio();

        addAndMakeVisible(loadAudioButton);
        addAndMakeVisible(playAudioButton);
        addAndMakeVisible(audioFileLabel);

        playAudioButton.setClickingTogglesState(true);
        audioFileLabel.setFont(juce::FontOptions(12.5f));
        audioFileLabel.setColour(juce::Label::textColourId, juce::Colour(0xffd8c29b));
        audioFileLabel.setJustificationType(juce::Justification::centredLeft);

        if (audioProcessor.hasTestAudioLoaded())
        {
            const bool playing = audioProcessor.isTestAudioPlaying();
            playAudioButton.setToggleState(playing, juce::dontSendNotification);
            playAudioButton.setButtonText(playing ? "STOP" : "PLAY");
            audioFileLabel.setText("Loaded: " + audioProcessor.getLoadedTestAudioName(),
                                   juce::dontSendNotification);
        }
        else
        {
            audioFileLabel.setText("Load a .wav / .mp3 / .flac to audition without a DAW",
                                   juce::dontSendNotification);
        }

        loadAudioButton.onClick = [this]
        {
            audioFileChooser = std::make_unique<juce::FileChooser>(
                "Select Audio File to Audition Through Wax Cylinder",
                juce::File{},
                "*.wav;*.mp3;*.flac;*.aiff;*.aif");

            const auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

            juce::Component::SafePointer<WaxCylinderAudioProcessorEditor> safeThis(this);
            audioFileChooser->launchAsync(flags, [safeThis](const juce::FileChooser &fc)
                                          {
                if (safeThis == nullptr)
                    return;

                const auto file = fc.getResult();
                if (file.existsAsFile() && safeThis->audioProcessor.loadTestAudioFile (file))
                {
                    safeThis->audioProcessor.setTestAudioPlaying (true);
                    safeThis->playAudioButton.setToggleState (true, juce::dontSendNotification);
                    safeThis->playAudioButton.setButtonText ("STOP");
                    safeThis->audioFileLabel.setText ("Playing: " + file.getFileName(),
                                                      juce::dontSendNotification);
                } });
        };

        playAudioButton.onClick = [this]
        {
            if (!audioProcessor.hasTestAudioLoaded())
            {
                playAudioButton.setToggleState(false, juce::dontSendNotification);
                audioFileLabel.setText("Click LOAD AUDIO first", juce::dontSendNotification);
                return;
            }

            const bool shouldPlay = playAudioButton.getToggleState();
            audioProcessor.setTestAudioPlaying(shouldPlay);
            playAudioButton.setButtonText(shouldPlay ? "STOP" : "PLAY");
            audioFileLabel.setText((shouldPlay ? "Playing: " : "Paused: ") + audioProcessor.getLoadedTestAudioName(),
                                   juce::dontSendNotification);
        };

        setSize(840, 622);
    }
    else
    {
        setSize(840, 566);
    }

    startTimerHz(60);
}

WaxCylinderAudioProcessorEditor::~WaxCylinderAudioProcessorEditor()
{
    stopTimer();
    audioProcessor.setTugStress(0.0f);
    setLookAndFeel(nullptr);
}

void WaxCylinderAudioProcessorEditor::configureKnob(juce::Slider &slider, juce::Label &label,
                                                    const juce::String &title)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    addAndMakeVisible(slider);

    label.setText(title, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xffd8be92));
    addAndMakeVisible(label);
}

void WaxCylinderAudioProcessorEditor::updateEraSelection(int eraIdx)
{
    currentEraIndex = juce::jlimit(0, 3, eraIdx);
    phonograph.setEraIndex(currentEraIndex);

    for (int i = 0; i < 4; ++i)
        if (eraButtons[static_cast<size_t>(i)])
            eraButtons[static_cast<size_t>(i)]->setSelected(i == currentEraIndex);

    repaint();
}

void WaxCylinderAudioProcessorEditor::timerCallback()
{
    const float lvl = audioProcessor.getMeterLevel();
    const float ph = audioProcessor.getMandrelPhase();

    phonograph.setTelemetry(lvl, ph);
    waxMeter.setLiveAudioLevel(lvl);
}

void WaxCylinderAudioProcessorEditor::paint(juce::Graphics &g)
{
    // Warm dark mahogany cabinet backdrop
    juce::ColourGradient bgGrad(
        juce::Colour(0xff261911), 0.0f, 0.0f,
        juce::Colour(0xff140c08), 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Top antique brass trim strip
    g.setColour(juce::Colour(0xffc99a45));
    g.fillRect(0, 0, getWidth(), 4);

    // Header Title & Active Cylinder Era Specs
    g.setColour(juce::Colour(0xfff4e0b8));
    g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
    g.drawText("WAX CYLINDER", 24, 14, 240, 28, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xffb09062));
    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    g.drawText("ACOUSTIC PHONOGRAPH EMULATOR", 24, 42, 260, 16, juce::Justification::centredLeft);

    const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(currentEraIndex)];
    const auto specBadge = juce::Rectangle<float>(310.0f, 16.0f, static_cast<float>(getWidth() - 334), 38.0f);
    g.setColour(juce::Colour(0xff1d130d));
    g.fillRoundedRectangle(specBadge, 7.0f);
    g.setColour(juce::Colour(0xff6b4f2b));
    g.drawRoundedRectangle(specBadge, 7.0f, 1.2f);

    g.setColour(juce::Colour(0xffefc976));
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(era.fullName, specBadge.withTrimmedTop(3.0f).withHeight(16.0f), juce::Justification::centred);

    g.setColour(juce::Colour(0xffb99e75));
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(era.specsText, specBadge.withTrimmedTop(19.0f).withHeight(15.0f), juce::Justification::centred);

    // Wooden cylinder shelf header label
    g.setColour(juce::Colour(0xff9b7d54));
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("SELECT CYLINDER ERA  (1888 -> 1926 PRE-VINYL)", 26, 386, 480, 16, juce::Justification::centredLeft);

    // Subtle mahogany rack frame behind the 4 clickable cylinders
    g.setColour(juce::Colour(0xff19100b));
    g.fillRoundedRectangle(22.0f, 404.0f, 504.0f, 144.0f, 10.0f);
    g.setColour(juce::Colour(0xff523b22));
    g.drawRoundedRectangle(22.0f, 404.0f, 504.0f, 144.0f, 10.0f, 1.2f);

    // Standalone Audio Test Bar backdrop
    if (audioProcessor.isStandalone())
    {
        g.setColour(juce::Colour(0xff1b120c));
        g.fillRect(0, 566, getWidth(), getHeight() - 566);
        g.setColour(juce::Colour(0xff4d3720));
        g.drawHorizontalLine(566, 0.0f, static_cast<float>(getWidth()));
    }
}

void WaxCylinderAudioProcessorEditor::resized()
{
    // Left Column: Interactive Phonograph Showcase + 4 Clickable Era Wax Cylinders
    phonograph.setBounds(22, 68, 504, 310);

    const int cylStartX = 32;
    const int cylY = 412;
    const int cylW = 116;
    const int cylH = 128;
    const int cylGap = 7;

    for (int i = 0; i < 4; ++i)
    {
        if (eraButtons[static_cast<size_t>(i)])
            eraButtons[static_cast<size_t>(i)]->setBounds(cylStartX + i * (cylW + cylGap), cylY, cylW, cylH);
    }

    // Right Column: Brass Wax Meter + 2x2 Brass Knobs + Spin Noise Switch
    const int rightX = 544;
    const int rightW = getWidth() - rightX - 22;

    waxMeter.setBounds(rightX, 68, rightW, 196);

    auto placeKnob = [](juce::Slider &s, juce::Label &l, int x, int y, int w, int h)
    {
        l.setBounds(x, y, w, 16);
        s.setBounds(x, y + 16, w, h - 16);
    };

    const int halfW = rightW / 2;
    const int knobH = 108;
    placeKnob(hornSlider, hornLabel, rightX, 280, halfW, knobH);
    placeKnob(wearSlider, wearLabel, rightX + halfW, 280, halfW, knobH);
    placeKnob(wobbleSlider, wobbleLabel, rightX, 396, halfW, knobH);
    placeKnob(outputSlider, outputLabel, rightX + halfW, 396, halfW, knobH);

    motorNoiseToggle.setBounds(rightX + 36, 514, rightW - 50, 28);

    // Standalone Audio Tester Bar
    if (audioProcessor.isStandalone())
    {
        loadAudioButton.setBounds(24, 578, 110, 32);
        playAudioButton.setBounds(144, 578, 84, 32);
        audioFileLabel.setBounds(240, 578, getWidth() - 264, 32);
    }
}