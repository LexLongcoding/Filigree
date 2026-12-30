// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks the plug-in without a host and takes screenshots: FiligreeTests [output folder]
#include "../Source/PluginEditor.h"
#include <iostream>
static int fails = 0; static void check (bool ok, const juce::String& s) { std::cout << (ok ? "ok    " : "FAIL  ") << s << std::endl; fails += ! ok; }
static void set (FiligreeProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float play (FiligreeProcessor& p, float level, int blocks, int ch = 2, int size = 512)
{ static int t = 0; juce::AudioBuffer<float> b (ch, size); juce::MidiBuffer m; float top = 0; for (int k = 0; k < blocks; ++k) { for (int i = 0; i < size; ++i, ++t) { const float x = (float) (t % 24000) / 48000.f, v = level * std::exp (-x * 6) * (std::sin (x * 1382) + .5f * std::sin (x * 4147) + .3f * std::sin (x * 13823)); for (int c = 0; c < ch; ++c) b.setSample (c, i, v); } p.processBlock (b, m); top = juce::jmax (top, b.getMagnitude (0, size)); } return top; }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String (argv[1]) == "--motifs") {   // a sheet of the ornaments, for working on them
        juce::Image im (juce::Image::RGB, 1200, 620, true); { juce::Graphics g (im); g.fillAll (art::ink); g.addTransform (juce::AffineTransform::scale (2)); using M = art::Motif; M ({ M::leaf, { 30, 250 }, -1.f, 230, 1.5f }).paint (g, art::goldTone); M ({ M::scroll, { 300, 280 }, -1.2f, 260, 5.f }).paint (g, art::goldTone); M ({ M::leaf, { 420, 130 }, -.6f, 100, 1.2f }).paint (g, art::enamel (art::magenta, true)); M ({ M::leaf, { 420, 240 }, -.6f, 60, -1.2f }).paint (g, art::enamel (art::cyan, false)); M ({ M::leaf, { 500, 280 }, -.6f, 40, 1 }).paint (g, art::goldTone); } auto f = juce::File::getCurrentWorkingDirectory().getChildFile ("motifs.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); return 0; }
    FiligreeProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); check (p.getLatencySamples() == 0, "no latency");
    for (int i = 0; i < FiligreeProcessor::numPresets(); ++i) { p.loadPreset (i); p.reset(); const float top = play (p, .4f, 700); check (std::isfinite (top) && top > .1f && top < 1.4f, "preset " + FiligreeProcessor::presetName (i) + " (peak " + juce::String (top, 2) + ")"); }
    p.loadPreset (4); set (p, "center", 1234); set (p, "low", -48); set (p, "direction", 1); juce::MemoryBlock st; p.getStateInformation (st); { FiligreeProcessor q; q.setStateInformation (st.getData(), (int) st.getSize()); bool same = q.currentPreset() == 4; for (auto* a : p.getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (a)) same &= std::abs (r->getValue() - q.apvts.getParameter (r->paramID)->getValue()) < 1e-3f; check (same, "settings are saved with the project"); }
    for (auto [id, txt, want] : { std::tuple<const char*, const char*, float> { "time", "1.5 s", 1500 }, { "time", "250", 250 }, { "time", "90 ms", 90 }, { "center", "2k", 2000 }, { "low", "off", -48 }, { "mix", "35 %", 35 } }) { auto* q = p.apvts.getParameter (id); check (std::abs (q->convertFrom0to1 (q->getValueForText (txt)) - want) < want * .01f + .6f, juce::String ("typing \"") + txt + "\" for " + id); }
    for (int n : { 1, 33, 4096 }) for (int ch : { 1, 2 }) { FiligreeProcessor q; q.setPlayConfigDetails (ch, ch, 44100, n); q.prepareToPlay (44100, n); check (std::isfinite (play (q, .5f, 60, ch, n)), "blocks of " + juce::String (n) + (ch == 1 ? ", mono" : ", stereo")); }
    { const auto opened = juce::Time::getMillisecondCounterHiRes(); FiligreeEditor e (p); std::cout << "      opening the window: " << juce::Time::getMillisecondCounterHiRes() - opened << " ms" << std::endl; juce::Image im (juce::Image::RGB, e.getWidth(), e.getHeight(), true); { juce::Graphics g (im); e.paintEntireComponent (g, true); } const auto t = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) { juce::Graphics g (im); g.reduceClipRegion (290, 108, 420, 226); e.paintEntireComponent (g, true); } std::cout << "      drawing the display: " << (juce::Time::getMillisecondCounterHiRes() - t) / 20 << " ms" << std::endl; }
    if (argc > 1)
    {
        const auto out = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]); out.createDirectory(); const auto save = [&] (const juce::Image& im, const char* n) { auto f = out.getChildFile (n); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); };
        const auto shot = [&] (const char* n, int preset, float level, float scale) { p.loadPreset (preset); p.reset(); p.uiScale = scale; FiligreeEditor e (p); for (int i = 0; i < 60; ++i) { play (p, level, 3); e.refresh(); } save (e.createComponentSnapshot (e.getLocalBounds(), true, 1.f), n); };
        shot ("idle.png", 0, 0, 1.f); shot ("main.png", 0, .6f, 1.5f); shot ("descending.png", 5, .6f, 1.5f); set (p, "bypass", 1); shot ("off.png", 0, 0, 1.f); set (p, "bypass", 0);
        { juce::Image im (juce::Image::ARGB, 512, 512, true); juce::Graphics g (im); juce::Path r; r.addRoundedRectangle (16, 16, 480, 480, 104); g.reduceClipRegion (r); g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a1a6e), 256, 160, juce::Colour (0xff080510), 256, 560, true)); g.fillAll(); using M = art::Motif; for (int i = 0; i < 3; ++i) { const float a = (float) i * 2.0944f - 1.75f; const juce::Point<float> c (256, 262); M ({ M::scroll, c, a + .75f, 330, -4.7f }).paint (g, art::goldTone); M ({ M::leaf, c, a - .1f, 215, .9f }).paint (g, i == 0 ? art::goldTone : art::enamel (art::band (i == 1 ? 0 : 1), true)); } art::drawGrain (g, { 228, 234, 56, 56 }); save (im, "icon.png"); }
    }
    std::cout << (fails ? "FAILED" : "All good") << std::endl; return fails;
}
