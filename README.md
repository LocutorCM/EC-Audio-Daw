# EC Audio Daw

Native macOS DAW focused on vocal production. The interface follows the user's supplied DAW reference: left-side library, central arrangement, lower mixer, right-side inspector, and a compact transport bar.

## Target
- macOS 12 Monterey and newer
- Intel x86_64 build target
- C++17 / JUCE 8.0.6
- Standalone desktop application

## Build
Install Xcode Command Line Tools and CMake 3.22+.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build --config Release --parallel 2
```

## Implemented in the current milestone
- Native JUCE application shell and reference-matched four-panel layout
- Audio device output initialization
- Import multiple WAV, AIFF, FLAC, MP3 and OGG files as separate tracks (formats supported by the JUCE build)
- Per-track waveform peak display
- Multitrack playback and summing
- Track mute and solo toggles from the arrangement lane headers
- Per-channel gain adjustment by dragging vertically in the mixer strip
- Stereo WAV mixdown export at 44.1 kHz / 24-bit

## Still in development
- Microphone recording and take management
- Clip selection, trimming, moving, splitting and snapping
- Real DSP processing for EQ, compressor, de-esser, saturation, reverb and delay
- Pan controls, sends, buses, automation and plugin hosting
- Mastering meters, loudness targets and export presets
- Intel Mac build verification and downloadable DMG

The processor rack and some mixer artwork are currently visual scaffolding; those effects are not yet processing audio. The record button is also not active yet.