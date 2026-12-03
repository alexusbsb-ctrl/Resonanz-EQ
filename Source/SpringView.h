#pragma once
#include <JuceHeader.h>

// Animacao em "slow-motion" do sistema massa-mola-amortecedor de uma banda.
// Massa maior = frequencia mais grave; mola mais rigida (mais espiras) = frequencia mais aguda.
// A amplitude vem da velocidade real da massa calculada no processamento de audio.
class SpringView : public juce::Component
{
public:
    explicit SpringView (juce::Colour c) : colour (c) { setInterceptsMouseClicks (false, false); }

    void tick (float motion, float freqNorm, float qValue)
    {
        fn = freqNorm;
        q = qValue;
        amp += (motion - amp) * (motion > amp ? 0.35f : 0.12f);
        phase += 0.25f + 0.5f * fn;
        if (phase > juce::MathConstants<float>::twoPi)
            phase -= juce::MathConstants<float>::twoPi;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        auto b = getLocalBounds().toFloat().reduced (2.0f);
        g.setColour (Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (b, 8.0f);

        const float ceilY = b.getY() + 8.0f;
        const float cx = b.getCentreX();
        g.setColour (colour.withAlpha (0.65f));
        g.fillRoundedRectangle (b.getX() + 8.0f, ceilY - 3.0f, b.getWidth() - 16.0f, 3.0f, 1.5f);

        const float massH = jmap (1.0f - fn, 12.0f, 26.0f);
        const float massW = jmap (1.0f - fn, 30.0f, 56.0f);
        const float travel = b.getHeight() * 0.20f;
        const float restY = b.getY() + b.getHeight() * 0.58f;
        const float y = restY + amp * std::sin (phase) * travel;
        const float massTop = y - massH * 0.5f;

        // mola
        const float off = massW * 0.25f;
        const float sx = cx - off;
        const int coils = 5 + (int) (fn * 6.0f);
        const int n = coils * 2;
        const float seg = (massTop - ceilY) / (float) (n + 2);
        Path sp;
        sp.startNewSubPath (sx, ceilY);
        sp.lineTo (sx, ceilY + seg);
        for (int i = 0; i < n; ++i)
            sp.lineTo (sx + (i % 2 == 0 ? 6.0f : -6.0f), ceilY + seg * (float) (2 + i));
        sp.lineTo (sx, massTop);
        g.setColour (colour);
        g.strokePath (sp, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));

        // amortecedor (haste fixa no teto, cilindro preso a massa)
        const float dx = cx + off;
        const float cylH = jmin (12.0f, massTop - ceilY - 2.0f);
        g.setColour (Colours::white.withAlpha (0.45f));
        g.drawLine (dx, ceilY, dx, massTop - cylH + 4.0f, 1.4f);
        g.fillRect (dx - 3.0f, massTop - cylH + 3.0f, 6.0f, 2.0f);
        g.setColour (Colours::white.withAlpha (0.6f));
        g.drawRoundedRectangle (dx - 5.0f, massTop - cylH, 10.0f, cylH, 1.5f, 1.2f);

        // massa
        auto mass = Rectangle<float> (cx - massW * 0.5f, massTop, massW, massH);
        g.setColour (colour.withAlpha (0.18f * amp + 0.05f));
        g.fillRoundedRectangle (mass.expanded (3.0f + amp * 8.0f), 8.0f);
        g.setGradientFill (ColourGradient (colour.brighter (0.3f), mass.getX(), mass.getY(),
                                           colour.darker (0.5f), mass.getX(), mass.getBottom(), false));
        g.fillRoundedRectangle (mass, 5.0f);
        g.setColour (Colours::white.withAlpha (0.25f));
        g.drawRoundedRectangle (mass, 5.0f, 1.0f);
    }

private:
    juce::Colour colour;
    float amp = 0.0f, phase = 0.0f, fn = 0.5f, q = 1.0f;
};
