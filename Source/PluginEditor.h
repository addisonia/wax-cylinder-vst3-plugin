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

    void drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider &slider) override;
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
    void updateEraSelection(int eraIdx);

    WaxCylinderAudioProcessor &audioProcessor;
    VintageBrassLookAndFeel brassLookAndFeel;

    // Interactive Centerpiece & Clickable Cylinder Rack
    PhonographPlayerComponent phonograph;
    std::array<std::unique_ptr<CylinderIconButton>, 4> eraButtons;

    // Antique Brass Wax Meter
    BrassWaxMeter waxMeter;

    // Secondary Brass Knobs & Motor Noise Switch
    juce::Slider hornSlider, wearSlider, wobbleSlider, outputSlider;
    juce::Label hornLabel, wearLabel, wobbleLabel, outputLabel;
    juce::ToggleButton motorNoiseToggle{"SPIN NOISE ALWAYS ON"};

    // Standalone Audio Test Bar (only visible in Standalone app)
    juce::TextButton loadAudioButton{"LOAD AUDIO"};
    juce::TextButton playAudioButton{"PLAY"};
    juce::Label audioFileLabel;
    std::unique_ptr<juce::FileChooser> audioFileChooser;

    // Parameter Attachments (MUST remain declared AFTER all UI components)
    std::unique_ptr<juce::ParameterAttachment> eraAtt;
    std::unique_ptr<juce::ParameterAttachment> waxMeterAtt;
    std::unique_ptr<juce::ParameterAttachment> wobbleTugAtt;

    std::unique_ptr<SliderAttachment> hornAtt, wearAtt, wobbleKnobAtt, outputAtt;
    std::unique_ptr<ButtonAttachment> motorNoiseAtt;

    int currentEraIndex = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaxCylinderAudioProcessorEditor)
};