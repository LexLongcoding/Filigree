// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "PluginProcessor.h"
#include "ui/Ornament.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>

struct FiligreeLook : juce::LookAndFeel_V4
{
    FiligreeLook(); juce::Font getComboBoxFont (juce::ComboBox&) override { return art::text (17); } juce::Font getPopupMenuFont() override { return art::text (17); }
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override; void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

// A marble dome in a beaded gold setting. The veins light up as the value rises.
class MarbleKnob : public juce::Slider
{
public:
    MarbleKnob (FiligreeProcessor&, const char* id, const char* name, juce::Colour, int seed, bool black, bool showValue = true);
    void place (juce::Point<int> centre, int diameter); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; bool hitTest (int, int) override; void valueChanged() override { repaint(); sayValue(); } void enablementChanged() override { repaint(); number.setAlpha (isEnabled() ? 1.f : .4f); }
    void sayValue(); juce::Label number; std::function<juce::String()> instead;
private:
    juce::String name; juce::Colour glow; const art::Marble& marble; int size = 80; juce::RangedAudioParameter& param; juce::AudioProcessorValueTreeState::SliderAttachment link;   // in this order: the link uses the parameter at once
    juce::Image setting; float settingScale = 0;
};
class GemButton : public juce::Button     // an engraved plate that lights up
{
public:
    GemButton (const juce::String& t, juce::Colour c) : juce::Button (t), colour (c) {} void paintButton (juce::Graphics&, bool, bool) override; juce::Colour colour; std::function<juce::String()> words;
};

class FiligreeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int W = 1000, H = 700;
    explicit FiligreeEditor (FiligreeProcessor&); ~FiligreeEditor() override; void paint (juce::Graphics&) override; void resized() override; void refresh() { timerCallback(); }
private:
    struct Panel : juce::Component { explicit Panel (FiligreeEditor& e) : ed (e) {} void paint (juce::Graphics&) override; FiligreeEditor& ed; };
    struct Window : juce::Component { explicit Window (FiligreeEditor& e) : ed (e) {} void paint (juce::Graphics&) override; FiligreeEditor& ed; };
    void timerCallback() override; void drawBackdrop (juce::Graphics&); void stepPreset (int); void fillMenu(); void chosen(); void askName(); void finishName (bool keep); std::vector<FiligreeProcessor::Preset> listed;
    juce::SharedResourcePointer<art::Shelf> shelf; FiligreeProcessor& proc; FiligreeLook look; Panel panel; Window window; juce::Image backdrop, neon[3]; struct Gilding { std::vector<art::Motif> scrolls, strand[3]; std::vector<juce::Rectangle<int>> glowing[3]; }; static std::shared_ptr<const Gilding> layout; std::shared_ptr<const Gilding> gilding; void growScrolls(); float lit[3] {}, shown[3] {}; juce::OwnedArray<MarbleKnob> knobs; MarbleKnob *timeKnob = nullptr, *rateKnob = nullptr;
    GemButton sync { "SYNC", art::cyan }, direction { "ASCENDING", art::magenta }, freeze { "FREEZE", art::cyan }, power { "", art::lime }, back { "<", art::amber }, next { ">", art::amber }, keep { "SAVE", art::amber }, shape[3] { { "BAND 4", art::violet }, { "BAND 2", art::violet }, { "LOW 4", art::violet } };
    juce::ComboBox division, presets; juce::TextEditor nameBox; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divisionLink; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncLink, freezeLink; juce::String lastKey; juce::ComponentBoundsConstrainer limits; bool replacing = false, removing = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FiligreeEditor)
};
