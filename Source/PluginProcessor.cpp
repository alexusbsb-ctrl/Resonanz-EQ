#include "PluginProcessor.h"
#include "PluginEditor.h"

static const float defFreq[] = { 30, 100, 400, 1500, 5000, 16000 };
static const int   defType[] = { 0, 1, 2, 2, 2, 3 };

ResonanzAudioProcessor::ResonanzAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    const StringArray types { "Low Cut", "Low Shelf", "Bell", "High Shelf", "High Cut" };
    for (int b = 0; b < numBands; ++b)
    {
        const String n = "Band " + String (b + 1) + " ";
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { pid (b, "on"), 1 }, n + "On", b != 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid (b, "type"), 1 }, n + "Type", types, defType[b]));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { pid (b, "freq"), 1 }, n + "Freq",
                    NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f), defFreq[b]));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { pid (b, "gain"), 1 }, n + "Gain",
                    NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { pid (b, "q"), 1 }, n + "Q",
                    NormalisableRange<float> (0.1f, 18.0f, 0.0f, 0.35f), 0.707f));
    }
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "character", 1 }, "Analog Character", 0.0f, 1.0f, 0.25f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "input", 1 }, "Input Gain", -24.0f, 24.0f, 0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output Gain", -24.0f, 24.0f, 0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ceiling", 1 }, "Limiter Ceiling", -12.0f, 0.0f, -0.3f));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "clip", 1 }, "Soft Clipper", true));
    return l;
}

rz::BandParams ResonanzAudioProcessor::getBand (int b) const
{
    rz::BandParams p;
    p.on     = apvts.getRawParameterValue (pid (b, "on"))->load() > 0.5f;
    p.type   = (rz::BandType) (int) apvts.getRawParameterValue (pid (b, "type"))->load();
    p.freq   = apvts.getRawParameterValue (pid (b, "freq"))->load();
    p.gainDb = apvts.getRawParameterValue (pid (b, "gain"))->load();
    p.q      = apvts.getRawParameterValue (pid (b, "q"))->load();
    return p;
}

void ResonanzAudioProcessor::prepareToPlay (double sr, int)
{
    for (auto& b : bands) b.prepare (sr);
    limiter.prepare (sr);
    inGain.reset (sr, 0.03); outGain.reset (sr, 0.03);
}

bool ResonanzAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && o == l.getMainInputChannelSet();
}

void ResonanzAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int nCh = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    for (int c = nCh; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);

    const float character = apvts.getRawParameterValue ("character")->load();
    for (int b = 0; b < numBands; ++b) bands[b].setParams (getBand (b), character);
    inGain.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("input")->load()));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));

    float* L = buffer.getWritePointer (0);
    float* R = nCh > 1 ? buffer.getWritePointer (1) : nullptr;
    bool unstable = false;
    for (int i = 0; i < n; ++i)
    {
        const float gi = inGain.getNextValue(), go = outGain.getNextValue();
        for (int c = 0; c < nCh; ++c)
        {
            float* d = c == 0 ? L : R;
            float x = rz::sanitize (d[i]) * gi;
            for (auto& b : bands) x = b.process (x, c);
            if (! std::isfinite (x)) unstable = true;
            d[i] = rz::sanitize (x * go);
        }
    }
    if (unstable) for (auto& b : bands) b.reset();

    limiter.process (L, R, n, apvts.getRawParameterValue ("ceiling")->load(),
                     apvts.getRawParameterValue ("clip")->load() > 0.5f);

    // Final output guard: no NaN/Inf/denormal can leave processBlock.
    float peak = 0.0f;
    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < n; ++i) { d[i] = juce::jlimit (-1.0f, 1.0f, rz::sanitize (d[i])); peak = juce::jmax (peak, std::abs (d[i])); }
    }
    outPeakDb.store (juce::Decibels::gainToDecibels (peak, -100.0f));
    grDb.store (limiter.gainReductionDb);
}

void ResonanzAudioProcessor::getStateInformation (juce::MemoryBlock& d)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d);
}
void ResonanzAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

const juce::String ResonanzAudioProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, rz::numFactoryPresets) ? juce::String::fromUTF8 (rz::factoryPresets[index].name) : juce::String();
}

void ResonanzAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, rz::numFactoryPresets)) return;
    currentProgram = index;
    const auto& pr = rz::factoryPresets[index];
    auto set = [this] (const juce::String& id, float v)
    {
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            prm->endChangeGesture();
        }
    };
    for (int b = 0; b < numBands; ++b)
    {
        const auto& pb = pr.b[b];
        set (pid (b, "on"), pb.on ? 1.0f : 0.0f);
        set (pid (b, "type"), (float) pb.type);
        set (pid (b, "freq"), pb.freq);
        set (pid (b, "gain"), pb.gain);
        set (pid (b, "q"), pb.q);
    }
    set ("character", pr.character);
    set ("input", pr.input);
    set ("output", pr.output);
    updateHostDisplay();
}

juce::AudioProcessorEditor* ResonanzAudioProcessor::createEditor() { return new ResonanzAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzAudioProcessor(); }
