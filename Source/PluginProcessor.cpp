// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;
static const double beats[] = { .25, 1.0 / 3, .5, .75, 2.0 / 3, 1, 1.5, 4.0 / 3, 2, 3, 4, 8 };
const juce::StringArray& FiligreeProcessor::divisions() { static const juce::StringArray d { "1/16", "1/8 T", "1/8", "1/8 D", "1/4 T", "1/4", "1/4 D", "1/2 T", "1/2", "1/2 D", "1 bar", "2 bars" }; return d; }

APVTS::ParameterLayout FiligreeProcessor::layout()
{
    APVTS::ParameterLayout l; using F = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>; using A = juce::AudioParameterFloatAttributes;
    const auto id = [] (const char* s) { return juce::ParameterID (s, 1); };
    const auto skew = [] (float lo, float hi, float mid) { R r (lo, hi); r.setSkewForCentre (mid); return r; };
    const auto percent = A().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; });
    const auto decibel = A().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return v <= -47.9f ? juce::String ("Off") : (v > .04f ? "+" : "") + juce::String (std::abs (v) < .05f ? 0.f : v, 1) + " dB"; }).withValueFromStringFunction ([] (const juce::String& s) { return s.trim().equalsIgnoreCase ("off") ? -48.f : s.getFloatValue(); });
    const auto millis = A().withLabel ("ms").withStringFromValueFunction ([] (float v, int) { return v >= 1000 ? juce::String (v * .001f, 2) + " s" : juce::String (juce::roundToInt (v)) + " ms"; }).withValueFromStringFunction ([] (const juce::String& s) { const auto t = s.trim().toLowerCase(); return t.getFloatValue() * (t.endsWith ("s") && ! t.endsWith ("ms") ? 1000.f : 1.f); });
    const auto hertz = A().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return v >= 1000 ? juce::String (v * .001f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; }).withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() * (s.containsIgnoreCase ("k") ? 1000.f : 1.f); });
    const auto slow = A().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " Hz"; });
    const auto octave = A().withLabel ("oct").withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " oct"; });
    const auto add = [&] (const char* i, const char* name, R range, float d, const A& a) { l.add (std::make_unique<F> (id (i), name, range, d, a)); };
    add ("time", "Time", skew (30, 4000, 500), 630, millis);
    l.add (std::make_unique<juce::AudioParameterBool> (id ("sync"), "Sync", false), std::make_unique<juce::AudioParameterChoice> (id ("division"), "Division", divisions(), 5));
    add ("feedback", "Feedback", R (0, 100), 55, percent);
    l.add (std::make_unique<juce::AudioParameterChoice> (id ("direction"), "Direction", juce::StringArray { "Ascending", "Descending" }, 0));
    add ("center", "Center", skew (150, 4000, 750), 750, hertz); add ("width", "Width", R (0, 100), 50, percent); add ("resonance", "Resonance", R (0, 100), 50, percent);
    l.add (std::make_unique<juce::AudioParameterChoice> (id ("shape"), "Filter", juce::StringArray { "Band 4-pole", "Band 2-pole", "Low 4-pole" }, 0));
    add ("sweep", "Sweep", R (0, 2), 0, octave); add ("rate", "Sweep Rate", skew (.02f, 8, .5f), .12f, slow); add ("spread", "Spread", R (0, 100), 60, percent); add ("mix", "Mix", R (0, 100), 40, percent);
    add ("output", "Output", R (-24, 12), 0, decibel); add ("low", "Low Level", skew (-48, 6, -9), 0, decibel); add ("mid", "Mid Level", skew (-48, 6, -9), 0, decibel); add ("high", "High Level", skew (-48, 6, -9), 0, decibel);
    l.add (std::make_unique<juce::AudioParameterBool> (id ("freeze"), "Freeze", false), std::make_unique<juce::AudioParameterBool> (id ("bypass"), "Bypass", false)); return l;
}

FiligreeProcessor::FiligreeProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo()).withOutput ("Output", juce::AudioChannelSet::stereo())), apvts (*this, nullptr, "FILIGREE", layout())
{
    folder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Filigree").getChildFile ("Presets");
    for (auto* p : getParameters()) if (auto* q = dynamic_cast<juce::AudioProcessorParameterWithID*> (p)) raw[q->paramID] = apvts.getRawParameterValue (q->paramID);
    time = raw["time"]; sync = raw["sync"]; division = raw["division"]; feedback = raw["feedback"]; direction = raw["direction"]; center = raw["center"]; width = raw["width"]; resonance = raw["resonance"]; shape = raw["shape"];
    sweep = raw["sweep"]; rate = raw["rate"]; spread = raw["spread"]; mix = raw["mix"]; output = raw["output"]; low = raw["low"]; mid = raw["mid"]; high = raw["high"]; freeze = raw["freeze"]; bypass = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("bypass"));
}
bool FiligreeProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{ const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet(), one = juce::AudioChannelSet::mono(), two = juce::AudioChannelSet::stereo(); return (out == two && (in == two || in == one)) || (out == one && in == one); }
void FiligreeProcessor::prepareToPlay (double sr, int) { engine.prepare (sr); }

void FiligreeProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(), ins = getTotalNumInputChannels(), outs = juce::jmin (2, b.getNumChannels()); if (n == 0 || outs == 0) return;
    if (auto* head = getPlayHead()) if (const auto at = head->getPosition()) if (const auto t = at->getBpm()) if (*t > 1) bpm = *t;
    filigree::Settings s; const auto pc = [] (const std::atomic<float>* v) { return v->load() * .01; }; const auto db = [] (const std::atomic<float>* v) { const float x = v->load(); return x <= -47.9f ? 0.0 : std::pow (10.0, x / 20); };
    s.time = time->load() * .001; if (*sync > .5f) { s.time = beats[juce::jlimit (0, 11, (int) *division)] * 60 / bpm.load(); while (s.time > filigree::Engine::maxTime) s.time *= .5; }
    s.feedback = pc (feedback); s.center = *center; s.width = pc (width); s.resonance = pc (resonance); s.sweep = *sweep; s.sweepRate = *rate; s.spread = pc (spread); s.mix = pc (mix); s.output = db (output);
    s.level[0] = db (low); s.level[1] = db (mid); s.level[2] = db (high); s.shape = juce::jlimit (0, 2, (int) *shape); s.descending = *direction > .5f; s.freeze = *freeze > .5f; s.bypass = bypass->get();
    if (switching.load() == 0) engine.set (s);   // half-way through a preset change, the old settings stay until all the new ones are there
    auto* l = b.getWritePointer (0); auto* r = outs > 1 ? b.getWritePointer (1) : nullptr;
    engine.process (l, ins > 1 && r != nullptr ? r : nullptr, l, r, n); tail = engine.tail(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
}

// ---- presets: only what differs from the defaults
struct Factory { const char* name; std::initializer_list<std::pair<const char*, float>> set; };
static const Factory factory[] = {
    { "Filigree", {} },
    { "Rising Lace", { { "time", 480 }, { "feedback", 62 }, { "resonance", 60 }, { "width", 65 }, { "spread", 80 } } },
    { "Falling Petals", { { "time", 760 }, { "direction", 1 }, { "feedback", 58 }, { "resonance", 55 }, { "sweep", .3f }, { "rate", .2f } } },
    { "Triplet Gallop", { { "sync", 1 }, { "division", 5 }, { "feedback", 45 }, { "resonance", 35 }, { "mix", 45 } } },
    { "Dotted Arcade", { { "sync", 1 }, { "division", 6 }, { "feedback", 60 }, { "resonance", 62 }, { "width", 70 }, { "spread", 100 } } },
    { "Cathedral Glass", { { "time", 1050 }, { "direction", 1 }, { "feedback", 85 }, { "resonance", 68 }, { "sweep", .8f }, { "rate", .12f }, { "mix", 55 }, { "width", 70 }, { "spread", 90 } } },
    { "Velvet Underlay", { { "time", 540 }, { "shape", 2 }, { "feedback", 50 }, { "resonance", 30 }, { "center", 520 }, { "high", -9 }, { "mix", 35 } } },
    { "Music Box", { { "time", 330 }, { "center", 1900 }, { "feedback", 72 }, { "resonance", 74 }, { "width", 35 }, { "low", -5 }, { "spread", 100 } } },
    { "Slow Tide", { { "time", 1600 }, { "shape", 1 }, { "feedback", 70 }, { "sweep", 1.2f }, { "rate", .07f }, { "resonance", 45 }, { "mix", 50 } } },
    { "Chatter", { { "time", 96 }, { "feedback", 66 }, { "resonance", 58 }, { "sweep", .9f }, { "rate", 2.4f }, { "width", 55 }, { "mix", 45 } } },
    { "Bass Heirloom", { { "sync", 1 }, { "division", 5 }, { "center", 420 }, { "low", -12 }, { "resonance", 42 }, { "feedback", 40 }, { "mix", 30 } } },
    { "Singing Wires", { { "time", 900 }, { "resonance", 90 }, { "feedback", 60 }, { "sweep", .15f }, { "rate", .1f }, { "output", -3 }, { "mix", 45 }, { "spread", 85 } } },
};
juce::StringArray FiligreeProcessor::factoryPresets() { juce::StringArray a; for (auto& f : factory) a.add (f.name); return a; }
juce::StringArray FiligreeProcessor::myPresets() const { juce::StringArray a; for (auto& f : folder.findChildFiles (juce::File::findFiles, false, "*.filigree")) a.add (f.getFileNameWithoutExtension()); a.sortNatural(); return a; }
juce::String FiligreeProcessor::tidy (const juce::String& name) { auto n = juce::File::createLegalFileName (name).trim(); while (n.startsWithChar ('.')) n = n.substring (1).trim(); return n.substring (0, 40).trim(); }
void FiligreeProcessor::apply (const std::map<juce::String, float>& v, const Preset& p)
{
    ++switching; std::vector<std::pair<juce::RangedAudioParameter*, float>> todo;
    for (auto* a : getParameters()) if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (a)) { if (q->paramID == "bypass" || q->paramID == "freeze") continue; const auto it = v.find (q->paramID); const float to = it == v.end() ? q->getDefaultValue() : q->convertTo0to1 (it->second); if (std::abs (to - q->getValue()) > 1e-6f) todo.push_back ({ q, to }); }
    for (auto& [q, to] : todo) q->beginChangeGesture(); for (auto& [q, to] : todo) q->setValueNotifyingHost (to); for (auto& [q, to] : todo) q->endChangeGesture();    // one gesture, so the host records them together
    { const juce::ScopedLock l (naming); preset = p; } --switching;
}
bool FiligreeProcessor::load (const Preset& p)
{
    std::map<juce::String, float> v; if (! p.mine) { for (auto& f : factory) if (p.name == f.name) { for (auto& [k, x] : f.set) v[k] = x; apply (v, p); return true; } return false; }
    const auto x = juce::parseXML (fileFor (p.name)); if (x == nullptr || ! x->hasTagName ("FILIGREE_PRESET")) return false;
    for (auto* e : x->getChildWithTagNameIterator ("SET")) { const auto n = e->getStringAttribute ("id"); const double d = e->getDoubleAttribute ("value"); if (auto* q = apvts.getParameter (n); q != nullptr && std::isfinite (d)) v[n] = (float) juce::jlimit ((double) q->getNormalisableRange().start, (double) q->getNormalisableRange().end, d); } apply (v, p); return true;
}
bool FiligreeProcessor::save (const juce::String& wanted)
{
    const auto name = tidy (wanted); if (name.isEmpty() || ! folder.createDirectory()) return false; juce::XmlElement x ("FILIGREE_PRESET"); x.setAttribute ("name", name); x.setAttribute ("version", FG_VERSION_STRING);
    for (auto* a : getParameters()) if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (a)) if (q->paramID != "bypass" && q->paramID != "freeze") { auto* e = x.createNewChildElement ("SET"); e->setAttribute ("id", q->paramID); e->setAttribute ("value", (double) q->convertFrom0to1 (q->getValue())); }
    if (! x.writeTo (fileFor (name))) return false; const juce::ScopedLock l (naming); preset = { name, true }; return true;
}
bool FiligreeProcessor::remove (const juce::String& name) { return fileFor (name).moveToTrash(); }
void FiligreeProcessor::getStateInformation (juce::MemoryBlock& m) { auto t = apvts.copyState(); const auto p = currentPreset(); t.setProperty ("uiScale", uiScale.load(), nullptr); t.setProperty ("preset", p.name, nullptr); t.setProperty ("mine", p.mine, nullptr); if (auto x = t.createXml()) copyXmlToBinary (*x, m); }
void FiligreeProcessor::setStateInformation (const void* d, int n)
{
    const auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return; auto t = juce::ValueTree::fromXml (*x); uiScale = juce::jlimit (.6f, 2.f, (float) t.getProperty ("uiScale", 1.f));
    { const juce::ScopedLock l (naming); preset = { t.getProperty ("preset", "Filigree").toString(), (bool) t.getProperty ("mine", false) }; } ++switching; apvts.replaceState (t); --switching;
}
juce::AudioProcessorEditor* FiligreeProcessor::createEditor() { return new FiligreeEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FiligreeProcessor(); }
