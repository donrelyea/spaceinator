#pragma once

#include "Parameters.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace space
{
struct FactoryPreset
{
    const char* name = "";
    const char* category = "";
    float amount = 55.0f;
    float lowCut = 30.0f;
    float highCut = 12000.0f;
    float sharpness = 45.0f;
    float attack = 4.0f;
    float release = 90.0f;
    int stereoMode = Stereo;
    int lookahead = ZeroLatency;
    float outputGain = 0.0f;
    float mix = 100.0f;
};

const std::vector<FactoryPreset>& getFactoryPresets();
void applyFactoryPreset (juce::AudioProcessorValueTreeState& apvts, int index);
} // namespace space
