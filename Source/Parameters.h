#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cmath>

namespace space
{
inline constexpr int kNumEqBands = 7;
inline constexpr int kNumDisplayBins = 160;
inline constexpr int kNumDuckBands = 32;
inline constexpr float kMaxDuckDb = 24.0f;
inline constexpr float kQualityLookaheadMs = 8.0f;
inline constexpr float kSidechainSilence = 1.0e-7f;

inline constexpr std::array<float, kNumEqBands> kEqFrequencies {{
    63.0f, 160.0f, 400.0f, 1000.0f, 2500.0f, 6300.0f, 12000.0f
}};

inline constexpr std::array<const char*, kNumEqBands> kEqBandIds {{
    "eq63", "eq160", "eq400", "eq1k", "eq2k5", "eq6k3", "eq12k"
}};

inline constexpr std::array<const char*, kNumEqBands> kEqBandLabels {{
    "63", "160", "400", "1k", "2.5k", "6.3k", "12k"
}};

enum StereoMode
{
    Stereo = 0,
    MidSide,
    MidOnly,
    SideOnly
};

enum LookaheadMode
{
    ZeroLatency = 0,
    QualityLookahead
};

inline float clamp01 (float v) noexcept
{
    return juce::jlimit (0.0f, 1.0f, v);
}

inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

inline float gainToDb (float g) noexcept
{
    return 20.0f * std::log10 (std::max (g, 1.0e-12f));
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
void resetToDefaults (juce::AudioProcessorValueTreeState& apvts);

struct ParameterIds
{
    static constexpr const char* amount = "amount";
    static constexpr const char* lowCut = "lowCut";
    static constexpr const char* highCut = "highCut";
    static constexpr const char* sharpness = "sharpness";
    static constexpr const char* attack = "attack";
    static constexpr const char* release = "release";
    static constexpr const char* stereoMode = "stereoMode";
    static constexpr const char* lookahead = "lookahead";
    static constexpr const char* outputGain = "outputGain";
    static constexpr const char* mix = "mix";
    static constexpr const char* delta = "delta";
    static constexpr const char* eqOn = "eqOn";
};
} // namespace space
