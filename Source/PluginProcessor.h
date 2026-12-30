// Filigree - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "dsp/Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

class FiligreeProcessor : public juce::AudioProcessor
{
public:
    FiligreeProcessor();
    void prepareToPlay (double, int) override; void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypass; }
    const juce::String getName() const override { return "Filigree"; }
    bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return tail.load(); }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;

    // Presets live in the plug-in's own menu: hosts that restore a "program" would otherwise undo saved settings.
    // Loading one changes every setting in the same audio block. Bypass and Freeze stay as they are.
    struct Preset { juce::String name; bool mine = false; bool operator== (const Preset& o) const { return name == o.name && mine == o.mine; } };
    static juce::StringArray factoryPresets(); juce::StringArray myPresets() const; Preset currentPreset() const { const juce::ScopedLock l (naming); return preset; }
    bool load (const Preset&); bool save (const juce::String& name); bool remove (const juce::String& name); static juce::String tidy (const juce::String& name);
    juce::File folder;      // where the user's own presets are, one small file each
    static const juce::StringArray& divisions();
    float value (const char* id) const { return raw.at (id)->load(); }
    juce::AudioProcessorValueTreeState apvts; filigree::Engine engine; std::atomic<float> uiScale { 1.f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::map<juce::String, std::atomic<float>*> raw; juce::AudioParameterBool* bypass; std::atomic<double> tail { 2 }, bpm { 120 }; Preset preset { "Filigree", false }; juce::CriticalSection naming; std::atomic<int> switching { 0 };
    void apply (const std::map<juce::String, float>&, const Preset&); juce::File fileFor (const juce::String& name) const { return folder.getChildFile (name + ".filigree"); }
    std::atomic<float> *time, *sync, *division, *feedback, *direction, *center, *width, *resonance, *shape, *sweep, *rate, *spread, *mix, *output, *low, *mid, *high, *freeze;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FiligreeProcessor)
};
