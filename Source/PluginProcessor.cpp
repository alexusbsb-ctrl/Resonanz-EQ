#include "PluginProcessor.h"
#include "PluginEditor.h"

PhysEQAudioProcessor::PhysEQAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", Params::createLayout())
{
    for (int b = 0; b < Params::kNumBands; ++b)
    {
        onP[b]   = apvts.getRawParameterValue (Params::id ("on", b));
        freqP[b] = apvts.getRawParameterValue (Params::id ("freq", b));
        gainP[b] = apvts.getRawParameterValue (Params::id ("gain", b));
        qP[b]    = apvts.getRawParameterValue (Params::id ("q", b));
        bandMotion[b].store (0.0f);
    }
    outP = apvts.getRawParameterValue ("out");
}

void PhysEQAudioProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    sampleRateForUI.store (sr);

    for (int b = 0; b < Params::kNumBands; ++b)
    {
        bands[(size_t) b].reset();
        smFreq[b].reset (sr, 0.03);
        smGain[b].reset (sr, 0.03);
        smQ[b].reset (sr, 0.03);

        const bool on = onP[b]->load() > 0.5f;
        smFreq[b].setCurrentAndTargetValue (freqP[b]->load());
        smGain[b].setCurrentAndTargetValue (on ? gainP[b]->load() : 0.0f);
        smQ[b].setCurrentAndTargetValue (qP[b]->load());
        bands[(size_t) b].setParams (sr, smFreq[b].getTargetValue(), smGain[b].getTargetValue(), smQ[b].getTargetValue());
    }

    lastOutGain = juce::Decibels::decibelsToGain (outP->load());
    smOut.reset (sr, 0.03);
    smOut.setCurrentAndTargetValue (lastOutGain);
    fifo.reset();
}

bool PhysEQAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void PhysEQAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, numSamples);

    if (numCh == 0 || numSamples == 0)
        return;

    for (int b = 0; b < Params::kNumBands; ++b)
    {
        const bool on = onP[b]->load() > 0.5f;
        smFreq[b].setTargetValue (freqP[b]->load());
        smGain[b].setTargetValue (on ? gainP[b]->load() : 0.0f);   // banda desligada = ganho 0 dB (sem clique)
        smQ[b].setTargetValue (qP[b]->load());
    }
    smOut.setTargetValue (juce::Decibels::decibelsToGain (outP->load()));

    std::array<double, Params::kNumBands> sumSq {};
    constexpr int chunk = 32;

    for (int start = 0; start < numSamples; start += chunk)
    {
        const int n = juce::jmin (chunk, numSamples - start);

        for (int b = 0; b < Params::kNumBands; ++b)
            if (smFreq[b].isSmoothing() || smGain[b].isSmoothing() || smQ[b].isSmoothing())
            {
                const float f = smFreq[b].skip (n);
                const float g = smGain[b].skip (n);
                const float q = smQ[b].skip (n);
                bands[(size_t) b].setParams (sampleRate, f, g, q);
            }

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* d = buffer.getWritePointer (ch) + start;
            for (int i = 0; i < n; ++i)
            {
                float x = d[i];
                for (int b = 0; b < Params::kNumBands; ++b)
                {
                    x = bands[(size_t) b].process (ch, x);
                    if (ch == 0)
                    {
                        const double v = (double) bands[(size_t) b].velocity (0);
                        sumSq[(size_t) b] += v * v;
                    }
                }
                d[i] = x;
            }
        }

        const float g1 = smOut.skip (n);
        for (int ch = 0; ch < numCh; ++ch)
            buffer.applyGainRamp (ch, start, n, lastOutGain, g1);
        lastOutGain = g1;
    }

    // energia por banda -> interface
    for (int b = 0; b < Params::kNumBands; ++b)
    {
        const float rms = (float) std::sqrt (sumSq[(size_t) b] / (double) numSamples);
        const float db = juce::Decibels::gainToDecibels (rms, -100.0f);
        bandMotion[b].store (juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 50.0f));
    }

    // analisador de espectro (mono pos-EQ)
    const int toWrite = juce::jmin (numSamples, fifo.getFreeSpace());
    if (toWrite > 0)
    {
        int s1, z1, s2, z2;
        fifo.prepareToWrite (toWrite, s1, z1, s2, z2);
        auto mono = [&] (int i)
        {
            float v = 0.0f;
            for (int ch = 0; ch < numCh; ++ch) v += buffer.getReadPointer (ch)[i];
            return v / (float) numCh;
        };
        for (int i = 0; i < z1; ++i) fifoBuffer[(size_t) (s1 + i)] = mono (i);
        for (int i = 0; i < z2; ++i) fifoBuffer[(size_t) (s2 + i)] = mono (z1 + i);
        fifo.finishedWrite (z1 + z2);
    }
}

int PhysEQAudioProcessor::readAnalyzerSamples (float* dest, int maxSamples)
{
    int ready = fifo.getNumReady();
    if (ready > maxSamples)   // descarta o que e mais antigo que a janela
    {
        int s1, z1, s2, z2;
        fifo.prepareToRead (ready - maxSamples, s1, z1, s2, z2);
        fifo.finishedRead (z1 + z2);
        ready = fifo.getNumReady();
    }
    ready = juce::jmin (ready, maxSamples);
    if (ready <= 0)
        return 0;

    int s1, z1, s2, z2;
    fifo.prepareToRead (ready, s1, z1, s2, z2);
    if (z1 > 0) std::copy_n (fifoBuffer.data() + s1, z1, dest);
    if (z2 > 0) std::copy_n (fifoBuffer.data() + s2, z2, dest + z1);
    fifo.finishedRead (z1 + z2);
    return z1 + z2;
}

juce::AudioProcessorEditor* PhysEQAudioProcessor::createEditor()
{
    return new PhysEQAudioProcessorEditor (*this);
}

void PhysEQAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void PhysEQAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PhysEQAudioProcessor();
}
