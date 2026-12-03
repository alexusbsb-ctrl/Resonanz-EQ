#pragma once
#include <JuceHeader.h>
#include <array>

namespace Params
{
    constexpr int   kNumBands = 6;
    constexpr float kMinFreq = 20.0f, kMaxFreq = 20000.0f;
    constexpr float kMinGainDb = -18.0f, kMaxGainDb = 18.0f;

    inline constexpr std::array<float, kNumBands> kDefaultFreqs { 60.0f, 180.0f, 600.0f, 2000.0f, 6000.0f, 14000.0f };

    inline juce::String id (const char* base, int band) { return juce::String (base) + juce::String (band + 1); }

    inline juce::NormalisableRange<float> freqRange()
    {
        return { kMinFreq, kMaxFreq,
                 [] (float s, float e, float p) { return s * std::pow (e / s, p); },
                 [] (float s, float e, float v) { return std::log (v / s) / std::log (e / s); },
                 [] (float s, float e, float v) { return juce::jlimit (s, e, v); } };
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;

        auto freqText = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + "k" : String (v, v < 100.0f ? 1 : 0); };
        auto freqParse = [] (const String& t)
        {
            auto s = t.trim().toLowerCase();
            float m = 1.0f;
            if (s.endsWithChar ('k')) { m = 1000.0f; s = s.dropLastCharacters (1); }
            return s.getFloatValue() * m;
        };
        auto dbText  = [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1); };
        auto dbParse = [] (const String& t) { return t.getFloatValue(); };
        auto qText   = [] (float v, int) { return String (v, 2); };

        for (int b = 0; b < kNumBands; ++b)
        {
            const String n = "Band " + String (b + 1) + " ";
            layout.add (std::make_unique<AudioParameterBool> (ParameterID { id ("on", b), 1 }, n + "On", true));
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id ("freq", b), 1 }, n + "Freq", freqRange(), kDefaultFreqs[(size_t) b],
                        AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (freqText).withValueFromStringFunction (freqParse)));
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id ("gain", b), 1 }, n + "Gain", NormalisableRange<float> (kMinGainDb, kMaxGainDb, 0.1f), 0.0f,
                        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText).withValueFromStringFunction (dbParse)));
            layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id ("q", b), 1 }, n + "Q", NormalisableRange<float> (0.2f, 12.0f, 0.01f, 0.4f), 1.0f,
                        AudioParameterFloatAttributes().withStringFromValueFunction (qText)));
        }

        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output", NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f,
                    AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; })
                                                   .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); })));
        return layout;
    }
}
