# Bulbul

**Bulbul (Life Pass Filter)** is a spectral generator for Reaper and other VST3 hosts. It releases
voices on its own: each voice is a small spectrum of partials on a pitch drawn from a scale, with its
own envelope, and every partial has its own place in the room. From very controlled (a locked loop in
a mode, on the project's grid) to fully random (free timing, off-scale pitches), and from 30 voices a
second down to one every 17 minutes for very slow ambient. Output from stereo to 20 channels; the
voices also go out as MIDI notes.

Original C++ (JUCE 8). Same multichannel system, accessibility and preset library as the other Life
Pass Filter plugins. The default theme takes its colours from the black bulbul of Taiwan: glossy
black, iridescent blue-green, a coral bill.

## What it does

- **Trigger**: *Sync to project* (voices land on the host's grid, 1/32 to 1 bar, while it plays) or *Free* (irregular timing around the average, like birds). **Density** is one knob for how often: 30 a second to one every 17 minutes. **Voices** (1-16) share 128 partials; when all are busy, the oldest fades over **Steal fade**. **Start with a note** plays at once when playback starts or a sound is chosen.
- **Lock**: 0 = every voice is a new draw; up = steps of a loop come back more often; 100 % = a fixed loop of 4 to 64 steps. Density and the scale still act on a locked loop. **New seed** draws again; the same seed always gives the same voices.
- **Density over time**: Steady, Dawn, Swell or Dusk over a cycle of 1-256 bars, with Amount, **Stagger** (-100 low registers first, 0 together, +100 high first; with Steady, the partials inside each voice), Bursts and Take turns, on the notes and/or the partials: a dawn chorus.
- **Pitch**: root and 54 scales: chromatic, off scale (any pitch), the 7 modes, the minor family (harmonic, melodic and their modes), pentatonic and blues, symmetric, world (Hirajoshi, In, Iwato, Kumoi, Yo, Ryukyu, Pelog, Slendro, Hijaz, Bhairav, Hungarian minor, Persian, maqams in quarter tones...), microtonal (EDO 5-72, just intonation, harmonic and subharmonic series, Bohlen-Pierce). Invert, weight of root and fifth, Low / High range, Leap (melodic steps), Octaves, Detune, Glide. MIDI notes in set the root.
- **Spectrum** of each voice: Partials, Tilt, Stretch, Odd / even, Air (noise bands), **Tune** (the partials follow the scale too), **Shimmer** (partials come and go), **Vary** (each voice draws its own spectrum). Lenses: Mirror, Fold, Shuffle, Crush, Life (cellular automaton).
- **Envelope** per voice: Attack, Decay, Sustain, Hold, Release (up to **infinite**: a voice lasts until a new one takes its place), Vary.
- **Space**: each partial placed by frequency, rank, bands, random or voice; Spread, Height, Swarm, Orbit (optionally faster for high partials), Doppler from each partial's movement, Scatter.
- **4 LFOs** (down to 0.001 Hz) on 16 destinations, XY pad morphing between four stored sounds, MIDI learn, 25 factory sounds in 6 families (Ambient, Chorus, Melodic, Microtonal, Lenses, Space), User banks.

## Multichannel (SPACE & OUT page)

| Output | Channels |
|---|---|
| Stereo | 2 |
| Rings of 4, 5, 6, 7, 8, 10, 12, 16 speakers | 4 to 16 |
| Ambisonics 1st, 2nd, 3rd order (AmbiX: ACN / SN3D, full sphere) | 4, 9, 16 |
| 5.1, 7.1, 5.1.2, 5.1.4, 7.1.2, 7.1.4, 9.1.6 (SMPTE / Dolby order) | 6 to 16 |
| Mix + band stems: the stereo mix on 1-2, nine frequency bands (50 Hz to 12.8 kHz) on 3-20 | 20 |
| One band per channel (mono) | 9 |

In Reaper, set the track's channel count to match (the Route button). The plugin offers 20
outputs and uses only what the format needs. To play another instrument with the voices, route
Bulbul's MIDI output to it (Reaper: the track's MIDI hardware output / sends).

## Install (Windows)

Copy `Bulbul.vst3` to `C:\Program Files\Common Files\VST3`, then rescan in Reaper
(Options > Preferences > Plug-ins > VST > Re-scan). It is listed as **Bulbul (Life Pass Filter)**
under VST3i. If Windows blocks the file: right-click the downloaded zip > Properties > Unblock.
macOS: the binaries are unsigned; after copying, run `xattr -dr com.apple.quarantine` on the plugin.

## Build

Requirements: CMake 3.22+, a C++17 compiler (Visual Studio 2022 on Windows, Xcode on macOS), Git.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBULBUL_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

On Windows, `BUILD.bat` does all of this and copies the VST3 next to it.
JUCE 8.0.4 is downloaded by CMake (or point `JUCE_DIR` at a local copy).
GitHub Actions builds Windows and macOS on every push to `main` and publishes a release.

The render test plays every factory sound and output format, checks the clock (Free average rate,
Sync grid), Lock loops, all 54 scales (and that D Dorian and its inversion keep their notes), infinite
release and voice stealing, determinism, extreme settings, and prints a CPU figure (about 5-9 % of one
cloud core with 16 voices sharing 128 partials). `BulbulRenderTest --demos <folder>` renders the
listening demos.

## Your sounds

The User library is `Bulbul user banks.json` in `%APPDATA%\LPF\Bulbul` on Windows,
`~/Library/Application Support/LPF/Bulbul` on macOS. The session keeps the sound that plays
and the pad corners.

## Accessibility

Themes (Black bulbul, Daylight, High contrast, Night), colour-blind palettes, Atkinson Hyperlegible or
OpenDyslexic, UI size 100-150 %, reduced motion, hints bar, full keyboard control (Tab, arrows,
Delete to reset, M for MIDI learn, `[` `]` to step sounds, N for a new seed, S to hear what is
happening, Ctrl+1-5 for pages), and screen-reader titles and descriptions for every control.
The field view describes itself in words (scale, clock, density, voices, Lock, where the density
curve is), so nothing is shown only as a picture.

## License

© 2026 Antoine Boucherikha (Life Pass Filter). Bulbul is free software: you can redistribute it and/or modify it
under the terms of the GNU Affero General Public License, version 3 (see `LICENSE`). It comes with no warranty.

It is built with JUCE (used under AGPLv3) and other open-source components listed in `THIRD_PARTY_NOTICES.md`.
Every release zip includes these files.
