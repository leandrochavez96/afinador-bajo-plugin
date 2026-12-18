#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "PitchDetector.h"

class AfinadorProcessor : public juce::AudioProcessor
{
public:
    AfinadorProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> detectedHz { 0.0f }, level { 0.0f };

private:
    PitchDetector detector;
    std::atomic<float>* channelParam = nullptr;
    std::atomic<float>* muteParam = nullptr;
    float env = 0.0f, envDecay = 0.9999f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AfinadorProcessor)
};
