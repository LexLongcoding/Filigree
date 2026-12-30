// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Four-pole resonant filter in the manner of the Mutable Instruments Ripples v4.0 core: four 33k / 220p cells in a row
// and an LM13700 transconductance amplifier around them. The amplifier's tanh curve limits the resonance, and a little of
// the input goes through it too, so the body of the sound holds up as resonance rises. Written from the component values
// of the open hardware design (Emilie Gillet, CC BY-SA 3.0). Volts throughout. No JUCE needed.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace filigree
{
enum Shape { Band4 = 0, Band2, Low4, numShapes };

struct RipplesFilter
{
    static constexpr double pi = 3.14159265358979323846;
    static constexpr double inGain = 33.0 / 100.0, fbDiv = 1.0 / 23.0, ffDiv = 1.0 / 301.0, vt2 = 2.0 * 0.02698;   // 2 x thermal voltage at 40 C

    // Loop gain for a position of the hardware's resonance knob (12 V through 62k into the amplifier). 4 = it sings by itself.
    static double loopGain (double knob) { return 33e3 * (12.0 * knob / 62e3) * fbDiv / vt2; }

    // Small-signal level at w (1 = cutoff)
    static double response (int shape, double k, double w)
    {
        using C = std::complex<double>; const C h = 1.0 / C (1.0, w), h2 = h * h, in = (inGain + k * ffDiv / fbDiv) / (1.0 + k * h2 * h2);
        return 3.0 * std::abs (in * (shape == Band2 ? 2.0 * (h - h2) : shape == Band4 ? 4.0 * h2 * (1.0 - h) * (1.0 - h) : h2 * h2));
    }
    // close to tanh (within 0.0001), and much quicker
    static double curve (double x) { x = std::clamp (x, -4.97, 4.97); const double q = x * x; return x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28))); }
    static double peak (int shape, double knob)   // the loudest point of the curve, tabulated
    {
        static const auto table = [] { std::array<std::array<double, 129>, numShapes> t {}; for (int s = 0; s < numShapes; ++s) for (int i = 0; i < 129; ++i) { double p = 0; const double k = std::min (loopGain (i / 128.0), 3.8); for (double w = .02; w < 20; w *= 1.02) p = std::max (p, response (s, k, w)); t[(size_t) s][(size_t) i] = p; } return t; }();
        const double x = std::clamp (knob, 0.0, 1.0) * 128.0; const int i = std::min (127, (int) x); const auto& t = table[(size_t) shape]; return t[(size_t) i] + (x - i) * (t[(size_t) i + 1] - t[(size_t) i]);
    }

    void prepare (double sampleRate, int oversample) { rate = sampleRate * oversample; os = oversample; track = 2 * pi * 2.4 / rate; reset(); }
    void reset() { for (auto& v : s) v = 0; held = dc = last = 0; }
    void set (double hz, double knob) { const double g = std::tan (pi * std::min (hz / rate, .45)); a = g / (1 + g); b = 1 / (1 + g); drive = loopGain (knob) * vt2 / fbDiv; }

    // mix: how much of each output shape to take
    double run (double x, const double* mix)
    {
        double sum = 0; for (int i = 1; i <= os; ++i) sum += step (held + (x - held) * i / os, mix); held = x; return sum / os;
    }

private:
    double step (double x, const double* mix)
    {
        dc += track * (x - dc); const double ff = (x - dc) * ffDiv, a4 = a * a * a * a, rest = b * (((s[0] * a + s[1]) * a + s[2]) * a + s[3]);
        double y = last, t = 0;                                        // y = a4 (in x + drive tanh ((ff - fb y) / vt2)) + rest
        for (int i = 0; i < 8; ++i)
        {
            t = curve ((ff - fbDiv * y) / vt2); const double e = (y - rest - a4 * (inGain * x + drive * t)) / (1 + a4 * drive * (1 - t * t) * fbDiv / vt2);
            y -= e; if (std::abs (e) < 1e-5) { t -= (1 - t * t) * fbDiv / vt2 * -e; break; }
        }
        last = y; double u = inGain * x + drive * t, o[4];
        for (int i = 0; i < 4; ++i) { const double v = (u - s[i]) * a; o[i] = v + s[i]; s[i] = std::clamp (o[i] + v, -21.0, 21.0); u = o[i]; }
        return 3.0 * (mix[Band4] * 4.0 * (o[1] - 2.0 * o[2] + o[3]) + mix[Band2] * 2.0 * (o[0] - o[1]) + mix[Low4] * o[3]);
    }
    double s[4] {}, held = 0, dc = 0, last = 0, a = 0, b = 1, drive = 0, rate = 48000, track = 0; int os = 1;
};
}
