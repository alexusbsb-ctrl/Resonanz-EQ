#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float minFreq = 20.0f;
    constexpr float maxFreq = 20000.0f;
    float getParam(juce::AudioProcessorValueTreeState& state, const char* id)
    {
        return state.getRawParameterValue(id)->load();
    }
}

ResonanzEQAudioProcessor::ResonanzEQAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzEQAudioProcessor::createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    using Choice = juce::AudioParameterChoice;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto freq = [](float lo, float hi, float def)
    {
        return juce::NormalisableRange<float>(lo, hi, 1.0f, 0.25f);
    };

    p.push_back(std::make_unique<APF>("lowFreq", "Low Freq", freq(30, 500, 110), 110));
    p.push_back(std::make_unique<APF>("lowGain", "Low Gain", -12.0f, 12.0f, 0.0f));
    p.push_back(std::make_unique<APF>("lowMidFreq", "Low-Mid Freq", freq(80, 2000, 350), 350));
    p.push_back(std::make_unique<APF>("lowMidGain", "Low-Mid Gain", -12.0f, 12.0f, 0.0f));
    p.push_back(std::make_unique<APF>("lowMidQ", "Low-Mid Q", 0.35f, 4.0f, 1.0f));
    p.push_back(std::make_unique<APF>("highMidFreq", "High-Mid Freq", freq(500, 10000, 2500), 2500));
    p.push_back(std::make_unique<APF>("highMidGain", "High-Mid Gain", -12.0f, 12.0f, 0.0f));
    p.push_back(std::make_unique<APF>("highMidQ", "High-Mid Q", 0.35f, 4.0f, 1.0f));
    p.push_back(std::make_unique<APF>("highFreq", "High Freq", freq(2000, 18000, 9000), 9000));
    p.push_back(std::make_unique<APF>("highGain", "High Gain", -12.0f, 12.0f, 0.0f));
    p.push_back(std::make_unique<APF>("peakFreq", "Resonance", freq(20, 20000, 1000), 1000));
    p.push_back(std::make_unique<APF>("peakGain", "Resonance Gain", -12.0f, 12.0f, 0.0f));
    p.push_back(std::make_unique<APF>("peakQ", "Resonance Q", 0.2f, 12.0f, 1.2f));
    p.push_back(std::make_unique<APF>("lowCut", "Low Cut", 20.0f, 500.0f, 20.0f));
    p.push_back(std::make_unique<APF>("highCut", "High Cut", 2000.0f, 20000.0f, 20000.0f));
    p.push_back(std::make_unique<APF>("output", "Output", -18.0f, 18.0f, 0.0f));
    p.push_back(std::make_unique<Choice>("model", "Circuit Model",
        juce::StringArray { "Passive Tube", "Inductor", "L-C Resonant" }, 0));
    return { p.begin(), p.end() };
}

void ResonanzEQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32>(samplesPerBlock), 1 };
    lowShelf.prepare(spec); lowMid.prepare(spec); highMid.prepare(spec); highShelf.prepare(spec);
    resonantPeakL.prepare(spec); resonantPeakR.prepare(spec);
    lowCutL.prepare(spec); lowCutR.prepare(spec); highCutL.prepare(spec); highCutR.prepare(spec);
    updateFilters();
    reset();
}

void ResonanzEQAudioProcessor::releaseResources() {}

void ResonanzEQAudioProcessor::reset()
{
    lowShelf.reset(); lowMid.reset(); highMid.reset(); highShelf.reset();
    resonantPeakL.reset(); resonantPeakR.reset();
    lowCutL.reset(); lowCutR.reset(); highCutL.reset(); highCutR.reset();
}

bool ResonanzEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void ResonanzEQAudioProcessor::updateFilters()
{
    const auto sr = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;
    const auto model = static_cast<int>(getParam(parameters, "model"));
    // The three modes change the damping/Q response of the resonant network.
    const float modelQ = model == 0 ? 0.82f : (model == 1 ? 1.12f : 1.45f);

    *lowShelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf(sr, getParam(parameters, "lowFreq"), 0.707f,
        juce::Decibels::decibelsToGain(getParam(parameters, "lowGain")));
    *lowMid.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, getParam(parameters, "lowMidFreq"),
        getParam(parameters, "lowMidQ"), juce::Decibels::decibelsToGain(getParam(parameters, "lowMidGain")));
    *highMid.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, getParam(parameters, "highMidFreq"),
        getParam(parameters, "highMidQ"), juce::Decibels::decibelsToGain(getParam(parameters, "highMidGain")));
    *highShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(sr, getParam(parameters, "highFreq"), 0.707f,
        juce::Decibels::decibelsToGain(getParam(parameters, "highGain")));

    const float peakQ = juce::jlimit(0.2f, 12.0f, getParam(parameters, "peakQ") * modelQ);
    *resonantPeakL.coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr,
        juce::jlimit(minFreq, maxFreq, getParam(parameters, "peakFreq")), peakQ,
        juce::Decibels::decibelsToGain(getParam(parameters, "peakGain")));
    *resonantPeakR.coefficients = *resonantPeakL.coefficients;

    const float lc = juce::jlimit(20.0f, 500.0f, getParam(parameters, "lowCut"));
    const float hc = juce::jlimit(2000.0f, 20000.0f, getParam(parameters, "highCut"));
    *lowCutL.coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, lc, 0.707f);
    *lowCutR.coefficients = *lowCutL.coefficients;
    *highCutL.coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass(sr, hc, 0.707f);
    *highCutR.coefficients = *highCutL.coefficients;
}

void ResonanzEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    updateFilters();
    const int channels = getTotalNumOutputChannels();
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* data = buffer.getWritePointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float x = data[i];
            if (ch == 0) { x = lowCutL.processSample(x); x = resonantPeakL.processSample(x); x = highCutL.processSample(x); }
            else { x = lowCutR.processSample(x); x = resonantPeakR.processSample(x); x = highCutR.processSample(x); }
            // Four tone-shaping stages: analog-inspired shelf and bell networks.
            // Apply per-channel state using the mono processor duplicators below.
            data[i] = x * juce::Decibels::decibelsToGain(getParam(parameters, "output"));
        }
    }

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    lowShelf.process(context);
    lowMid.process(context);
    highMid.process(context);
    highShelf.process(context);
}

void ResonanzEQAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ResonanzEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* ResonanzEQAudioProcessor::createEditor()
{
    return new ResonanzEQAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResonanzEQAudioProcessor();
}
