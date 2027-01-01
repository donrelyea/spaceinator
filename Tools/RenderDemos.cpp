#include "../Source/PluginProcessor.h"
#include "../Source/Parameters.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <cmath>
#include <iostream>

namespace
{
void writeWav (const juce::File& file, const juce::AudioBuffer<float>& buffer, double sr)
{
    file.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::FileOutputStream> stream (file.createOutputStream());
    if (stream == nullptr)
        return;
    std::unique_ptr<juce::AudioFormatWriter> writer (
        wav.createWriterFor (stream.get(), sr, static_cast<unsigned int> (buffer.getNumChannels()), 24, {}, 0));
    if (writer == nullptr)
        return;
    stream.release();
    writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

float envExp (int i, int n, float decay)
{
    return std::exp (-decay * static_cast<float> (i) / static_cast<float> (std::max (n, 1)));
}

void makeKick (juce::AudioBuffer<float>& kick, double sr)
{
    const int n = kick.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (sr);
        const float beat = std::fmod (t, 0.5f); // 120 BPM
        const int bi = static_cast<int> (beat * sr);
        float s = 0.0f;
        if (beat < 0.18f)
        {
            const float freq = 148.0f * std::exp (-beat * 18.0f) + 42.0f;
            s = 0.9f * envExp (bi, static_cast<int> (0.18 * sr), 5.5f)
                * std::sin (2.0f * juce::MathConstants<float>::pi * freq * beat);
            s += 0.12f * envExp (bi, static_cast<int> (0.02 * sr), 8.0f)
                 * ((i * 13) % 17) / 17.0f;
        }
        kick.setSample (0, i, s);
        kick.setSample (1, i, s);
    }
}

void makeBass (juce::AudioBuffer<float>& bass, double sr)
{
    const int n = bass.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (sr);
        const float f0 = 55.0f;
        float s = 0.34f * std::sin (2.0f * juce::MathConstants<float>::pi * f0 * t);
        s += 0.16f * std::sin (2.0f * juce::MathConstants<float>::pi * f0 * 2.0f * t);
        s += 0.08f * std::sin (2.0f * juce::MathConstants<float>::pi * f0 * 3.0f * t);
        s += 0.05f * std::sin (2.0f * juce::MathConstants<float>::pi * 880.0f * t);
        bass.setSample (0, i, s);
        bass.setSample (1, i, s * 0.96f);
    }
}

void makeVocal (juce::AudioBuffer<float>& vocal, double sr)
{
    const int n = vocal.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (sr);
        const float syll = 0.55f + 0.45f * std::sin (2.0f * juce::MathConstants<float>::pi * 3.2f * t);
        const float f0 = 196.0f + 8.0f * std::sin (2.0f * juce::MathConstants<float>::pi * 5.0f * t);
        float s = 0.22f * std::sin (2.0f * juce::MathConstants<float>::pi * f0 * t);
        s += 0.16f * std::sin (2.0f * juce::MathConstants<float>::pi * 720.0f * t);
        s += 0.12f * std::sin (2.0f * juce::MathConstants<float>::pi * 1220.0f * t);
        s += 0.08f * std::sin (2.0f * juce::MathConstants<float>::pi * 2480.0f * t);
        s *= syll;
        vocal.setSample (0, i, s);
        vocal.setSample (1, i, s * 0.9f);
    }
}

void makeGuitars (juce::AudioBuffer<float>& gtr, double sr)
{
    const int n = gtr.getNumSamples();
    const float freqsL[] = { 196.0f, 246.9f, 293.7f, 392.0f };
    const float freqsR[] = { 174.6f, 220.0f, 261.6f, 349.2f };
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (sr);
        float l = 0, r = 0;
        for (int k = 0; k < 4; ++k)
        {
            l += 0.08f * std::sin (2.0f * juce::MathConstants<float>::pi * freqsL[k] * t + 0.2f * k);
            r += 0.08f * std::sin (2.0f * juce::MathConstants<float>::pi * freqsR[k] * t + 0.4f * k);
            l += 0.05f * std::sin (2.0f * juce::MathConstants<float>::pi * freqsL[k] * 4.0f * t);
            r += 0.05f * std::sin (2.0f * juce::MathConstants<float>::pi * freqsR[k] * 4.0f * t);
            l += 0.035f * std::sin (2.0f * juce::MathConstants<float>::pi * freqsL[k] * 6.0f * t);
            r += 0.035f * std::sin (2.0f * juce::MathConstants<float>::pi * freqsR[k] * 6.0f * t);
        }
        gtr.setSample (0, i, l);
        gtr.setSample (1, i, r);
    }
}

void mixStereo (juce::AudioBuffer<float>& dest, const juce::AudioBuffer<float>& a,
                const juce::AudioBuffer<float>& b, float ga, float gb)
{
    dest.setSize (2, a.getNumSamples());
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < a.getNumSamples(); ++i)
            dest.setSample (c, i, a.getSample (c, i) * ga + b.getSample (c, i) * gb);
}

void processTrack (SpaceinatorProcessor& proc, juce::AudioBuffer<float>& track,
                   const juce::AudioBuffer<float>& side, int block)
{
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buf (4, block);
    int pos = 0;
    while (pos < track.getNumSamples())
    {
        const int n = std::min (block, track.getNumSamples() - pos);
        buf.setSize (4, n, false, false, true);
        buf.clear();
        buf.copyFrom (0, 0, track, 0, pos, n);
        buf.copyFrom (1, 0, track, 1, pos, n);
        buf.copyFrom (2, 0, side, 0, pos, n);
        buf.copyFrom (3, 0, side, 1, pos, n);
        proc.processBlock (buf, midi);
        track.copyFrom (0, pos, buf, 0, 0, n);
        track.copyFrom (1, pos, buf, 1, 0, n);
        pos += n;
    }
}
} // namespace

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const juce::File outDir = argc > 1 ? juce::File (juce::String (argv[1]))
                                       : juce::File::getCurrentWorkingDirectory().getChildFile ("demos");
    outDir.createDirectory();

    constexpr double sr = 48000.0;
    constexpr int seconds = 4;
    constexpr int n = static_cast<int> (sr) * seconds;
    constexpr int block = 256;

    juce::AudioBuffer<float> kick (2, n), bass (2, n), vocal (2, n), gtr (2, n);
    makeKick (kick, sr);
    makeBass (bass, sr);
    makeVocal (vocal, sr);
    makeGuitars (gtr, sr);

    auto enableSc = [] (SpaceinatorProcessor& proc)
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (juce::AudioChannelSet::stereo());
        layout.inputBuses.add (juce::AudioChannelSet::stereo());
        layout.outputBuses.add (juce::AudioChannelSet::stereo());
        proc.setBusesLayout (layout);
        proc.prepareToPlay (sr, block);
    };

    {
        SpaceinatorProcessor proc;
        enableSc (proc);
        proc.loadFactoryPreset (space::findFactoryPresetIndex ("Drums > Kick Key on Bass"));
        juce::AudioBuffer<float> ducked;
        ducked.makeCopyOf (bass);
        processTrack (proc, ducked, kick, block);

        juce::AudioBuffer<float> before, after;
        mixStereo (before, bass, kick, 0.85f, 0.9f);
        mixStereo (after, ducked, kick, 0.85f, 0.9f);
        writeWav (outDir.getChildFile ("kick-bass-before.wav"), before, sr);
        writeWav (outDir.getChildFile ("kick-bass-after.wav"), after, sr);
        writeWav (outDir.getChildFile ("bass-dry.wav"), bass, sr);
        writeWav (outDir.getChildFile ("bass-ducked.wav"), ducked, sr);
    }

    {
        SpaceinatorProcessor proc;
        enableSc (proc);
        proc.loadFactoryPreset (space::findFactoryPresetIndex ("Vocals > Lead Key on Guitars Aggressive"));
        juce::AudioBuffer<float> ducked;
        ducked.makeCopyOf (gtr);
        processTrack (proc, ducked, vocal, block);

        juce::AudioBuffer<float> before, after;
        mixStereo (before, gtr, vocal, 0.8f, 0.95f);
        mixStereo (after, ducked, vocal, 0.8f, 0.95f);
        writeWav (outDir.getChildFile ("vocal-guitars-before.wav"), before, sr);
        writeWav (outDir.getChildFile ("vocal-guitars-after.wav"), after, sr);
        writeWav (outDir.getChildFile ("guitars-dry.wav"), gtr, sr);
        writeWav (outDir.getChildFile ("guitars-ducked.wav"), ducked, sr);
    }

    std::cout << "Wrote demos to " << outDir.getFullPathName() << std::endl;
    return 0;
}
