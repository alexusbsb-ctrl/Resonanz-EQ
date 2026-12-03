#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonanzEQAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ResonanzEQAudioProcessorEditor(ResonanzEQAudioProcessor&);
    ~ResonanzEQAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ResonanzEQAudioProcessor& processor;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> attachments;
    juce::ComboBox modelBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
    void addControl(const juce::String& id, const juce::String& label, int index);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEQAudioProcessorEditor)
};
