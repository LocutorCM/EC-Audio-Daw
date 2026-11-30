# EC Audio DAW for Android

This is the first Android companion app module for the EC Audio DAW repository.

## Build
The GitHub Actions workflow `.github/workflows/android-apk.yml` builds a debug APK from this directory and uploads it as an artifact.

## Current prototype scope
- Dark EC Audio visual theme inspired by the supplied DAW reference.
- Touch controls for importing audio, play and stop.
- Android document picker supports importing one or more audio files.
- The current playback prototype plays the first imported audio file.

## Not yet implemented
This is not yet a full multitrack audio engine. The waveform lanes and mixer meters are visual layout elements; imported files are listed in the arrangement, but are not yet synchronized/mixed as separate tracks. Recording, clip editing, automation, per-track DSP, native plugin hosting, and WAV mixdown still need implementation. Desktop AU/VST3 plugins do not run on Android; mobile DSP effects will need Android-native implementations.
