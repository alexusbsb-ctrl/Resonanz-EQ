#pragma once
#include <JuceHeader.h>

namespace Theme
{
    inline juce::Colour bandColour (int i)
    {
        static const juce::Colour c[] = { juce::Colour (0xff3ddcff), juce::Colour (0xff5b8cff), juce::Colour (0xff9b6bff),
                                          juce::Colour (0xffe75bff), juce::Colour (0xffff5b8a), juce::Colour (0xffffb35b) };
        return c[i % 6];
    }
    inline juce::Colour cyan()    { return juce::Colour (0xff3ddcff); }
    inline juce::Colour magenta() { return juce::Colour (0xffe75bff); }
}
