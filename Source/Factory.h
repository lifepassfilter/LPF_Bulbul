// Bulbul (Life Pass Filter) — factory sounds, by family: from slow ambient to dense choruses.
#pragma once

#include "Library.h"
#include "BulbulEngine.h"

namespace bulbul
{
struct FactoryBank { juce::String name; std::vector<Cell> cells; };

inline float scaleIdx (const char* name)
{
    const auto& s = scales();
    for (int i = 0; i < (int) s.size(); ++i) if (juce::String (s[(size_t) i].name) == name) return (float) i;
    jassertfalse; return 0.0f;
}
inline float noteIdx (const char* n) { return (float) rootNames().indexOf (n); }

inline std::vector<FactoryBank> buildFactory (const Sound& base)
{
    std::vector<FactoryBank> banks;
    using KV = std::initializer_list<std::pair<const char*, float>>;
    auto add = [&banks, &base] (const juce::String& bank, const juce::String& name, KV kv)
    {
        Sound s = base;
        for (auto& [k, v] : kv) s[k] = v;
        if (banks.empty() || banks.back().name != bank) banks.push_back ({ bank, {} });
        banks.back().cells.push_back ({ name, s });
    };
    const float inf = kReleaseInfinite;

    // Ambient: slow, long, spacious
    add ("Ambient", "Morning Glass",     { { "clock", ClockFree }, { "density", 0.4f }, { "root", noteIdx ("D") }, { "scale", scaleIdx ("Dorian") },
                                           { "partials", 16 }, { "tilt", -6 }, { "stretch", 0.06f }, { "air", 0.15f }, { "vary", 0.4f },
                                           { "attack", 1.2f }, { "decay", 1.0f }, { "sustain", 0.6f }, { "hold", 2.0f }, { "release", 6.0f }, { "voices", 6 },
                                           { "low", 50 }, { "high", 81 }, { "spread", 0.8f }, { "orbit", 6 } });
    add ("Ambient", "Very Slow Light",   { { "clock", ClockFree }, { "density", 0.005f }, { "root", noteIdx ("A") }, { "scale", scaleIdx ("Lydian") },
                                           { "partials", 24 }, { "tilt", -7 }, { "air", 0.25f }, { "shimmer", 0.25f }, { "attack", 8.0f }, { "decay", 6.0f },
                                           { "sustain", 0.8f }, { "hold", 20.0f }, { "release", inf }, { "voices", 4 }, { "stealFade", 12.0f },
                                           { "low", 38 }, { "high", 76 }, { "spread", 1 }, { "orbit", 2 } });
    add ("Ambient", "Infinite Organ",    { { "clock", ClockFree }, { "density", 0.03f }, { "root", noteIdx ("C") }, { "scale", scaleIdx ("Ionian (major)") },
                                           { "partials", 20 }, { "tilt", -5 }, { "oddEven", 0.3f }, { "attack", 3.0f }, { "sustain", 0.75f }, { "hold", 6.0f },
                                           { "release", inf }, { "voices", 5 }, { "stealFade", 6.0f }, { "low", 36 }, { "high", 72 }, { "placeBy", PlaceRank } });
    add ("Ambient", "Kumoi Mist",        { { "clock", ClockFree }, { "density", 0.12f }, { "root", noteIdx ("E") }, { "scale", scaleIdx ("Kumoi") },
                                           { "partials", 14 }, { "tilt", -9 }, { "air", 0.45f }, { "tune", 0.6f }, { "attack", 2.5f }, { "hold", 3.0f },
                                           { "release", 12.0f }, { "voices", 8 }, { "low", 52 }, { "high", 88 }, { "swarm", 0.25f } });
    add ("Ambient", "Harmonic Choir",    { { "clock", ClockFree }, { "density", 0.15f }, { "root", noteIdx ("G") }, { "scale", scaleIdx ("Harmonic series 8-16") },
                                           { "partials", 32 }, { "tilt", -6 }, { "tune", 1 }, { "attack", 2.0f }, { "hold", 4.0f }, { "release", 10.0f },
                                           { "voices", 6 }, { "low", 43 }, { "high", 79 }, { "spread", 1 } });

    // Chorus: density over time, registers waking in turn
    add ("Chorus", "Dawn Chorus",        { { "clock", ClockFree }, { "density", 4.0f }, { "shape", ShapeDawn }, { "cycle", 32 }, { "stagger", -0.6f },
                                           { "burst", 0.5f }, { "turns", 0.3f }, { "root", noteIdx ("F#") }, { "scale", scaleIdx ("Major pentatonic") },
                                           { "partials", 8 }, { "tilt", -12 }, { "vary", 0.6f }, { "attack", 0.01f }, { "decay", 0.15f }, { "sustain", 0.3f },
                                           { "hold", 0.12f }, { "release", 0.4f }, { "voices", 12 }, { "low", 66 }, { "high", 100 }, { "glideMs", 60 },
                                           { "placeBy", PlaceRandom }, { "spread", 1 }, { "swarm", 0.3f } });
    add ("Chorus", "Dusk Thinning",      { { "clock", ClockFree }, { "density", 3.0f }, { "shape", ShapeDusk }, { "cycle", 32 }, { "stagger", 0.6f },
                                           { "root", noteIdx ("B") }, { "scale", scaleIdx ("Hirajoshi") }, { "partials", 10 }, { "tilt", -10 },
                                           { "attack", 0.02f }, { "hold", 0.3f }, { "release", 1.5f }, { "voices", 10 }, { "low", 60 }, { "high", 96 }, { "spread", 1 } });
    add ("Chorus", "Swell of Insects",   { { "clock", ClockFree }, { "density", 14.0f }, { "shape", ShapeSwell }, { "cycle", 16 }, { "burst", 0.7f },
                                           { "root", noteIdx ("C#") }, { "scale", scaleIdx ("Chromatic") }, { "partials", 6 }, { "tilt", 0 },
                                           { "shimmer", 0.6f }, { "crush", 0.15f }, { "attack", 0.003f }, { "decay", 0.05f }, { "sustain", 0.2f },
                                           { "hold", 0.04f }, { "release", 0.15f }, { "voices", 16 }, { "low", 84 }, { "high", 112 }, { "placeBy", PlaceRandom },
                                           { "spread", 1 }, { "scatter", 0.6f } });
    add ("Chorus", "Forest Call and Reply", { { "clock", ClockFree }, { "density", 1.5f }, { "turns", 0.9f }, { "burst", 0.8f }, { "root", noteIdx ("A") },
                                           { "scale", scaleIdx ("Yo") }, { "partials", 9 }, { "tilt", -11 }, { "leap", 3 }, { "glideMs", 120 },
                                           { "attack", 0.02f }, { "hold", 0.25f }, { "release", 0.8f }, { "voices", 8 }, { "low", 64 }, { "high", 96 },
                                           { "placeBy", PlaceVoice }, { "spread", 1 } });

    // Melodic: synced to the project
    add ("Melodic", "Turing Dorian",     { { "clock", ClockSync }, { "grid", 1 }, { "density", 4.0f }, { "lock", 0.85f }, { "steps", 1 },
                                           { "root", noteIdx ("D") }, { "scale", scaleIdx ("Dorian") }, { "partials", 12 }, { "tilt", -8 }, { "leap", 2 },
                                           { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.3f }, { "hold", 0.15f }, { "release", 1.2f }, { "voices", 8 },
                                           { "low", 55 }, { "high", 79 } });
    add ("Melodic", "Locked Bells",      { { "clock", ClockSync }, { "grid", 2 }, { "density", 2.0f }, { "lock", 1 }, { "steps", 2 },
                                           { "root", noteIdx ("G") }, { "scale", scaleIdx ("Lydian") }, { "partials", 18 }, { "tilt", -3 }, { "stretch", 0.35f },
                                           { "tune", 0.5f }, { "attack", 0.003f }, { "decay", 2.5f }, { "sustain", 0.0f }, { "hold", 0.5f }, { "release", 4.0f },
                                           { "voices", 10 }, { "low", 60 }, { "high", 91 }, { "placeBy", PlaceRandom } });
    add ("Melodic", "Phrygian Pulse",    { { "clock", ClockSync }, { "grid", 1 }, { "density", 6.0f }, { "lock", 0.6f }, { "steps", 2 },
                                           { "root", noteIdx ("E") }, { "scale", scaleIdx ("Phrygian dominant") }, { "partials", 10 }, { "tilt", -5 },
                                           { "oddEven", 0.8f }, { "attack", 0.004f }, { "decay", 0.2f }, { "sustain", 0.2f }, { "hold", 0.1f }, { "release", 0.5f },
                                           { "voices", 6 }, { "low", 40 }, { "high", 70 } });
    add ("Melodic", "Blues at Night",    { { "clock", ClockSync }, { "grid", 2 }, { "density", 1.5f }, { "lock", 0.4f }, { "root", noteIdx ("A") },
                                           { "scale", scaleIdx ("Blues") }, { "partials", 14 }, { "tilt", -7 }, { "air", 0.2f }, { "leap", 2 }, { "glideMs", 80 },
                                           { "attack", 0.02f }, { "hold", 0.6f }, { "release", 2.5f }, { "voices", 6 }, { "low", 45 }, { "high", 76 } });
    add ("Melodic", "Whole Tone Drift",  { { "clock", ClockSync }, { "grid", 3 }, { "density", 1.0f }, { "root", noteIdx ("C") },
                                           { "scale", scaleIdx ("Whole tone") }, { "partials", 20 }, { "tilt", -6 }, { "glideMs", 900 }, { "attack", 0.8f },
                                           { "hold", 2.0f }, { "release", 5.0f }, { "voices", 5 }, { "low", 48 }, { "high", 84 }, { "orbit", 20 } });

    // Microtonal
    add ("Microtonal", "19-EDO Rain",    { { "clock", ClockFree }, { "density", 3.0f }, { "scale", scaleIdx ("Equal divisions (EDO)") }, { "edo", 19 },
                                           { "partials", 10 }, { "tilt", -8 }, { "tune", 0.8f }, { "attack", 0.003f }, { "decay", 0.6f }, { "sustain", 0.0f },
                                           { "hold", 0.2f }, { "release", 2.0f }, { "voices", 12 }, { "low", 60 }, { "high", 96 }, { "placeBy", PlaceRandom }, { "spread", 1 } });
    add ("Microtonal", "Bohlen-Pierce Ice", { { "clock", ClockFree }, { "density", 0.6f }, { "scale", scaleIdx ("Bohlen-Pierce (tritave)") },
                                           { "partials", 14 }, { "tilt", -4 }, { "oddEven", 1 }, { "tune", 1 }, { "attack", 0.5f }, { "hold", 2.0f },
                                           { "release", 8.0f }, { "voices", 6 }, { "low", 48 }, { "high", 88 }, { "spread", 1 } });
    add ("Microtonal", "Maqam Rast",     { { "clock", ClockSync }, { "grid", 1 }, { "density", 3.0f }, { "lock", 0.5f }, { "root", noteIdx ("C") },
                                           { "scale", scaleIdx ("Maqam Rast (quarter tones)") }, { "partials", 12 }, { "tilt", -7 }, { "leap", 2 },
                                           { "glideMs", 40 }, { "attack", 0.01f }, { "hold", 0.3f }, { "release", 1.5f }, { "voices", 6 }, { "low", 55 }, { "high", 79 } });
    add ("Microtonal", "Slendro Gongs",  { { "clock", ClockSync }, { "grid", 2 }, { "density", 1.2f }, { "lock", 0.7f }, { "steps", 2 }, { "root", noteIdx ("D") },
                                           { "scale", scaleIdx ("Slendro (approx.)") }, { "partials", 24 }, { "tilt", -2 }, { "stretch", 0.55f }, { "shimmer", 0.2f },
                                           { "attack", 0.002f }, { "decay", 3.0f }, { "sustain", 0.0f }, { "hold", 0.3f }, { "release", 5.0f }, { "voices", 8 },
                                           { "low", 50 }, { "high", 86 } });
    add ("Microtonal", "Off-scale Swarm", { { "clock", ClockFree }, { "density", 8.0f }, { "scale", scaleIdx ("Off scale (free pitch)") }, { "partials", 8 },
                                           { "tilt", -6 }, { "vary", 0.8f }, { "attack", 0.05f }, { "hold", 0.4f }, { "release", 1.5f }, { "voices", 16 },
                                           { "low", 55 }, { "high", 100 }, { "swarm", 0.8f }, { "doppler", 0.6f }, { "spread", 1 } });

    // Lenses: the spectrum bent
    add ("Lenses", "Undertone Bells",    { { "clock", ClockFree }, { "density", 0.8f }, { "scale", scaleIdx ("Minor pentatonic") }, { "root", noteIdx ("F") },
                                           { "partials", 16 }, { "tilt", -4 }, { "mirror", 1 }, { "pivot", 900 }, { "attack", 0.003f }, { "decay", 2.0f },
                                           { "sustain", 0.1f }, { "hold", 0.4f }, { "release", 4.0f }, { "voices", 8 }, { "low", 60 }, { "high", 84 } });
    add ("Lenses", "Crushed Garden",     { { "clock", ClockSync }, { "grid", 0 }, { "density", 8.0f }, { "lock", 0.5f }, { "scale", scaleIdx ("Iwato") },
                                           { "partials", 20 }, { "tilt", -2 }, { "crush", 0.5f }, { "shuffle", 0.6f }, { "attack", 0.002f }, { "hold", 0.05f },
                                           { "release", 0.3f }, { "voices", 12 }, { "low", 60 }, { "high", 96 }, { "placeBy", PlaceRandom } });
    add ("Lenses", "Rule 110 Choir",     { { "clock", ClockFree }, { "density", 0.5f }, { "scale", scaleIdx ("Aeolian (minor)") }, { "partials", 32 },
                                           { "tilt", -4 }, { "life", 1 }, { "lifeRule", 2 }, { "lifeRate", 6 }, { "attack", 1.0f }, { "hold", 3.0f },
                                           { "release", 6.0f }, { "voices", 4 }, { "low", 45 }, { "high", 72 }, { "placeBy", PlaceRank }, { "spread", 1 } });
    add ("Lenses", "Folded Light",       { { "clock", ClockFree }, { "density", 0.3f }, { "scale", scaleIdx ("Lydian augmented") }, { "partials", 40 },
                                           { "tilt", 0 }, { "fold", 2400 }, { "stretch", 0.4f }, { "air", 0.15f }, { "attack", 1.5f }, { "hold", 3.0f },
                                           { "release", 10.0f }, { "voices", 4 }, { "low", 48 }, { "high", 76 },
                                           { "l1_on", 1 }, { "l1_dest", DStretch }, { "l1_shape", LSine }, { "l1_rate", 0.05f }, { "l1_depth", 0.4f } });

    // Space
    add ("Space", "Doppler Flock",       { { "clock", ClockFree }, { "density", 2.0f }, { "scale", scaleIdx ("Major pentatonic") }, { "partials", 12 },
                                           { "tilt", -8 }, { "swarm", 0.8f }, { "doppler", 1 }, { "roomSize", 40 }, { "attack", 0.05f }, { "hold", 1.0f },
                                           { "release", 3.0f }, { "voices", 10 }, { "low", 60 }, { "high", 92 }, { "placeBy", PlaceRandom }, { "spread", 1 } });
    add ("Space", "Spectral Vortex",     { { "clock", ClockFree }, { "density", 0.25f }, { "scale", scaleIdx ("Hungarian minor") }, { "partials", 40 },
                                           { "tilt", -5 }, { "orbit", 45 }, { "orbitByPitch", 1 }, { "doppler", 0.4f }, { "attack", 2.0f }, { "hold", 4.0f },
                                           { "release", 12.0f }, { "voices", 4 }, { "low", 40 }, { "high", 76 }, { "placeBy", PlaceBands }, { "spread", 1 } });
    return banks;
}

} // namespace bulbul
