# Bulbul

**Bulbul (Life Pass Filter)** is a generator of imaginary habitats for Reaper and other VST3 hosts.
Two worlds sound together:

- the **atmosphere**: a note generator whose voices are small spectra on pitches from a scale. Each
  partial can become a narrow band of noise that breathes from a tone to wind and back;
- the **creatures**: invented insects, frogs and birds, three species per family, each grown from a
  seed with a handful of genes. They call by the hour and the temperature, alone, in turns or in sync,
  free or tuned to the scale, each individual at its own place in the room.

From very controlled (a locked loop in a mode, a cricket choir tuned in D) to fully random (free timing,
off-scale pitches, strange mutated creatures). Output from stereo to 20 channels; notes and calls also
go out as MIDI.

Original C++ (JUCE 8). Same multichannel system, accessibility and preset library as the other Life
Pass Filter plugins. The default theme takes its colours from the black bulbul of Taiwan: glossy
black, iridescent blue-green, a coral bill.

## What it does

### Habitat (HABITAT page)

- **World**: **Time of day** (each family has its hours: insects all night and a little by day, frogs at night, birds at dawn, by day and at dusk); **Day runs** with the project, one day lasting **Day length** (30 s to 4 h); **Temperature** (warm: faster calls, as with real insects and frogs); **Solo** one layer.
- **Atmosphere**: on/off and level, **Noise** (each partial becomes a band of noise: 0 pure, then whistling, breath, wind), **Focus** (each note starts as breath and narrows into a tone), **Breath** (each note opens and closes over a cycle, high partials a little later), **Decorrelate** (every speaker gets its own noise: the atmosphere surrounds you).
- **Insects, Frogs, Birds**: on/off, level, **Tuned** (0: their own pitches; 100 %: every call lands on the scale) and **Strange** (slower, lower, breathier, further from anything real).

### Species (SPECIES page)

- Three species per family, each with a made-up Latin name. **Seed and branches**: the species in the middle, eight mutations around it; click a branch to hear it, the seed to come back, **Adopt as seed** to keep it (the old seed goes to the lineage), **Grow new branches** at a **Branch length** from cousins to another planet, **New species** for a fresh one. **Lock** the genes you love: branches never touch them.
- **Genes**: Call (insects: chirp, trill, buzz, tick; frogs: croak, whistle, quack, purr; birds: singer, repeater, warbler, caller), Size, Tempo, Regularity, Purity, Complexity, Temper, two genes of the family (pulse rate and duty; snout and pulse rate; repetition and song length), the bird's syllable shapes (flat, up, down, chevron, trill, warble), Individuals (up to 8), Distance (far: quieter and darker), Sociability (alone, alternate, sync), Level. Every gene is a host parameter: saved with sounds, automatable, morphed by the pad.

### Atmosphere generator (the other pages)

- **Trigger**: *Sync to project* (voices land on the host's grid, 1/32 to 1 bar, while it plays) or *Free* (irregular timing around the average, like birds). **Density** is one knob for how often: 30 a second to one every 17 minutes. **Voices** (1-16) share 128 partials; when all are busy, the oldest fades over **Steal fade**. **Start with a note** plays at once when playback starts or a sound is chosen.
- **Lock**: 0 = every voice is a new draw; up = steps of a loop come back more often; 100 % = a fixed loop of 4 to 64 steps. Density and the scale still act on a locked loop. **New seed** draws again; the same seed always gives the same voices (and the same creature timing).
- **Density over time**: Steady, Dawn, Swell or Dusk over a cycle of 1-256 bars, with Amount, **Stagger** (-100 low registers first, 0 together, +100 high first; with Steady, the partials inside each voice), Bursts and Take turns, on the notes and/or the partials.
- **Pitch**: root and 54 scales (shared with Tuned creatures): chromatic, off scale (any pitch), the 7 modes, the minor family, pentatonic and blues, symmetric, world (Hirajoshi, In, Iwato, Kumoi, Yo, Ryukyu, Pelog, Slendro, Hijaz, Bhairav, Hungarian minor, Persian, maqams in quarter tones...), microtonal (EDO 5-72, just intonation, harmonic and subharmonic series, Bohlen-Pierce). Invert, weight of root and fifth, Low / High range, Leap, Octaves, Detune, Glide. MIDI notes in set the root.
- **Spectrum** of each voice: Partials, Tilt, Stretch, Odd / even, Air, **Tune** (the partials follow the scale), **Shimmer**, **Vary**. Lenses: Mirror, Fold, Shuffle, Crush, Life (cellular automaton).
- **Envelope** per voice: Attack, Decay, Sustain, Hold, Release (up to **infinite**), Vary.
- **Space**: each partial placed by frequency, rank, bands, random or voice; Spread, Height, Swarm, Orbit, Doppler, Scatter. Creatures have their own places: birds above, frogs low, insects around, drifting slowly.
- **4 LFOs** (down to 0.001 Hz) on 16 destinations, XY pad morphing between four stored sounds, MIDI learn, 33 factory sounds in 7 families (Habitats, Ambient, Chorus, Melodic, Microtonal, Lenses, Space), User banks.
- **MIDI out**: atmosphere notes on the MIDI channel, insects, frogs and birds on the next three channels.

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
release and voice stealing, the habitat (every family calls, the hour wakes and sends to sleep, warm
creatures call faster, solo, Tuned calls on the scale, decorrelation, noise bands at every width,
branches and locked genes), determinism, extreme settings, and prints CPU figures (the worst case,
72 creatures and 16 noisy voices, about 10-14 % of one cloud core; a factory habitat about 2 %).
`BulbulRenderTest --demos <folder>` renders the listening demos.

## Your sounds

The User library is `Bulbul user banks.json` in `%APPDATA%\LPF\Bulbul` on Windows,
`~/Library/Application Support/LPF/Bulbul` on macOS. The session keeps the sound that plays
and the pad corners.

## Accessibility

Themes (Black bulbul, Daylight, High contrast, Night), colour-blind palettes, Atkinson Hyperlegible or
OpenDyslexic, UI size 100-150 %, reduced motion, hints bar, full keyboard control (Tab, arrows,
Delete to reset, M for MIDI learn, `[` `]` to step sounds, N for a new seed, S to hear what is
happening, Ctrl+1-7 for pages), and screen-reader titles and descriptions for every control.
Every branch of a species is a button with its name and mutation. The field view describes itself in
words (scale, clock, density, voices, Lock, the hour, which creatures are calling), so nothing is shown
only as a picture; families differ by shape as well as colour (insects dots, frogs bars and diamonds,
birds strokes and triangles).

## License

© 2026 Antoine Boucherikha (Life Pass Filter). Bulbul is free software: you can redistribute it and/or modify it
under the terms of the GNU Affero General Public License, version 3 (see `LICENSE`). It comes with no warranty.

It is built with JUCE (used under AGPLv3) and other open-source components listed in `THIRD_PARTY_NOTICES.md`.
Every release zip includes these files.
