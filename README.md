# EC Audio Daw

Native macOS DAW focused on vocal production. The interface is inspired by the supplied reference and includes a library, arrangement area, mixer, transport and plugin rack.

## Platform and build
- macOS 12 Monterey and newer
- Intel x86_64 build configured in GitHub Actions
- C++17 and JUCE 8.0.6
- CMake 3.22+

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build --config Release --parallel 2
```

## Current source implementation
- Standalone DAW application shell and reference-inspired four-panel UI
- Audio device output initialization
- Import WAV, AIFF, FLAC, MP3 and OGG files as separate tracks (decoder availability depends on JUCE build)
- Waveform peak display, multitrack playback, mute and solo
- Basic per-channel gain adjustment and stereo WAV 44.1 kHz / 24-bit mixdown
- AU and VST3 host formats enabled in the DAW
- Plugin scanner searches standard system and user Audio Unit and VST3 plugin folders
- Ten independent plugin inserts per track, with per-channel plugin instances and editor windows
- Six native plugin targets configured for AU and VST3: EC Equalizer, EC Compressor, EC De-Esser, EC Saturator, EC Reverb and EC Delay
- Shared native plugin source with parameter state save/restore and a compact three-control editor
- Per-insert bypass and adjacent insert swapping, saved with the session and respected by playback and offline export
- `.eca` sessions copy source audio into a sibling `<Session>_Media` folder and load from that relative path, with fallback for older absolute-path sessions
- Intel macOS workflow builds the standalone application and all six plugin targets, then uploads their bundles as one Actions artifact

## DSP implementation status
The native effects now expose dedicated controls and distinct processing paths: EC Equalizer provides low/high cut, low/high shelving and a parametric mid band; EC Compressor provides threshold, ratio, attack, release and makeup; EC De-Esser uses a frequency split with adjustable detection and reduction; EC Saturator provides drive, bias and output; EC Reverb provides room, damping, width and wet; and EC Delay provides time, feedback and stereo ping-pong. These are first production-oriented DSP implementations, not yet a substitute for measured commercial processors: oversampling, advanced metering, parameter smoothing, preset libraries and extensive listening/stress tests remain necessary. Legacy Amount and Tone parameter IDs are retained for older state compatibility.

## Important limitations before release
- Ten plugin instances per track are represented in the current host, with per-insert bypass and adjacent-slot reordering. External AU/VST3 compatibility, stability, latency compensation and real-world multi-plugin stress testing still require validation.
- Plugin editor windows are managed independently per track and insert. Insert bypass (including offline export) and moving an insert into an adjacent slot are supported; parameter automation and a preset browser remain future work.
- Recording, clip editing, time alignment, pan controls, buses, sends, and mastering/loudness tools remain in development.
- The app and AU/VST3 bundles must pass the current Intel GitHub Actions build and be tested in a real macOS 12+ Intel environment before distribution.
