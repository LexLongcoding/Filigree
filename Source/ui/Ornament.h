// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// All the artwork is drawn in code: engraved acanthus scrolls, twisted gold wire, veined marble, and soft light.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

namespace art
{
inline const juce::Colour gold { 0xffe2b65a }, paleGold { 0xfffff0bf }, darkGold { 0xff6d4513 }, ink { 0xff0b0716 }, ivory { 0xfff6ead0 };
inline const juce::Colour magenta { 0xffff97c1 }, cyan { 0xff8ed8f5 }, lime { 0xffa6e8b0 }, violet { 0xffbfa6f7 }, amber { 0xffffc48e };   // rose, powder blue, mint, lavender, peach
inline juce::Colour band (int b) { return b == 0 ? magenta : b == 1 ? cyan : lime; }

// A bundle of wire: ribbons that taper, plus the little granules that finish them off
struct Wire
{
    juce::Path body, shine, twist; std::vector<juce::Rectangle<float>> grains;
    // A stem that starts at an angle, sways, and winds up into a spiral, with smaller curls growing from it
    void curl (juce::Point<float> from, float angle, float length, float turn, float thick, int depth, float sway = .5f);
    void line (const juce::Path&, float thick);        // plain wire along any path
    void leaf (juce::Point<float> at, float angle, float size);
    void grain (juce::Point<float> at, float r) { grains.push_back (juce::Rectangle<float> (r * 2, r * 2).withCentre (at)); }
    void add (const Wire&, const juce::AffineTransform&);
    void paintGold (juce::Graphics&) const;
    void paintNeon (juce::Graphics&, juce::Colour, float level) const;
};
// The two motifs of baroque scrollwork, shaded the way an engraver does it: cuts that are wide and dark where a petal starts
// and run out to nothing, so that its tip stays bright.
//   leaf    an acanthus: broad petals that overlap along both sides of a bending spine
//   scroll  a smooth C-scroll that thickens as it winds in and ends in a ball
struct Tone { juce::Colour tip, middle, root, cut; };
extern const Tone goldTone; Tone enamel (juce::Colour, bool lit);
struct Motif
{
    enum Kind { leaf, scroll }; struct Seed { Kind kind; juce::Point<float> from; float angle, length, turn; };       // turn: which way it bends, and how much
    explicit Motif (const Seed&, bool engrave = true); void paint (juce::Graphics&, const Tone&) const; Seed mirrored (float axis) const;
    struct Petal { juce::Path shape, cuts; juce::Point<float> root, tip; }; std::vector<Petal> petals;     // back to front
    std::vector<juce::Point<float>> edge; std::vector<std::pair<juce::Point<float>, float>> mass, spine;   // its outline, the space it fills, and where others can grow from (with the direction)
    juce::Rectangle<float> bounds; Seed seed;
private:
    bool engraved;
    void petal (juce::Point<float> base, float direction, juce::Point<float> end, float endDirection, float head, float notch);
    void ribbon (const std::vector<juce::Point<float>>&, const std::vector<float>& widths, float side, int cuts, float ball);
};

// Fits motifs into the free space around the controls, large ones first. Neighbours may overlap a little; controls stay clear.
class Garden
{
public:
    Garden (float width, float height, juce::int64 seed) : cols ((int) (width / cell) + 1), rows ((int) (height / cell) + 1), taken ((size_t) (cols * rows), 0), rnd (seed) {}
    void keepOut (juce::Rectangle<float>); void keepOut (juce::Point<float>, float radius); bool plant (const Motif::Seed&); void fill (Motif::Kind, float length, int attempts, float overlap); std::vector<Motif> motifs;
private:
    static constexpr float cell = 2.f; int cols, rows; std::vector<char> taken; juce::Random rnd; bool place (const Motif::Seed&, float overlap); char look (juce::Point<float> p) const { const int x = (int) (p.x / cell), y = (int) (p.y / cell); return p.x < 0 || p.y < 0 || x >= cols || y >= rows ? (char) 1 : taken[(size_t) (y * cols + x)]; } void mark (juce::Point<float>, float r, char what);
};
void neonStroke (juce::Graphics&, const juce::Path&, juce::Colour, float thick, float level);
void drawGrain (juce::Graphics&, juce::Rectangle<float>);

// Marble faces. The veins come separately so that they can light up.
struct Marble { juce::Image stone, veins; };
// Fonts and stones, made once and shared by every window. They go with the last window, not when the host unloads the
// plug-in, which is too late for them on Windows. Hold it with a juce::SharedResourcePointer.
struct Shelf { Shelf(); ~Shelf(); juce::Typeface::Ptr title, text; std::map<int, Marble> marbles; };
const Marble& marbleFor (int seed, bool black);

juce::Path scalloped (juce::Rectangle<float>, float bite);     // a frame with hollowed corners
juce::Font title (float h); juce::Font text (float h);
}
