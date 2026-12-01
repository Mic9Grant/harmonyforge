<!-- © 2026 Danvion Michael Grant — all rights reserved -->

# Harmony Forge

**Vocal Harmonizer · Auto-Tune · Choir Engine** — a VST3 / AU audio effect for FL Studio by Danvion Michael Grant.

## About

Harmony Forge listens to a lead vocal, tracks its pitch in real time, corrects it to your key and scale, and builds up to four harmony voices from it. Each voice can follow the scale (3rds, 5ths, octaves…), a fixed semitone shift, or a chord you hold on a MIDI keyboard. Each voice can also be multiplied into a choir of up to 32 virtual singers. Every singer gets its own seeded timing, pitch drift and formant "fingerprint". Pitch shifting uses PSOLA (pitch-synchronous overlap-add), so voices keep natural formants. Consonants and breaths bypass the shifter automatically.

- Type: audio effect (Mixer insert) with MIDI input
- Plugin code: `Hfrg` · Manufacturer code: `Dmgr` · Bundle ID: `com.dmgrant.harmonyforge`
- Latency: 40 ms, reported to FL for automatic delay compensation
- Feature status: **73 implemented, 42 partly, 185 roadmap** of the 300-feature spec. See [FEATURES.md](FEATURES.md).

## Controls

**Pitch & Auto-Tune**
- **Key / Scale / Input Range / Target**: Target = *Scale* snaps to the scale; *MIDI Notes* snaps to the notes you hold.
- **Note grid** (C…B): your own scale; used when Scale = *Custom*. Dots above it show the active scale.
- **Retune**: 0 ms is the robot effect; 50–150 ms sounds natural.
- **Amount**: how much correction is applied.
- **Humanize**: slower retune on long notes.
- **Flex-Tune**: only corrects notes sung within N cents of the target.
- **Nat. Vib**: 0 % removes vibrato, 200 % exaggerates it.
- **Stability**: note-change hysteresis.
- **Tracking**: detector sensitivity.
- **Sibilance**: how readily consonants bypass the shifter.
- **Transpose / Formant**: for the lead only.
- **Vib Depth / Rate / Delay**: synthetic vibrato.
- **A4 Ref**: master tuning, 415–466 Hz.
- **Auto-Tune On**: when off, the lead passes through dry.
- **Freeze Harm.**: holds the harmony notes while you keep singing.

**Harmony Voices** (4 colour-coded lanes)
- **Mode**: Diatonic (scale intervals), Chromatic (semitones) or MIDI Chord (voice 1 = highest held note).
- **Per voice**: Level, Pan, Octave, Detune, Formant, Delay, Flatten, Glide.
  - **Flatten** 0 % = the voice copies the lead's slides and vibrato; 100 % = the voice stays dead on its note.

**Choir & Mix**
- **Choir Size**: 1–8 singers per voice.
- **Spread**: loose ↔ tight ensemble.
- **Width**: stereo width, 0–200 %.
- **Seed**: choir fingerprint.
- **Reverb / Room**, then **Lead / Harmony / Output** levels.
- A safety limiter at −0.3 dBFS is always on.

**Style menu**: 14 one-click starting points: Natural Tune, Hard Tune, Pop/R&B Stack, Gospel, Classical SATB, Barbershop, Cinematic Epic, Jazz, Indie Gang, Soul Trio, Doo-Wop, Celtic, Rock Anthem, Children's Choir.

**About** (top-right button): version, credits and copyright.

## Using MIDI in FL Studio
For *MIDI Notes* target or *MIDI Chord* mode:
1. Add a MIDI Out channel to the Channel Rack.
2. Set the MIDI Out channel's port number to match Harmony Forge's **Input port** (gear icon → MIDI).
3. Play or write notes on that MIDI Out channel.

## Building
The repository builds itself with GitHub Actions (`.github/workflows/build.yml`) for Windows and macOS. Local build:
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target HarmonyForge_VST3
```
Tests: configure with `-DBUILD_HOST_TEST=ON`, then run `HarmonyForgeEngineTest` and `HarmonyForgeHostTest --snapshot ui.png`.

## Licences
JUCE 8 is AGPLv3 or a commercial licence (with a free tier for small developers). Check juce.com before selling. VST is a trademark of Steinberg Media Technologies GmbH.

© 2026 Danvion Michael Grant — all rights reserved

<!-- © 2026 Danvion Michael Grant — all rights reserved -->
