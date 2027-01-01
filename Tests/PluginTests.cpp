#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Parameters.h"
#include "../Source/Presets.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
int gFails = 0;

void expect (bool cond, const juce::String& msg)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << msg << std::endl;
        ++gFails;
    }
    else
    {
        std::cout << "PASS: " << msg << std::endl;
    }
}

void setParam (SpaceinatorProcessor& proc, const juce::String& id, float denorm)
{
    if (auto* p = proc.apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (denorm));
}

bool enableSidechain (SpaceinatorProcessor& proc)
{
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add (juce::AudioChannelSet::stereo());
    layout.inputBuses.add (juce::AudioChannelSet::stereo());
    layout.outputBuses.add (juce::AudioChannelSet::stereo());
    return proc.setBusesLayout (layout);
}

void fillTone (juce::AudioBuffer<float>& b, int ch, double sr, float hz, float amp, int start)
{
    auto* x = b.getWritePointer (ch);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float t = static_cast<float> (start + i) / static_cast<float> (sr);
        x[i] = amp * std::sin (2.0f * juce::MathConstants<float>::pi * hz * t);
    }
}

float goertzel (const juce::AudioBuffer<float>& b, int ch, double sr, float hz, int start, int count)
{
    const float w = 2.0f * juce::MathConstants<float>::pi * hz / static_cast<float> (sr);
    const float coeff = 2.0f * std::cos (w);
    float s0 = 0, s1 = 0, s2 = 0;
    const auto* x = b.getReadPointer (ch);
    for (int i = 0; i < count; ++i)
    {
        s0 = x[start + i] + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    const float real = s1 - s2 * std::cos (w);
    const float imag = s2 * std::sin (w);
    return std::sqrt (real * real + imag * imag) / static_cast<float> (count);
}

bool buffersEqual (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int channels)
{
    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < a.getNumSamples(); ++i)
            if (a.getSample (c, i) != b.getSample (c, i))
                return false;
    return true;
}

int countClicks (const juce::AudioBuffer<float>& b, float jumpThreshold)
{
    int clicks = 0;
    for (int c = 0; c < juce::jmin (2, b.getNumChannels()); ++c)
    {
        for (int i = 2; i < b.getNumSamples(); ++i)
        {
            const float d1 = b.getSample (c, i) - b.getSample (c, i - 1);
            const float d0 = b.getSample (c, i - 1) - b.getSample (c, i - 2);
            if (std::abs (d1) > jumpThreshold && std::abs (d1) > 6.0f * std::abs (d0) + 0.02f)
                ++clicks;
        }
    }
    return clicks;
}
} // namespace

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    juce::ignoreUnused (argc, argv);

    constexpr double sr = 48000.0;
    constexpr int block = 256;

    SpaceinatorProcessor proc;
    expect (enableSidechain (proc), "stereo sidechain layout accepted");
    proc.prepareToPlay (sr, block);
    juce::MidiBuffer midi;

    expect (proc.getBusCount (true) >= 2, "processor exposes a sidechain input bus");
    expect (proc.getChannelCountOfBus (true, 1) == 2, "sidechain bus is stereo");

    // Bit-exact passthrough at Amount 0, including independent stereo.
    {
        space::resetToDefaults (proc.apvts);
        setParam (proc, space::ParameterIds::amount, 0.0f);
        proc.prepareToPlay (sr, block);

        juce::AudioBuffer<float> buf (4, block);
        juce::AudioBuffer<float> dry (2, block);
        bool exact = true;
        int samplePos = 0;
        for (int b = 0; b < 24; ++b)
        {
            buf.clear();
            for (int i = 0; i < block; ++i)
            {
                const float t = static_cast<float> (samplePos + i) / static_cast<float> (sr);
                buf.setSample (0, i, 0.37f * std::sin (2.0f * juce::MathConstants<float>::pi * 220.0f * t));
                buf.setSample (1, i, 0.29f * std::sin (2.0f * juce::MathConstants<float>::pi * 330.0f * t + 0.7f));
                buf.setSample (2, i, 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 60.0f * t));
                buf.setSample (3, i, 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 60.0f * t));
            }
            dry.copyFrom (0, 0, buf, 0, 0, block);
            dry.copyFrom (1, 0, buf, 1, 0, block);
            proc.processBlock (buf, midi);
            if (b >= 8)
                exact = exact && buffersEqual (dry, buf, 2);
            samplePos += block;
        }
        expect (exact, "Amount 0 is bit-exact stereo passthrough");
        expect (proc.getLatencySamples() == 0, "zero-latency mode reports 0 samples");
    }

    // No sidechain signal: silent detector, Amount up, still bit-exact.
    {
        space::resetToDefaults (proc.apvts);
        setParam (proc, space::ParameterIds::amount, 80.0f);
        proc.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (4, block);
        juce::AudioBuffer<float> dry (2, block);
        bool exact = true;
        int samplePos = 0;
        for (int b = 0; b < 20; ++b)
        {
            buf.clear();
            fillTone (buf, 0, sr, 110.0f, 0.4f, samplePos);
            fillTone (buf, 1, sr, 165.0f, 0.3f, samplePos);
            dry.copyFrom (0, 0, buf, 0, 0, block);
            dry.copyFrom (1, 0, buf, 1, 0, block);
            proc.processBlock (buf, midi);
            if (b >= 8)
                exact = exact && buffersEqual (dry, buf, 2);
            samplePos += block;
        }
        expect (exact, "silent sidechain is bit-exact passthrough");
    }

    // Frequency-selective ducking: kick-like 70 Hz sidechain cuts bass low end, leaves mids.
    {
        space::resetToDefaults (proc.apvts);
        setParam (proc, space::ParameterIds::amount, 90.0f);
        setParam (proc, space::ParameterIds::lowCut, 30.0f);
        setParam (proc, space::ParameterIds::highCut, 250.0f);
        setParam (proc, space::ParameterIds::sharpness, 70.0f);
        setParam (proc, space::ParameterIds::attack, 1.0f);
        setParam (proc, space::ParameterIds::release, 40.0f);
        setParam (proc, space::ParameterIds::lookahead, 0.0f);
        proc.prepareToPlay (sr, block);

        constexpr int blocks = 48;
        juce::AudioBuffer<float> out (2, blocks * block);
        juce::AudioBuffer<float> in (2, blocks * block);
        juce::AudioBuffer<float> buf (4, block);
        int samplePos = 0;
        for (int b = 0; b < blocks; ++b)
        {
            buf.clear();
            for (int i = 0; i < block; ++i)
            {
                const float t = static_cast<float> (samplePos + i) / static_cast<float> (sr);
                const float bass = 0.35f * std::sin (2.0f * juce::MathConstants<float>::pi * 70.0f * t)
                                 + 0.28f * std::sin (2.0f * juce::MathConstants<float>::pi * 900.0f * t);
                buf.setSample (0, i, bass);
                buf.setSample (1, i, bass * 0.92f);
                const float kick = 0.7f * std::sin (2.0f * juce::MathConstants<float>::pi * 70.0f * t);
                buf.setSample (2, i, kick);
                buf.setSample (3, i, kick);
                in.setSample (0, samplePos + i, bass);
                in.setSample (1, samplePos + i, bass * 0.92f);
            }
            proc.processBlock (buf, midi);
            out.copyFrom (0, samplePos, buf, 0, 0, block);
            out.copyFrom (1, samplePos, buf, 1, 0, block);
            samplePos += block;
        }

        const int start = blocks * block / 2;
        const int count = blocks * block / 2;
        const float inLow = goertzel (in, 0, sr, 70.0f, start, count);
        const float outLow = goertzel (out, 0, sr, 70.0f, start, count);
        const float inMid = goertzel (in, 0, sr, 900.0f, start, count);
        const float outMid = goertzel (out, 0, sr, 900.0f, start, count);
        const float lowDb = 20.0f * std::log10 (std::max (outLow, 1.0e-9f) / std::max (inLow, 1.0e-9f));
        const float midDb = 20.0f * std::log10 (std::max (outMid, 1.0e-9f) / std::max (inMid, 1.0e-9f));

        expect (lowDb < -4.0f, "kick sidechain cuts bass low end by " + juce::String (lowDb, 2) + " dB");
        expect (std::abs (midDb) < 1.5f, "bass mids stay within 1.5 dB (delta " + juce::String (midDb, 2) + " dB)");
        expect (lowDb < midDb - 3.0f, "ducking is frequency-selective");
    }

    // Quality mode reports lookahead latency.
    {
        setParam (proc, space::ParameterIds::lookahead, 1.0f);
        juce::AudioBuffer<float> buf (4, block);
        buf.clear();
        proc.processBlock (buf, midi);
        expect (proc.getLatencySamples() > 0, "quality mode reports lookahead latency");
        setParam (proc, space::ParameterIds::lookahead, 0.0f);
        proc.processBlock (buf, midi);
        expect (proc.getLatencySamples() == 0, "returning to zero-latency reports 0");
    }

    // Internal fallback when sidechain bus is disabled.
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (juce::AudioChannelSet::stereo());
        layout.inputBuses.add (juce::AudioChannelSet::disabled());
        layout.outputBuses.add (juce::AudioChannelSet::stereo());
        expect (proc.setBusesLayout (layout), "disabled sidechain layout accepted");
        proc.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (2, block);
        fillTone (buf, 0, sr, 200.0f, 0.2f, 0);
        fillTone (buf, 1, sr, 200.0f, 0.2f, 0);
        proc.processBlock (buf, midi);
        expect (! proc.isSidechainConnected(), "falls back to internal input when sidechain is disconnected");
        enableSidechain (proc);
        proc.prepareToPlay (sr, block);
    }

    // Parameter sweep should not click hard.
    {
        space::resetToDefaults (proc.apvts);
        setParam (proc, space::ParameterIds::amount, 40.0f);
        proc.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (4, block);
        int clicks = 0;
        int samplePos = 0;
        for (int step = 0; step <= 20; ++step)
        {
            setParam (proc, space::ParameterIds::amount, static_cast<float> (step) * 5.0f);
            for (int b = 0; b < 3; ++b)
            {
                buf.clear();
                fillTone (buf, 0, sr, 180.0f, 0.25f, samplePos);
                fillTone (buf, 1, sr, 180.0f, 0.25f, samplePos);
                fillTone (buf, 2, sr, 80.0f, 0.4f, samplePos);
                fillTone (buf, 3, sr, 80.0f, 0.4f, samplePos);
                proc.processBlock (buf, midi);
                clicks += countClicks (buf, 0.55f);
                samplePos += block;
            }
        }
        expect (clicks == 0, "amount sweep produces no clicks (clicks=" + juce::String (clicks) + ")");
    }

    expect (proc.getNumPrograms() >= 40, "factory bank is a full categorized set");
    expect (space::findFactoryPresetIndex ("Drums > Kick Key on Bass") >= 0, "kick-on-bass preset kept");
    expect (space::findFactoryPresetIndex ("Vocals > Lead Key on Guitars") >= 0, "lead-on-guitars preset kept");
    expect (space::findFactoryPresetIndex ("Vocals > Lead Key on Pads/Keys") >= 0, "lead-on-pads preset kept");
    expect (space::findFactoryPresetIndex ("Drums > Snare Key on Guitars") >= 0, "snare-on-guitars preset kept");
    expect (space::findFactoryPresetIndex ("Guitars > Lead Key on Rhythm Guitars") >= 0, "lead-on-rhythm preset kept");
    expect (space::findFactoryPresetIndex ("Bass > Bass Guitar Key on Drums") >= 0, "bass-on-drums preset exists");

    juce::StringArray categories;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        proc.setCurrentProgram (i);
        const auto& preset = space::getFactoryPresets()[static_cast<size_t> (i)];
        expect (proc.getProgramName (i) == juce::String (preset.name),
                "preset name matches bank: " + juce::String (preset.name));
        expect (juce::String (preset.description).isNotEmpty(),
                "preset has a description: " + juce::String (preset.name));
        expect (juce::String (preset.category).isNotEmpty() && juce::String (preset.keySource).isNotEmpty()
                    && juce::String (preset.target).isNotEmpty(),
                "preset has category, key, and target: " + juce::String (preset.name));
        if (! categories.contains (preset.category))
            categories.add (preset.category);

        auto valueOf = [&] (const char* id) -> float
        {
            if (auto* p = proc.apvts.getParameter (id))
                return p->convertFrom0to1 (p->getValue());
            return std::numeric_limits<float>::quiet_NaN();
        };

        const float amount = valueOf (space::ParameterIds::amount);
        const float low = valueOf (space::ParameterIds::lowCut);
        const float high = valueOf (space::ParameterIds::highCut);
        const float sharp = valueOf (space::ParameterIds::sharpness);
        const float attack = valueOf (space::ParameterIds::attack);
        const float release = valueOf (space::ParameterIds::release);
        const float mode = valueOf (space::ParameterIds::stereoMode);
        const float look = valueOf (space::ParameterIds::lookahead);
        const float out = valueOf (space::ParameterIds::outputGain);
        const float mix = valueOf (space::ParameterIds::mix);

        const bool rangesOk = amount >= 0.0f && amount <= 100.0f
                              && low >= 20.0f && low <= 20000.0f
                              && high >= 20.0f && high <= 20000.0f
                              && low < high
                              && sharp >= 0.0f && sharp <= 100.0f
                              && attack >= 0.1f && attack <= 80.0f
                              && release >= 10.0f && release <= 800.0f
                              && mode >= 0.0f && mode <= 3.0f
                              && look >= 0.0f && look <= 1.0f
                              && out >= -24.0f && out <= 24.0f
                              && mix >= 0.0f && mix <= 100.0f;
        expect (rangesOk, "preset ranges valid: " + juce::String (preset.name));

        bool eqFlat = true;
        for (int b = 0; b < space::kNumEqBands; ++b)
            eqFlat = eqFlat && std::abs (valueOf (space::kEqBandIds[static_cast<size_t> (b)])) < 0.01f;
        expect (eqFlat, "preset graphic EQ stays flat: " + juce::String (preset.name));

        juce::AudioBuffer<float> buf (4, block);
        buf.clear();
        fillTone (buf, 0, sr, 220.0f, 0.2f, 0);
        fillTone (buf, 1, sr, 220.0f, 0.2f, 0);
        fillTone (buf, 2, sr, 100.0f, 0.3f, 0);
        fillTone (buf, 3, sr, 100.0f, 0.3f, 0);
        proc.processBlock (buf, midi);
        bool finite = true;
        for (int c = 0; c < 2; ++c)
            for (int s = 0; s < block; ++s)
                finite = finite && std::isfinite (buf.getSample (c, s));
        expect (finite, "preset finite: " + proc.getProgramName (i));
    }

    expect (categories.contains ("Drums") && categories.contains ("Vocals")
                && categories.contains ("Guitars") && categories.contains ("Bass")
                && categories.contains ("Keys/Synths"),
            "preset browser categories cover the key sources");

    juce::MemoryBlock state;
    proc.getStateInformation (state);
    SpaceinatorProcessor restored;
    restored.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
    expect (restored.apvts.state.isValid(), "state restore valid");

    {
        proc.loadFactoryPreset (space::findFactoryPresetIndex ("Drums > Kick Key on Bass"));
        setParam (proc, space::ParameterIds::amount, 70.0f);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        expect (editor != nullptr, "editor created");
        editor->setSize (1120, 780);

        // Drive a few blocks so the spectrum has something to draw.
        juce::AudioBuffer<float> buf (4, block);
        for (int b = 0; b < 16; ++b)
        {
            buf.clear();
            fillTone (buf, 0, sr, 90.0f, 0.3f, b * block);
            fillTone (buf, 1, sr, 90.0f, 0.28f, b * block);
            fillTone (buf, 2, sr, 70.0f, 0.6f, b * block);
            fillTone (buf, 3, sr, 70.0f, 0.6f, b * block);
            proc.processBlock (buf, midi);
        }

        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        expect (image.isValid() && image.getWidth() > 0, "UI snapshot valid");
        juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile ("spaceinator-ui.png");
        if (argc > 1)
            out = juce::File (juce::String (argv[1]));
        juce::PNGImageFormat png;
        juce::FileOutputStream stream (out);
        expect (stream.openedOk() && png.writeImageToStream (image, stream), "wrote spaceinator-ui.png");
        std::cout << "UI snapshot: " << out.getFullPathName() << std::endl;

        if (auto* spaceEditor = dynamic_cast<SpaceinatorEditor*> (editor.get()))
        {
            spaceEditor->showPresetBrowser (true);
            auto browserImage = spaceEditor->createComponentSnapshot (spaceEditor->getLocalBounds(), true, 1.0f);
            expect (browserImage.isValid() && browserImage.getWidth() > 0, "preset browser snapshot valid");
            juce::File browserOut = juce::File::getCurrentWorkingDirectory().getChildFile ("spaceinator-presets.png");
            juce::FileOutputStream browserStream (browserOut);
            expect (browserStream.openedOk() && png.writeImageToStream (browserImage, browserStream),
                    "wrote spaceinator-presets.png");
            std::cout << "Preset browser snapshot: " << browserOut.getFullPathName() << std::endl;
        }
    }

    proc.releaseResources();

    if (gFails > 0)
    {
        std::cerr << gFails << " test(s) failed" << std::endl;
        return 1;
    }

    std::cout << "All tests passed" << std::endl;
    return 0;
}
