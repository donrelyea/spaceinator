# Spaceinator

Spaceinator is a stereo sidechain effect by **Relyea**. Insert it on the track that needs to make room — a bass, pad, guitar bus, or rhythm part — and feed the priority signal (kick, vocal, snare, lead) into its sidechain. It listens to the sidechain spectrum in real time and turns down **only the frequencies that overlap**, and **only while they overlap**. The rest of the track stays put.

Formats: VST3, Audio Unit, and Standalone for macOS 11+ (universal `arm64` + `x86_64`).

## How it works

1. The plugin analyses the sidechain and the track with a short FFT.
2. A 32-band dynamic EQ draws a live reduction curve from that overlap.
3. **Sharpness** decides whether the cut is tight and selective or broader and gentler.
4. **Low Cut** and **High Cut** limit where ducking is allowed to happen.
5. A 7-band graphic EQ sits at the end of the chain and defaults to flat.

**Zero Latency** applies the curve with no extra delay. **Quality** adds a short 8 ms lookahead so the cut can start as the priority hit arrives, and reports that latency to the host.

When **Amount** is 0, or when the detector is silent, the audio passes through unchanged (stereo stays stereo). If no sidechain is connected, Spaceinator falls back to the track’s own input and the header shows **SIDECHAIN INTERNAL**.

## Controls

| Control | What it does |
| --- | --- |
| **Amount** | How deep the overlapping frequencies are turned down. 0% is a clean bypass. |
| **Low Cut / High Cut** | Focus range. Ducking only happens between these frequencies. |
| **Sharpness** | Selectivity. Higher values make narrower, more surgical cuts. |
| **Attack / Release** | How quickly the cut grabs and lets go. |
| **Target** | Stereo, Mid/Side, Mid Only, or Side Only. |
| **Lookahead** | Zero Latency, or Quality (8 ms, reported to the host). |
| **Output** | Makeup gain after ducking. |
| **Mix** | Dry/wet blend. |
| **Delta** | Listen to only what is being removed. |
| **Graphic EQ** | Seven bands at the end of the chain, flat by default. |

The display shows the sidechain spectrum (coral), the track spectrum (cyan), and the live reduction curve (magenta, hanging from the top).

## Factory presets

The preset browser groups the factory bank by the sidechain key. The earlier job presets are still here, renamed into those groups. Graphic EQ stays flat in every preset.

| Preset | Key source | Target | What it does |
| --- | --- | --- | --- |
| Init | None | Any | Clean start. Amount is 0, so the track passes through until you raise it. |
| Drums > Kick Key on Bass Gentle | Kick | Bass | Light kick pocket in the bass, about 40-120 Hz, with a fast grab and release. |
| Drums > Kick Key on Bass | Kick | Bass | Medium kick key on bass. Ducks the kick fundamental so the bass stays out of the beater. |
| Drums > Kick Key on Bass Aggressive | Kick | Bass | Deep kick pocket. Strong low-end duck with a very fast attack and short release. |
| Drums > Kick Key on Bass Zero Latency | Kick | Bass | Same kick-on-bass job with no lookahead, for live or latency-sensitive sessions. |
| Drums > Kick Key on Synth Pad Gentle | Kick | Synth Pad | Gentle kick dip in a pad's low body so the downbeat stays clear. |
| Drums > Kick Key on Synth Pad | Kick | Synth Pad | Kick key on a synth pad. Clears the pad's low end on each kick without thinning the pad. |
| Drums > Kick Key on Synth Pad Aggressive | Kick | Synth Pad | Harder kick hole in the pad. Wider low focus and a stronger duck. |
| Drums > Snare Key on Guitars Gentle | Snare | Guitars | Light snare space in guitars, covering body and crack without a big level drop. |
| Drums > Snare Key on Guitars | Snare | Guitars | Snare key on guitars. Focuses on snare body around 150-300 Hz and crack around 2-5 kHz. |
| Drums > Snare Key on Guitars Aggressive | Snare | Guitars | Strong snare carve in guitars. Fast attack, short release, sharp selectivity. |
| Drums > Snare Key on Keys | Snare | Keys | Snare key on piano or keys so the backbeat cuts through the midrange. |
| Drums > Kit Key on Guitar Bus Gentle | Full Kit / Drum Bus | Guitar Bus | Gentle kit key on a guitar bus. Lets the drums speak without pumping the guitars. |
| Drums > Kit Key on Guitar Bus | Full Kit / Drum Bus | Guitar Bus | Drum bus key on a guitar bus. Medium duck across the kit's main clash range. |
| Drums > Kit Key on Guitar Bus Aggressive | Full Kit / Drum Bus | Guitar Bus | Aggressive kit key on guitars. Deeper, faster ducking when the kit needs the front. |
| Drums > Kit Key on Bass | Full Kit / Drum Bus | Bass | Kit key on bass, focused on the low clash so kick and toms stay defined. |
| Drums > Hats Key on Guitars | Hats/Cymbals | Guitars | Hat and cymbal key on guitars. Fast, tight duck in the top end only. |
| Drums > Hats Key on Pads | Hats/Cymbals | Pads | Hats key on pads so the shimmer stays audible without dulling the pad. |
| Vocals > Lead Key on Guitars Gentle | Lead Vocal | Guitars | Gentle lead-vocal key on guitars. Mid-only, slow and smooth, so the guitars do not pump. |
| Vocals > Lead Key on Guitars | Lead Vocal | Guitars | Lead vocal key on guitars. Mid-only duck in the presence range, moderate depth. |
| Vocals > Lead Key on Guitars Aggressive | Lead Vocal | Guitars | Stronger vocal pocket in guitars. Still smooth, with a bit more depth and focus. |
| Vocals > Lead Key on Pads/Keys Gentle | Lead Vocal | Pads/Keys | Gentle vocal key on pads or keys. Broad, slow ducking in the intelligibility range. |
| Vocals > Lead Key on Pads/Keys | Lead Vocal | Pads/Keys | Lead vocal key on pads and keys. Mid-only, moderate depth, about 300 Hz to 5 kHz. |
| Vocals > Lead Key on Pads/Keys Aggressive | Lead Vocal | Pads/Keys | Deeper vocal space in pads and keys, still slow enough to avoid pumping. |
| Vocals > Lead Key on Full Mix Bus Gentle | Lead Vocal | Full Mix Bus | Gentle vocal key on the mix bus. Small presence dip so the vocal sits forward. |
| Vocals > Lead Key on Full Mix Bus | Lead Vocal | Full Mix Bus | Lead vocal key on the full mix bus. Moderate mid duck in the presence range. |
| Vocals > Lead Key on Full Mix Bus Aggressive | Lead Vocal | Full Mix Bus | Stronger mix-bus vocal pocket. Use carefully so the band does not breathe too hard. |
| Vocals > Backing Key on Lead Vocal | Backing Vocal | Lead Vocal | Backing-vocal key on the lead. Soft mid duck so stacks stay behind the lead. |
| Vocals > Backing Key on Guitars | Backing Vocal | Guitars | Backing vocal key on guitars. Gentle mid-only space for the harmony parts. |
| Vocals > Spoken Key on Music Bed | Spoken/Podcast | Music Bed | Spoken-word key on a music bed. Slow, broad duck so speech stays intelligible. |
| Vocals > Podcast Key on Music Bed | Spoken/Podcast | Music Bed | Podcast key on a music bed. A little deeper and slower than the spoken preset. |
| Guitars > Lead Key on Rhythm Guitars Gentle | Lead Guitar | Rhythm Guitars | Gentle lead-guitar key on rhythm guitars. Mid focus, medium timing. |
| Guitars > Lead Key on Rhythm Guitars | Lead Guitar | Rhythm Guitars | Lead guitar key on rhythm guitars. Ducks the mids where the lead needs to speak. |
| Guitars > Lead Key on Rhythm Guitars Aggressive | Lead Guitar | Rhythm Guitars | Stronger lead pocket in the rhythm guitars, still in the midrange. |
| Guitars > Rhythm Key on Pads | Rhythm Guitar | Pads | Rhythm guitar key on pads. Medium duck in the guitar midrange. |
| Guitars > Lead Key on Keys | Lead Guitar | Keys | Lead guitar key on piano or keys so the solo stays in front of the chords. |
| Bass > Bass Guitar Key on Drums Gentle | Bass Guitar | Drums | Gentle bass key on drums. Eases the drum low end where bass notes overlap. |
| Bass > Bass Guitar Key on Drums | Bass Guitar | Drums | Bass guitar key on drums. Cuts about 40-250 Hz so the bass notes come forward. |
| Bass > Bass Guitar Key on Drums Aggressive | Bass Guitar | Drums | Deeper bass key on drums. Stronger low and low-mid duck that still follows the notes. |
| Bass > Bass Guitar Key on Guitars Gentle | Bass Guitar | Guitars | Gentle bass key on guitars, about 80-300 Hz, so guitar lows leave room for the bass. |
| Bass > Bass Guitar Key on Guitars | Bass Guitar | Guitars | Bass guitar key on guitars. Medium duck around 80-300 Hz while bass notes sound. |
| Bass > Bass Guitar Key on Guitars Aggressive | Bass Guitar | Guitars | Stronger bass key on guitars. Clears more low-mid guitar energy under the bass. |
| Bass > Synth Bass Key on Drums | Synth/Sub Bass | Drums | Synth bass key on drums. Medium-fast note following in the low end. |
| Bass > Sub Bass Key on Drums | Synth/Sub Bass | Drums | Sub bass key on drums. Tight low focus so the sub stays solid against the kick and toms. |
| Keys > Piano Key on Pads | Piano | Pads | Piano key on pads. Medium timing and a mid focus so the piano stays clear. |
| Keys > Synth Lead Key on Pads | Synth Lead | Pads | Synth lead key on pads. Mid-only duck in the lead's main range. |
| Keys > Keys Key on Bass | Keys | Bass | Keys key on bass when piano or synth lows mask the bass notes. |
| Keys > Pad Key on Rhythm Guitars | Pad | Rhythm Guitars | Pad key on rhythm guitars. Slow, gentle mid duck so the pad can sit behind the guitars. |

## Use it in a mix

1. Put Spaceinator on the track that should yield.
2. Route the priority track into Spaceinator’s **sidechain** input.
3. Start from a factory preset, then raise **Amount** until the priority part sits clearly without the supporting track disappearing.
4. Tighten **Low Cut / High Cut** if you only want the clash region to move.
5. Use **Delta** to hear exactly what was carved out.

### Reason

1. Create an audio track (or mix channel) for the bass, pad, or guitar bus and insert **Spaceinator** as an insert effect.
2. On the kick, vocal, or other priority track, open the mixer channel and find the **sidechain** / **external sidechain** routing for that insert, or use Reason’s sidechain input on the Spaceinator device.
3. In the Spaceinator window, confirm the header reads **SIDECHAIN EXTERNAL**. If it still says **INTERNAL**, the sidechain is not connected and the plugin is listening to its own input.
4. Play both tracks. The display should show the priority spectrum in coral and the reduction curve moving only where they overlap.

Reason’s VST3 sidechain input is the second stereo bus. Enable it on the Spaceinator device if the host leaves auxiliary buses off by default.

### Ableton Live

1. Insert Spaceinator on the track that should duck.
2. In the device, turn on the sidechain section and choose the kick or vocal track as the source.
3. The header should read **SIDECHAIN EXTERNAL**.

### Logic Pro

1. Insert Spaceinator on the track that should duck.
2. In the plugin header, set **Side Chain** to the kick or vocal track.
3. The header should read **SIDECHAIN EXTERNAL**.

## Build

Needs CMake 3.22+, Ninja, and a C++20 compiler. JUCE 8 is fetched automatically.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
```

On macOS, CI builds a universal binary:

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

Artefacts land in `build/Spaceinator_artefacts/Release/`. The unit-test binary writes an offscreen editor snapshot to `build/spaceinator-ui.png`.

## Licence

Spaceinator is licensed under the GNU Affero General Public License, version 3. See [LICENSE](LICENSE). JUCE is used under the AGPLv3 open-source terms.
