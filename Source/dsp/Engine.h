#pragma once

#include "../Parameters.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

namespace space
{
struct EngineParams
{
    float amount = 0.55f;
    float lowCutHz = 30.0f;
    float highCutHz = 12000.0f;
    float sharpness = 0.45f;
    float attackMs = 4.0f;
    float releaseMs = 90.0f;
    int stereoMode = Stereo;
    int lookaheadMode = ZeroLatency;
    float outputGainDb = 0.0f;
    float mix = 1.0f;
    bool delta = false;
    bool eqOn = true;
    std::array<float, kNumEqBands> eqDb {};
};

struct DisplayFrame
{
    std::array<float, kNumDisplayBins> sidechain {};
    std::array<float, kNumDisplayBins> track {};
    std::array<float, kNumDisplayBins> reduction {};
    float maxReductionDb = 0.0f;
    bool usingExternalSidechain = false;
    bool detectorSilent = true;
};

class Engine
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& main,
                  const juce::AudioBuffer<float>* sidechain,
                  bool sidechainConnected,
                  const EngineParams& params);

    int getLatencySamples() const noexcept { return latencySamples; }
    int computeLatencySamples (int lookaheadMode) const noexcept;

    DisplayFrame getDisplayFrame() const;
    bool isUsingExternalSidechain() const noexcept { return usingExternal.load(); }

private:
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float z1 = 0, z2 = 0;
        void reset() noexcept { z1 = z2 = 0; }
        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
        void setPeaking (float freq, float q, float gainDb, float sr) noexcept;
        void setLowShelf (float freq, float gainDb, float sr) noexcept;
        void setHighShelf (float freq, float gainDb, float sr) noexcept;
        void setIdentity() noexcept;
    };

    struct DelayLine
    {
        std::vector<float> data;
        int write = 0;
        void prepare (int size);
        void reset();
        void push (float x) noexcept;
        float read (int delay) const noexcept;
    };

    void updateBandLayout();
    void analyseHop (const EngineParams& params, bool detectorSilent);
    void computeReduction (const EngineParams& params, bool detectorSilent);
    void applyDuck (float& left, float& right, const EngineParams& params, float mix, bool delta);
    void applyGraphicEq (float& left, float& right, const EngineParams& params);
    void pushHistory (float mainL, float mainR, float scL, float scR);
    bool graphicEqIsFlat (const EngineParams& params) const noexcept;
    bool isTransparent (const EngineParams& params, bool detectorSilent) const noexcept;
    float bandFocus (float freq, float lowHz, float highHz) const noexcept;
    void publishDisplay (bool detectorSilent);
    static void encodeMidSide (float l, float r, float& m, float& s) noexcept;
    static void decodeMidSide (float m, float s, float& l, float& r) noexcept;

    double sr = 48000.0;
    int maxBlock = 512;
    int latencySamples = 0;
    int hopCounter = 0;
    int hopSize = 128;
    int fftSize = 2048;
    int qualityDelay = 0;

    juce::dsp::FFT fft { 11 };
    juce::dsp::WindowingFunction<float> window { 2048, juce::dsp::WindowingFunction<float>::hann, true };

    std::vector<float> histMain;
    std::vector<float> histSc;
    std::vector<float> fftMain;
    std::vector<float> fftSc;
    std::vector<float> magMain;
    std::vector<float> magSc;
    int histWrite = 0;

    std::array<float, kNumDuckBands> bandFreq {};
    std::array<float, kNumDuckBands> bandQ {};
    std::array<float, kNumDuckBands> bandMain {};
    std::array<float, kNumDuckBands> bandSc {};
    std::array<float, kNumDuckBands> bandTarget {};
    std::array<float, kNumDuckBands> bandEnv {};
    std::array<float, kNumDuckBands> bandGain {};

    std::array<Biquad, kNumDuckBands> duckL {};
    std::array<Biquad, kNumDuckBands> duckR {};
    std::array<Biquad, kNumDuckBands> duckL2 {};
    std::array<Biquad, kNumDuckBands> duckR2 {};
    std::array<float, kNumDuckBands> lastDuckDb {};

    std::array<Biquad, kNumEqBands> eqL {};
    std::array<Biquad, kNumEqBands> eqR {};
    std::array<float, kNumEqBands> lastEqDb {};
    bool lastEqOn = true;

    DelayLine delayL, delayR, delayDryL, delayDryR;
    DelayLine lookScL, lookScR;

    juce::SmoothedValue<float> amountSmooth, mixSmooth, outSmooth, bypassSmooth;
    juce::SmoothedValue<float> attackCoeff, releaseCoeff;

    DisplayFrame display {};
    mutable juce::SpinLock displayLock;
    std::atomic<bool> usingExternal { false };

    float detectorRms = 0.0f;
    int lastLookaheadMode = ZeroLatency;
    int lastStereoMode = Stereo;
    bool primed = false;
};
} // namespace space
