# Bulbul

**Bulbul (Life Pass Filter)** is a spectral instrument for Reaper and other VST3 hosts.
Every sound is a population of partials (sine waves). Each partial has its own pitch, level
and place in the room, and its own behaviour. One control, the **Leash**, takes them from a
perfectly still, ordered spectrum to partials that drift, leap and escape. Around it: lenses that
bend the whole spectrum, bird-like **Song**, a two-voice **Syrinx** that goes through the
non-linear regimes of animal voices, and **Niches** that make the partials sing where the
track's input leaves room. Output goes from stereo to 20 channels, with every partial placed on
its own.

Original C++ (JUCE 8), same multichannel system, accessibility and preset library as the other
Life Pass Filter plugins (Facet, Sediments, Shoals, Migrations).

## What it does

- **Three sources.** *Series*: a harmonic series you shape (Partials, Tilt, Odd / even, Stretch, Shift, Air, Bloom). *Sample*: drop any wav / aif / flac / ogg / mp3 (up to 5 minutes): it is analysed into up to 128 partial tracks, read at Position and Scan speed; Keys = Transpose, **Region** (each note lets only the partials near its pitch sing: a spectral keyboard) or Fixed. *Live input*: the track's audio, analysed in real time and played as partials.
- **Leash**: 0 = every partial stays exactly in place; up = Drift (wandering pitch), Leaps (jumps that come back), Flicker (shimmering level), Wander (movement in the room); past 70 % partials may escape the spectrum altogether. Everything random comes from the **Seed**: the same seed always gives the same wild behaviour; **MUTATE** takes the next one. **Tuning** (12-TET, just, pentatonic, whole tone, harmonic) with **Snap** pulls the wild partials back to a scale: with a long leash they leap from note to note.
- **Lenses**: **Mirror** (turns the spectrum upside down around a Pivot: the harmonic series becomes an undertone series), **Fold**, **Shuffle** (each partial takes another's level), **Crush** (a coarse grid for frequencies and levels), **Life** (an elementary cellular automaton, rules 30, 90, 110, 150, 184, switches partials on and off).
- **Song**: bird-like phrases (syllables repeated in motifs, then a rest) in six styles: mixed, nightingale, trills, whistles, chirps, insects. Rate, Range, **Chorus** (each band of partials sings its own phrases, taking turns like a dawn chorus), Sync to the host's tempo.
- **Syrinx**: the odd partials become a second voice (Interval). Turning Syrinx up goes through *two voices* (locking to a simple ratio), *subharmonics*, *biphonation* and *deterministic chaos*. Aftertouch pushes it.
- **Niches** (the acoustic niche hypothesis): listens to the track's input. *Duck*: partials go quiet where the input is loud. *Seek*: they move to free frequencies. *Polite*: everything waits while the input sounds.
- **Space**: Place by frequency (low in the middle, high around), rank, bands, random or voice; Spread, Height, **Swarm** (partials fly like a flock, pulled home by a spring), **Orbit** (optionally faster for high partials: a spectral vortex), **Doppler** from each partial's own movement (Room size; Wild range x 0.05 to x 20), Scatter.
- **4 LFOs** (sine, triangle, saw, square, s/h, smooth random) on 16 destinations. Mod wheel lengthens the Leash.
- **Play**: up to 8 voices sharing 128 partials, Drone (sounds all the time, notes retune it), Attack, Release, Portamento, Glide (how long every setting change takes to arrive).
- **XY pad**: STORE sounds in A-D and morph between them; Lock space and Lock pitch; pad sets in the library.
- **Preset menu** (click the sound's name): 38 factory sounds in 8 families (Strict, Alive, Song, Syrinx, Feral, Habitat, Sample, Live), User banks and Kept sounds shared by every instance; Save, Rename, Delete, Export, Import.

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
outputs and uses only what the format needs. For Live input and Niches, the track's audio goes
in on the plugin's input (stereo); it is analysed, never passed through.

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

The render test plays every factory sound and every output format, checks notes and release,
voice stealing, extreme settings, determinism (same seed, same sound; Mutate changes it), that
Leash 0 keeps the series exactly harmonic, and prints a CPU figure (about 7-8 % of one cloud core
for 128 partials, stereo to 20 channels). `BulbulRenderTest --demos <folder>` renders the
listening demos.

## Your sounds

The User library is `Bulbul user banks.json` in `%APPDATA%\LPF\Bulbul` on Windows,
`~/Library/Application Support/LPF/Bulbul` on macOS. The session keeps the sound that plays,
the pad corners and the sample path (the sample is analysed again on load).

## Accessibility

Themes (Dusk, Daylight, High contrast, Night), colour-blind palettes, Atkinson Hyperlegible or
OpenDyslexic, UI size 100-150 %, reduced motion, hints bar, full keyboard control (Tab, arrows,
Delete to reset, M for MIDI learn, `[` `]` to step sounds, U to mutate, S to hear what is
happening, Ctrl+1-5 for pages), and screen-reader titles and descriptions for every control.
The spectrum view describes itself in words (source, partials sounding, Leash, Syrinx regime,
Song, Niches), so nothing is shown only as a picture.

## License

© 2026 Antoine Boucherikha (Life Pass Filter). Bulbul is free software: you can redistribute it and/or modify it
under the terms of the GNU Affero General Public License, version 3 (see `LICENSE`). It comes with no warranty.

It is built with JUCE (used under AGPLv3) and other open-source components listed in `THIRD_PARTY_NOTICES.md`.
Every release zip includes these files.
