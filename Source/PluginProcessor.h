#pragma once
#include <JuceHeader.h>
#include "ResonanzDSP.h"

class ResonanzAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numBands = 6;
    ResonanzAudioProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    rz::BandParams getBand (int i) const;
    static juce::String pid (int band, const char* name) { return "b" + juce::String (band) + name; }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outPeakDb { -100.0f }, grDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    rz::PhysicalBand bands[numBands];
    rz::SafetyLimiter limiter;
    juce::SmoothedValue<float> inGain, outGain;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzAudioProcessor)
};
