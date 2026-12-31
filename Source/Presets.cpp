#include "Presets.h"

namespace space
{
const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets {
        { "Init", "Utility", 0.0f, 30.0f, 12000.0f, 45.0f, 4.0f, 90.0f, Stereo, ZeroLatency, 0.0f, 100.0f },

        { "Kick vs Bass", "Kick / Bass", 62.0f, 28.0f, 220.0f, 58.0f, 1.2f, 70.0f, Stereo, QualityLookahead, 0.0f, 100.0f },
        { "Kick vs Bass Gentle", "Kick / Bass", 38.0f, 32.0f, 180.0f, 42.0f, 2.5f, 110.0f, Stereo, QualityLookahead, 0.0f, 100.0f },
        { "Kick vs Bass Aggressive", "Kick / Bass", 88.0f, 24.0f, 280.0f, 72.0f, 0.6f, 48.0f, Stereo, QualityLookahead, 0.0f, 100.0f },

        { "Vocal vs Guitars", "Vocal", 58.0f, 700.0f, 4500.0f, 50.0f, 6.0f, 120.0f, MidOnly, ZeroLatency, 0.0f, 100.0f },
        { "Vocal vs Guitars Gentle", "Vocal", 34.0f, 800.0f, 3800.0f, 38.0f, 10.0f, 160.0f, MidOnly, ZeroLatency, 0.0f, 100.0f },
        { "Vocal vs Guitars Aggressive", "Vocal", 84.0f, 500.0f, 5500.0f, 68.0f, 3.0f, 80.0f, MidOnly, QualityLookahead, 0.0f, 100.0f },

        { "Vocal vs Synth Pad", "Vocal", 52.0f, 250.0f, 6000.0f, 36.0f, 12.0f, 180.0f, Stereo, ZeroLatency, 0.0f, 100.0f },
        { "Vocal vs Synth Pad Gentle", "Vocal", 30.0f, 300.0f, 5000.0f, 28.0f, 18.0f, 240.0f, Stereo, ZeroLatency, 0.0f, 100.0f },
        { "Vocal vs Synth Pad Aggressive", "Vocal", 80.0f, 180.0f, 7500.0f, 55.0f, 6.0f, 110.0f, MidSide, QualityLookahead, 0.0f, 100.0f },

        { "Snare vs Guitars", "Snare", 60.0f, 1200.0f, 6500.0f, 62.0f, 1.5f, 85.0f, Stereo, QualityLookahead, 0.0f, 100.0f },
        { "Snare vs Guitars Gentle", "Snare", 36.0f, 1500.0f, 5500.0f, 48.0f, 3.0f, 120.0f, Stereo, ZeroLatency, 0.0f, 100.0f },
        { "Snare vs Guitars Aggressive", "Snare", 86.0f, 900.0f, 8000.0f, 74.0f, 0.8f, 55.0f, Stereo, QualityLookahead, 0.0f, 100.0f },

        { "Lead vs Rhythm", "Lead", 50.0f, 400.0f, 5000.0f, 48.0f, 8.0f, 140.0f, MidOnly, ZeroLatency, 0.0f, 100.0f },
        { "Lead vs Rhythm Gentle", "Lead", 28.0f, 500.0f, 4200.0f, 34.0f, 14.0f, 190.0f, MidOnly, ZeroLatency, 0.0f, 100.0f },
        { "Lead vs Rhythm Aggressive", "Lead", 78.0f, 280.0f, 6500.0f, 66.0f, 4.0f, 90.0f, MidSide, QualityLookahead, 0.0f, 100.0f },
    };
    return presets;
}

void applyFactoryPreset (juce::AudioProcessorValueTreeState& apvts, int index)
{
    const auto& presets = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, static_cast<int> (presets.size())))
        return;

    const auto& p = presets[static_cast<size_t> (index)];
    auto set = [&] (const char* id, float denorm)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (denorm));
    };

    set (ParameterIds::amount, p.amount);
    set (ParameterIds::lowCut, p.lowCut);
    set (ParameterIds::highCut, p.highCut);
    set (ParameterIds::sharpness, p.sharpness);
    set (ParameterIds::attack, p.attack);
    set (ParameterIds::release, p.release);
    set (ParameterIds::stereoMode, static_cast<float> (p.stereoMode));
    set (ParameterIds::lookahead, static_cast<float> (p.lookahead));
    set (ParameterIds::outputGain, p.outputGain);
    set (ParameterIds::mix, p.mix);
    set (ParameterIds::delta, 0.0f);
    set (ParameterIds::eqOn, 1.0f);
    for (int i = 0; i < kNumEqBands; ++i)
        set (kEqBandIds[static_cast<size_t> (i)], 0.0f);
}
} // namespace space
