#include "Engine.h"
#include <cmath>
#include <cstring>

namespace space
{
namespace
{
constexpr float kPi = juce::MathConstants<float>::pi;
constexpr float kMinHz = 30.0f;
constexpr float kMaxHz = 16000.0f;

float timeCoeff (float ms, float sampleRate) noexcept
{
    const float seconds = std::max (ms, 0.05f) * 0.001f;
    return std::exp (-1.0f / (seconds * sampleRate));
}

int hzToBin (float hz, int fftSize, double sampleRate) noexcept
{
    const int bin = juce::roundToInt (hz * static_cast<float> (fftSize) / static_cast<float> (sampleRate));
    return juce::jlimit (1, fftSize / 2 - 1, bin);
}
} // namespace

void Engine::Biquad::setIdentity() noexcept
{
    b0 = 1; b1 = 0; b2 = 0; a1 = 0; a2 = 0;
}

void Engine::Biquad::setPeaking (float freq, float q, float gainDb, float sampleRate) noexcept
{
    if (std::abs (gainDb) < 0.01f)
    {
        setIdentity();
        return;
    }

    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = 2.0f * kPi * juce::jlimit (10.0f, sampleRate * 0.45f, freq) / sampleRate;
    const float cosw = std::cos (w0);
    const float sinw = std::sin (w0);
    const float alpha = sinw / (2.0f * std::max (q, 0.05f));
    const float b0n = 1.0f + alpha * A;
    const float b1n = -2.0f * cosw;
    const float b2n = 1.0f - alpha * A;
    const float a0n = 1.0f + alpha / A;
    const float a1n = -2.0f * cosw;
    const float a2n = 1.0f - alpha / A;
    b0 = b0n / a0n;
    b1 = b1n / a0n;
    b2 = b2n / a0n;
    a1 = a1n / a0n;
    a2 = a2n / a0n;
}

void Engine::Biquad::setLowShelf (float freq, float gainDb, float sampleRate) noexcept
{
    if (std::abs (gainDb) < 0.01f)
    {
        setIdentity();
        return;
    }
    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = 2.0f * kPi * juce::jlimit (10.0f, sampleRate * 0.45f, freq) / sampleRate;
    const float cosw = std::cos (w0);
    const float sinw = std::sin (w0);
    const float alpha = sinw / 2.0f * std::sqrt (2.0f);
    const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;
    const float b0n = A * ((A + 1.0f) - (A - 1.0f) * cosw + twoSqrtAAlpha);
    const float b1n = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosw);
    const float b2n = A * ((A + 1.0f) - (A - 1.0f) * cosw - twoSqrtAAlpha);
    const float a0n = (A + 1.0f) + (A - 1.0f) * cosw + twoSqrtAAlpha;
    const float a1n = -2.0f * ((A - 1.0f) + (A + 1.0f) * cosw);
    const float a2n = (A + 1.0f) + (A - 1.0f) * cosw - twoSqrtAAlpha;
    b0 = b0n / a0n; b1 = b1n / a0n; b2 = b2n / a0n; a1 = a1n / a0n; a2 = a2n / a0n;
}

void Engine::Biquad::setHighShelf (float freq, float gainDb, float sampleRate) noexcept
{
    if (std::abs (gainDb) < 0.01f)
    {
        setIdentity();
        return;
    }
    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = 2.0f * kPi * juce::jlimit (10.0f, sampleRate * 0.45f, freq) / sampleRate;
    const float cosw = std::cos (w0);
    const float sinw = std::sin (w0);
    const float alpha = sinw / 2.0f * std::sqrt (2.0f);
    const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;
    const float b0n = A * ((A + 1.0f) + (A - 1.0f) * cosw + twoSqrtAAlpha);
    const float b1n = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw);
    const float b2n = A * ((A + 1.0f) + (A - 1.0f) * cosw - twoSqrtAAlpha);
    const float a0n = (A + 1.0f) - (A - 1.0f) * cosw + twoSqrtAAlpha;
    const float a1n = 2.0f * ((A - 1.0f) - (A + 1.0f) * cosw);
    const float a2n = (A + 1.0f) - (A - 1.0f) * cosw - twoSqrtAAlpha;
    b0 = b0n / a0n; b1 = b1n / a0n; b2 = b2n / a0n; a1 = a1n / a0n; a2 = a2n / a0n;
}

void Engine::DelayLine::prepare (int size)
{
    data.assign (static_cast<size_t> (std::max (size, 8)), 0.0f);
    write = 0;
}

void Engine::DelayLine::reset()
{
    std::fill (data.begin(), data.end(), 0.0f);
    write = 0;
}

void Engine::DelayLine::push (float x) noexcept
{
    if (data.empty())
        return;
    data[static_cast<size_t> (write)] = x;
    write = (write + 1) % static_cast<int> (data.size());
}

float Engine::DelayLine::read (int delay) const noexcept
{
    if (data.empty())
        return 0.0f;
    const int n = static_cast<int> (data.size());
    int idx = write - 1 - delay;
    while (idx < 0)
        idx += n;
    return data[static_cast<size_t> (idx % n)];
}

int Engine::computeLatencySamples (int lookaheadMode) const noexcept
{
    if (lookaheadMode == QualityLookahead)
        return std::max (1, juce::roundToInt (kQualityLookaheadMs * 0.001 * sr));
    return 0;
}

void Engine::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate > 0.0 ? sampleRate : 48000.0;
    maxBlock = std::max (maxBlockSize, 16);
    fftSize = 2048;
    hopSize = 128;
    qualityDelay = computeLatencySamples (QualityLookahead);
    latencySamples = 0;

    histMain.assign (static_cast<size_t> (fftSize), 0.0f);
    histSc.assign (static_cast<size_t> (fftSize), 0.0f);
    fftMain.assign (static_cast<size_t> (fftSize * 2), 0.0f);
    fftSc.assign (static_cast<size_t> (fftSize * 2), 0.0f);
    magMain.assign (static_cast<size_t> (fftSize / 2 + 1), 0.0f);
    magSc.assign (static_cast<size_t> (fftSize / 2 + 1), 0.0f);

    const int delaySize = qualityDelay + maxBlock + 8;
    delayL.prepare (delaySize);
    delayR.prepare (delaySize);
    delayDryL.prepare (delaySize);
    delayDryR.prepare (delaySize);
    lookScL.prepare (delaySize);
    lookScR.prepare (delaySize);

    amountSmooth.reset (sr, 0.012);
    mixSmooth.reset (sr, 0.012);
    outSmooth.reset (sr, 0.012);
    bypassSmooth.reset (sr, 0.010);
    amountSmooth.setCurrentAndTargetValue (0.0f);
    mixSmooth.setCurrentAndTargetValue (1.0f);
    outSmooth.setCurrentAndTargetValue (1.0f);
    bypassSmooth.setCurrentAndTargetValue (1.0f);

    updateBandLayout();
    reset();
}

void Engine::reset()
{
    histWrite = 0;
    hopCounter = 0;
    detectorRms = 0.0f;
    primed = false;
    std::fill (histMain.begin(), histMain.end(), 0.0f);
    std::fill (histSc.begin(), histSc.end(), 0.0f);
    magMain.assign (magMain.size(), 0.0f);
    magSc.assign (magSc.size(), 0.0f);
    bandMain.fill (0.0f);
    bandSc.fill (0.0f);
    bandTarget.fill (0.0f);
    bandEnv.fill (0.0f);
    bandGain.fill (1.0f);
    lastDuckDb.fill (0.0f);
    lastEqDb.fill (999.0f);
    lastEqOn = true;
    lastLookaheadMode = ZeroLatency;
    lastStereoMode = Stereo;

    for (auto& f : duckL) { f.reset(); f.setIdentity(); }
    for (auto& f : duckR) { f.reset(); f.setIdentity(); }
    for (auto& f : duckL2) { f.reset(); f.setIdentity(); }
    for (auto& f : duckR2) { f.reset(); f.setIdentity(); }
    for (auto& f : eqL) { f.reset(); f.setIdentity(); }
    for (auto& f : eqR) { f.reset(); f.setIdentity(); }

    delayL.reset(); delayR.reset(); delayDryL.reset(); delayDryR.reset();
    lookScL.reset(); lookScR.reset();

    DisplayFrame empty;
    {
        const juce::SpinLock::ScopedLockType lock (displayLock);
        display = empty;
    }
    usingExternal.store (false);
}

void Engine::updateBandLayout()
{
    const float logMin = std::log (kMinHz);
    const float logMax = std::log (std::min (kMaxHz, static_cast<float> (sr * 0.45)));
    for (int i = 0; i < kNumDuckBands; ++i)
    {
        const float t = (static_cast<float> (i) + 0.5f) / static_cast<float> (kNumDuckBands);
        bandFreq[static_cast<size_t> (i)] = std::exp (logMin + t * (logMax - logMin));
        const float t0 = static_cast<float> (i) / static_cast<float> (kNumDuckBands);
        const float t1 = static_cast<float> (i + 1) / static_cast<float> (kNumDuckBands);
        const float f0 = std::exp (logMin + t0 * (logMax - logMin));
        const float f1 = std::exp (logMin + t1 * (logMax - logMin));
        const float ratio = std::max (f1 / std::max (f0, 1.0f), 1.01f);
        bandQ[static_cast<size_t> (i)] = std::sqrt (ratio) / (ratio - 1.0f);
    }
}

void Engine::encodeMidSide (float l, float r, float& m, float& s) noexcept
{
    m = 0.5f * (l + r);
    s = 0.5f * (l - r);
}

void Engine::decodeMidSide (float m, float s, float& l, float& r) noexcept
{
    l = m + s;
    r = m - s;
}

bool Engine::graphicEqIsFlat (const EngineParams& params) const noexcept
{
    if (! params.eqOn)
        return true;
    for (float g : params.eqDb)
        if (std::abs (g) > 0.001f)
            return false;
    return true;
}

bool Engine::isTransparent (const EngineParams& params, bool detectorSilent) const noexcept
{
    const bool amountZero = params.amount <= 1.0e-6f;
    const bool mixFull = params.mix >= 0.999f;
    const bool outUnity = std::abs (params.outputGainDb) < 1.0e-4f;
    return (amountZero || detectorSilent)
           && mixFull
           && outUnity
           && ! params.delta
           && graphicEqIsFlat (params)
           && params.lookaheadMode == ZeroLatency;
}

float Engine::bandFocus (float freq, float lowHz, float highHz) const noexcept
{
    const float lo = std::min (lowHz, highHz);
    const float hi = std::max (lowHz, highHz);
    if (freq < lo)
    {
        const float oct = std::log2 (std::max (lo, 1.0f) / std::max (freq, 1.0f));
        return juce::jlimit (0.0f, 1.0f, 1.0f - oct / 0.35f);
    }
    if (freq > hi)
    {
        const float oct = std::log2 (freq / std::max (hi, 1.0f));
        return juce::jlimit (0.0f, 1.0f, 1.0f - oct / 0.35f);
    }
    return 1.0f;
}

void Engine::pushHistory (float mainL, float mainR, float scL, float scR)
{
    const float mainM = 0.5f * (mainL + mainR);
    const float scM = 0.5f * (scL + scR);
    histMain[static_cast<size_t> (histWrite)] = mainM;
    histSc[static_cast<size_t> (histWrite)] = scM;
    histWrite = (histWrite + 1) % fftSize;
}

void Engine::analyseHop (const EngineParams& params, bool detectorSilent)
{
    juce::ignoreUnused (params);
    std::fill (fftMain.begin(), fftMain.end(), 0.0f);
    std::fill (fftSc.begin(), fftSc.end(), 0.0f);

    for (int i = 0; i < fftSize; ++i)
    {
        const int idx = (histWrite + i) % fftSize;
        fftMain[static_cast<size_t> (i)] = histMain[static_cast<size_t> (idx)];
        fftSc[static_cast<size_t> (i)] = histSc[static_cast<size_t> (idx)];
    }

    window.multiplyWithWindowingTable (fftMain.data(), static_cast<size_t> (fftSize));
    window.multiplyWithWindowingTable (fftSc.data(), static_cast<size_t> (fftSize));
    fft.performFrequencyOnlyForwardTransform (fftMain.data());
    fft.performFrequencyOnlyForwardTransform (fftSc.data());

    const int bins = fftSize / 2;
    for (int i = 0; i <= bins; ++i)
    {
        magMain[static_cast<size_t> (i)] = fftMain[static_cast<size_t> (i)];
        magSc[static_cast<size_t> (i)] = fftSc[static_cast<size_t> (i)];
    }

    for (int b = 0; b < kNumDuckBands; ++b)
    {
        const float f = bandFreq[static_cast<size_t> (b)];
        const float fLo = f / 1.12f;
        const float fHi = f * 1.12f;
        const int i0 = hzToBin (fLo, fftSize, sr);
        const int i1 = hzToBin (fHi, fftSize, sr);
        float sumM = 0.0f, sumS = 0.0f;
        int count = 0;
        for (int i = i0; i <= i1; ++i)
        {
            sumM += magMain[static_cast<size_t> (i)];
            sumS += magSc[static_cast<size_t> (i)];
            ++count;
        }
        const float inv = count > 0 ? 1.0f / static_cast<float> (count) : 0.0f;
        bandMain[static_cast<size_t> (b)] = sumM * inv;
        bandSc[static_cast<size_t> (b)] = detectorSilent ? 0.0f : sumS * inv;
    }
}

void Engine::computeReduction (const EngineParams& params, bool detectorSilent)
{
    float scPeak = 1.0e-9f;
    for (int b = 0; b < kNumDuckBands; ++b)
        scPeak = std::max (scPeak, bandSc[static_cast<size_t> (b)]);

    const float sharp = clamp01 (params.sharpness);
    const float amount = clamp01 (params.amount);
    const float hopSec = static_cast<float> (hopSize) / static_cast<float> (sr);
    const float att = timeCoeff (params.attackMs, 1.0f / hopSec);
    const float rel = timeCoeff (params.releaseMs, 1.0f / hopSec);
    const float peakDb = gainToDb (scPeak);
    // Higher sharpness raises the sidechain floor so only stronger overlaps duck.
    const float floorDb = juce::jmap (sharp, peakDb - 36.0f, peakDb - 14.0f);

    std::array<float, kNumDuckBands> raw {};
    for (int b = 0; b < kNumDuckBands; ++b)
    {
        const float sc = bandSc[static_cast<size_t> (b)];
        const float main = bandMain[static_cast<size_t> (b)];
        const float scDb = gainToDb (sc);
        const float presence = juce::jlimit (0.0f, 1.0f, (scDb - floorDb) / 12.0f);
        const float both = (main > 1.0e-6f && sc > 1.0e-6f) ? 1.0f : presence;
        const float focus = bandFocus (bandFreq[static_cast<size_t> (b)], params.lowCutHz, params.highCutHz);
        float depth = detectorSilent ? 0.0f : amount * presence * both * focus;
        depth = juce::jlimit (0.0f, 1.0f, depth);
        raw[static_cast<size_t> (b)] = depth;
    }

    // Frequency smoothing: low sharpness spreads the cut, high sharpness keeps it tight.
    const int radius = sharp > 0.75f ? 0 : (sharp > 0.4f ? 1 : 2);
    for (int b = 0; b < kNumDuckBands; ++b)
    {
        float acc = 0.0f, wsum = 0.0f;
        for (int k = -radius; k <= radius; ++k)
        {
            const int j = b + k;
            if (j < 0 || j >= kNumDuckBands)
                continue;
            const float w = 1.0f / (1.0f + static_cast<float> (std::abs (k)));
            acc += raw[static_cast<size_t> (j)] * w;
            wsum += w;
        }
        const float target = wsum > 0.0f ? acc / wsum : 0.0f;
        float env = bandEnv[static_cast<size_t> (b)];
        if (target > env)
            env = target + att * (env - target);
        else
            env = target + rel * (env - target);
        bandEnv[static_cast<size_t> (b)] = env;
        bandTarget[static_cast<size_t> (b)] = target;
        bandGain[static_cast<size_t> (b)] = dbToGain (-env * kMaxDuckDb);
    }
}

void Engine::applyDuck (float& left, float& right, const EngineParams& params, float mix, bool delta)
{
    float procL = left;
    float procR = right;
    float dryL = left;
    float dryR = right;

    const int mode = params.stereoMode;
    if (mode == MidSide || mode == MidOnly || mode == SideOnly)
    {
        float m, s, dm, ds;
        encodeMidSide (left, right, m, s);
        dm = m; ds = s;
        if (mode != SideOnly)
        {
            for (int b = 0; b < kNumDuckBands; ++b)
            {
                m = duckL[static_cast<size_t> (b)].process (m);
                m = duckL2[static_cast<size_t> (b)].process (m);
            }
        }
        if (mode != MidOnly)
        {
            for (int b = 0; b < kNumDuckBands; ++b)
            {
                s = duckR[static_cast<size_t> (b)].process (s);
                s = duckR2[static_cast<size_t> (b)].process (s);
            }
        }
        decodeMidSide (m, s, procL, procR);
        decodeMidSide (dm, ds, dryL, dryR);
    }
    else
    {
        for (int b = 0; b < kNumDuckBands; ++b)
        {
            procL = duckL[static_cast<size_t> (b)].process (procL);
            procL = duckL2[static_cast<size_t> (b)].process (procL);
            procR = duckR[static_cast<size_t> (b)].process (procR);
            procR = duckR2[static_cast<size_t> (b)].process (procR);
        }
    }

    float wetL = procL;
    float wetR = procR;
    if (delta)
    {
        wetL = dryL - procL;
        wetR = dryR - procR;
    }

    left = dryL * (1.0f - mix) + wetL * mix;
    right = dryR * (1.0f - mix) + wetR * mix;
}

void Engine::applyGraphicEq (float& left, float& right, const EngineParams& params)
{
    if (! params.eqOn || graphicEqIsFlat (params))
        return;

    bool changed = params.eqOn != lastEqOn;
    for (int i = 0; i < kNumEqBands; ++i)
        if (std::abs (params.eqDb[static_cast<size_t> (i)] - lastEqDb[static_cast<size_t> (i)]) > 0.001f)
            changed = true;

    if (changed)
    {
        const float srF = static_cast<float> (sr);
        eqL[0].setLowShelf (kEqFrequencies[0], params.eqDb[0], srF);
        eqR[0].setLowShelf (kEqFrequencies[0], params.eqDb[0], srF);
        for (int i = 1; i < kNumEqBands - 1; ++i)
        {
            eqL[static_cast<size_t> (i)].setPeaking (kEqFrequencies[static_cast<size_t> (i)], 1.4f,
                                                    params.eqDb[static_cast<size_t> (i)], srF);
            eqR[static_cast<size_t> (i)].setPeaking (kEqFrequencies[static_cast<size_t> (i)], 1.4f,
                                                    params.eqDb[static_cast<size_t> (i)], srF);
        }
        eqL[static_cast<size_t> (kNumEqBands - 1)].setHighShelf (kEqFrequencies[static_cast<size_t> (kNumEqBands - 1)],
                                                                params.eqDb[static_cast<size_t> (kNumEqBands - 1)], srF);
        eqR[static_cast<size_t> (kNumEqBands - 1)].setHighShelf (kEqFrequencies[static_cast<size_t> (kNumEqBands - 1)],
                                                                params.eqDb[static_cast<size_t> (kNumEqBands - 1)], srF);
        for (int i = 0; i < kNumEqBands; ++i)
            lastEqDb[static_cast<size_t> (i)] = params.eqDb[static_cast<size_t> (i)];
        lastEqOn = params.eqOn;
    }

    for (int i = 0; i < kNumEqBands; ++i)
    {
        left = eqL[static_cast<size_t> (i)].process (left);
        right = eqR[static_cast<size_t> (i)].process (right);
    }
}

void Engine::publishDisplay (bool detectorSilent)
{
    DisplayFrame frame;
    const float logMin = std::log (20.0f);
    const float logMax = std::log (20000.0f);
    const int bins = fftSize / 2;

    auto magToDisp = [] (float mag) -> float
    {
        const float db = gainToDb (mag / 64.0f);
        return juce::jlimit (0.0f, 1.0f, (db + 84.0f) / 84.0f);
    };

    for (int i = 0; i < kNumDisplayBins; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (kNumDisplayBins - 1);
        const float hz = std::exp (logMin + t * (logMax - logMin));
        const int bin = juce::jlimit (1, bins - 1, hzToBin (hz, fftSize, sr));
        frame.track[static_cast<size_t> (i)] = magToDisp (magMain[static_cast<size_t> (bin)]);
        frame.sidechain[static_cast<size_t> (i)] = magToDisp (magSc[static_cast<size_t> (bin)]);

        float red = 0.0f;
        float best = 1.0e9f;
        for (int b = 0; b < kNumDuckBands; ++b)
        {
            const float d = std::abs (std::log (hz / bandFreq[static_cast<size_t> (b)]));
            if (d < best)
            {
                best = d;
                red = bandEnv[static_cast<size_t> (b)] * kMaxDuckDb;
            }
        }
        frame.reduction[static_cast<size_t> (i)] = juce::jlimit (0.0f, 1.0f, red / kMaxDuckDb);
        frame.maxReductionDb = std::max (frame.maxReductionDb, red);
    }

    frame.usingExternalSidechain = usingExternal.load();
    frame.detectorSilent = detectorSilent;

    const juce::SpinLock::ScopedLockType lock (displayLock);
    display = frame;
}

DisplayFrame Engine::getDisplayFrame() const
{
    const juce::SpinLock::ScopedLockType lock (displayLock);
    return display;
}

void Engine::process (juce::AudioBuffer<float>& main,
                      const juce::AudioBuffer<float>* sidechain,
                      bool sidechainConnected,
                      const EngineParams& params)
{
    const int n = main.getNumSamples();
    if (n <= 0)
        return;

    usingExternal.store (sidechainConnected);
    latencySamples = computeLatencySamples (params.lookaheadMode);

    auto* left = main.getWritePointer (0);
    auto* right = main.getNumChannels() > 1 ? main.getWritePointer (1) : left;

    const float* scL = nullptr;
    const float* scR = nullptr;
    juce::AudioBuffer<float> internalSc;
    if (sidechainConnected && sidechain != nullptr && sidechain->getNumChannels() > 0)
    {
        scL = sidechain->getReadPointer (0);
        scR = sidechain->getNumChannels() > 1 ? sidechain->getReadPointer (1) : scL;
    }
    else
    {
        scL = left;
        scR = right;
    }

    float blockPeak = 0.0f;
    for (int i = 0; i < n; ++i)
        blockPeak = std::max (blockPeak, std::max (std::abs (scL[i]), std::abs (scR[i])));
    detectorRms = 0.85f * detectorRms + 0.15f * blockPeak;
    const bool detectorSilent = detectorRms < kSidechainSilence && blockPeak < kSidechainSilence;

    amountSmooth.setTargetValue (clamp01 (params.amount));
    mixSmooth.setTargetValue (clamp01 (params.mix));
    outSmooth.setTargetValue (dbToGain (params.outputGainDb));

    // Desired dry state ignores the bypass smoother. Including bypass.isSmoothing()
    // here created a deadlock: fading toward dry made the next block decide "not dry"
    // and reverse the fade, so the hard passthrough path never engaged.
    const bool wantDry = isTransparent (params, detectorSilent)
                         && ! amountSmooth.isSmoothing()
                         && ! mixSmooth.isSmoothing()
                         && ! outSmooth.isSmoothing();

    if (params.lookaheadMode != lastLookaheadMode)
    {
        delayL.reset(); delayR.reset(); delayDryL.reset(); delayDryR.reset();
        lastLookaheadMode = params.lookaheadMode;
        bypassSmooth.setCurrentAndTargetValue (0.0f);
    }
    bypassSmooth.setTargetValue (wantDry ? 1.0f : 0.0f);

    if (wantDry && bypassSmooth.getCurrentValue() >= 0.999f && ! bypassSmooth.isSmoothing())
    {
        for (int i = 0; i < n; ++i)
        {
            pushHistory (left[i], right[i], scL[i], scR[i]);
            delayL.push (left[i]);
            delayR.push (right[i]);
            delayDryL.push (left[i]);
            delayDryR.push (right[i]);
            ++hopCounter;
            if (hopCounter >= hopSize)
            {
                hopCounter = 0;
                analyseHop (params, true);
                computeReduction (params, true);
                publishDisplay (true);
            }
        }
        amountSmooth.setCurrentAndTargetValue (clamp01 (params.amount));
        mixSmooth.setCurrentAndTargetValue (clamp01 (params.mix));
        outSmooth.setCurrentAndTargetValue (dbToGain (params.outputGainDb));
        bypassSmooth.setCurrentAndTargetValue (1.0f);
        primed = true;
        return;
    }

    const float qSharp = juce::jmap (clamp01 (params.sharpness), 0.7f, 1.55f);
    bool duckChanged = false;
    for (int b = 0; b < kNumDuckBands; ++b)
    {
        const float gdb = -bandEnv[static_cast<size_t> (b)] * kMaxDuckDb * clamp01 (params.amount);
        if (std::abs (gdb - lastDuckDb[static_cast<size_t> (b)]) > 0.02f)
            duckChanged = true;
        lastDuckDb[static_cast<size_t> (b)] = gdb;
    }
    if (duckChanged || ! primed || params.stereoMode != lastStereoMode)
    {
        const float srF = static_cast<float> (sr);
        for (int b = 0; b < kNumDuckBands; ++b)
        {
            const float gdb = lastDuckDb[static_cast<size_t> (b)];
            const float q = bandQ[static_cast<size_t> (b)] * qSharp;
            duckL[static_cast<size_t> (b)].setPeaking (bandFreq[static_cast<size_t> (b)], q, gdb * 0.62f, srF);
            duckR[static_cast<size_t> (b)].setPeaking (bandFreq[static_cast<size_t> (b)], q, gdb * 0.62f, srF);
            duckL2[static_cast<size_t> (b)].setPeaking (bandFreq[static_cast<size_t> (b)], q * 0.85f, gdb * 0.38f, srF);
            duckR2[static_cast<size_t> (b)].setPeaking (bandFreq[static_cast<size_t> (b)], q * 0.85f, gdb * 0.38f, srF);
        }
        lastStereoMode = params.stereoMode;
    }

    const int delaySamps = computeLatencySamples (params.lookaheadMode);

    for (int i = 0; i < n; ++i)
    {
        const float inL = left[i];
        const float inR = right[i];
        const float detL = scL[i];
        const float detR = scR[i];

        pushHistory (inL, inR, detL, detR);
        delayL.push (inL);
        delayR.push (inR);
        delayDryL.push (inL);
        delayDryR.push (inR);

        ++hopCounter;
        if (hopCounter >= hopSize)
        {
            hopCounter = 0;
            analyseHop (params, detectorSilent);
            computeReduction (params, detectorSilent);
            publishDisplay (detectorSilent);

            const float qNow = juce::jmap (clamp01 (params.sharpness), 0.7f, 1.55f);
            const float srF = static_cast<float> (sr);
            const float amt = amountSmooth.getCurrentValue();
            for (int b = 0; b < kNumDuckBands; ++b)
            {
                const float gdb = -bandEnv[static_cast<size_t> (b)] * kMaxDuckDb * amt;
                lastDuckDb[static_cast<size_t> (b)] = gdb;
                const float q = bandQ[static_cast<size_t> (b)] * qNow;
                duckL[static_cast<size_t> (b)].setPeaking (bandFreq[static_cast<size_t> (b)], q, gdb * 0.62f, srF);
                duckR[static_cast<size_t> (b)].setPeaking (bandFreq[static_cast<size_t> (b)], q, gdb * 0.62f, srF);
                duckL2[static_cast<size_t> (b)].setPeaking (bandFreq[static_cast<size_t> (b)], q * 0.85f, gdb * 0.38f, srF);
                duckR2[static_cast<size_t> (b)].setPeaking (bandFreq[static_cast<size_t> (b)], q * 0.85f, gdb * 0.38f, srF);
            }
        }

        float workL = delaySamps > 0 ? delayL.read (delaySamps) : inL;
        float workR = delaySamps > 0 ? delayR.read (delaySamps) : inR;
        const float dryL = delaySamps > 0 ? delayDryL.read (delaySamps) : inL;
        const float dryR = delaySamps > 0 ? delayDryR.read (delaySamps) : inR;

        const float mix = mixSmooth.getNextValue();
        const float bypass = bypassSmooth.getNextValue();
        amountSmooth.getNextValue();

        applyDuck (workL, workR, params, mix, params.delta);
        applyGraphicEq (workL, workR, params);
        const float g = outSmooth.getNextValue();
        workL *= g;
        workR *= g;

        if (bypass > 0.0f)
        {
            workL = workL * (1.0f - bypass) + dryL * bypass;
            workR = workR * (1.0f - bypass) + dryR * bypass;
        }

        if (! std::isfinite (workL)) workL = 0.0f;
        if (! std::isfinite (workR)) workR = 0.0f;

        left[i] = workL;
        if (right != left)
            right[i] = workR;
    }

    primed = true;
}
} // namespace space
