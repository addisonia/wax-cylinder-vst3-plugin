#pragma once

#include "PluginProcessor.h"
#include "PhonographComponent.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>

class VintageBrassLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VintageBrassLookAndFeel();

    juce::Font getLabelFont(juce::Label &label) override;
    juce::Font getTextButtonFont(juce::TextButton &button, int buttonHeight) override;
    juce::Label *createSliderTextBox(juce::Slider &slider) override;

    void drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider &slider) override;

    void drawLinearSlider(juce::Graphics &g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style, juce::Slider &slider) override;

    void drawToggleButton(juce::Graphics &g, juce::ToggleButton &button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
};

class WaxCylinderAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit WaxCylinderAudioProcessorEditor(WaxCylinderAudioProcessor &);
    ~WaxCylinderAudioProcessorEditor() override;

    void paint(juce::Graphics &) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void configureKnob(juce::Slider &slider, juce::Label &label, const juce::String &title);
    void configureMiniIOKnob(juce::Slider &slider, juce::Label &label, const juce::String &title,
                             juce::Colour accentColour, bool bipolar);
    void updateEraSelection(int eraIdx);
    static juce::String formatTimeMMSS(double seconds);

    WaxCylinderAudioProcessor &audioProcessor;
    VintageBrassLookAndFeel brassLookAndFeel;

    // Interactive Centerpiece & Clickable Cylinder Rack
    PhonographPlayerComponent phonograph;
    std::array<std::unique_ptr<CylinderIconButton>, 4> eraButtons;

    // Antique Brass Wax Meter (CLEAN -> CHUNKY)
    BrassWaxMeter waxMeter;

    // 2x2 Main Brass Knobs (HORN, WEAR, WOBBLE, MOLD) + Spin Noise Toggle Switch
    juce::Slider hornSlider, wearSlider, wobbleSlider, moldSlider;
    juce::Label hornLabel, wearLabel, wobbleLabel, moldLabel;
    juce::ToggleButton motorNoiseToggle{"SPIN NOISE"};

    // Minimal Bottom Footer Strip (IN, DRY, WET, VOL)
    juce::Slider inputGainSlider, dryLevelSlider, wetLevelSlider, masterVolSlider;
    juce::Label inputGainLabel, dryLevelLabel, wetLevelLabel, masterVolLabel;

    // Standalone Audio Test Bar + Timeline Scrub Slider (only visible in Standalone app)
    juce::TextButton loadAudioButton{"LOAD"};
    juce::TextButton playAudioButton{"PLAY"};
    juce::Label audioFileLabel;
    juce::Label timelineTimeLabel;
    juce::Slider timelineSlider;
    bool isScrubbingTimeline = false;
    std::unique_ptr<juce::FileChooser> audioFileChooser;

    // Parameter Attachments (MUST remain declared AFTER all UI components)
    std::unique_ptr<juce::ParameterAttachment> eraAtt;
    std::unique_ptr<juce::ParameterAttachment> waxMeterAtt;
    std::unique_ptr<juce::ParameterAttachment> wobbleTugAtt;

    std::unique_ptr<SliderAttachment> hornAtt, wearAtt, wobbleKnobAtt, moldAtt;
    std::unique_ptr<SliderAttachment> inputGainAtt, dryLevelAtt, wetLevelAtt, masterVolAtt;
    std::unique_ptr<ButtonAttachment> motorNoiseAtt;

    int currentEraIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaxCylinderAudioProcessorEditor)
};