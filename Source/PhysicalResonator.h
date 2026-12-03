#pragma once
#include <algorithm>
#include <cmath>
#include <complex>

/*
    Ressonador massa-mola-amortecedor (m x'' + c x' + k x = F).

    Cada banda do equalizador e um oscilador amortecido real, discretizado com a
    transformada bilinear (estrutura TPT / zero-delay feedback), de modo que:

        massa     m = 1 (normalizada)
        rigidez   k = w0^2         -> define a frequencia central
        amortec.  c = w0 / (A*Q)   -> A = 10^(dB/40): o ganho "muda o amortecimento"
        forca     F = sinal de entrada
        saida     y = x + (G-1) * c * v      (v = velocidade da massa, G = ganho linear)

    Isso equivale exatamente ao prototipo analogico de um filtro "bell" (peaking),
    mas com a fisica do sistema massa-mola explicita: o estado interno e posicao e
    velocidade da massa, que a interface usa para animar o conjunto mola/massa.
*/
class PhysicalResonator
{
public:
    void reset() noexcept
    {
        for (auto& c : ch) c = ChannelState{};
    }

    void setParams (double sampleRate, double freqHz, double gainDb, double q) noexcept
    {
        const double f = std::clamp (freqHz, 10.0, sampleRate * 0.45);
        gLin  = std::pow (10.0, gainDb / 20.0);
        const double A = std::sqrt (gLin);
        g     = std::tan (kPi * f / sampleRate);
        R     = 1.0 / (2.0 * A * std::max (0.05, q));       // razao de amortecimento
        denom = 1.0 / (1.0 + 2.0 * R * g + g * g);
        bandScale = 2.0 * R;                                // velocidade normalizada (pico = 1)
        coupling  = (gLin - 1.0) * bandScale;
    }

    inline float process (int c, float x) noexcept
    {
        auto& s = ch[c];
        const double hp = ((double) x - (2.0 * R + g) * s.s1 - s.s2) * denom;
        const double bp = g * hp + s.s1;      // velocidade da massa
        const double lp = g * bp + s.s2;      // posicao da massa
        s.s1 = g * hp + bp;
        s.s2 = g * bp + lp;
        s.vel = (float) (bandScale * bp);
        return (float) ((double) x + coupling * bp);
    }

    float velocity (int c) const noexcept { return ch[c].vel; }

    // Resposta em magnitude (dB) exata do filtro digital, para desenhar a curva.
    static double magnitudeDb (double f, double fs, double f0, double gainDb, double q) noexcept
    {
        f0 = std::clamp (f0, 10.0, fs * 0.45);
        f  = std::clamp (f, 1.0, fs * 0.499);
        const double G = std::pow (10.0, gainDb / 20.0);
        const double A = std::sqrt (G);
        const double gg = std::tan (kPi * f0 / fs);
        const double R_ = 1.0 / (2.0 * A * std::max (0.05, q));
        const double W = std::tan (kPi * f / fs) / gg;
        const std::complex<double> s (0.0, W);
        const std::complex<double> bp = s / std::complex<double> (1.0 - W * W, 2.0 * R_ * W);
        const std::complex<double> H = 1.0 + (G - 1.0) * 2.0 * R_ * bp;
        return 20.0 * std::log10 (std::max (1.0e-9, std::abs (H)));
    }

private:
    static constexpr double kPi = 3.14159265358979323846;
    struct ChannelState { double s1 = 0.0, s2 = 0.0; float vel = 0.0f; };
    ChannelState ch[2];
    double g = 0.1, R = 0.5, denom = 1.0, coupling = 0.0, bandScale = 1.0, gLin = 1.0;
};
