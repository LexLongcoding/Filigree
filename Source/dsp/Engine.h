// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The three-band cascading delay. The input is split by three resonant filters. Each band has its own delay line and is
// heard at one third, two thirds or the whole of the pattern time, so every repeat climbs (or falls) through the bands.
// Each line feeds itself after the whole time, through another filter. No JUCE needed.
#pragma once
#include "RipplesFilter.h"
#include <atomic>
#include <vector>

namespace filigree
{
struct Settings
{
    double time = .6, feedback = .55, center = 750, width = .5, resonance = .5, sweep = 0, sweepRate = .12, spread = .6, mix = .4, output = 1, level[3] = { 1, 1, 1 };
    int shape = Band4; bool descending = false, freeze = false, bypass = false;
};

class Engine
{
public:
    static constexpr double maxTime = 12.0, knobTop = .92;   // Resonance at 100 %: past the point where the filters sing
    static double spacing (double width) { return std::pow (2.0, .6 + 1.7 * width); }

    void prepare (double sampleRate)
    {
        fs = sampleRate; int n = 1; while (n < (int) ((maxTime + .05) * fs) + 8) n <<= 1; mask = n - 1; for (auto& l : line) l.assign ((size_t) n, 0.f);
        const int in = fs > 100000 ? 1 : fs > 60000 ? 2 : 4; for (int b = 0; b < 3; ++b) { split[b].prepare (fs, in); loop[b].prepare (fs, 1); }
        leanL = leanR = 0; for (int i = 0; i < 2; ++i) even[i] = evenGoal[i] = 1;
        RipplesFilter::peak (0, 0); reset();
    }
    void reset()
    {
        for (auto& l : line) std::fill (l.begin(), l.end(), 0.f);
        for (int b = 0; b < 3; ++b) { split[b].reset(); loop[b].reset(); env[b] = 0; meter[b] = 0; }
        pos = 0; tick = 0; first = true; quiet = 0;   // the sweep carries on: hosts may do this when they stop or loop
    }
    // Safe to call at any time from the audio thread
    void set (const Settings& s) { want = s; }
    const Settings& settings() const { return want; }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (--tick <= 0) { tick = control; update(); }
            const double l = inL[i], r = inR != nullptr ? inR[i] : l, x = (l + r) * .5 * now.send;
            step (now.dry, goal.dry); step (now.wet, goal.wet); step (now.out, goal.out); step (now.send, goal.send); step (now.ice, goal.ice); step (now.order, goal.order); step (now.fb, goal.fb);
            delay += (delayGoal - delay) * glide;
            double wl = 0, wr = 0; if (std::abs (x) > 1e-6) quiet = 0;
            if (quiet < sleepAfter)
            {
                ++quiet; phase += .31 / fs; if (phase >= 100) phase -= 100;
                for (int b = 0; b < 3; ++b)
                {
                    const double wow = (1 - now.ice) * .00035 * fs * wobble[b];
                    const double e = now.ice > .999 ? 0 : read (b, delay + wow), hold = now.ice > 0 ? line[b][(size_t) ((pos - (int) std::lround (delay)) & mask)] : 0.0;
                    double y = 0; if (now.order < 1) y += (1 - now.order) * read (b, delay * (b + 1) / 3.0 + wow); if (now.order > 0) y += now.order * read (b, delay * (3 - b) / 3.0 + wow);
                    const double s = split[b].run (x * 10 + 1e-9, shape) * .1 * inLevel[b], back = loop[b].run (e * 10, shape) * .1 * loopLevel;
                    const double fresh = std::tanh ((s + now.fb * (.35 * e + .65 * back)) * 1.2) / 1.2, keep = fresh + now.ice * (hold - fresh);
                    line[b][(size_t) pos] = (float) keep; if (std::abs (keep) > 1e-5 || std::abs (y) > 1e-5) quiet = 0;
                    step (now.level[b], goal.level[b]); step (now.panL[b], goal.panL[b]); step (now.panR[b], goal.panR[b]);
                    y *= now.level[b]; wl += y * now.panL[b]; wr += y * now.panR[b]; const double m = std::abs (y); env[b] += (m - env[b]) * (m > env[b] ? attack : release);
                }
                pos = (pos + 1) & mask;
            }
            else { for (auto& e : env) e *= 1 - release; }
            if (outR != nullptr) balance (wl, wr);
            wl = soft (wl); wr = soft (wr);
            if (outR != nullptr) { outL[i] = (float) (l * now.dry + wl * now.wet * now.out); outR[i] = (float) (r * now.dry + wr * now.wet * now.out); }
            else outL[i] = (float) (l * now.dry + (wl + wr) * .5 * now.wet * now.out);
        }
        for (int b = 0; b < 3; ++b) meter[b].store ((float) env[b], std::memory_order_relaxed);
    }

    double tail() const { return want.feedback > .985 ? 60.0 : std::min (60.0, want.time * (1 + std::log (.001) / std::log (std::max (.02, want.feedback)))); }
    bool resting() const { return quiet >= sleepAfter; }
    // for the display
    std::atomic<float> meter[3] {}, hz[3] {};

private:
    static constexpr int control = 8;
    struct Live { double dry = 1, wet = 0, out = 1, send = 1, ice = 0, order = 0, fb = 0, level[3] {}, panL[3] {}, panR[3] {}; } now, goal;

    // Spread puts the low band left and the high band right, and the high band is the loud one. This follows how far the echoes lean
    // over several repeats and evens out the two sides, by 9 dB at the most. Single echoes still move from side to side.
    void balance (double& l, double& r)
    {
        const double a = l * l, b = r * r;
        if (a + b > 1e-10) { leanL += (a - leanL) * follow; leanR += (b - leanR) * follow; }   // holds while it is quiet
        if (tick == control) { const double q = std::clamp ((leanL + 1e-9) / (leanR + 1e-9), .125, 8.0); evenGoal[0] = std::sqrt ((q + 1) / (2 * q)); evenGoal[1] = std::sqrt ((q + 1) / 2); }
        for (int i = 0; i < 2; ++i) even[i] += (evenGoal[i] - even[i]) * settle;
        l *= even[0]; r *= even[1];
    }
    void step (double& v, double to) const { v += (to - v) * smooth; if (std::abs (to - v) < 1e-7) v = to; }
    static double soft (double v) { const double a = std::abs (v); return a < .8 ? v : std::copysign (.8 + .35 * std::tanh ((a - .8) / .35), v); }
    double read (int b, double back) const   // cubic between samples, so repeats keep their top end
    {
        const double p = std::max (2.0, back); const int k = (int) p; const double f = p - k; const auto* d = line[b].data(); const auto at = [&] (int j) { return (double) d[(size_t) ((pos - k - j) & mask)]; };
        const double y0 = at (-1), y1 = at (0), y2 = at (1), y3 = at (2), c1 = .5 * (y2 - y0), c2 = y0 - 2.5 * y1 + 2 * y2 - .5 * y3, c3 = .5 * (y3 - y0) + 1.5 * (y1 - y2); return ((c3 * f + c2) * f + c1) * f + y1;
    }
    void update()
    {
        const Settings& s = want; const bool ice = s.freeze && ! s.bypass;
        goal.dry = s.bypass ? 1 : std::min (1.0, 2 * (1 - s.mix)) * s.output; goal.wet = std::min (1.0, 2 * s.mix); goal.out = s.output;
        goal.send = s.bypass ? 0 : 1; goal.ice = ice ? 1 : 0; goal.order = s.descending ? 1 : 0; goal.fb = std::clamp (s.feedback, 0.0, 1.0) * .995;
        for (int b = 0; b < 3; ++b) { const double p = (.5 + .5 * s.spread * (b - 1)) * RipplesFilter::pi / 2; goal.level[b] = s.level[b]; goal.panL[b] = std::cos (p) * 1.41421; goal.panR[b] = std::sin (p) * 1.41421; }
        if (! ice) delayGoal = std::clamp (s.time, .02, maxTime) * fs; else if (! wasIce) delayGoal = delay = std::round (delay);
        wasIce = ice; const double c = first ? 1 : 1 - std::exp (-control / (.03 * fs));
        center += (std::log2 (s.center) - center) * c; width += (s.width - width) * c; res += (s.resonance - res) * c; sweep += (s.sweep - sweep) * c;
        for (int i = 0; i < numShapes; ++i) shape[i] += ((i == s.shape ? 1.0 : 0.0) - shape[i]) * c;
        lfo += s.sweepRate * control / fs; lfo -= std::floor (lfo); const double knob = res * knobTop, apart = .6 + 1.7 * width; double gain = 0, back = 0;
        for (int i = 0; i < numShapes; ++i) { gain += shape[i] * std::pow (RipplesFilter::peak (i, knob), -.75); back += shape[i] / RipplesFilter::peak (i, .12); }
        loopLevel = back; static constexpr double lift[3] = { 1.1, 1.8, 3.6 };   // guitars and keys have less up top
        for (int b = 0; b < 3; ++b)
        {
            const double f = std::clamp (std::pow (2.0, center + (b - 1) * apart + sweep * std::sin (2 * RipplesFilter::pi * lfo - 1.5708 + b * .7)), 25.0, std::min (18000.0, fs * .42));
            split[b].set (f, knob); loop[b].set (f, .12); inLevel[b] = gain * (lift[b] + (b == 2 ? 2 * width : 0)); hz[b].store ((float) f, std::memory_order_relaxed);
            wobble[b] = std::sin (2 * RipplesFilter::pi * phase * (1 + .42 * b) + b * 2.1);
        }
        follow = 1 - std::exp (-1 / (std::max (1.5, 2.5 * s.time) * fs)); settle = 1 - std::exp (-1 / (.8 * fs));
        smooth = 1 - std::exp (-1 / (.012 * fs)); glide = 1 - std::exp (-1 / (.09 * fs)); attack = 1 - std::exp (-1 / (.004 * fs)); release = 1 - std::exp (-1 / (.16 * fs)); sleepAfter = (int) (delayGoal + .3 * fs);
        if (first) { now = goal; delay = delayGoal; first = false; }
    }

    double fs = 48000, delay = 0, delayGoal = 0, center = 9.5, width = .5, res = 0, sweep = 0, lfo = 0, phase = 0, smooth = 1, glide = 1, attack = 1, release = 1, loopLevel = 1;
    double leanL = 0, leanR = 0, follow = 0, settle = 0, even[2] { 1, 1 }, evenGoal[2] { 1, 1 };
    double shape[numShapes] { 1, 0, 0 }, inLevel[3] {}, wobble[3] {}, env[3] {}; int pos = 0, mask = 0, tick = 0, quiet = 0, sleepAfter = 0; bool first = true, wasIce = false;
    std::vector<float> line[3]; RipplesFilter split[3], loop[3]; Settings want;
};
}
