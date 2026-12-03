#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
constexpr float minFreq = 20.0f, maxFreq = 20000.0f;
float param(juce::AudioProcessorValueTreeState& s, const char* id) {
    return s.getRawParameterValue(id)->load();
}
}

ResonanzEQAudioProcessor::ResonanzEQAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzEQAudioProcessor::createParameterLayout() {
    using Float = juce::AudioParameterFloat;
    using Choice = juce::AudioParameterChoice;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto fr = [](float lo, float hi) { return juce::NormalisableRange<float>(lo, hi, 1.0f, 0.25f); };
    p.push_back(std::make_unique<Float>("lowFreq","Low Freq",fr(30,500),110));
    p.push_back(std::make_unique<Float>("lowGain","Low Gain",-12,12,0));
    p.push_back(std::make_unique<Float>("lowMidFreq","Low-Mid Freq",fr(80,2000),350));
    p.push_back(std::make_unique<Float>("lowMidGain","Low-Mid Gain",-12,12,0));
    p.push_back(std::make_unique<Float>("lowMidQ","Low-Mid Q",0.35f,4.0f,1.0f));
    p.push_back(std::make_unique<Float>("highMidFreq","High-Mid Freq",fr(500,10000),2500));
    p.push_back(std::make_unique<Float>("highMidGain","High-Mid Gain",-12,12,0));
    p.push_back(std::make_unique<Float>("highMidQ","High-Mid Q",0.35f,4.0f,1.0f));
    p.push_back(std::make_unique<Float>("highFreq","High Freq",fr(2000,18000),9000));
    p.push_back(std::make_unique<Float>("highGain","High Gain",-12,12,0));
    p.push_back(std::make_unique<Float>("peakFreq","Resonance Freq",fr(20,20000),1000));
    p.push_back(std::make_unique<Float>("peakGain","Resonance Gain",-12,12,0));
    p.push_back(std::make_unique<Float>("peakQ","Resonance Q",0.2f,12.0f,1.2f));
    p.push_back(std::make_unique<Float>("lowCut","Low Cut",20,500,20));
    p.push_back(std::make_unique<Float>("highCut","High Cut",2000,20000,20000));
    p.push_back(std::make_unique<Float>("output","Output",-18,18,0));
    p.push_back(std::make_unique<Choice>("model","Circuit Model",
        juce::StringArray{"Passive Tube","Inductor","L-C Resonant"},0));
    return {p.begin(),p.end()};
}

void ResonanzEQAudioProcessor::prepareToPlay(double sr, int blockSize) {
    juce::dsp::ProcessSpec spec{sr,static_cast<juce::uint32>(blockSize),
        static_cast<juce::uint32>(getTotalNumOutputChannels())};
    lowShelf.prepare(spec); lowMid.prepare(spec); highMid.prepare(spec); highShelf.prepare(spec);
    resonantPeakL.prepare(spec); resonantPeakR.prepare(spec);
    lowCutL.prepare(spec); lowCutR.prepare(spec); highCutL.prepare(spec); highCutR.prepare(spec);
    updateFilters();
}
void ResonanzEQAudioProcessor::releaseResources() {}

bool ResonanzEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto in=l.getMainInputChannelSet(), out=l.getMainOutputChannelSet();
    return in==out && (in==juce::AudioChannelSet::mono() || in==juce::AudioChannelSet::stereo());
}

void ResonanzEQAudioProcessor::updateFilters() {
    const double sr=getSampleRate()>0 ? getSampleRate() : 44100.0;
    const int model=static_cast<int>(param(parameters,"model"));
    const float modelQ=model==0 ? 0.82f : (model==1 ? 1.12f : 1.45f);
    *lowShelf.state=*Coefficients::makeLowShelf(sr,param(parameters,"lowFreq"),0.707f,
        juce::Decibels::decibelsToGain(param(parameters,"lowGain")));
    *lowMid.state=*Coefficients::makePeakFilter(sr,param(parameters,"lowMidFreq"),param(parameters,"lowMidQ"),
        juce::Decibels::decibelsToGain(param(parameters,"lowMidGain")));
    *highMid.state=*Coefficients::makePeakFilter(sr,param(parameters,"highMidFreq"),param(parameters,"highMidQ"),
        juce::Decibels::decibelsToGain(param(parameters,"highMidGain")));
    *highShelf.state=*Coefficients::makeHighShelf(sr,param(parameters,"highFreq"),0.707f,
        juce::Decibels::decibelsToGain(param(parameters,"highGain")));

    auto peak=Coefficients::makePeakFilter(sr,juce::jlimit(minFreq,maxFreq,param(parameters,"peakFreq")),
        juce::jlimit(0.2f,12.0f,param(parameters,"peakQ")*modelQ),
        juce::Decibels::decibelsToGain(param(parameters,"peakGain")));
    resonantPeakL.coefficients=peak; resonantPeakR.coefficients=peak;
    auto lo=Coefficients::makeHighPass(sr,juce::jlimit(20.0f,500.0f,param(parameters,"lowCut")),0.707f);
    lowCutL.coefficients=lo; lowCutR.coefficients=lo;
    auto hi=Coefficients::makeLowPass(sr,juce::jlimit(2000.0f,20000.0f,param(parameters,"highCut")),0.707f);
    highCutL.coefficients=hi; highCutR.coefficients=hi;
}

void ResonanzEQAudioProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    juce::ScopedNoDenormals guard;
    updateFilters();
    const int chans=juce::jmin(getTotalNumOutputChannels(),b.getNumChannels());
    const float gain=juce::Decibels::decibelsToGain(param(parameters,"output"));
    for(int ch=0;ch<chans;++ch) {
        auto* d=b.getWritePointer(ch);
        auto& lc=ch==0?lowCutL:lowCutR;
        auto& pk=ch==0?resonantPeakL:resonantPeakR;
        auto& hc=ch==0?highCutL:highCutR;
        for(int i=0;i<b.getNumSamples();++i) {
            float x=lc.processSample(d[i]); x=pk.processSample(x); x=hc.processSample(x);
            d[i]=x*gain;
        }
    }
    juce::dsp::AudioBlock<float> block(b);
    juce::dsp::ProcessContextReplacing<float> context(block);
    lowShelf.process(context); lowMid.process(context); highMid.process(context); highShelf.process(context);
}
void ResonanzEQAudioProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto state=parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml,dest);
}
void ResonanzEQAudioProcessor::setStateInformation(const void* data,int size) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));
    if(xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* ResonanzEQAudioProcessor::createEditor() {
    return new ResonanzEQAudioProcessorEditor(*this);
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzEQAudioProcessor(); }
