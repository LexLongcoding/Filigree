// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
using namespace art; using AT = juce::AffineTransform; using RF = juce::Rectangle<float>;
static const juce::Rectangle<int> glass (290, 108, 420, 226);

FiligreeLook::FiligreeLook()
{
    setColour (juce::ComboBox::textColourId, ivory); setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff150c28)); setColour (juce::PopupMenu::textColourId, ivory); setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff4a2478)); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff150c28)); setColour (juce::TextEditor::textColourId, juce::Colours::white); setColour (juce::TextEditor::highlightColourId, violet.withAlpha (.5f)); setColour (juce::TextEditor::focusedOutlineColourId, gold); setColour (juce::CaretComponent::caretColourId, gold);
}
static void plate (juce::Graphics& g, RF r, juce::Colour fill)
{ const auto p = scalloped (r.reduced (1.5f), juce::jmin (7.f, r.getHeight() * .26f)); g.setColour (juce::Colours::black.withAlpha (.5f)); g.fillPath (p, AT::translation (0, 1.5f)); g.setColour (fill); g.fillPath (p); g.setGradientFill (juce::ColourGradient (paleGold, r.getX(), r.getY(), juce::Colour (0xffa06c22), r.getRight(), r.getBottom(), false)); g.strokePath (p, juce::PathStrokeType (1.4f)); }
void FiligreeLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c)
{ plate (g, RF (0, 0, (float) w, (float) h), juce::Colour (0xff1a1032)); juce::Path t; const float x = (float) w - 17, y = (float) h * .5f; t.addTriangle (x - 4.5f, y - 2.5f, x + 4.5f, y - 2.5f, x, y + 3.5f); g.setColour (gold.withAlpha (c.isEnabled() ? 1.f : .35f)); g.fillPath (t); }
void FiligreeLook::positionComboBoxText (juce::ComboBox& c, juce::Label& l) { l.setBounds (10, 1, c.getWidth() - 34, c.getHeight() - 2); l.setFont (getComboBoxFont (c)); l.setJustificationType (juce::Justification::centred); }
void GemButton::paintButton (juce::Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat(); const bool on = getToggleState();
    if (getButtonText().isEmpty())   // the power jewel
    {
        r = r.reduced (9); if (on) for (int i = 4; i > 0; --i) { g.setColour (colour.withAlpha (.09f)); g.fillEllipse (r.expanded ((float) i * 2.2f)); }
        g.setGradientFill (juce::ColourGradient (paleGold, r.getX(), r.getY(), darkGold, r.getRight(), r.getBottom(), false)); g.fillEllipse (r); r = r.reduced (3); g.setGradientFill (juce::ColourGradient (on ? colour.brighter (.9f) : juce::Colour (0xff554a66), r.getX() + r.getWidth() * .35f, r.getY() + r.getHeight() * .28f, on ? colour.darker (1.1f) : juce::Colour (0xff120c1e), r.getRight(), r.getBottom(), true)); g.fillEllipse (r); g.setColour (juce::Colours::white.withAlpha (.75f)); g.fillEllipse (r.withSizeKeepingCentre (r.getWidth() * .3f, r.getHeight() * .18f).translated (-r.getWidth() * .1f, -r.getHeight() * .24f)); return;
    }
    plate (g, r, on ? colour.withMultipliedSaturation (1.5f).withMultipliedBrightness (.34f).withAlpha (1.f) : juce::Colour (over ? 0xff24163f : 0xff1a1032)); if (on) { g.setColour (colour.withAlpha (.35f)); g.drawRoundedRectangle (r.reduced (4), 3, 2.6f); }
    const auto t = words ? words() : getButtonText(); g.setFont (art::text (15.5f).withExtraKerningFactor (.06f)); if (on) { g.setColour (colour.withAlpha (.5f)); for (auto d : { -1.f, 1.f }) g.drawText (t, r.translated (d, 0), juce::Justification::centred); } g.setColour (on ? juce::Colours::white : ivory.withAlpha (isEnabled() ? .85f : .35f)); g.drawText (t, r, juce::Justification::centred);
}

// ---- knobs
MarbleKnob::MarbleKnob (FiligreeProcessor& p, const char* id, const char* n, juce::Colour c, int seed, bool black, bool) : name (n), glow (c), marble (marbleFor (seed, black)), param (*p.apvts.getParameter (id)), link (p.apvts, id, *this)
{
    setSliderStyle (RotaryHorizontalVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setRotaryParameters (juce::degreesToRadians (225.f), juce::degreesToRadians (495.f), true); setVelocityModeParameters (.4, 1, .09, true, juce::ModifierKeys::shiftModifier); setMouseDragSensitivity (220); setTitle (n); setDoubleClickReturnValue (true, param.convertFrom0to1 (param.getDefaultValue()));
    number.setFont (text (16)); number.setJustificationType (juce::Justification::centred); number.setColour (juce::Label::textColourId, ivory); number.setEditable (true, true, false); number.setTooltip ("Click to type a value"); number.setTitle (juce::String (n) + " value"); number.onTextChange = [this] { const float v = param.getValueForText (number.getText()); setValue (param.convertFrom0to1 (juce::jlimit (0.f, 1.f, v)), juce::sendNotificationSync); sayValue(); }; sayValue();
}
void MarbleKnob::sayValue() { number.setText (instead && instead().isNotEmpty() ? instead() : param.getText (param.convertTo0to1 ((float) getValue()), 24), juce::dontSendNotification); }
void MarbleKnob::place (juce::Point<int> c, int d) { size = d; const int box = d + 40; setBounds (juce::Rectangle<int> (box, box).withCentre (c)); number.setBounds (juce::Rectangle<int> (juce::jmax (84, d), 22).withCentre ({ c.x, c.y + d / 2 + 42 })); }
void MarbleKnob::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) number.showEditor(); else Slider::mouseDown (e); }
bool MarbleKnob::hitTest (int x, int y) { return juce::Point<int> (x, y).getDistanceFrom (getLocalBounds().getCentre()) < size / 2 + 8; }
void MarbleKnob::paint (juce::Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre(); const float r = (float) size * .5f, v = (float) valueToProportionOfLength (getValue()), a0 = juce::degreesToRadians (225.f), a1 = juce::degreesToRadians (495.f), a = a0 + v * (a1 - a0), dim = isEnabled() ? 1.f : .35f;
    const float zoom = juce::jlimit (1.f, 4.f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (setting.isNull() || std::abs (settingScale - zoom) > .01f)   // the gold: only drawn again when the window changes size
    {
        settingScale = zoom; setting = juce::Image (juce::Image::ARGB, (int) std::ceil ((float) getWidth() * zoom), (int) std::ceil ((float) getHeight() * zoom), true); juce::Graphics s (setting); s.addTransform (AT::scale (zoom)); const auto ring = [&] (float k) { return RF (k * 2, k * 2).withCentre (c); };
        for (int i = 6; i > 0; --i) { s.setColour (juce::Colours::black.withAlpha (.09f)); s.fillEllipse (ring (r + (float) i * .9f).translated (0, r * .09f)); }
        s.setGradientFill (juce::ColourGradient (juce::Colour (0xffffe9ab), c.x - r, c.y - r, juce::Colour (0xff7a4c14), c.x + r, c.y + r, false)); s.fillEllipse (ring (r)); s.setColour (juce::Colour (0xff2c1a08)); s.fillEllipse (ring (r * .955f)); const int beads = juce::roundToInt (r * .98f); const float at = r * .885f, br = juce::MathConstants<float>::pi * at / (float) beads * .92f; for (int i = 0; i < beads; ++i) { const float q = juce::MathConstants<float>::twoPi * (float) i / (float) beads; drawGrain (s, RF (br * 2, br * 2).withCentre (c.getPointOnCircumference (at, q))); }
        s.setGradientFill (juce::ColourGradient (juce::Colour (0xff8a5a1c), c.x - r, c.y - r, juce::Colour (0xffffe3a0), c.x + r, c.y + r, false)); s.fillEllipse (ring (r * .82f)); s.setColour (juce::Colour (0xff1a0f05)); s.fillEllipse (ring (r * .785f));
    }
    juce::Path track, arc; track.addCentredArc (c.x, c.y, r + 8, r + 8, 0, a0, a1, true); g.setColour (juce::Colour (0xff3a2a5c).withAlpha (.75f)); g.strokePath (track, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const bool both = getMinimum() < 0 && std::abs (getMaximum()) > 0 && juce::String (name) == "OUTPUT"; const float z = both ? a0 + (float) valueToProportionOfLength (0.0) * (a1 - a0) : a0; if (std::abs (a - z) > .01f) { arc.addCentredArc (c.x, c.y, r + 8, r + 8, 0, juce::jmin (a, z), juce::jmax (a, z), true); neonStroke (g, arc, glow, 2.4f, .95f * dim); }
    g.drawImage (setting, getLocalBounds().toFloat());
    const float m = r * .775f; { juce::Graphics::ScopedSaveState keep (g); juce::Path disc; disc.addEllipse (RF (m * 2, m * 2).withCentre (c)); g.reduceClipRegion (disc); const float k = m * 2.02f / 240; const auto turn = AT::translation (-120, -120).scaled (k).rotated (a - juce::MathConstants<float>::twoPi).translated (c.x, c.y); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImageTransformed (marble.stone, turn);
        g.setColour (glow.withMultipliedSaturation (1.7f).withMultipliedBrightness (.97f).withAlpha ((.3f + .7f * v) * dim)); g.drawImageTransformed (marble.veins, turn, true);
        juce::ColourGradient dome (juce::Colours::white.withAlpha (.34f), c.x - m * .42f, c.y - m * .52f, juce::Colours::black.withAlpha (.62f), c.x + m * .95f, c.y + m * 1.05f, true); dome.addColour (.38, juce::Colours::white.withAlpha (.03f)); dome.addColour (.62, juce::Colours::black.withAlpha (.08f)); g.setGradientFill (dome); g.fillEllipse (RF (m * 2, m * 2).withCentre (c)); g.setColour (juce::Colours::white.withAlpha (.3f)); g.fillEllipse (RF (m * .75f, m * .36f).withCentre ({ c.x - m * .24f, c.y - m * .6f })); }
    juce::Path hand; hand.addRoundedRectangle (-r * .038f, -m * .9f, r * .076f, m * .44f, r * .03f); const auto spin = AT::rotation (a).translated (c.x, c.y); g.setColour (juce::Colours::black.withAlpha (.6f)); g.strokePath (hand, juce::PathStrokeType (r * .06f), spin.translated (0, 1)); g.setColour (juce::Colour (0xffd9a344)); g.fillPath (hand, spin); const auto gem = c.getPointOnCircumference (m * .8f, a); for (auto [k, al] : { std::pair (.17f, .2f), { .11f, .45f } }) { g.setColour (glow.withAlpha (al * dim)); g.fillEllipse (RF (r * k * 2, r * k * 2).withCentre (gem)); } g.setColour (juce::Colours::white.withAlpha (.4f + .6f * dim)); g.fillEllipse (RF (r * .1f, r * .1f).withCentre (gem));
}

// ---- the window
FiligreeEditor::FiligreeEditor (FiligreeProcessor& p) : AudioProcessorEditor (p), proc (p), panel (*this), window (*this)
{
    setLookAndFeel (&look); addAndMakeVisible (panel); panel.setBounds (0, 0, W, H); panel.addAndMakeVisible (window); window.setBounds (glass); window.setInterceptsMouseClicks (false, false);
    const auto knob = [&] (const char* id, const char* name, juce::Colour c, int x, int y, int d, bool black = false) { auto* k = knobs.add (new MarbleKnob (p, id, name, c, 11 + knobs.size() * 7, black)); panel.addAndMakeVisible (k); panel.addAndMakeVisible (k->number); k->place ({ x, y }, d); return k; };
    timeKnob = knob ("time", "TIME", cyan, 150, 196, 146); knob ("mix", "MIX", magenta, 850, 196, 146);
    struct Row { const char *id, *name; juce::Colour c; }; const Row row[] = { { "feedback", "FEEDBACK", magenta }, { "center", "CENTER", violet }, { "width", "WIDTH", violet }, { "resonance", "RESONANCE", amber }, { "sweep", "SWEEP", lime }, { "rate", "RATE", lime }, { "spread", "SPREAD", cyan }, { "output", "OUTPUT", amber } };
    for (int i = 0; i < 8; ++i) { auto* k = knob (row[i].id, row[i].name, row[i].c, 87 + i * 118, 446, 82); if (i == 5) rateKnob = k; }
    knob ("low", "LOW", magenta, 402, 594, 64, true); knob ("mid", "MID", cyan, 500, 594, 64, true); knob ("high", "HIGH", lime, 598, 594, 64, true);
    timeKnob->instead = [this] { return proc.value ("sync") > .5f ? FiligreeProcessor::divisions()[(int) proc.value ("division")] : juce::String(); };

    for (auto* b : { &sync, &direction, &freeze, &power, &back, &next, &keep, &shape[0], &shape[1], &shape[2] }) panel.addAndMakeVisible (b);
    sync.setClickingTogglesState (true); freeze.setClickingTogglesState (true); syncLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "sync", sync); freezeLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "freeze", freeze);
    const auto put = [&p] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); };
    direction.words = [this] { return proc.value ("direction") > .5f ? juce::String ("DESCENDING") : juce::String ("ASCENDING"); }; direction.onClick = [this, put] { put ("direction", proc.value ("direction") > .5f ? 0.f : 1.f); }; power.onClick = [this, put] { put ("bypass", proc.value ("bypass") > .5f ? 0.f : 1.f); }; for (int i = 0; i < 3; ++i) shape[i].onClick = [put, i] { put ("shape", (float) i); };
    power.setTitle ("Power"); power.setTooltip ("Off: the echoes ring out, then the sound passes untouched"); back.onClick = [this] { stepPreset (-1); }; next.onClick = [this] { stepPreset (1); }; back.setTitle ("Previous preset"); next.setTitle ("Next preset");
    keep.setTooltip ("Save the current settings as a preset"); keep.words = [this] { return juce::String (replacing ? "REPLACE" : nameBox.isVisible() ? "OK" : "SAVE"); }; keep.onClick = [this] { if (nameBox.isVisible()) finishName (true); else askName(); };
    panel.addChildComponent (nameBox); nameBox.setFont (text (17)); nameBox.setInputRestrictions (40); nameBox.setTextToShowWhenEmpty ("Name", ivory.withAlpha (.4f)); nameBox.setJustification (juce::Justification::centred); nameBox.setTitle ("Preset name"); nameBox.onReturnKey = [this] { finishName (true); }; nameBox.onEscapeKey = [this] { finishName (false); }; nameBox.onTextChange = [this] { replacing = false; keep.repaint(); };
    division.addItemList (FiligreeProcessor::divisions(), 1); divisionLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "division", division); presets.setTitle ("Preset"); fillMenu(); presets.onChange = [this] { chosen(); }; for (auto* c : { &division, &presets }) { c->setLookAndFeel (&look); panel.addAndMakeVisible (c); }
    sync.setBounds (64, 338, 76, 32); division.setBounds (146, 338, 92, 32); direction.setBounds (740, 338, 126, 32); freeze.setBounds (872, 338, 84, 32); power.setBounds (932, 24, 46, 46); back.setBounds (346, 350, 32, 32); presets.setBounds (382, 350, 162, 32); nameBox.setBounds (382, 350, 162, 32); keep.setBounds (548, 350, 70, 32); next.setBounds (622, 350, 32, 32); for (int i = 0; i < 3; ++i) shape[i].setBounds (44 + i * 90, 602, 86, 34);

    growScrolls();
    limits.setFixedAspectRatio ((double) W / H); limits.setSizeLimits (W * 6 / 10, H * 6 / 10, W * 2, H * 2); setConstrainer (&limits); setResizable (true, true); setSize (juce::roundToInt ((float) W * p.uiScale), juce::roundToInt ((float) H * p.uiScale)); timerCallback(); startTimerHz (30);
}
FiligreeEditor::~FiligreeEditor() { stopTimer(); for (auto* c : { &division, &presets }) c->setLookAndFeel (nullptr); setLookAndFeel (nullptr); }

// ---- presets
enum { removeId = 9001, reallyId, folderId };
void FiligreeEditor::fillMenu()
{
    listed.clear(); presets.clear (juce::dontSendNotification); presets.addSectionHeading ("Filigree"); for (auto& n : FiligreeProcessor::factoryPresets()) { listed.push_back ({ n, false }); presets.addItem (n, (int) listed.size()); }
    const auto mine = proc.myPresets(); if (! mine.isEmpty()) { presets.addSectionHeading ("My presets"); for (auto& n : mine) { listed.push_back ({ n, true }); presets.addItem (n, (int) listed.size()); } }
    const auto now = proc.currentPreset(); presets.addSeparator(); if (now.mine && mine.contains (now.name)) presets.addItem (removing ? "Really delete \"" + now.name + "\"?" : "Delete \"" + now.name + "\"", removing ? reallyId : removeId); presets.addItem ("Show my presets folder", folderId);
    for (size_t i = 0; i < listed.size(); ++i) if (listed[i] == now) { presets.setSelectedId ((int) i + 1, juce::dontSendNotification); return; } presets.setText (now.name, juce::dontSendNotification);
}
void FiligreeEditor::chosen()
{
    const int id = presets.getSelectedId(); const auto now = proc.currentPreset(); const bool sure = removing; removing = false;
    if (id == folderId) { proc.folder.createDirectory(); proc.folder.startAsProcess(); }
    else if (id == removeId) { removing = true; fillMenu(); juce::Component::SafePointer<FiligreeEditor> me (this); juce::MessageManager::callAsync ([me] { if (me != nullptr) me->presets.showPopup(); }); return; }   // ask once more
    else if (id == reallyId && sure) { if (proc.remove (now.name)) proc.load ({ FiligreeProcessor::factoryPresets()[0], false }); }
    else if (juce::isPositiveAndBelow (id - 1, (int) listed.size())) proc.load (listed[(size_t) id - 1]);
    fillMenu();
}
void FiligreeEditor::stepPreset (int by) { fillMenu(); const auto now = proc.currentPreset(); const int n = (int) listed.size(); int at = by > 0 ? -1 : 0; for (int i = 0; i < n; ++i) if (listed[(size_t) i] == now) at = i; proc.load (listed[(size_t) ((at + by + n) % n)]); fillMenu(); }
void FiligreeEditor::askName() { const auto now = proc.currentPreset(); replacing = false; nameBox.setText (now.mine ? now.name : juce::String(), juce::dontSendNotification); nameBox.setVisible (true); presets.setVisible (false); nameBox.grabKeyboardFocus(); nameBox.selectAll(); keep.repaint(); }
void FiligreeEditor::finishName (bool ok)
{
    if (ok) { const auto n = FiligreeProcessor::tidy (nameBox.getText()); if (n.isEmpty()) { nameBox.grabKeyboardFocus(); return; } if (! replacing && proc.myPresets().contains (n, true)) { replacing = true; keep.repaint(); return; } if (! proc.save (n)) { nameBox.setText ("Couldn't save", juce::dontSendNotification); return; } }
    replacing = false; nameBox.setVisible (false); presets.setVisible (true); keep.repaint(); fillMenu();
}
void FiligreeEditor::paint (juce::Graphics& g) { g.fillAll (ink); }
void FiligreeEditor::resized() { const float s = (float) getWidth() / (float) W; proc.uiScale = s; panel.setTransform (AT::scale (s)); backdrop = {}; }
void FiligreeEditor::timerCallback()
{
    const bool off = proc.value ("bypass") > .5f; const auto light = [] (GemButton& b, bool on) { if (b.getToggleState() != on) b.setToggleState (on, juce::dontSendNotification); }; light (power, ! off); light (direction, proc.value ("direction") > .5f); for (int i = 0; i < 3; ++i) light (shape[i], (int) proc.value ("shape") == i);
    division.setEnabled (sync.getToggleState()); rateKnob->setEnabled (proc.value ("sweep") > .005f); timeKnob->setEnabled (! sync.getToggleState()); juce::String key; key << (int) sync.getToggleState() << (int) proc.value ("division") << proc.currentPreset().name << (int) proc.currentPreset().mine; if (key != lastKey) { lastKey = key; timeKnob->sayValue(); fillMenu(); }
    for (int b = 0; b < 3; ++b) { const float m = proc.engine.meter[b].load(), to = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (m, -80.f) + 46) / 34); lit[b] = to > lit[b] ? to : lit[b] * .86f + to * .14f; if (std::abs (lit[b] - shown[b]) > .02f) { shown[b] = lit[b]; for (auto& r : gilding->glowing[b]) panel.repaint (r); } }
    window.repaint();
}
// The gold is laid out once, around everything that has to stay readable: first the left half, which is mirrored, then the
// corner that only the right side has free. Some leaves are enamelled and light up: the low band's on the left, the mid
// band's in the middle and the high band's on the right.
std::shared_ptr<const FiligreeEditor::Gilding> FiligreeEditor::layout;
void FiligreeEditor::growScrolls()
{
    if (layout != nullptr) { gilding = layout; return; }   // every window has the same
    auto made = std::make_shared<Gilding>(); auto& [scrolls, strand, glowing] = *made; auto* strands = strand; auto* glows = glowing;
    Garden left (500, H, 20), corner (W, H, 5); const auto flipped = [] (RF r) { return r.withX (W - r.getRight()); };
    const auto block = [&] (RF r) { left.keepOut (r); left.keepOut (flipped (r)); corner.keepOut (r); }; const auto round = [&] (juce::Point<float> c, float r) { left.keepOut (c, r); left.keepOut ({ W - c.x, c.y }, r); corner.keepOut (c, r); };
    block ({ 0, 0, W, 20 }); block ({ 0, 0, 20, H }); block ({ W - 20.f, 0, 20, H }); block ({ 0, H - 20.f, W, 20 }); block ({ 382, 18, 236, 74 }); block (glass.toFloat().expanded (16)); round ({ 955, 47 }, 23); corner.keepOut (RF (0, 0, W, 548)); corner.keepOut (RF (0, 0, 690, H));
    for (auto* k : knobs) { const auto c = k->getBounds().getCentre().toFloat(); const float r = (float) (k->getWidth() - 40) * .5f; round (c, r + 12); const float w = juce::jmax (84.f, (float) k->getTitle().length() * 11.5f + 4); block (RF (w, 40).withCentre ({ c.x, c.y + r + 33 })); }
    for (auto* c : { (juce::Component*) &sync, (juce::Component*) &division, (juce::Component*) &direction, (juce::Component*) &freeze, (juce::Component*) &back, (juce::Component*) &presets, (juce::Component*) &next, (juce::Component*) &shape[0], (juce::Component*) &shape[1], (juce::Component*) &shape[2] }) block (c->getBounds().toFloat().expanded (3)); block ({ 132, 574, 90, 24 });
    const auto lf = Motif::leaf, sc = Motif::scroll; using S = Motif::Seed; const auto furnish = [&] (Garden& g) { for (float l : { 130.f, 108.f, 90.f }) { g.fill (lf, l, 500, .12f); g.fill (sc, l * .85f, 250, .06f); } for (float l : { 74.f, 60.f, 48.f, 39.f }) { g.fill (lf, l, 900, .15f); g.fill (sc, l, 500, .06f); } };
    for (auto& s : { S { sc, { 374, 62 }, 2.95f, 290, -4.6f }, S { lf, { 372, 72 }, 2.6f, 120, -1.3f }, S { sc, { 24, 116 }, -.75f, 210, 4.8f }, S { lf, { 24, 120 }, -.4f, 120, 1.2f }, S { sc, { 272, 214 }, -1.8f, 180, -4.8f }, S { lf, { 272, 236 }, 1.9f, 130, 1.3f }, S { sc, { 24, 322 }, -1.2f, 150, 4.8f }, S { lf, { 24, 200 }, 1.2f, 100, -1.2f }, S { lf, { 26, 392 }, .2f, 80, .9f }, S { sc, { 498, 544 }, 3.05f, 150, 5 }, S { lf, { 498, 398 }, 1.75f, 60, -1 }, S { sc, { 24, 674 }, -.5f, 190, 5 }, S { lf, { 24, 550 }, .1f, 120, 1 }, S { lf, { 336, 674 }, -1.7f, 130, 1.2f }, S { sc, { 330, 660 }, -2.4f, 130, -5 }, S { lf, { 200, 672 }, 3.2f, 90, 1 }, S { lf, { 300, 394 }, 3.f, 90, -.9f }, S { lf, { 146, 394 }, 1.5f, 60, .8f }, S { lf, { 264, 394 }, 1.5f, 60, -.8f }, S { lf, { 382, 400 }, 1.5f, 60, .8f }, S { lf, { 264, 556 }, 1.f, 90, .9f }, S { lf, { 146, 556 }, 1.8f, 80, -.9f }, S { lf, { 262, 96 }, 2.4f, 110, 1.1f } }) left.plant (s);
    furnish (left); int n = 0; const auto shine = [&] (int b, Motif m) { glows[b].push_back (m.bounds.expanded (8).getSmallestIntegerContainer()); strands[b].push_back (std::move (m)); };
    for (auto& m : left.motifs)
    {
        const Motif r (m.mirrored (500)); if (m.seed.kind == lf && m.seed.length < 100 && ++n % 4 == 2) { const bool middle = m.bounds.getCentreX() > 325; shine (middle ? 1 : 0, m); shine (middle ? 1 : 2, r); continue; }
        scrolls.push_back (m); if (! (r.bounds.getCentreX() > 672 && r.bounds.getCentreY() > 552)) scrolls.push_back (r);
    }
    for (auto& s : { S { sc, { 974, 674 }, -2.75f, 300, 4.8f }, S { lf, { 974, 660 }, -2.2f, 130, -1.2f }, S { sc, { 700, 674 }, -.9f, 190, 4.8f }, S { lf, { 696, 640 }, -.6f, 120, 1.2f }, S { lf, { 974, 566 }, 2.8f, 130, 1.1f } }) corner.plant (s); furnish (corner); n = 0; for (auto& m : corner.motifs) if (m.seed.kind == lf && m.seed.length < 100 && ++n % 4 == 2) shine (2, m); else scrolls.push_back (m);
    gilding = layout = made;
}
void FiligreeEditor::drawBackdrop (juce::Graphics& g)
{
    juce::ColourGradient velvet (juce::Colour (0xff26124a), W * .5f, H * .3f, juce::Colour (0xff080510), W * .5f, H * 1.25f, true); velvet.addColour (.5, juce::Colour (0xff150a2c)); g.setGradientFill (velvet); g.fillAll();
    { Wire d; d.curl ({ 0, 0 }, -1.2f, 96, 1, 1.3f, 1); d.curl ({ 0, 0 }, -1.94f, 96, -1, 1.3f, 1); d.curl ({ 0, 0 }, 1.2f, 70, -1, 1.1f, 0); d.curl ({ 0, 0 }, 1.94f, 70, 1, 1.1f, 0); g.setColour (juce::Colour (0xff9a6cff).withAlpha (.075f)); for (int y = 0; y < 9; ++y) for (int x = 0; x < 12; ++x) g.fillPath (d.body, AT::translation ((float) x * 92 + (y % 2 ? 46.f : 0.f), (float) y * 84 + 20)); }   // damask
    Wire quarter;   // drawn once for a corner, then mirrored
    { juce::Path edge; edge.startNewSubPath (500, 10); edge.lineTo (30, 10); edge.cubicTo (30, 22, 22, 30, 10, 30); edge.lineTo (10, 350); quarter.line (edge, 3.2f); juce::Path in; in.startNewSubPath (500, 17); in.lineTo (36, 17); in.cubicTo (34, 27, 27, 34, 17, 36); in.lineTo (17, 350); quarter.line (in, 1.1f); quarter.grain ({ 15, 15 }, 4.2f); for (int i = 0; i < 24; ++i) quarter.grain ({ 60 + (float) i * 19, 13.6f }, 1.5f); for (int i = 0; i < 15; ++i) quarter.grain ({ 13.6f, 60 + (float) i * 19 }, 1.5f); }
    Wire frame; for (int i = 0; i < 4; ++i) frame.add (quarter, AT (i & 1 ? -1.f : 1.f, 0, i & 1 ? (float) W : 0.f, 0, i & 2 ? -1.f : 1.f, i & 2 ? (float) H : 0.f)); frame.paintGold (g);
    for (size_t i = gilding->scrolls.size(); i-- > 0;) gilding->scrolls[i].paint (g, goldTone);   // the youngest underneath
    for (int b = 0; b < 3; ++b) for (auto& m : gilding->strand[b]) m.paint (g, enamel (band (b), false));
    { Wire w; const auto r = glass.toFloat().expanded (9); w.line (scalloped (r, 22), 4.4f); w.line (scalloped (r.expanded (6), 25), 1.4f); for (float x : { r.getX() + 6, r.getRight() - 6 }) for (float y : { r.getY() + 6, r.getBottom() - 6 }) w.grain ({ x, y }, 5.4f); w.grain ({ 500, r.getY() - 2 }, 6.5f); for (float d : { 13.f, 23.f, 31.f }) for (float s : { -1.f, 1.f }) w.grain ({ 500 + s * d, r.getY() - 2 }, 4.6f - d * .08f); w.paintGold (g); }
    // the name
    { const juce::String n ("Filigree"); juce::GlyphArrangement ga; ga.addFittedText (title (62), n, 300, 20, 400, 66, juce::Justification::centred, 1); juce::Path p; ga.createPath (p); const auto b = p.getBounds(); p.applyTransform (AT::translation (500 - b.getCentreX(), 54 - b.getCentreY())); g.setColour (ink.withAlpha (.6f)); g.strokePath (p, juce::PathStrokeType (12, juce::PathStrokeType::curved)); for (auto [w, a] : { std::pair (9.f, .12f), { 5.f, .2f } }) { g.setColour (magenta.withAlpha (a)); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved)); }
      g.setColour (juce::Colours::black); g.fillPath (p, AT::translation (1.5f, 2.5f)); juce::ColourGradient m (juce::Colour (0xfffff6d5), 0, 26, juce::Colour (0xff9c6420), 0, 84, false); m.addColour (.45, juce::Colour (0xfff0c566)); m.addColour (.52, juce::Colour (0xffa8702a)); m.addColour (.7, juce::Colour (0xffe9bd62)); g.setGradientFill (m); g.fillPath (p); g.setColour (paleGold.withAlpha (.7f)); g.strokePath (p, juce::PathStrokeType (.6f)); }
    // labels, engraved under each knob
    g.setFont (text (15.5f).withExtraKerningFactor (.1f)); for (auto* k : knobs) { const auto r = k->getBounds(); const RF w (170, 20); const auto at = w.withCentre ({ (float) r.getCentreX(), (float) r.getCentreY() + (float) (r.getWidth() - 40) * .5f + 23 }); g.setColour (juce::Colours::black.withAlpha (.8f)); g.drawText (k->getTitle(), at.translated (0, 1.4f), juce::Justification::centred); g.setColour (gold.brighter (.25f)); g.drawText (k->getTitle(), at, juce::Justification::centred); }
    g.setColour (gold.brighter (.25f)); g.drawText ("FILTER", RF (44, 577, 266, 20), juce::Justification::centred);
}
void FiligreeEditor::Panel::paint (juce::Graphics& g)
{
    const float z = juce::jlimit (.5f, 4.f, g.getInternalContext().getPhysicalPixelScaleFactor()); const int w = juce::roundToInt (W * z), h = juce::roundToInt (H * z);
    if (ed.backdrop.getWidth() != w || ed.backdrop.getHeight() != h) { ed.backdrop = juce::Image (juce::Image::RGB, w, h, false); { juce::Graphics b (ed.backdrop); b.addTransform (AT::scale (z)); ed.drawBackdrop (b); } for (int i = 0; i < 3; ++i) { ed.neon[i] = juce::Image (juce::Image::ARGB, w, h, true); juce::Graphics n (ed.neon[i]); n.addTransform (AT::scale (z)); for (auto& m : ed.gilding->strand[i]) { for (auto [w, a] : { std::pair (11.f, .05f), { 6.f, .09f }, { 3.f, .16f } }) { n.setColour (band (i).withAlpha (a)); for (auto& q : m.petals) n.strokePath (q.shape, juce::PathStrokeType (w, juce::PathStrokeType::curved)); } m.paint (n, enamel (band (i), true)); } } }
    const auto draw = [&] (const juce::Image& im) { g.drawImageTransformed (im, AT::scale (1 / z)); }; draw (ed.backdrop); for (int i = 0; i < 3; ++i) { g.setOpacity (ed.shown[i]); draw (ed.neon[i]); } g.setOpacity (1);
}
void FiligreeEditor::Window::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const auto rim = scalloped (r, 16); g.reduceClipRegion (rim); juce::ColourGradient dark (juce::Colour (0xff1d0d3a), r.getCentreX(), r.getBottom(), juce::Colour (0xff05030b), r.getCentreX(), r.getY(), false); g.setGradientFill (dark); g.fillAll();
    auto& p = ed.proc; const float left = 14, right = r.getWidth() - 14, top = 12, base = 160, lo = 40, hi = 16000; const auto X = [&] (float f) { return left + (right - left) * std::log (f / lo) / std::log (hi / lo); };
    g.setFont (text (13)); for (auto f : { 100.f, 1000.f, 10000.f }) { g.setColour (juce::Colours::white.withAlpha (.09f)); g.drawVerticalLine ((int) X (f), top, base); g.setColour (ivory.withAlpha (.5f)); g.drawText (f < 1000 ? juce::String ((int) f) : juce::String ((int) f / 1000) + "k", RF (40, 14).withCentre ({ X (f), base + 9 }), juce::Justification::centred); }
    const int s = juce::jlimit (0, 2, (int) p.value ("shape")); const double knob = p.value ("resonance") * .01 * filigree::Engine::knobTop, k = juce::jmin (3.85, filigree::RipplesFilter::loopGain (knob)), norm = std::pow (filigree::RipplesFilter::peak (s, knob), -.75); const char* ids[] = { "low", "mid", "high" };
    for (int b = 0; b < 3; ++b)
    {
        const float hz = juce::jmax (25.f, p.engine.hz[b].load() > 0 ? p.engine.hz[b].load() : p.value ("center") * (float) std::pow (filigree::Engine::spacing (p.value ("width") * .01), b - 1)), gain = p.value (ids[b]); juce::Path line; bool begun = false; for (float x = left; x <= right; x += 1.5f) { const float f = lo * std::pow (hi / lo, (x - left) / (right - left)); const float db = (float) (20 * std::log10 (filigree::RipplesFilter::response (s, k, f / hz) * norm + 1e-6)) + (gain <= -47.9f ? -90 : gain); const float y = juce::jlimit (top - 6, base + 12, juce::jmap (db, -30.f, 11.f, base, top + 6)); if (! begun) line.startNewSubPath (x, y); else line.lineTo (x, y); begun = true; }
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (0, 0, getWidth(), (int) base); const float l = ed.lit[b]; juce::Path fill (line); fill.lineTo (right, base); fill.lineTo (left, base); fill.closeSubPath(); g.setGradientFill (juce::ColourGradient (band (b).withAlpha (.1f + .5f * l), 0, top, band (b).withAlpha (.02f), 0, base, false)); g.fillPath (fill); neonStroke (g, line, band (b), 1.7f, .4f + .6f * l);
    }
    // the pattern: three gems in the order they sound, then their fading repeats
    const float y = 201; const bool down = p.value ("direction") > .5f; const float fb = p.value ("freeze") > .5f ? 1.f : p.value ("feedback") * .01f; g.setColour (gold.withAlpha (.4f)); g.drawLine (left + 8, y, right - 8, y, 1);
    for (int n = 0; n < 12; ++n) { const int b = down ? 2 - n % 3 : n % 3; const float x = juce::jmap ((float) n, 0.f, 11.f, left + 22, right - 22), a = std::pow (fb, (float) (n / 3)), l = (n < 3 ? 1.f : .6f) * ed.lit[b], q = (6.8f - (float) (n / 3) * .7f); if (p.value (ids[b]) <= -47.9f) continue; juce::Path d; d.addQuadrilateral (x, y - q, x + q, y, x, y + q, x - q, y); { juce::ColourGradient halo (band (b).withAlpha ((.35f + .6f * l) * a), x, y, band (b).withAlpha (0.f), x + q * 3, y, true); g.setGradientFill (halo); g.fillEllipse (RF (q * 6, q * 6).withCentre ({ x, y })); } g.setColour (band (b).interpolatedWith (juce::Colours::white, .55f * l).withAlpha (juce::jlimit (.06f, 1.f, (.55f + .45f * l) * a))); g.fillPath (d); g.setColour (paleGold.withAlpha (juce::jmax (.12f, .8f * a))); g.strokePath (d, juce::PathStrokeType (.9f)); }
    if (p.value ("bypass") > .5f) { g.setColour (juce::Colours::black.withAlpha (.45f)); g.fillAll(); } g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (.09f), 0, 0, juce::Colours::transparentWhite, 60, 110, false)); g.fillAll();
}
