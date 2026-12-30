// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Ornament.h"
#include <BinaryData.h>

namespace art
{
using P = juce::Point<float>; using juce::MathConstants;
static P at (P p, float a, float d) { return { p.x + std::cos (a) * d, p.y + std::sin (a) * d }; }

static void ribbon (juce::Path& out, const std::vector<P>& pts, const std::vector<float>& w, float shift = 0)
{
    const int n = (int) pts.size(); if (n < 2) return; std::vector<P> l, r;
    for (int i = 0; i < n; ++i) { const auto d = pts[(size_t) juce::jmin (n - 1, i + 1)] - pts[(size_t) juce::jmax (0, i - 1)]; const float a = std::atan2 (d.y, d.x) + MathConstants<float>::halfPi, h = w[(size_t) i] * .5f; const P c = pts[(size_t) i] + P (shift * h, shift * h); l.push_back (at (c, a, h)); r.push_back (at (c, a, -h)); }
    out.startNewSubPath (l[0]); for (int i = 1; i < n; ++i) out.lineTo (l[(size_t) i]); for (int i = n; --i >= 0;) out.lineTo (r[(size_t) i]); out.closeSubPath();
}
static void lay (Wire& k, const std::vector<P>& pts, const std::vector<float>& w)
{
    ribbon (k.body, pts, w); auto thin = w; for (auto& v : thin) v *= .34f; ribbon (k.shine, pts, thin, -.42f);
    float run = 0; for (size_t i = 1; i + 1 < pts.size(); ++i) { run += pts[i].getDistanceFrom (pts[i - 1]); if (w[i] > 1.3f && run > w[i] * 1.05f) { run = 0; const auto d = pts[i + 1] - pts[i - 1]; const float a = std::atan2 (d.y, d.x) + .95f; const P p = at (pts[i], a, w[i] * .5f), q = at (pts[i], a, -w[i] * .5f); k.twist.startNewSubPath (p); k.twist.lineTo (q); } }
}
// ---- leaves and scrolls
const Tone goldTone { juce::Colour (0xfffff0c2), juce::Colour (0xffe3b355), juce::Colour (0xff7a4710), juce::Colour (0xff221103) };
Tone enamel (juce::Colour c, bool lit) { const juce::Colour night (0xff1a0f33); return lit ? Tone { c.interpolatedWith (juce::Colours::white, .55f), c, c.interpolatedWith (night, .3f), night.interpolatedWith (c, .12f) } : Tone { c.interpolatedWith (night, .28f), c.interpolatedWith (night, .48f), c.interpolatedWith (night, .7f), night }; }

static float ballSize (float length) { return 1.4f + .058f * juce::jmin (length, 90.f) + .028f * juce::jmax (0.f, length - 90); }
static P bezier (P a, P b, P c, P d, float t) { const float u = 1 - t; return a * (u * u * u) + b * (3 * u * u * t) + c * (3 * u * t * t) + d * (t * t * t); }
static P normalAt (const std::vector<P>& c, float x) { const int n = (int) c.size() - 1, i = juce::jlimit (0, n - 1, (int) (x * (float) n)); const P d = c[(size_t) i + 1] - c[(size_t) i]; const float l = juce::jmax (1e-4f, d.getDistanceFromOrigin()); return { -d.y / l, d.x / l }; }
static P pointAt (const std::vector<P>& c, float x) { const float q = juce::jlimit (0.f, 1.f, x) * (float) (c.size() - 1); const size_t i = juce::jmin (c.size() - 2, (size_t) q); return c[i] + (c[i + 1] - c[i]) * (q - (float) i); }

void Motif::petal (P base, float dir, P end, float endDir, float head, float notch)
{
    const float len = base.getDistanceFrom (end); std::vector<P> c; const int m = 26; for (int i = 0; i <= m; ++i) c.push_back (bezier (base, at (base, dir, len * .5f), at (end, endDir, -len * .42f), end, (float) i / m));
    const auto half = [head] (float t) { const float swell = juce::jmin (1.f, t / .62f), s = std::pow (swell, 1.5f) * (2.2f - 1.2f * swell); return head * .5f * (.09f + .91f * s) * (t < .62f ? 1.f : std::pow (juce::jmax (0.f, 1 - std::pow ((t - .62f) / .38f, 1.75f)), .8f)); };
    const auto rim = [&] (float t, float side) { const float bite = side * notch > 0 ? 1 - .2f * std::exp (-std::pow ((t - .73f) / .04f, 2.f)) + .1f * std::exp (-std::pow ((t - .84f) / .06f, 2.f)) : 1; return pointAt (c, t) + normalAt (c, t) * (side * half (t) * bite); };
    Petal p; p.root = base; p.tip = end; const int n = 40; p.shape.startNewSubPath (rim (0, 1)); for (int i = 1; i <= n; ++i) p.shape.lineTo (rim ((float) i / n, 1)); for (int i = n; i >= 0; --i) p.shape.lineTo (rim ((float) i / n, -1)); p.shape.closeSubPath();
    for (int i = 4; i <= n; i += 3) for (float s : { -1.f, 1.f }) edge.push_back (rim ((float) i / n, s)); for (int i = 3; i <= m; i += 2) mass.push_back ({ c[(size_t) i], half ((float) i / m) * .9f });
    const int cuts = ! engraved ? 0 : juce::jlimit (2, 8, juce::roundToInt (head / 2.5f)); for (int k = 0; k < cuts; ++k)
    {
        const float u = cuts == 1 ? 0 : -.8f + 1.6f * (float) k / (float) (cuts - 1), reach = .52f + .24f * std::abs (u) + .1f * (float) ((k * 3) % 4) / 3.f, wide = .8f / (float) cuts; std::vector<P> l, r; for (int i = 0; i <= 14; ++i) { const float t = reach * (float) i / 14, h = half (t), o = wide * std::pow (1 - (float) i / 14, .8f); const P q = pointAt (c, t), e = normalAt (c, t); l.push_back (q + e * (h * (u + o))); r.push_back (q + e * (h * (u - o))); }
        p.cuts.startNewSubPath (l[0]); for (size_t i = 1; i < l.size(); ++i) p.cuts.lineTo (l[i]); for (size_t i = r.size(); i-- > 0;) p.cuts.lineTo (r[i]); p.cuts.closeSubPath();
    }
    petals.push_back (std::move (p));
}
void Motif::ribbon (const std::vector<P>& c, const std::vector<float>& w, float side, int cuts, float ball)
{
    Petal p; p.root = c.front(); p.tip = c.back(); const size_t n = c.size(); const auto rim = [&] (size_t i, float u) { return c[i] + normalAt (c, (float) i / (float) (n - 1)) * (u * w[i] * .5f); };
    p.shape.setUsingNonZeroWinding (true); p.shape.startNewSubPath (rim (0, 1)); for (size_t i = 1; i < n; ++i) p.shape.lineTo (rim (i, 1)); for (size_t i = n; i-- > 0;) p.shape.lineTo (rim (i, -1)); p.shape.closeSubPath();
    for (size_t i = 3; i < n; i += 3) { for (float s : { -1.f, 1.f }) edge.push_back (rim (i, s)); mass.push_back ({ c[i], w[i] * .5f + .5f }); }
    for (int k = 0; engraved && k < cuts; ++k) { const float u = side * (.74f - (cuts > 3 ? .36f : .46f) * (float) k), wide = cuts > 3 ? .13f : .17f; const size_t from = (size_t) ((float) n * (.05f + .05f * (float) k)), to = (size_t) ((float) n * (.86f - .16f * (float) k)); std::vector<P> l, r; for (size_t i = from; i < to; ++i) { const float o = wide * std::sin (MathConstants<float>::pi * std::pow ((float) (i - from) / (float) (to - from), .7f)); l.push_back (rim (i, u + o)); r.push_back (rim (i, u - o)); } if (l.size() < 3) continue; p.cuts.startNewSubPath (l[0]); for (size_t i = 1; i < l.size(); ++i) p.cuts.lineTo (l[i]); for (size_t i = r.size(); i-- > 0;) p.cuts.lineTo (r[i]); p.cuts.closeSubPath(); }
    if (ball > 0) { const auto b = juce::Rectangle<float> (ball * 2, ball * 2).withCentre (c.back()); juce::Path knob; knob.addEllipse (b); p.shape.addPath (knob); mass.push_back ({ c.back(), ball }); for (int i = 0; i < 8; ++i) edge.push_back (at (c.back(), (float) i * .785f, ball)); }
    petals.push_back (std::move (p));
}
static P walk (const Motif::Seed& s, int i, int n, float& h, P p) { const float t = (float) i / (float) n; h = s.angle + s.turn * (s.kind == Motif::leaf ? .3f * t + .7f * t * t : -.16f * std::sin (t * 3.1f) + std::pow (t, 1.75f)); return at (p, h, s.length / (float) n); }
Motif::Motif (const Seed& s, bool engrave) : seed (s), engraved (engrave)
{
    const float L = s.length, way = s.turn < 0 ? -1.f : 1.f; const int n = 60; std::vector<P> c { s.from }; std::vector<float> a { s.angle }; P p = s.from;
    for (int i = 1; i <= n; ++i) { float h; p = walk (s, i, n, h, p); c.push_back (p); a.push_back (h); }
    const auto heading = [&] (float t) { return a[(size_t) juce::jlimit (0, n, (int) (t * n))]; }; for (int i = 4; i < n * (s.kind == leaf ? 5 : 7) / 10; i += 3) spine.push_back ({ c[(size_t) i], a[(size_t) i] });
    if (s.kind == scroll) { std::vector<float> w; for (int i = 0; i <= n; ++i) { const float t = (float) i / n; w.push_back (1.4f + L * .062f * std::pow (t, .85f)); } const float knob = ballSize (L);
        if (L > 78) for (float t : { .52f, .4f, .28f, .16f }) { const float t1 = t + .15f, size = .75f + .5f * std::sin (t * 5); const P end = at (pointAt (c, t1), heading (t1) - way * MathConstants<float>::halfPi, L * .1f * size + 3); petal (pointAt (c, t), heading (t), end, heading (t1) - way * .75f, L * .068f * size + 2, -way); }   // large ones carry petals along their backs
        ribbon (c, w, way, L > 150 ? 4 : L > 60 ? 3 : 1, knob); }
    else
    {
        const int pairs = L > 84 ? 4 : 3; petal (pointAt (c, .5f), heading (.5f), at (c.back(), heading (1) + way * .3f, L * .08f), heading (1) + way * 1.15f, L * .125f, way);
        for (int k = pairs; --k >= 0;) for (float side : { way, -way })      // from the tip back to the root, each pair over the one beyond it
        {
            const float f = (float) k / (float) pairs, inner = side == way ? .74f : 1.f, long_ = k % 2 == 0 ? 1.f : .84f, t0 = .01f + .5f * f, t1 = juce::jmin (1.f, t0 + (.36f + .05f * inner) * long_), swell = std::sin (MathConstants<float>::pi * (.34f + .42f * f)), out = L * .3f * swell * inner * long_, dir = heading (t0) + side * .06f, turned = heading (t1) + side * (.98f - .42f * f);
            const P end = at (pointAt (c, t1), heading (t1) + side * MathConstants<float>::halfPi, out); petal (pointAt (c, t0), dir, end, turned, L * (.128f + .03f * swell) * (.86f + .14f * inner), side);
        }
        std::vector<P> stem; std::vector<float> w; for (int i = 0; i <= n * 7 / 10; ++i) { stem.push_back (c[(size_t) i]); w.push_back (L * .046f * (1 - (float) i / (n * .72f)) * juce::jmin (1.f, .15f + (float) i / 9.f) + .4f); } ribbon (stem, w, way, 1, 0);
    }
    bounds = petals[0].shape.getBounds(); for (auto& q : petals) bounds = bounds.getUnion (q.shape.getBounds());
}
Motif::Seed Motif::mirrored (float x) const { return { seed.kind, { 2 * x - seed.from.x, seed.from.y }, MathConstants<float>::pi - seed.angle, seed.length, -seed.turn }; }
void Motif::paint (juce::Graphics& g, const Tone& t) const
{
    juce::Path all; all.setUsingNonZeroWinding (true); for (auto& p : petals) all.addPath (p.shape); g.setColour (juce::Colours::black.withAlpha (.5f)); for (auto& p : petals) g.fillPath (p.shape, juce::AffineTransform::translation (1.2f, 2.f));
    for (auto& p : petals)
    {
        if (seed.kind == scroll && &p == &petals.back()) { const auto b = p.shape.getBounds(); juce::ColourGradient m (t.tip, b.getX(), b.getY(), t.root.interpolatedWith (t.middle, .5f), b.getRight(), b.getBottom(), false); m.addColour (.5, t.middle); g.setGradientFill (m); }
        else { juce::ColourGradient m (t.root, p.root.x, p.root.y, t.tip, p.tip.x, p.tip.y, false); m.addColour (.55, t.middle); g.setGradientFill (m); }
        g.fillPath (p.shape); g.setColour (t.cut.withAlpha (.88f)); g.fillPath (p.cuts); g.setColour (t.cut); g.strokePath (p.shape, juce::PathStrokeType (.8f, juce::PathStrokeType::curved));
    }
    if (seed.kind == scroll) { const auto c = petals.back().tip; const float r = ballSize (seed.length); juce::ColourGradient m (t.tip, c.x - r * .35f, c.y - r * .4f, t.middle, c.x + r, c.y + r, true); g.setGradientFill (m); g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c)); }
}

void Garden::mark (P p, float r, char what) { const int k = (int) std::ceil (r / cell), cx = (int) (p.x / cell), cy = (int) (p.y / cell); for (int y = juce::jmax (0, cy - k); y <= juce::jmin (rows - 1, cy + k); ++y) for (int x = juce::jmax (0, cx - k); x <= juce::jmin (cols - 1, cx + k); ++x) if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= k * k) { auto& t = taken[(size_t) (y * cols + x)]; if (t != 1) t = what; } }
void Garden::keepOut (P c, float r) { mark (c, r, 1); }
void Garden::keepOut (juce::Rectangle<float> r) { for (int y = juce::jmax (0, (int) (r.getY() / cell)); y <= juce::jmin (rows - 1, (int) (r.getBottom() / cell)); ++y) for (int x = juce::jmax (0, (int) (r.getX() / cell)); x <= juce::jmin (cols - 1, (int) (r.getRight() / cell)); ++x) taken[(size_t) (y * cols + x)] = 1; }
bool Garden::place (const Motif::Seed& s, float overlap)
{
    { P p = s.from; float h; for (int i = 1; i <= 16; ++i) { p = walk (s, i, 16, h, p); const char t = look (p); if (t == 1 || (t == 2 && i > 5 && overlap < .1f)) return false; } if (look (p) == 2) return false; }   // most don't fit, and this finds out quickly
    Motif m (s, false); int hits = 0, count = 0; const float near = s.length * .2f + 5;
    for (auto& p : m.edge) { const char t = look (p); if (t == 1) return false; if (p.getDistanceFrom (s.from) < near) continue; ++count; hits += t == 2; }
    if ((float) hits > overlap * (float) count) return false; for (auto& [p, r] : m.mass) mark (p, r, 2); motifs.push_back (Motif (s)); return true;
}
bool Garden::plant (const Motif::Seed& s) { for (float k = 1; k > .4f; k *= .9f) for (float bend : { 0.f, .2f, -.2f, .45f, -.45f, .75f, -.75f }) for (float t : { 1.f, .75f, -1.f }) { auto q = s; q.length *= k; q.angle += bend; q.turn *= t; if (place (q, .1f)) return true; } return false; }
void Garden::fill (Motif::Kind kind, float length, int attempts, float overlap)
{
    for (int i = 0; i < attempts && ! motifs.empty(); ++i)
    {
        const auto& host = motifs[(size_t) rnd.nextInt ((int) motifs.size())]; const auto [p, a] = host.spine[(size_t) rnd.nextInt ((int) host.spine.size())]; const float side = rnd.nextBool() ? 1.f : -1.f, open = .35f + .75f * rnd.nextFloat();
        place ({ kind, p, a + side * open, length * (.88f + .24f * rnd.nextFloat()), (rnd.nextFloat() < .7f ? side : -side) * (kind == Motif::leaf ? .7f + 1.1f * rnd.nextFloat() : 4.6f + 1.2f * rnd.nextFloat()) }, overlap);
    }
}
void Wire::curl (P from, float angle, float length, float turn, float thick, int depth, float sway)
{
    const int n = juce::jmax (24, (int) (length / 1.5f)); std::vector<P> pts { from }; std::vector<float> w { thick }; std::vector<float> heads { angle }; P p = from;
    const float step = length / (float) n, wind = MathConstants<float>::twoPi * 1.45f;
    for (int i = 1; i <= n; ++i) { const float t = (float) i / (float) n; const float a = angle + turn * (-sway * std::sin (t * 2.6f) * (1 - t) + wind * std::pow (t, 3.1f)); p = at (p, a, step); pts.push_back (p); heads.push_back (a); w.push_back (thick * (1 - .62f * t)); }
    lay (*this, pts, w); grain (p, thick * .78f);
    if (depth <= 0) return;
    static const float where[] = { .16f, .33f, .5f }; for (int c = 0; c < 3; ++c)
    {
        const size_t i = (size_t) (where[c] * (float) n); const float side = (c % 2 == 0 ? -turn : turn);
        curl (pts[i], heads[i] + side * .42f, length * (.56f - .07f * (float) c), side, thick * .7f, depth - 1, .25f); if (depth > 1 || c == 0) leaf (pts[i], heads[i] - side * .75f, thick * 4.2f);
    }
}
void Wire::line (const juce::Path& path, float thick)
{
    juce::PathFlatteningIterator it (path, {}, .2f); std::vector<P> pts; std::vector<float> w; const auto flush = [&] { if (pts.size() > 1) lay (*this, pts, w); pts.clear(); w.clear(); };
    while (it.next()) { if (pts.empty() || pts.back().getDistanceFrom ({ it.x1, it.y1 }) > .01f) { flush(); pts.push_back ({ it.x1, it.y1 }); w.push_back (thick); } const P a (it.x1, it.y1), b (it.x2, it.y2); const int k = juce::jmax (1, (int) (a.getDistanceFrom (b) / 2)); for (int i = 1; i <= k; ++i) { pts.push_back (a + (b - a) * ((float) i / (float) k)); w.push_back (thick); } }
    flush();
}
void Wire::leaf (P p, float angle, float size)
{
    juce::Path l; const P tip = at (p, angle, size), a = at (p, angle - .65f, size * .62f), b = at (p, angle + .65f, size * .62f); l.startNewSubPath (p); l.quadraticTo (a, tip); l.quadraticTo (b, p); l.closeSubPath();
    juce::Path o; juce::PathStrokeType (juce::jmax (.7f, size * .09f)).createStrokedPath (o, l); body.addPath (o); grain (at (p, angle, size * .5f), size * .1f);
}
void Wire::add (const Wire& o, const juce::AffineTransform& t) { body.addPath (o.body, t); shine.addPath (o.shine, t); twist.addPath (o.twist, t); for (auto& g : o.grains) grains.push_back (juce::Rectangle<float> (g.getWidth(), g.getHeight()).withCentre (g.getCentre().transformedBy (t))); }
void drawGrain (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black.withAlpha (.45f)); g.fillEllipse (r.translated (r.getWidth() * .12f, r.getHeight() * .22f).expanded (.4f));
    g.setGradientFill (juce::ColourGradient (paleGold, r.getX() + r.getWidth() * .32f, r.getY() + r.getHeight() * .28f, darkGold, r.getRight(), r.getBottom(), true)); g.fillEllipse (r);
}
void Wire::paintGold (juce::Graphics& g) const
{
    const auto b = body.getBounds(); g.setColour (juce::Colours::black.withAlpha (.55f)); g.fillPath (body, juce::AffineTransform::translation (1.1f, 1.9f));
    juce::ColourGradient metal (juce::Colour (0xfff7d98a), b.getX(), b.getY(), juce::Colour (0xffb07a2a), b.getRight(), b.getBottom(), false); metal.addColour (.28, gold); metal.addColour (.5, juce::Colour (0xffc48a35)); metal.addColour (.72, juce::Colour (0xffebc46c));
    g.setGradientFill (metal); g.fillPath (body); g.setColour (darkGold.withAlpha (.8f)); g.strokePath (twist, juce::PathStrokeType (.65f)); g.setColour (paleGold.withAlpha (.85f)); g.fillPath (shine); for (auto& r : grains) drawGrain (g, r);
}
void neonStroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float t, float level)
{
    static const float grow[] = { 9, 5.6f, 3.3f, 1.9f }, a[] = { .035f, .07f, .13f, .26f }; for (int i = 0; i < 4; ++i) { g.setColour (c.withAlpha (a[i] * level)); g.strokePath (p, juce::PathStrokeType (t * grow[i], juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    g.setColour (c.interpolatedWith (juce::Colours::white, .08f + .22f * level).withAlpha (juce::jmin (1.f, .45f + .55f * level))); g.strokePath (p, juce::PathStrokeType (t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void Wire::paintNeon (juce::Graphics& g, juce::Colour c, float level) const
{
    static const float grow[] = { 11, 6.5f, 3 }, a[] = { .05f, .09f, .16f }; for (int i = 0; i < 3; ++i) { g.setColour (c.withAlpha (a[i] * level)); g.strokePath (body, juce::PathStrokeType (grow[i], juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    g.setColour (c.interpolatedWith (juce::Colours::white, .15f + .6f * level).withAlpha (juce::jmin (1.f, .3f + .7f * level))); g.fillPath (body); for (auto& r : grains) g.fillEllipse (r);
}

// ---- marble
static float hash (int x, int y, int s) { auto h = (juce::uint32) (x * 374761393 + y * 668265263 + s * 974634777); h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.f; }
static float noise (float x, float y, int s) { const int ix = (int) std::floor (x), iy = (int) std::floor (y); float fx = x - (float) ix, fy = y - (float) iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); const float a = hash (ix, iy, s), b = hash (ix + 1, iy, s), c = hash (ix, iy + 1, s), d = hash (ix + 1, iy + 1, s); return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy; }
static float cloud (float x, float y, int s) { float v = 0, k = .5f; for (int i = 0; i < 5; ++i) { v += k * noise (x, y, s + i); x = x * 2.03f + 3.1f; y = y * 2.03f + 1.7f; k *= .5f; } return v; }
static float swirl (float x, float y, int s) { return noise (x, y, s) * .62f + noise (x * 2.1f + 3, y * 2.1f + 1, s + 1) * .27f + noise (x * 4.3f, y * 4.3f, s + 2) * .11f; }
static Marble makeMarble (int size, int seed, bool black)
{
    Marble m { juce::Image (juce::Image::ARGB, size, size, true), juce::Image (juce::Image::ARGB, size, size, true) }; juce::Image::BitmapData st (m.stone, juce::Image::BitmapData::writeOnly), ve (m.veins, juce::Image::BitmapData::writeOnly);
    const float tilt = hash (seed, 3, 9) * 6.28f, ca = std::cos (tilt), sa = std::sin (tilt), o1 = hash (seed, 1, 1) * 6, o2 = hash (seed, 2, 5) * 6, o3 = hash (seed, 5, 2) * 6;
    for (int j = 0; j < size; ++j) for (int i = 0; i < size; ++i)
    {
        const float x = ((float) i / (float) size) * 2.f + 10, y = ((float) j / (float) size) * 2.f + 10, u = (x - 11) * ca + (y - 11) * sa, w = (x - 11) * -sa + (y - 11) * ca, w1 = swirl (x * 1.3f, y * 1.3f, seed) - .5f, w2 = swirl (x * 1.6f + 9, y * 1.6f, seed + 20) - .5f, fray = cloud (x * 5, y * 5, seed + 50) - .5f;
        const auto vein = [] (float phase, float width) { const float d = std::abs (std::sin (phase)) / width; return 1 / (1 + d * d * d); };          // long streaks that wander
        const float grey = vein (u * 1.7f + w1 * 4.2f + fray * .35f + o1, .05f + .16f * juce::jmax (0.f, w2 + .3f)), side = vein (u * 1.1f + w * .9f + w2 * 4.6f + fray * .4f + o2, .035f), rich = vein (w * .8f + u * .8f + w1 * 5 + fray * .3f + o2 + 1.4f, .02f);
        const float phase = u * 1.25f - w * .35f + w2 * 3.8f + w1 * 1.2f + fray * .3f + o3, core = vein (phase, .05f), halo = vein (phase, .2f), haze = juce::jlimit (0.f, 1.f, .5f + w1 * 1.5f + fray * .5f);
        juce::Colour c; if (black) c = juce::Colour::fromFloatRGBA (.06f + .07f * haze, .05f + .055f * haze, .1f + .12f * haze, 1).interpolatedWith (juce::Colour (0xffd8d0ee), juce::jlimit (0.f, 1.f, side * .55f + rich * .3f));
        else c = juce::Colour (0xfffaf7f1).interpolatedWith (juce::Colour (0xffcdc9d3), haze * .7f).interpolatedWith (juce::Colour (0xff77728a), juce::jlimit (0.f, 1.f, grey * .6f + side * .45f)).interpolatedWith (juce::Colour (0xffc48c34), juce::jlimit (0.f, 1.f, rich * .85f));
        st.setPixelColour (i, j, c); ve.setPixelColour (i, j, juce::Colours::white.withAlpha (juce::jlimit (0.f, 1.f, core * .85f + halo * .3f)));
    }
    return m;
}
static Shelf* shelf = nullptr; Shelf::Shelf() : title (juce::Typeface::createSystemTypefaceFor (BinaryData::CinzelDecorativeBold_ttf, BinaryData::CinzelDecorativeBold_ttfSize)), text (juce::Typeface::createSystemTypefaceFor (BinaryData::MarcellusRegular_ttf, BinaryData::MarcellusRegular_ttfSize)) { shelf = this; } Shelf::~Shelf() { shelf = nullptr; }
const Marble& marbleFor (int seed, bool black) { auto& made = shelf->marbles; auto it = made.find (seed); if (it == made.end()) it = made.emplace (seed, makeMarble (240, seed, black)).first; return it->second; }
juce::Path scalloped (juce::Rectangle<float> r, float k)
{
    juce::Path p; const float x = r.getX(), y = r.getY(), X = r.getRight(), Y = r.getBottom(), c = k * .55f; p.startNewSubPath (x + k, y); p.lineTo (X - k, y);
    p.cubicTo (X - k, y + c, X - c, y + k, X, y + k); p.lineTo (X, Y - k); p.cubicTo (X - c, Y - k, X - k, Y - c, X - k, Y); p.lineTo (x + k, Y); p.cubicTo (x + k, Y - c, x + c, Y - k, x, Y - k); p.lineTo (x, y + k); p.cubicTo (x + c, y + k, x + k, y + c, x + k, y); p.closeSubPath(); return p;
}
juce::Font title (float h) { return juce::Font (juce::FontOptions (shelf->title).withHeight (h)); }
juce::Font text (float h) { return juce::Font (juce::FontOptions (shelf->text).withHeight (h)); }
}
