#pragma once
#include <JuceHeader.h>
#include <vector>

struct Preset
{
    juce::String name;
    juce::String category; // DOOM / CYBER / BOTH
    juce::String clip;     // suggested MIDI clip name (see DSP/MidiClips.cpp)
    std::vector<std::pair<juce::String, float>> values;
};

const std::vector<Preset>& getFactoryPresets();
