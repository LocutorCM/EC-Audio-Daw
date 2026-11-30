# EC Audio Daw

A native macOS digital audio workstation focused on vocal recording, editing, mixing and mastering.

## Fresh-start repository

This project is being rebuilt from a clean source tree. The initial implementation establishes the JUCE application shell, the reference-inspired dark DAW layout, audio-device output, and audio-file import/playback.

## Target platform

- macOS 12 Monterey and newer
- Intel x86_64 first; Apple Silicon compatibility can be added to universal builds
- C++17 and JUCE 8.0.6
- Standalone macOS application

## Build

Requirements: Xcode Command Line Tools, CMake 3.22+, and an internet connection on the first configure/build so CMake can download JUCE.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build --config Release
```

The generated app bundle is under `build/EC_Audio_Daw_artefacts/Release/`.

## Current implementation status

- [x] JUCE desktop application shell
- [x] Reference-inspired four-panel DAW layout
- [x] Audio device initialization and output callback
- [x] Import and playback of common audio formats supported by JUCE
- [ ] Multitrack clips and editing
- [ ] Recording to track
- [ ] Functional mixer, automation and buses
- [ ] Vocal effects DSP and plugin hosting
- [ ] Export/render engine
- [ ] Installer and Intel Mac CI validation

The mixer and effect panels in this first milestone are UI scaffolding; their DSP controls will be connected in subsequent milestones.
