#pragma once
#include <JuceHeader.h>
#include "Params.h"
#include "PhysicalResonator.h"

class PhysEQAudioProcessor : public juce::AudioProcessor
{
public:
    PhysEQAudioProcessor();
    ~PhysEQAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PhysEQ"; }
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

    // --- usado pela interface ---
    int    readAnalyzerSamples (float* dest, int maxSamples);
    double getSampleRateForUI() const noexcept { return sampleRateForUI.load(); }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> bandMotion[Params::kNumBands];   // 0..1, energia/velocidade da massa de cada banda

private:
    static constexpr int kFifoSize = 1 << 14;

    std::array<PhysicalResonator, Params::kNumBands> bands;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smFreq[Params::kNumBands];
    juce::SmoothedValue<float> smGain[Params::kNumBands], smQ[Params::kNumBands];
    juce::SmoothedValue<float> smOut;
    float lastOutGain = 1.0f;

    std::atomic<float>* onP[Params::kNumBands];
    std::atomic<float>* freqP[Params::kNumBands];
    std::atomic<float>* gainP[Params::kNumBands];
    std::atomic<float>* qP[Params::kNumBands];
    std::atomic<float>* outP = nullptr;

    double sampleRate = 44100.0;
    std::atomic<double> sampleRateForUI { 44100.0 };

    juce::AbstractFifo fifo { kFifoSize };
    std::vector<float> fifoBuffer = std::vector<float> ((size_t) kFifoSize, 0.0f);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhysEQAudioProcessor)
};
