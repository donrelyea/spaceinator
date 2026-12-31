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

Init, then three strengths each of: Kick vs Bass, Vocal vs Guitars, Vocal vs Synth Pad, Snare vs Guitars, and Lead vs Rhythm.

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
