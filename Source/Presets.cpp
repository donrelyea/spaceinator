#include "Presets.h"

namespace space
{
namespace
{
FactoryPreset make (const char* name, const char* category, const char* keySource, const char* target,
                    const char* description, float amount, float lowCut, float highCut, float sharpness,
                    float attack, float release, int stereoMode, int lookahead)
{
    FactoryPreset p;
    p.name = name;
    p.category = category;
    p.keySource = keySource;
    p.target = target;
    p.description = description;
    p.amount = amount;
    p.lowCut = lowCut;
    p.highCut = highCut;
    p.sharpness = sharpness;
    p.attack = attack;
    p.release = release;
    p.stereoMode = stereoMode;
    p.lookahead = lookahead;
    return p;
}
} // namespace

const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets {
        make ("Init", "Utility", "None", "Any",
              "Clean start. Amount is 0, so the track passes through until you raise it.",
              0.0f, 30.0f, 12000.0f, 45.0f, 4.0f, 90.0f, Stereo, ZeroLatency),

        // Drums: percussive keys, fast attack/release, sharp focus, Quality lookahead.
        make ("Drums > Kick Key on Bass Gentle", "Drums", "Kick", "Bass",
              "Light kick pocket in the bass, about 40-120 Hz, with a fast grab and release.",
              36.0f, 40.0f, 120.0f, 62.0f, 2.2f, 100.0f, Stereo, QualityLookahead),
        make ("Drums > Kick Key on Bass", "Drums", "Kick", "Bass",
              "Medium kick key on bass. Ducks the kick fundamental so the bass stays out of the beater.",
              58.0f, 40.0f, 120.0f, 68.0f, 1.2f, 70.0f, Stereo, QualityLookahead),
        make ("Drums > Kick Key on Bass Aggressive", "Drums", "Kick", "Bass",
              "Deep kick pocket. Strong low-end duck with a very fast attack and short release.",
              82.0f, 38.0f, 140.0f, 76.0f, 0.6f, 48.0f, Stereo, QualityLookahead),
        make ("Drums > Kick Key on Bass Zero Latency", "Drums", "Kick", "Bass",
              "Same kick-on-bass job with no lookahead, for live or latency-sensitive sessions.",
              58.0f, 40.0f, 120.0f, 68.0f, 1.0f, 70.0f, Stereo, ZeroLatency),
        make ("Drums > Kick Key on Synth Pad Gentle", "Drums", "Kick", "Synth Pad",
              "Gentle kick dip in a pad's low body so the downbeat stays clear.",
              32.0f, 40.0f, 220.0f, 55.0f, 2.5f, 110.0f, Stereo, QualityLookahead),
        make ("Drums > Kick Key on Synth Pad", "Drums", "Kick", "Synth Pad",
              "Kick key on a synth pad. Clears the pad's low end on each kick without thinning the pad.",
              54.0f, 40.0f, 250.0f, 60.0f, 1.5f, 90.0f, Stereo, QualityLookahead),
        make ("Drums > Kick Key on Synth Pad Aggressive", "Drums", "Kick", "Synth Pad",
              "Harder kick hole in the pad. Wider low focus and a stronger duck.",
              78.0f, 36.0f, 320.0f, 70.0f, 0.8f, 60.0f, Stereo, QualityLookahead),

        make ("Drums > Snare Key on Guitars Gentle", "Drums", "Snare", "Guitars",
              "Light snare space in guitars, covering body and crack without a big level drop.",
              34.0f, 160.0f, 4800.0f, 58.0f, 2.4f, 110.0f, Stereo, QualityLookahead),
        make ("Drums > Snare Key on Guitars", "Drums", "Snare", "Guitars",
              "Snare key on guitars. Focuses on snare body around 150-300 Hz and crack around 2-5 kHz.",
              58.0f, 150.0f, 5000.0f, 66.0f, 1.2f, 75.0f, Stereo, QualityLookahead),
        make ("Drums > Snare Key on Guitars Aggressive", "Drums", "Snare", "Guitars",
              "Strong snare carve in guitars. Fast attack, short release, sharp selectivity.",
              82.0f, 150.0f, 5200.0f, 74.0f, 0.7f, 50.0f, Stereo, QualityLookahead),
        make ("Drums > Snare Key on Keys", "Drums", "Snare", "Keys",
              "Snare key on piano or keys so the backbeat cuts through the midrange.",
              52.0f, 150.0f, 5000.0f, 64.0f, 1.4f, 80.0f, Stereo, QualityLookahead),

        make ("Drums > Kit Key on Guitar Bus Gentle", "Drums", "Full Kit / Drum Bus", "Guitar Bus",
              "Gentle kit key on a guitar bus. Lets the drums speak without pumping the guitars.",
              30.0f, 80.0f, 6000.0f, 48.0f, 2.8f, 120.0f, Stereo, QualityLookahead),
        make ("Drums > Kit Key on Guitar Bus", "Drums", "Full Kit / Drum Bus", "Guitar Bus",
              "Drum bus key on a guitar bus. Medium duck across the kit's main clash range.",
              50.0f, 70.0f, 7000.0f, 54.0f, 2.0f, 100.0f, Stereo, QualityLookahead),
        make ("Drums > Kit Key on Guitar Bus Aggressive", "Drums", "Full Kit / Drum Bus", "Guitar Bus",
              "Aggressive kit key on guitars. Deeper, faster ducking when the kit needs the front.",
              74.0f, 60.0f, 8000.0f, 62.0f, 1.0f, 70.0f, Stereo, QualityLookahead),
        make ("Drums > Kit Key on Bass", "Drums", "Full Kit / Drum Bus", "Bass",
              "Kit key on bass, focused on the low clash so kick and toms stay defined.",
              56.0f, 40.0f, 250.0f, 60.0f, 1.6f, 85.0f, Stereo, QualityLookahead),

        make ("Drums > Hats Key on Guitars", "Drums", "Hats/Cymbals", "Guitars",
              "Hat and cymbal key on guitars. Fast, tight duck in the top end only.",
              48.0f, 5000.0f, 12000.0f, 72.0f, 0.6f, 45.0f, Stereo, QualityLookahead),
        make ("Drums > Hats Key on Pads", "Drums", "Hats/Cymbals", "Pads",
              "Hats key on pads so the shimmer stays audible without dulling the pad.",
              42.0f, 5500.0f, 13000.0f, 68.0f, 0.8f, 55.0f, SideOnly, ZeroLatency),

        // Vocals: slower timing, presence focus, gentler selectivity, moderate depth.
        make ("Vocals > Lead Key on Guitars Gentle", "Vocals", "Lead Vocal", "Guitars",
              "Gentle lead-vocal key on guitars. Mid-only, slow and smooth, so the guitars do not pump.",
              30.0f, 400.0f, 4500.0f, 32.0f, 22.0f, 320.0f, MidOnly, ZeroLatency),
        make ("Vocals > Lead Key on Guitars", "Vocals", "Lead Vocal", "Guitars",
              "Lead vocal key on guitars. Mid-only duck in the presence range, moderate depth.",
              46.0f, 300.0f, 5000.0f, 36.0f, 16.0f, 240.0f, MidOnly, ZeroLatency),
        make ("Vocals > Lead Key on Guitars Aggressive", "Vocals", "Lead Vocal", "Guitars",
              "Stronger vocal pocket in guitars. Still smooth, with a bit more depth and focus.",
              66.0f, 300.0f, 5200.0f, 44.0f, 12.0f, 180.0f, MidOnly, ZeroLatency),
        make ("Vocals > Lead Key on Pads/Keys Gentle", "Vocals", "Lead Vocal", "Pads/Keys",
              "Gentle vocal key on pads or keys. Broad, slow ducking in the intelligibility range.",
              28.0f, 350.0f, 4500.0f, 28.0f, 26.0f, 360.0f, MidOnly, ZeroLatency),
        make ("Vocals > Lead Key on Pads/Keys", "Vocals", "Lead Vocal", "Pads/Keys",
              "Lead vocal key on pads and keys. Mid-only, moderate depth, about 300 Hz to 5 kHz.",
              44.0f, 300.0f, 5000.0f, 34.0f, 18.0f, 280.0f, MidOnly, ZeroLatency),
        make ("Vocals > Lead Key on Pads/Keys Aggressive", "Vocals", "Lead Vocal", "Pads/Keys",
              "Deeper vocal space in pads and keys, still slow enough to avoid pumping.",
              64.0f, 280.0f, 5500.0f, 40.0f, 12.0f, 200.0f, MidOnly, ZeroLatency),
        make ("Vocals > Lead Key on Full Mix Bus Gentle", "Vocals", "Lead Vocal", "Full Mix Bus",
              "Gentle vocal key on the mix bus. Small presence dip so the vocal sits forward.",
              26.0f, 400.0f, 4500.0f, 30.0f, 24.0f, 340.0f, MidOnly, ZeroLatency),
        make ("Vocals > Lead Key on Full Mix Bus", "Vocals", "Lead Vocal", "Full Mix Bus",
              "Lead vocal key on the full mix bus. Moderate mid duck in the presence range.",
              42.0f, 300.0f, 5000.0f, 34.0f, 18.0f, 260.0f, MidOnly, ZeroLatency),
        make ("Vocals > Lead Key on Full Mix Bus Aggressive", "Vocals", "Lead Vocal", "Full Mix Bus",
              "Stronger mix-bus vocal pocket. Use carefully so the band does not breathe too hard.",
              60.0f, 280.0f, 5200.0f, 40.0f, 14.0f, 200.0f, MidOnly, ZeroLatency),

        make ("Vocals > Backing Key on Lead Vocal", "Vocals", "Backing Vocal", "Lead Vocal",
              "Backing-vocal key on the lead. Soft mid duck so stacks stay behind the lead.",
              36.0f, 400.0f, 4500.0f, 32.0f, 20.0f, 280.0f, MidOnly, ZeroLatency),
        make ("Vocals > Backing Key on Guitars", "Vocals", "Backing Vocal", "Guitars",
              "Backing vocal key on guitars. Gentle mid-only space for the harmony parts.",
              34.0f, 350.0f, 4800.0f, 30.0f, 22.0f, 300.0f, MidOnly, ZeroLatency),

        make ("Vocals > Spoken Key on Music Bed", "Vocals", "Spoken/Podcast", "Music Bed",
              "Spoken-word key on a music bed. Slow, broad duck so speech stays intelligible.",
              48.0f, 300.0f, 5000.0f, 28.0f, 18.0f, 280.0f, MidOnly, ZeroLatency),
        make ("Vocals > Podcast Key on Music Bed", "Vocals", "Spoken/Podcast", "Music Bed",
              "Podcast key on a music bed. A little deeper and slower than the spoken preset.",
              56.0f, 250.0f, 5500.0f, 26.0f, 24.0f, 360.0f, Stereo, ZeroLatency),

        // Guitars: medium timing, mid focus.
        make ("Guitars > Lead Key on Rhythm Guitars Gentle", "Guitars", "Lead Guitar", "Rhythm Guitars",
              "Gentle lead-guitar key on rhythm guitars. Mid focus, medium timing.",
              28.0f, 250.0f, 2800.0f, 40.0f, 12.0f, 180.0f, MidOnly, ZeroLatency),
        make ("Guitars > Lead Key on Rhythm Guitars", "Guitars", "Lead Guitar", "Rhythm Guitars",
              "Lead guitar key on rhythm guitars. Ducks the mids where the lead needs to speak.",
              48.0f, 200.0f, 3000.0f, 46.0f, 8.0f, 140.0f, MidOnly, ZeroLatency),
        make ("Guitars > Lead Key on Rhythm Guitars Aggressive", "Guitars", "Lead Guitar", "Rhythm Guitars",
              "Stronger lead pocket in the rhythm guitars, still in the midrange.",
              70.0f, 200.0f, 3200.0f, 54.0f, 6.0f, 110.0f, MidOnly, QualityLookahead),
        make ("Guitars > Rhythm Key on Pads", "Guitars", "Rhythm Guitar", "Pads",
              "Rhythm guitar key on pads. Medium duck in the guitar midrange.",
              44.0f, 200.0f, 3000.0f, 42.0f, 10.0f, 160.0f, Stereo, ZeroLatency),
        make ("Guitars > Lead Key on Keys", "Guitars", "Lead Guitar", "Keys",
              "Lead guitar key on piano or keys so the solo stays in front of the chords.",
              46.0f, 220.0f, 3200.0f, 48.0f, 8.0f, 150.0f, MidOnly, ZeroLatency),

        // Bass as the key: follow notes, cut overlapping lows and low-mids.
        make ("Bass > Bass Guitar Key on Drums Gentle", "Bass", "Bass Guitar", "Drums",
              "Gentle bass key on drums. Eases the drum low end where bass notes overlap.",
              32.0f, 40.0f, 220.0f, 38.0f, 14.0f, 200.0f, Stereo, ZeroLatency),
        make ("Bass > Bass Guitar Key on Drums", "Bass", "Bass Guitar", "Drums",
              "Bass guitar key on drums. Cuts about 40-250 Hz so the bass notes come forward.",
              52.0f, 40.0f, 250.0f, 42.0f, 10.0f, 160.0f, Stereo, ZeroLatency),
        make ("Bass > Bass Guitar Key on Drums Aggressive", "Bass", "Bass Guitar", "Drums",
              "Deeper bass key on drums. Stronger low and low-mid duck that still follows the notes.",
              74.0f, 40.0f, 280.0f, 50.0f, 8.0f, 130.0f, Stereo, ZeroLatency),
        make ("Bass > Bass Guitar Key on Guitars Gentle", "Bass", "Bass Guitar", "Guitars",
              "Gentle bass key on guitars, about 80-300 Hz, so guitar lows leave room for the bass.",
              30.0f, 80.0f, 280.0f, 36.0f, 14.0f, 210.0f, Stereo, ZeroLatency),
        make ("Bass > Bass Guitar Key on Guitars", "Bass", "Bass Guitar", "Guitars",
              "Bass guitar key on guitars. Medium duck around 80-300 Hz while bass notes sound.",
              50.0f, 80.0f, 300.0f, 40.0f, 10.0f, 170.0f, Stereo, ZeroLatency),
        make ("Bass > Bass Guitar Key on Guitars Aggressive", "Bass", "Bass Guitar", "Guitars",
              "Stronger bass key on guitars. Clears more low-mid guitar energy under the bass.",
              72.0f, 70.0f, 320.0f, 48.0f, 8.0f, 140.0f, Stereo, ZeroLatency),
        make ("Bass > Synth Bass Key on Drums", "Bass", "Synth/Sub Bass", "Drums",
              "Synth bass key on drums. Medium-fast note following in the low end.",
              54.0f, 35.0f, 220.0f, 44.0f, 8.0f, 150.0f, Stereo, ZeroLatency),
        make ("Bass > Sub Bass Key on Drums", "Bass", "Synth/Sub Bass", "Drums",
              "Sub bass key on drums. Tight low focus so the sub stays solid against the kick and toms.",
              58.0f, 30.0f, 120.0f, 52.0f, 9.0f, 160.0f, Stereo, ZeroLatency),

        // Keys and synths.
        make ("Keys > Piano Key on Pads", "Keys/Synths", "Piano", "Pads",
              "Piano key on pads. Medium timing and a mid focus so the piano stays clear.",
              42.0f, 200.0f, 4000.0f, 40.0f, 10.0f, 180.0f, Stereo, ZeroLatency),
        make ("Keys > Synth Lead Key on Pads", "Keys/Synths", "Synth Lead", "Pads",
              "Synth lead key on pads. Mid-only duck in the lead's main range.",
              48.0f, 300.0f, 4500.0f, 44.0f, 8.0f, 150.0f, MidOnly, ZeroLatency),
        make ("Keys > Keys Key on Bass", "Keys/Synths", "Keys", "Bass",
              "Keys key on bass when piano or synth lows mask the bass notes.",
              40.0f, 80.0f, 400.0f, 42.0f, 12.0f, 180.0f, Stereo, ZeroLatency),
        make ("Keys > Pad Key on Rhythm Guitars", "Keys/Synths", "Pad", "Rhythm Guitars",
              "Pad key on rhythm guitars. Slow, gentle mid duck so the pad can sit behind the guitars.",
              34.0f, 250.0f, 3500.0f, 32.0f, 20.0f, 280.0f, Stereo, ZeroLatency),
    };
    return presets;
}

int findFactoryPresetIndex (const juce::String& name)
{
    const auto& presets = getFactoryPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        if (name == presets[static_cast<size_t> (i)].name)
            return i;
    return -1;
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
