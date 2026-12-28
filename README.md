# AI Music Producer

AI Music Producer is intended to be a standalone FL Studio Channel Rack instrument (VST3 Generator), not a Mixer insert effect.

## Current prototype status

- VST3 is configured as an instrument with MIDI input and stereo audio output.
- The existing ANALYZER, STEMS, MELODY, DRUMS, BASS, ARRANGEMENT and AI ASSISTANT interface is retained.
- The MELODY, DRUMS and BASS Piano Roll data is saved in the plugin state.
- The current processor intentionally outputs silence. A sound engine, AI backend, audio analysis, stem separation, MIDI export and audible note playback have not been implemented yet.

## Build

```sh
cmake -B build
cmake --build build --config Release
```

## FL Studio installation test

Install the generated `AI Music Producer.vst3` folder into the system VST3 directory, rescan plugins in FL Studio, then add it from the Channel Rack's generator/plugin picker.

A successful compile does not by itself prove FL Studio host compatibility. Verify that the plugin appears as a Generator and opens from the Channel Rack. Do not add it to a Mixer insert as an effect.

## Development

The instrument/generator architecture is the host integration foundation. Audio synthesis and AI features are separate future implementation phases.
