#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class AfinadorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AfinadorEditor (AfinadorProcessor&);
    ~AfinadorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    AfinadorProcessor& proc;
    float shownHz = 0.0f, shownLevel = 0.0f;

    juce::Slider a4Slider;
    juce::Label a4Label;
    juce::ComboBox channelBox;
    juce::ToggleButton muteButton { "Silenciar salida" };

    using APVTS = juce::AudioProcessorValueTreeState;
    std::unique_ptr<APVTS::SliderAttachment> a4Att;
    std::unique_ptr<APVTS::ComboBoxAttachment> channelAtt;
    std::unique_ptr<APVTS::ButtonAttachment> muteAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AfinadorEditor)
};
