#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PhysicalResonator.h"
#include "Theme.h"

// Analisador de espectro + curva de resposta + nos arrastaveis.
//  - arrastar no: frequencia (X) e ganho (Y)
//  - roda do mouse sobre o no: Q
//  - duplo clique no no: liga/desliga a banda
class GraphComponent : public juce::Component
{
public:
    explicit GraphComponent (PhysEQAudioProcessor& p) : proc (p)
    {
        spectrum.fill (-120.0f);
        timeBuf.fill (0.0f);
        pullBuf.fill (0.0f);
        fftData.fill (0.0f);
    }

    void tick()
    {
        const int n = proc.readAnalyzerSamples (pullBuf.data(), fftSize);
        if (n > 0)
        {
            std::memmove (timeBuf.data(), timeBuf.data() + n, (size_t) (fftSize - n) * sizeof (float));
            std::copy (pullBuf.data(), pullBuf.data() + n, timeBuf.data() + (fftSize - n));
        }

        std::fill (fftData.begin(), fftData.end(), 0.0f);
        std::copy (timeBuf.begin(), timeBuf.end(), fftData.begin());
        window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        for (int i = 0; i < fftSize / 2; ++i)
        {
            const float level = fftData[(size_t) i] / ((float) fftSize * 0.25f);
            const float db = juce::Decibels::gainToDecibels (level, -120.0f);
            float& s = spectrum[(size_t) i];
            s = db > s ? 0.5f * s + 0.5f * db : 0.9f * s + 0.1f * db;
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        auto full = getLocalBounds().toFloat();
        g.setColour (Colour (0x80101326));
        g.fillRoundedRectangle (full, 14.0f);
        g.setColour (Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (full.reduced (0.5f), 14.0f, 1.0f);

        const auto p = plot();
        drawGrid (g, p);
        drawSpectrum (g, p);
        drawCurves (g, p);
        drawNodes (g);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const int h = hitTest (e.position);
        if (h != hover)
        {
            hover = h;
            setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragging = hitTest (e.position);
        if (dragging < 0) return;
        if (auto* pOn = proc.apvts.getParameter (Params::id ("on", dragging)))
            if (pOn->getValue() < 0.5f) pOn->setValueNotifyingHost (1.0f);
        gesture (Params::id ("freq", dragging), true);
        gesture (Params::id ("gain", dragging), true);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging < 0) return;
        setParam (Params::id ("freq", dragging), freqFromX (e.position.x));
        setParam (Params::id ("gain", dragging), dbFromY (e.position.y));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragging < 0) return;
        gesture (Params::id ("freq", dragging), false);
        gesture (Params::id ("gain", dragging), false);
        dragging = -1;
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int h = hitTest (e.position);
        if (h < 0) return;
        if (auto* pOn = proc.apvts.getParameter (Params::id ("on", h)))
        {
            pOn->beginChangeGesture();
            pOn->setValueNotifyingHost (pOn->getValue() > 0.5f ? 0.0f : 1.0f);
            pOn->endChangeGesture();
        }
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const int h = hitTest (e.position);
        if (h < 0) return;
        const auto id = Params::id ("q", h);
        const float q = proc.apvts.getRawParameterValue (id)->load();
        gesture (id, true);
        setParam (id, q * std::exp (w.deltaY * 0.8f));
        gesture (id, false);
    }

private:
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr float kDbRange = 20.0f;

    struct Band { float f, g, q; bool on; };

    Band getBand (int b) const
    {
        return { proc.apvts.getRawParameterValue (Params::id ("freq", b))->load(),
                 proc.apvts.getRawParameterValue (Params::id ("gain", b))->load(),
                 proc.apvts.getRawParameterValue (Params::id ("q", b))->load(),
                 proc.apvts.getRawParameterValue (Params::id ("on", b))->load() > 0.5f };
    }

    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (16.0f, 14.0f); }
    float xFromFreq (float f) const { auto p = plot(); return p.getX() + p.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); }
    float freqFromX (float x) const
    {
        auto p = plot();
        return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, (x - p.getX()) / p.getWidth()));
    }
    float yFromDb (float db) const { auto p = plot(); return p.getCentreY() - db / kDbRange * (p.getHeight() * 0.5f); }
    float dbFromY (float y) const { auto p = plot(); return (p.getCentreY() - y) / (p.getHeight() * 0.5f) * kDbRange; }

    int hitTest (juce::Point<float> pt) const
    {
        int best = -1;
        float bestD = 14.0f;
        for (int b = 0; b < Params::kNumBands; ++b)
        {
            const auto bv = getBand (b);
            const juce::Point<float> c (xFromFreq (bv.f), yFromDb (bv.on ? bv.g : 0.0f));
            const float d = c.getDistanceFrom (pt);
            if (d < bestD) { bestD = d; best = b; }
        }
        return best;
    }

    void setParam (const juce::String& id, float value)
    {
        if (auto* prm = proc.apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (value));
    }

    void gesture (const juce::String& id, bool begin)
    {
        if (auto* prm = proc.apvts.getParameter (id))
        {
            if (begin) prm->beginChangeGesture(); else prm->endChangeGesture();
        }
    }

    void drawGrid (juce::Graphics& g, juce::Rectangle<float> p)
    {
        using namespace juce;
        g.setFont (Font (FontOptions (10.0f)));
        const float freqs[] = { 30, 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
        for (float f : freqs)
        {
            const float x = xFromFreq (f);
            g.setColour (Colours::white.withAlpha (0.05f));
            g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
            if (f == 30) continue;
            g.setColour (Colours::white.withAlpha (0.35f));
            g.drawText (f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f),
                        Rectangle<float> (x - 20.0f, p.getBottom() - 12.0f, 40.0f, 12.0f), Justification::centred, false);
        }
        for (int db = -15; db <= 15; db += 5)
        {
            const float y = yFromDb ((float) db);
            g.setColour (Colours::white.withAlpha (db == 0 ? 0.16f : 0.05f));
            g.drawHorizontalLine ((int) y, p.getX(), p.getRight());
        }
        for (int db : { -12, -6, 0, 6, 12 })
        {
            g.setColour (Colours::white.withAlpha (0.35f));
            g.drawText ((db > 0 ? "+" : "") + String (db), Rectangle<float> (p.getX() + 2.0f, yFromDb ((float) db) - 6.0f, 28.0f, 12.0f),
                        Justification::centredLeft, false);
        }
    }

    void drawSpectrum (juce::Graphics& g, juce::Rectangle<float> p)
    {
        using namespace juce;
        const double fs = proc.getSampleRateForUI();
        const float floorDb = -90.0f, topDb = -10.0f;
        Path path;
        bool started = false;
        float firstX = 0.0f, lastX = 0.0f;
        for (int i = 1; i < fftSize / 2; ++i)
        {
            const float f = (float) (i * fs / fftSize);
            if (f < 20.0f || f > 20000.0f) continue;
            const float x = xFromFreq (f);
            const float y = p.getBottom() - jmap (jlimit (floorDb, topDb, spectrum[(size_t) i]), floorDb, topDb, 0.0f, p.getHeight());
            if (! started) { path.startNewSubPath (x, y); firstX = x; started = true; }
            else path.lineTo (x, y);
            lastX = x;
        }
        if (! started) return;

        Path fill (path);
        fill.lineTo (lastX, p.getBottom());
        fill.lineTo (firstX, p.getBottom());
        fill.closeSubPath();
        g.setGradientFill (ColourGradient (Theme::cyan().withAlpha (0.28f), 0.0f, p.getY(), Theme::cyan().withAlpha (0.0f), 0.0f, p.getBottom(), false));
        g.fillPath (fill);
        g.setColour (Theme::cyan().withAlpha (0.45f));
        g.strokePath (path, PathStrokeType (1.0f));
    }

    void drawCurves (juce::Graphics& g, juce::Rectangle<float> p)
    {
        using namespace juce;
        const double fs = proc.getSampleRateForUI();
        const int numPts = jmax (2, (int) (p.getWidth() / 2.0f));
        const float zeroY = yFromDb (0.0f);
        std::vector<float> total ((size_t) numPts, 0.0f);
        const int active = dragging >= 0 ? dragging : hover;

        for (int b = 0; b < Params::kNumBands; ++b)
        {
            const auto bv = getBand (b);
            if (! bv.on) continue;
            Path bp;
            for (int i = 0; i < numPts; ++i)
            {
                const float x = p.getX() + p.getWidth() * (float) i / (float) (numPts - 1);
                const float db = (float) PhysicalResonator::magnitudeDb (freqFromX (x), fs, bv.f, bv.g, bv.q);
                total[(size_t) i] += db;
                const float y = yFromDb (db);
                if (i == 0) bp.startNewSubPath (x, y); else bp.lineTo (x, y);
            }
            if (b == active)
            {
                Path f (bp);
                f.lineTo (p.getRight(), zeroY);
                f.lineTo (p.getX(), zeroY);
                f.closeSubPath();
                g.setColour (Theme::bandColour (b).withAlpha (0.16f));
                g.fillPath (f);
            }
            g.setColour (Theme::bandColour (b).withAlpha (b == active ? 0.8f : 0.3f));
            g.strokePath (bp, PathStrokeType (1.2f));
        }

        Path tp;
        for (int i = 0; i < numPts; ++i)
        {
            const float x = p.getX() + p.getWidth() * (float) i / (float) (numPts - 1);
            const float y = yFromDb (total[(size_t) i]);
            if (i == 0) tp.startNewSubPath (x, y); else tp.lineTo (x, y);
        }

        Path area (tp);
        area.lineTo (p.getRight(), zeroY);
        area.lineTo (p.getX(), zeroY);
        area.closeSubPath();
        g.setGradientFill (ColourGradient (Theme::cyan().withAlpha (0.10f), p.getX(), 0.0f, Theme::magenta().withAlpha (0.10f), p.getRight(), 0.0f, false));
        g.fillPath (area);

        const ColourGradient grad (Theme::cyan(), p.getX(), 0.0f, Theme::magenta(), p.getRight(), 0.0f, false);
        g.setGradientFill (grad.withMultipliedAlpha (0.10f));
        g.strokePath (tp, PathStrokeType (9.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setGradientFill (grad.withMultipliedAlpha (0.25f));
        g.strokePath (tp, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setGradientFill (grad);
        g.strokePath (tp, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    void drawNodes (juce::Graphics& g)
    {
        using namespace juce;
        const int active = dragging >= 0 ? dragging : hover;
        g.setFont (Font (FontOptions (10.0f, Font::bold)));
        for (int b = 0; b < Params::kNumBands; ++b)
        {
            const auto bv = getBand (b);
            const float x = xFromFreq (bv.f), y = yFromDb (bv.on ? bv.g : 0.0f);
            const auto col = Theme::bandColour (b);
            if (b == active)
            {
                g.setColour (col.withAlpha (0.25f));
                g.fillEllipse (x - 15.0f, y - 15.0f, 30.0f, 30.0f);
            }
            g.setColour (Colour (0xff10121f));
            g.fillEllipse (x - 9.0f, y - 9.0f, 18.0f, 18.0f);
            g.setColour (col.withAlpha (bv.on ? 1.0f : 0.4f));
            g.drawEllipse (x - 9.0f, y - 9.0f, 18.0f, 18.0f, 2.0f);
            g.setColour (Colours::white.withAlpha (bv.on ? 0.95f : 0.5f));
            g.drawText (String (b + 1), Rectangle<float> (x - 9.0f, y - 9.0f, 18.0f, 18.0f), Justification::centred, false);
        }
    }

    PhysEQAudioProcessor& proc;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize * 2> fftData;
    std::array<float, fftSize> timeBuf, pullBuf;
    std::array<float, fftSize / 2> spectrum;
    int hover = -1, dragging = -1;
};
