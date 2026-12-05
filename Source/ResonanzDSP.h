#pragma once
#include <cmath>
#include <complex>
#include <algorithm>

// Physical-modeling band: a TPT state-variable filter whose two integrators are
// modelled as real capacitors with dielectric saturation (soft nonlinearity on
// the stored charge). "Character" controls how strongly the capacitor model saturates.
namespace rz
{
enum class BandType { LowCut = 0, LowShelf, Bell, HighShelf, HighCut };

inline float sanitize (float x) noexcept
{
    if (! std::isfinite (x)) return 0.0f;
    if (std::abs (x) < 1.0e-15f) return 0.0f; // denormal flush
    return x;
}

struct BandParams { BandType type = BandType::Bell; float freq = 1000, gainDb = 0, q = 0.707f; bool on = true; };

class PhysicalBand
{
public:
    void prepare (double sr) { fs = sr; reset(); }
    void reset() { for (auto& s : ic1) s = 0; for (auto& s : ic2) s = 0; }

    void setParams (const BandParams& p, float characterAmt)
    {
        params = p; character = characterAmt;
        const double f = std::clamp ((double) p.freq, 10.0, fs * 0.49);
        const double A = std::pow (10.0, p.gainDb / 40.0);
        double g = std::tan (juce_pi * f / fs);
        double k = 1.0 / std::max (0.05, (double) p.q);
        m0 = 1; m1 = 0; m2 = 0;
        switch (p.type)
        {
            case BandType::LowCut:    m0 = 1; m1 = -k; m2 = -1; break;
            case BandType::HighCut:   m0 = 0; m1 = 0;  m2 = 1;  break;
            case BandType::Bell:      k = 1.0 / (std::max (0.05, (double) p.q) * A); m1 = k * (A * A - 1.0); break;
            case BandType::LowShelf:  g /= std::sqrt (A); m1 = k * (A - 1.0); m2 = A * A - 1.0; break;
            case BandType::HighShelf: g *= std::sqrt (A); m0 = A * A; m1 = k * (1.0 - A) * A; m2 = 1.0 - A * A; break;
        }
        a1 = 1.0 / (1.0 + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }

    float process (float x, int ch) noexcept
    {
        if (! params.on) return x;
        double& s1 = ic1[ch]; double& s2 = ic2[ch];
        const double v0 = x;
        const double v3 = v0 - s2;
        const double v1 = a1 * s1 + a2 * v3;
        const double v2 = s2 + a2 * s1 + a3 * v3;
        s1 = capacitor (2.0 * v1 - s1);
        s2 = capacitor (2.0 * v2 - s2);
        if (! std::isfinite (s1) || ! std::isfinite (s2)) { s1 = s2 = 0; return 0.0f; }
        if (std::abs (s1) < 1e-20) s1 = 0; if (std::abs (s2) < 1e-20) s2 = 0;
        return (float) (m0 * v0 + m1 * v1 + m2 * v2);
    }

    // Analog prototype magnitude (for the UI curve)
    static double magnitudeDb (const BandParams& p, double freq)
    {
        if (! p.on) return 0.0;
        using C = std::complex<double>;
        const C s (0.0, freq / p.freq);
        const double A = std::pow (10.0, p.gainDb / 40.0), Q = std::max (0.05, (double) p.q), sA = std::sqrt (A);
        C h;
        switch (p.type)
        {
            case BandType::LowCut:    h = s * s / (s * s + s / Q + 1.0); break;
            case BandType::HighCut:   h = 1.0 / (s * s + s / Q + 1.0); break;
            case BandType::Bell:      h = (s * s + s * (A / Q) + 1.0) / (s * s + s / (A * Q) + 1.0); break;
            case BandType::LowShelf:  h = A * (s * s + sA / Q * s + A) / (A * s * s + sA / Q * s + 1.0); break;
            case BandType::HighShelf: h = A * (A * s * s + sA / Q * s + 1.0) / (s * s + sA / Q * s + A); break;
        }
        return 20.0 * std::log10 (std::max (1e-9, std::abs (h)));
    }

private:
    static constexpr double juce_pi = 3.14159265358979323846;
    double capacitor (double q) const noexcept
    {
        if (character <= 0.0f) return q;
        const double sat = 4.0;                       // dielectric saturation point
        return q + character * (sat * std::tanh (q / sat) - q);
    }
    BandParams params; float character = 0;
    double fs = 44100, a1 = 0, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0;
    double ic1[2] {}, ic2[2] {};
};

// Safety stage: look-free peak limiter + soft clipper at ceiling.
class SafetyLimiter
{
public:
    void prepare (double sr) { fs = sr; env = 1.0f; setRelease (80.0f); }
    void setRelease (float ms) { rel = std::exp (-1.0f / (0.001f * ms * (float) fs)); }
    float gainReductionDb = 0;

    void process (float* l, float* r, int n, float ceilingDb, bool clipOn) noexcept
    {
        const float ceil = std::pow (10.0f, ceilingDb / 20.0f);
        float maxGr = 1.0f;
        for (int i = 0; i < n; ++i)
        {
            float a = sanitize (l[i]), b = r ? sanitize (r[i]) : a;
            const float peak = std::max (std::abs (a), std::abs (b));
            const float target = peak > ceil ? ceil / peak : 1.0f;
            env = target < env ? target : target + rel * (env - target);
            a *= env; b *= env; maxGr = std::min (maxGr, env);
            if (clipOn) { a = clip (a, ceil); b = clip (b, ceil); }
            a = std::clamp (a, -ceil, ceil); b = std::clamp (b, -ceil, ceil); // hard safety
            l[i] = sanitize (a); if (r) r[i] = sanitize (b);
        }
        gainReductionDb = -20.0f * std::log10 (std::max (1e-6f, maxGr));
    }
private:
    static float clip (float x, float c) noexcept
    {
        const float knee = 0.8f * c, ax = std::abs (x);
        if (ax <= knee) return x;
        const float over = (ax - knee) / (c - knee);
        return std::copysign (knee + (c - knee) * std::tanh (over), x);
    }
    double fs = 44100; float env = 1, rel = 0.999f;
};
}
