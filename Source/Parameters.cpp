#include "Parameters.h"

namespace space
{
namespace
{
juce::String freqText (float hz, int)
{
    if (hz >= 1000.0f)
        return juce::String (hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz";
    return juce::String (juce::roundToInt (hz)) + " Hz";
}

float freqFromText (const juce::String& text)
{
    auto t = text.trim().toLowerCase();
    const bool khz = t.contains ("k");
    t = t.retainCharacters ("0123456789.");
    const float v = t.getFloatValue();
    return khz ? v * 1000.0f : v;
}

juce::NormalisableRange<float> freqRange()
{
    juce::NormalisableRange<float> range (20.0f, 20000.0f, 0.01f);
    range.setSkewForCentre (800.0f);
    return range;
}

juce::NormalisableRange<float> timeRange (float minMs, float maxMs, float centre)
{
    juce::NormalisableRange<float> range (minMs, maxMs, 0.01f);
    range.setSkewForCentre (centre);
    return range;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::amount, 1 }, "Amount",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 55.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::lowCut, 1 }, "Low Cut",
        freqRange(), 30.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (freqText)
            .withValueFromStringFunction (freqFromText)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::highCut, 1 }, "High Cut",
        freqRange(), 12000.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (freqText)
            .withValueFromStringFunction (freqFromText)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::sharpness, 1 }, "Sharpness",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 45.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::attack, 1 }, "Attack",
        timeRange (0.1f, 80.0f, 8.0f), 4.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::release, 1 }, "Release",
        timeRange (10.0f, 800.0f, 120.0f), 90.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParameterIds::stereoMode, 1 }, "Target",
        juce::StringArray { "Stereo", "Mid/Side", "Mid Only", "Side Only" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParameterIds::lookahead, 1 }, "Lookahead",
        juce::StringArray { "Zero Latency", "Quality" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::outputGain, 1 }, "Output",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::mix, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIds::delta, 1 }, "Delta", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIds::eqOn, 1 }, "EQ On", true));

    for (int i = 0; i < kNumEqBands; ++i)
    {
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { kEqBandIds[static_cast<size_t> (i)], 1 },
            juce::String (kEqBandLabels[static_cast<size_t> (i)]) + " Hz",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));
    }

    return { params.begin(), params.end() };
}

void resetToDefaults (juce::AudioProcessorValueTreeState& apvts)
{
    for (auto* param : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}
} // namespace space
