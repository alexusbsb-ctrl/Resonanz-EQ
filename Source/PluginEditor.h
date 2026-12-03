#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "LookAndFeel.h"
#include "GraphComponent.h"
#include "BandCard.h"

class PhysEQAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit PhysEQAudioProcessorEditor (PhysEQAudioProcessor&);
    ~PhysEQAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    PhysEQAudioProcessor& proc;
    ModernLookAndFeel lnf;
    GraphComponent graph;
    std::array<std::unique_ptr<BandCard>, Params::kNumBands> cards;
    juce::Slider outSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhysEQAudioProcessorEditor)
};
