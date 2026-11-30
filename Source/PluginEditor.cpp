#include "PluginEditor.h"
#include <cmath>

VintageBrassLookAndFeel::VintageBrassLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff0dec0));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff4a351f));
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a110b));
    setColour(juce::ToggleButton::textColourId, juce::Colour(0xffe8d2a9));
    setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffe8b954));
    setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(0xff66523a));
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff322116));
    setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffa85a1c));
    setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff3e1c0));
    setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));
}

juce::Font VintageBrassLookAndFeel::getLabelFont(juce::Label &label)
{
    const float h = label.getFont().getHeight();
    return WaxFont::make(h > 0.0f ? h : 13.0f);
}

juce::Font VintageBrassLookAndFeel::getTextButtonFont(juce::TextButton &, int buttonHeight)
{
    return WaxFont::make(juce::jlimit(11.0f, 14.0f, static_cast<float>(buttonHeight) * 0.54f));
}

juce::Label *VintageBrassLookAndFeel::createSliderTextBox(juce::Slider &slider)
{
    auto *l = LookAndFeel_V4::createSliderTextBox(slider);
    const bool isMini = static_cast<bool>(slider.getProperties().getWithDefault("miniIO", false));
    l->setFont(WaxFont::make(isMini ? 12.0f : 13.0f));
    l->setColour(juce::Label::textColourId, juce::Colour(0xfff0dec0));
    l->setColour(juce::Label::backgroundColourId, juce::Colour(0xff19100a));
    l->setColour(juce::Label::outlineColourId, isMini ? juce::Colour(0xff4c3620) : juce::Colours::transparentBlack);
    return l;
}

void VintageBrassLookAndFeel::drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height,
                                               float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                               juce::Slider &slider)
{
    const bool isMini = static_cast<bool>(slider.getProperties().getWithDefault("miniIO", false));
    const bool isBipolar = static_cast<bool>(slider.getProperties().getWithDefault("bipolar", false));
    const float margin = isMini ? 3.5f : 6.0f;
    const float radius = juce::jmax(5.0f, static_cast<float>(juce::jmin(width / 2, height / 2)) - margin);
    const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float rx = centreX - radius;
    const float ry = centreY - radius;
    const float rw = radius * 2.0f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const float arcThickness = isMini ? 2.4f : 3.2f;
    const float arcRadius = radius + (isMini ? 2.2f : 3.0f);

    juce::Path bgArc;
    bgArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff3b291a));
    g.strokePath(bgArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const auto accentCol = slider.getProperties().contains("accentHex")
                               ? juce::Colour(static_cast<juce::uint32>(static_cast<int64_t>(slider.getProperties()["accentHex"])))
                               : juce::Colour(0xffe5b352);

    float arcStart = rotaryStartAngle;
    if (isBipolar)
    {
        const double zeroNorm = slider.valueToProportionOfLength(0.0);
        arcStart = rotaryStartAngle + static_cast<float>(zeroNorm) * (rotaryEndAngle - rotaryStartAngle);
    }

    juce::Path valArc;
    valArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f,
                         juce::jmin(arcStart, angle), juce::jmax(arcStart, angle), true);
    g.setColour(accentCol);
    g.strokePath(valArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::ColourGradient knobGrad(
        juce::Colour(0xff5c4328), rx, ry,
        juce::Colour(0xff1c130d), rx + rw, ry + rw, false);
    g.setGradientFill(knobGrad);
    g.fillEllipse(rx, ry, rw, rw);

    g.setColour(isMini ? juce::Colour(0xff9d7a3c) : juce::Colour(0xffc99c4a));
    g.drawEllipse(rx, ry, rw, rw, isMini ? 1.2f : 1.8f);

    juce::Path pointer;
    const float pointerW = isMini ? 2.0f : 3.0f;
    const float pointerLength = radius * 0.62f;
    pointer.addRoundedRectangle(-pointerW * 0.5f, -radius + (isMini ? 2.4f : 4.0f), pointerW, pointerLength, 1.0f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

    g.setColour(juce::Colour(0xfff6e7c8));
    g.fillPath(pointer);
}

void VintageBrassLookAndFeel::drawLinearSlider(juce::Graphics &g, int x, int y, int width, int height,
                                               float sliderPos, float, float,
                                               juce::Slider::SliderStyle, juce::Slider &)
{
    const float trackH = 5.5f;
    const float trackY = static_cast<float>(y) + (static_cast<float>(height) - trackH) * 0.5f;
    const float startX = static_cast<float>(x) + 6.0f;
    const float endX = static_cast<float>(x + width) - 6.0f;
    const float clampedPos = juce::jlimit(startX, endX, sliderPos);

    g.setColour(juce::Colour(0xff2b1d14));
    g.fillRoundedRectangle(startX, trackY, endX - startX, trackH, 2.75f);
    g.setColour(juce::Colour(0xff5a4227));
    g.drawRoundedRectangle(startX, trackY, endX - startX, trackH, 2.75f, 1.0f);

    if (clampedPos > startX)
    {
        g.setColour(juce::Colour(0xffdfa848));
        g.fillRoundedRectangle(startX, trackY, clampedPos - startX, trackH, 2.75f);
    }

    const float thumbR = 6.0f;
    const float cy = trackY + trackH * 0.5f;
    g.setColour(juce::Colour(0xfff4d68c));
    g.fillEllipse(clampedPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour(juce::Colour(0xff3a2411));
    g.drawEllipse(clampedPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f, 1.4f);
}

void VintageBrassLookAndFeel::drawToggleButton(juce::Graphics &g, juce::ToggleButton &button,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    const bool isOn = button.getToggleState();

    g.setColour(isOn ? juce::Colour(0xff2e1f13) : juce::Colour(0xff1a110b));
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(isOn ? juce::Colour(0xffcfa14a)
                     : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff7d5d33) : juce::Colour(0xff4a341f)));
    g.drawRoundedRectangle(bounds, 8.0f, 1.3f);

    const float swW = 38.0f;
    const float swH = 18.0f;
    const float swX = bounds.getX() + 14.0f;
    const float swY = bounds.getCentreY() - swH * 0.5f;

    g.setColour(isOn ? juce::Colour(0xffc9892b) : juce::Colour(0xff2a1e16));
    g.fillRoundedRectangle(swX, swY, swW, swH, swH * 0.5f);
    g.setColour(isOn ? juce::Colour(0xfff2cc73) : juce::Colour(0xff63492c));
    g.drawRoundedRectangle(swX, swY, swW, swH, swH * 0.5f, 1.2f);

    const float knobD = swH - 4.0f;
    const float knobX = isOn ? (swX + swW - knobD - 2.0f) : (swX + 2.0f);
    g.setColour(isOn ? juce::Colour(0xfffff2d4) : juce::Colour(0xffa8906b));
    g.fillEllipse(knobX, swY + 2.0f, knobD, knobD);

    g.setColour(isOn ? juce::Colour(0xfff6e0b3) : juce::Colour(0xffb89f78));
    g.setFont(WaxFont::make(13.5f));
    const auto textArea = bounds.withTrimmedLeft(swW + 24.0f).withTrimmedRight(10.0f);
    g.drawText(button.getButtonText(), textArea, juce::Justification::centredLeft);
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

    // 3. Antique Brass Wax Meter (CLEAN -> CHUNKY)
    addAndMakeVisible(waxMeter);

    // 4. Main 2x2 Brass Knobs (HORN, WEAR, WOBBLE, MOLD) + Spin Noise Toggle Switch
    configureKnob(hornSlider, hornLabel, "HORN");
    configureKnob(wearSlider, wearLabel, "WEAR");
    configureKnob(wobbleSlider, wobbleLabel, "WOBBLE");
    configureKnob(moldSlider, moldLabel, "MOLD");
    moldSlider.getProperties().set("accentHex", static_cast<int64_t>(0xff9cb578));

    motorNoiseToggle.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible(motorNoiseToggle);

    // 5. Minimal Bottom Footer Strip (IN, DRY, WET, VOL)
    configureMiniIOKnob(inputGainSlider, inputGainLabel, "IN", juce::Colour(0xff7fb6c9), true);
    configureMiniIOKnob(dryLevelSlider, dryLevelLabel, "DRY", juce::Colour(0xffd8c29b), false);
    configureMiniIOKnob(wetLevelSlider, wetLevelLabel, "WET", juce::Colour(0xffe8b44c), false);
    configureMiniIOKnob(masterVolSlider, masterVolLabel, "VOL", juce::Colour(0xfff4e0b8), false);

    // 6. Wire APVTS Parameter Attachments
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
        phonograph.onResetCurrentEra = [this]
        { audioProcessor.resetCurrentEraParameters(); };
    }

    hornAtt = std::make_unique<SliderAttachment>(apvts, "horn", hornSlider);
    wearAtt = std::make_unique<SliderAttachment>(apvts, "wear", wearSlider);
    wobbleKnobAtt = std::make_unique<SliderAttachment>(apvts, "wobble", wobbleSlider);
    moldAtt = std::make_unique<SliderAttachment>(apvts, "mold", moldSlider);
    inputGainAtt = std::make_unique<SliderAttachment>(apvts, "inputGain", inputGainSlider);
    dryLevelAtt = std::make_unique<SliderAttachment>(apvts, "dryLevel", dryLevelSlider);
    wetLevelAtt = std::make_unique<SliderAttachment>(apvts, "wetLevel", wetLevelSlider);
    masterVolAtt = std::make_unique<SliderAttachment>(apvts, "masterVol", masterVolSlider);
    motorNoiseAtt = std::make_unique<ButtonAttachment>(apvts, "motorNoise", motorNoiseToggle);

    // 7. Standalone Audio Looper + Timeline Scrub Bar
    if (audioProcessor.isStandalone())
    {
        audioProcessor.tryAutoLoadLastTestAudio();

        addAndMakeVisible(loadAudioButton);
        addAndMakeVisible(playAudioButton);
        addAndMakeVisible(timelineSlider);
        addAndMakeVisible(timelineTimeLabel);
        addAndMakeVisible(audioFileLabel);

        playAudioButton.setClickingTogglesState(true);

        audioFileLabel.setFont(WaxFont::make(12.0f));
        audioFileLabel.setColour(juce::Label::textColourId, juce::Colour(0xffb8a07a));
        audioFileLabel.setJustificationType(juce::Justification::centredLeft);

        timelineTimeLabel.setFont(WaxFont::make(13.0f));
        timelineTimeLabel.setColour(juce::Label::textColourId, juce::Colour(0xffefc976));
        timelineTimeLabel.setJustificationType(juce::Justification::centredRight);
        timelineTimeLabel.setText("00:00 / 00:00", juce::dontSendNotification);

        timelineSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        timelineSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        timelineSlider.setRange(0.0, 1.0, 0.0001);
        timelineSlider.setSliderSnapsToMousePosition(true);
        timelineSlider.setMouseCursor(juce::MouseCursor::PointingHandCursor);

        timelineSlider.onDragStart = [this]
        { isScrubbingTimeline = true; };
        timelineSlider.onDragEnd = [this]
        {
            isScrubbingTimeline = false;
            if (audioProcessor.hasTestAudioLoaded())
                audioProcessor.seekTestAudioNormalized(timelineSlider.getValue());
        };
        timelineSlider.onValueChange = [this]
        {
            if ((isScrubbingTimeline || timelineSlider.isMouseButtonDown()) && audioProcessor.hasTestAudioLoaded())
            {
                const double pos = timelineSlider.getValue();
                audioProcessor.seekTestAudioNormalized(pos);
                const double dur = audioProcessor.getTestAudioDurationSeconds();
                timelineTimeLabel.setText(formatTimeMMSS(pos * dur) + " / " + formatTimeMMSS(dur),
                                          juce::dontSendNotification);
            }
        };

        if (audioProcessor.hasTestAudioLoaded())
        {
            const bool playing = audioProcessor.isTestAudioPlaying();
            playAudioButton.setToggleState(playing, juce::dontSendNotification);
            playAudioButton.setButtonText(playing ? "STOP" : "PLAY");
            audioFileLabel.setText("TRACK: " + audioProcessor.getLoadedTestAudioName(),
                                   juce::dontSendNotification);
        }
        else
        {
            audioFileLabel.setText("LOAD .WAV OR .MP3 TO AUDITION",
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
                    safeThis->audioFileLabel.setText ("TRACK: " + file.getFileName(),
                                                      juce::dontSendNotification);
                    safeThis->timelineSlider.setValue (0.0, juce::dontSendNotification);
                } });
        };

        playAudioButton.onClick = [this]
        {
            if (!audioProcessor.hasTestAudioLoaded())
            {
                playAudioButton.setToggleState(false, juce::dontSendNotification);
                audioFileLabel.setText("CLICK LOAD FIRST", juce::dontSendNotification);
                return;
            }

            const bool shouldPlay = playAudioButton.getToggleState();
            audioProcessor.setTestAudioPlaying(shouldPlay);
            playAudioButton.setButtonText(shouldPlay ? "STOP" : "PLAY");
        };

        setSize(840, 664);
    }
    else
    {
        setSize(840, 620);
    }

    startTimerHz(60);
}

WaxCylinderAudioProcessorEditor::~WaxCylinderAudioProcessorEditor()
{
    stopTimer();
    audioProcessor.setTugStress(0.0f);
    setLookAndFeel(nullptr);
}

juce::String WaxCylinderAudioProcessorEditor::formatTimeMMSS(double seconds)
{
    const int totalSec = juce::jmax(0, static_cast<int>(std::floor(seconds)));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    return juce::String::formatted("%02d:%02d", mins, secs);
}

void WaxCylinderAudioProcessorEditor::configureKnob(juce::Slider &slider, juce::Label &label,
                                                    const juce::String &title)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 18);
    addAndMakeVisible(slider);

    label.setText(title, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(WaxFont::make(13.0f));
    label.setColour(juce::Label::textColourId, juce::Colour(0xffd8be92));
    addAndMakeVisible(label);
}

void WaxCylinderAudioProcessorEditor::configureMiniIOKnob(juce::Slider &slider, juce::Label &label,
                                                          const juce::String &title,
                                                          juce::Colour accentColour,
                                                          bool bipolar)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 20);
    slider.getProperties().set("miniIO", true);
    slider.getProperties().set("bipolar", bipolar);
    slider.getProperties().set("accentHex", static_cast<int64_t>(accentColour.getARGB()));
    addAndMakeVisible(slider);

    label.setText(title, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centredRight);
    label.setFont(WaxFont::make(12.0f));
    label.setColour(juce::Label::textColourId, accentColour);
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
    const float wax = audioProcessor.apvts.getRawParameterValue("wax")->load();
    const float horn = audioProcessor.apvts.getRawParameterValue("horn")->load();
    const float wear = audioProcessor.apvts.getRawParameterValue("wear")->load();
    const float mold = audioProcessor.apvts.getRawParameterValue("mold")->load();

    phonograph.setWaxPercent(wax);
    phonograph.setHornPercent(horn);
    phonograph.setWearPercent(wear);
    phonograph.setMoldPercent(mold);
    if (!phonograph.isDraggingWobble())
        phonograph.setWobblePercent(audioProcessor.apvts.getRawParameterValue("wobble")->load());

    phonograph.setTelemetry(lvl, ph);
    waxMeter.setLiveAudioLevel(lvl);

    if (audioProcessor.isStandalone() && audioProcessor.hasTestAudioLoaded() && !isScrubbingTimeline)
    {
        const double posNorm = audioProcessor.getTestAudioPositionNormalized();
        const double durSec = audioProcessor.getTestAudioDurationSeconds();
        timelineSlider.setValue(posNorm, juce::dontSendNotification);
        timelineTimeLabel.setText(formatTimeMMSS(posNorm * durSec) + " / " + formatTimeMMSS(durSec),
                                  juce::dontSendNotification);
    }
}

void WaxCylinderAudioProcessorEditor::paint(juce::Graphics &g)
{
    juce::ColourGradient bgGrad(
        juce::Colour(0xff261911), 0.0f, 0.0f,
        juce::Colour(0xff140c08), 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Top antique brass trim strip
    g.setColour(juce::Colour(0xffc99a45));
    g.fillRect(0, 0, getWidth(), 4);

    // Header Title & Subtitle ("By FS Audio")
    g.setColour(juce::Colour(0xfff4e0b8));
    g.setFont(WaxFont::make(27.0f));
    g.drawText("WAX CYLINDER", 24, 11, 250, 30, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xffb09062));
    g.setFont(WaxFont::make(13.5f));
    g.drawText("By FS Audio", 24, 41, 260, 17, juce::Justification::centredLeft);

    // Active Cylinder Era Specs Badge
    const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(currentEraIndex)];
    const auto specBadge = juce::Rectangle<float>(310.0f, 15.0f, static_cast<float>(getWidth() - 334), 40.0f);
    g.setColour(juce::Colour(0xff1d130d));
    g.fillRoundedRectangle(specBadge, 7.0f);
    g.setColour(juce::Colour(0xff6b4f2b));
    g.drawRoundedRectangle(specBadge, 7.0f, 1.2f);

    g.setColour(juce::Colour(0xffefc976));
    g.setFont(WaxFont::make(15.0f));
    g.drawText(era.fullName, specBadge.withTrimmedTop(3.0f).withHeight(17.0f), juce::Justification::centred);

    g.setColour(juce::Colour(0xffb99e75));
    g.setFont(WaxFont::make(12.0f));
    g.drawText(era.specsText, specBadge.withTrimmedTop(20.0f).withHeight(16.0f), juce::Justification::centred);

    // Wooden cylinder shelf header label
    g.setColour(juce::Colour(0xff9b7d54));
    g.setFont(WaxFont::make(12.5f));
    g.drawText("SELECT CYLINDER ERA  (1888 - 1926 PRE-VINYL)", 26, 392, 480, 17, juce::Justification::centredLeft);

    // Mahogany rack frame behind the 4 clickable cylinders
    g.setColour(juce::Colour(0xff19100b));
    g.fillRoundedRectangle(22.0f, 412.0f, 504.0f, 144.0f, 10.0f);
    g.setColour(juce::Colour(0xff523b22));
    g.drawRoundedRectangle(22.0f, 412.0f, 504.0f, 144.0f, 10.0f, 1.2f);

    // Standalone Timeline Bar backdrop
    const int footerY = audioProcessor.isStandalone() ? 614 : 570;
    if (audioProcessor.isStandalone())
    {
        g.setColour(juce::Colour(0xff19110c));
        g.fillRect(0, 570, getWidth(), 44);
        g.setColour(juce::Colour(0xff4d3720));
        g.drawHorizontalLine(570, 0.0f, static_cast<float>(getWidth()));
    }

    // Minimal Slim Bottom Footer Bar (IN | DRY | WET | VOL)
    g.setColour(juce::Colour(0xff130c08));
    g.fillRect(0, footerY, getWidth(), getHeight() - footerY);
    g.setColour(juce::Colour(0xff5a4124));
    g.drawHorizontalLine(footerY, 0.0f, static_cast<float>(getWidth()));
}

void WaxCylinderAudioProcessorEditor::resized()
{
    // Left Column: Interactive Phonograph Showcase + 4 Clickable Era Wax Cylinders
    phonograph.setBounds(22, 68, 504, 318);

    const int cylStartX = 32;
    const int cylY = 420;
    const int cylW = 116;
    const int cylH = 128;
    const int cylGap = 7;

    for (int i = 0; i < 4; ++i)
    {
        if (eraButtons[static_cast<size_t>(i)])
            eraButtons[static_cast<size_t>(i)]->setBounds(cylStartX + i * (cylW + cylGap), cylY, cylW, cylH);
    }

    // Right Column: Brass Wax Meter + 2x2 Main Knobs + Spin Noise Toggle Switch
    const int rightX = 544;
    const int rightW = getWidth() - rightX - 22;

    waxMeter.setBounds(rightX, 68, rightW, 184);

    auto placeKnob = [](juce::Slider &s, juce::Label &l, int x, int y, int w, int h)
    {
        l.setBounds(x, y, w, 17);
        s.setBounds(x, y + 17, w, h - 17);
    };

    const int halfW = rightW / 2;
    const int knobH = 108;
    placeKnob(hornSlider, hornLabel, rightX, 264, halfW, knobH);
    placeKnob(wearSlider, wearLabel, rightX + halfW, 264, halfW, knobH);
    placeKnob(wobbleSlider, wobbleLabel, rightX, 382, halfW, knobH);
    placeKnob(moldSlider, moldLabel, rightX + halfW, 382, halfW, knobH);

    motorNoiseToggle.setBounds(rightX + 48, 506, rightW - 96, 36);

    // Standalone Timeline Bar + Minimal Bottom I/O & Master Volume Footer
    const int footerY = audioProcessor.isStandalone() ? 614 : 570;

    if (audioProcessor.isStandalone())
    {
        loadAudioButton.setBounds(24, 579, 76, 26);
        playAudioButton.setBounds(106, 579, 66, 26);
        timelineSlider.setBounds(182, 579, 530, 26);
        timelineTimeLabel.setBounds(718, 579, 98, 26);

        audioFileLabel.setBounds(24, footerY + 13, 276, 24);
    }

    // Inline Footer Strip: IN | DRY | WET | VOL
    inputGainLabel.setBounds(308, footerY + 15, 22, 20);
    inputGainSlider.setBounds(332, footerY + 6, 92, 38);

    dryLevelLabel.setBounds(430, footerY + 15, 30, 20);
    dryLevelSlider.setBounds(462, footerY + 6, 92, 38);

    wetLevelLabel.setBounds(560, footerY + 15, 32, 20);
    wetLevelSlider.setBounds(594, footerY + 6, 92, 38);

    masterVolLabel.setBounds(692, footerY + 15, 32, 20);
    masterVolSlider.setBounds(726, footerY + 6, 92, 38);
}