// Bulbul (Life Pass Filter) — factory sounds, by family: from habitats to slow ambient and dense choruses.
#pragma once

#include <algorithm>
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
    // Habitats: a breathing atmosphere and invented creatures (insects, frogs, birds)
    add ("Habitats", "Breathing Marsh",  { { "clock", ClockFree }, { "density", 0.13f }, { "root", noteIdx ("D") }, { "scale", scaleIdx ("Dorian") },
                                           { "partials", 12 }, { "tilt", -5 }, { "noise", 0.45f }, { "breath", 10.0f }, { "decor", 1.0f },
                                           { "attack", 6.0f }, { "decay", 4.0f }, { "sustain", 0.85f }, { "hold", 16.0f }, { "release", 18.0f }, { "voices", 6 },
                                           { "stealFade", 8.0f }, { "low", 40 }, { "high", 69 }, { "atmLevel", -8.0f },
                                           { "hour", 1.5f }, { "temp", 21.0f }, { "insTuned", 0.7f }, { "frgTuned", 0.7f },
                                           { "ins1_on", 1 }, { "ins1_seed", 211 }, { "ins1_kind", 0 }, { "ins1_size", 0.25f }, { "ins1_tempo", 0.6f }, { "ins1_purity", 0.85f },
                                           { "ins1_complex", 0.35f }, { "ins1_g1", 0.45f }, { "ins1_count", 4 }, { "ins1_social", SocialSync }, { "ins1_dist", 0.45f },
                                           { "ins2_on", 1 }, { "ins2_seed", 77 }, { "ins2_kind", 1 }, { "ins2_size", 0.55f }, { "ins2_tempo", 0.35f }, { "ins2_purity", 0.6f },
                                           { "ins2_complex", 0.3f }, { "ins2_g1", 0.25f }, { "ins2_count", 2 }, { "ins2_dist", 0.7f }, { "ins2_level", -4.0f },
                                           { "frg1_on", 1 }, { "frg1_seed", 640 }, { "frg1_kind", 0 }, { "frg1_size", 0.55f }, { "frg1_tempo", 0.45f }, { "frg1_purity", 0.75f },
                                           { "frg1_complex", 0.4f }, { "frg1_g1", 0.45f }, { "frg1_g2", 0.5f }, { "frg1_count", 3 }, { "frg1_social", SocialAlternate },
                                           { "frg2_on", 1 }, { "frg2_seed", 913 }, { "frg2_kind", 1 }, { "frg2_size", 0.55f }, { "frg2_tempo", 0.5f }, { "frg2_purity", 0.95f },
                                           { "frg2_complex", 0.3f }, { "frg2_count", 2 }, { "frg2_dist", 0.6f } });
    add ("Habitats", "Island Dawn",      { { "clock", ClockFree }, { "density", 0.1f }, { "root", noteIdx ("D") }, { "scale", scaleIdx ("Dorian") },
                                           { "partials", 12 }, { "tilt", -5 }, { "noise", 0.4f }, { "breath", 9.0f }, { "decor", 1.0f },
                                           { "attack", 6.0f }, { "sustain", 0.85f }, { "hold", 14.0f }, { "release", 16.0f }, { "voices", 5 }, { "stealFade", 8.0f },
                                           { "low", 40 }, { "high", 69 }, { "atmLevel", -9.0f },
                                           { "hour", 4.3f }, { "dayFollow", 1 }, { "dayLength", 6.0f }, { "temp", 24.0f },
                                           { "insTuned", 1 }, { "frgTuned", 1 }, { "brdTuned", 1 },
                                           { "ins1_on", 1 }, { "ins1_seed", 512 }, { "ins1_kind", 0 }, { "ins1_size", 0.2f }, { "ins1_tempo", 0.6f }, { "ins1_purity", 0.8f },
                                           { "ins1_complex", 0.45f }, { "ins1_count", 3 }, { "ins1_social", SocialSync },
                                           { "ins2_on", 1 }, { "ins2_seed", 4404 }, { "ins2_kind", 2 }, { "ins2_size", 0.1f }, { "ins2_tempo", 0.4f }, { "ins2_purity", 0.5f },
                                           { "ins2_complex", 0.5f }, { "ins2_g1", 0.6f }, { "ins2_count", 2 }, { "ins2_social", SocialAlternate }, { "ins2_level", -6.0f },
                                           { "frg1_on", 1 }, { "frg1_seed", 1203 }, { "frg1_kind", 0 }, { "frg1_size", 0.6f }, { "frg1_complex", 0.35f }, { "frg1_count", 3 },
                                           { "frg1_social", SocialAlternate },
                                           { "frg2_on", 1 }, { "frg2_seed", 88 }, { "frg2_kind", 2 }, { "frg2_size", 0.3f }, { "frg2_g1", 0.7f }, { "frg2_count", 2 },
                                           { "brd1_on", 1 }, { "brd1_seed", 3021 }, { "brd1_kind", 0 }, { "brd1_size", 0.45f }, { "brd1_tempo", 0.55f }, { "brd1_purity", 0.85f },
                                           { "brd1_complex", 0.6f }, { "brd1_g1", 0.45f }, { "brd1_g2", 0.5f }, { "brd1_count", 1 }, { "brd1_shapes", 0b011110 },
                                           { "brd2_on", 1 }, { "brd2_seed", 1777 }, { "brd2_kind", 2 }, { "brd2_size", 0.35f }, { "brd2_tempo", 0.7f }, { "brd2_purity", 0.75f },
                                           { "brd2_complex", 0.7f }, { "brd2_count", 2 }, { "brd2_social", SocialAlternate }, { "brd2_shapes", 0b110011 },
                                           { "brd3_on", 1 }, { "brd3_seed", 61 }, { "brd3_kind", 1 }, { "brd3_size", 0.7f }, { "brd3_tempo", 0.45f }, { "brd3_purity", 0.9f },
                                           { "brd3_complex", 0.3f }, { "brd3_count", 2 }, { "brd3_dist", 0.8f }, { "brd3_shapes", 0b001001 } });
    add ("Habitats", "Cricket Choir in D", { { "clock", ClockFree }, { "density", 0.08f }, { "root", noteIdx ("D") }, { "scale", scaleIdx ("Major pentatonic") },
                                           { "partials", 8 }, { "tilt", -8 }, { "noise", 0.15f }, { "focus", 4.0f }, { "attack", 4.0f }, { "sustain", 0.8f },
                                           { "hold", 10.0f }, { "release", 12.0f }, { "voices", 4 }, { "low", 50 }, { "high", 74 }, { "atmLevel", -10.0f },
                                           { "hour", 23.0f }, { "temp", 26.0f }, { "insTuned", 1 },
                                           { "ins1_on", 1 }, { "ins1_seed", 31 }, { "ins1_kind", 0 }, { "ins1_size", 0.3f }, { "ins1_tempo", 0.65f }, { "ins1_purity", 0.9f },
                                           { "ins1_complex", 0.3f }, { "ins1_count", 5 }, { "ins1_social", SocialSync },
                                           { "ins2_on", 1 }, { "ins2_seed", 32 }, { "ins2_kind", 0 }, { "ins2_size", 0.45f }, { "ins2_tempo", 0.5f }, { "ins2_purity", 0.85f },
                                           { "ins2_complex", 0.5f }, { "ins2_count", 4 }, { "ins2_social", SocialAlternate },
                                           { "ins3_on", 1 }, { "ins3_seed", 33 }, { "ins3_kind", 1 }, { "ins3_size", 0.6f }, { "ins3_tempo", 0.3f }, { "ins3_purity", 0.7f },
                                           { "ins3_complex", 0.25f }, { "ins3_count", 2 }, { "ins3_dist", 0.8f } });
    add ("Habitats", "Frog Pond",        { { "clock", ClockFree }, { "density", 0.06f }, { "root", noteIdx ("G") }, { "scale", scaleIdx ("Aeolian (minor)") },
                                           { "partials", 10 }, { "tilt", -7 }, { "noise", 0.3f }, { "breath", 12.0f }, { "attack", 5.0f }, { "sustain", 0.8f },
                                           { "hold", 12.0f }, { "release", 14.0f }, { "voices", 4 }, { "low", 36 }, { "high", 62 }, { "atmLevel", -8.0f },
                                           { "hour", 22.0f }, { "temp", 19.0f }, { "frgTuned", 0.5f },
                                           { "frg1_on", 1 }, { "frg1_seed", 404 }, { "frg1_kind", 0 }, { "frg1_size", 0.75f }, { "frg1_complex", 0.5f }, { "frg1_g1", 0.25f },
                                           { "frg1_g2", 0.35f }, { "frg1_count", 3 }, { "frg1_social", SocialAlternate },
                                           { "frg2_on", 1 }, { "frg2_seed", 405 }, { "frg2_kind", 2 }, { "frg2_size", 0.35f }, { "frg2_complex", 0.6f }, { "frg2_g1", 0.7f },
                                           { "frg2_count", 3 }, { "frg2_social", SocialAlternate },
                                           { "frg3_on", 1 }, { "frg3_seed", 406 }, { "frg3_kind", 1 }, { "frg3_size", 0.5f }, { "frg3_tempo", 0.6f }, { "frg3_count", 3 },
                                           { "frg3_dist", 0.7f } });
    add ("Habitats", "Bird Garden",      { { "clock", ClockFree }, { "density", 0.1f }, { "root", noteIdx ("A") }, { "scale", scaleIdx ("Lydian") },
                                           { "partials", 10 }, { "tilt", -6 }, { "noise", 0.25f }, { "focus", 3.0f }, { "attack", 3.0f }, { "sustain", 0.8f },
                                           { "hold", 8.0f }, { "release", 10.0f }, { "voices", 4 }, { "low", 45 }, { "high", 72 }, { "atmLevel", -9.0f },
                                           { "hour", 6.5f }, { "temp", 18.0f }, { "brdTuned", 0.8f },
                                           { "brd1_on", 1 }, { "brd1_seed", 2201 }, { "brd1_kind", 0 }, { "brd1_size", 0.5f }, { "brd1_tempo", 0.6f }, { "brd1_complex", 0.65f },
                                           { "brd1_count", 2 }, { "brd1_social", SocialAlternate },
                                           { "brd2_on", 1 }, { "brd2_seed", 2202 }, { "brd2_kind", 2 }, { "brd2_size", 0.3f }, { "brd2_tempo", 0.75f }, { "brd2_complex", 0.8f },
                                           { "brd2_count", 2 }, { "brd2_shapes", 0b110110 },
                                           { "brd3_on", 1 }, { "brd3_seed", 2203 }, { "brd3_kind", 3 }, { "brd3_size", 0.65f }, { "brd3_tempo", 0.5f }, { "brd3_count", 3 },
                                           { "brd3_dist", 0.75f }, { "brd3_shapes", 0b000110 } });
    add ("Habitats", "Strange Planet",   { { "clock", ClockFree }, { "density", 0.09f }, { "root", noteIdx ("C#") }, { "scale", scaleIdx ("Hirajoshi") },
                                           { "partials", 14 }, { "tilt", -4 }, { "noise", 0.6f }, { "breath", 14.0f }, { "focus", 6.0f }, { "decor", 1.0f },
                                           { "attack", 7.0f }, { "sustain", 0.85f }, { "hold", 18.0f }, { "release", 20.0f }, { "voices", 6 }, { "low", 33 }, { "high", 64 },
                                           { "atmLevel", -9.0f }, { "insLevel", 4.0f }, { "hour", 5.0f }, { "temp", 14.0f }, { "insStrange", 0.7f }, { "frgStrange", 0.6f }, { "brdStrange", 0.75f },
                                           { "insTuned", 0.8f }, { "frgTuned", 0.8f }, { "brdTuned", 0.9f },
                                           { "ins1_on", 1 }, { "ins1_seed", 7001 }, { "ins1_kind", 1 }, { "ins1_count", 3 }, { "ins1_social", SocialSync },
                                           { "frg1_on", 1 }, { "frg1_seed", 7002 }, { "frg1_kind", 3 }, { "frg1_count", 2 }, { "frg1_social", SocialAlternate },
                                           { "brd1_on", 1 }, { "brd1_seed", 7003 }, { "brd1_kind", 0 }, { "brd1_complex", 0.7f }, { "brd1_count", 2 } });
    add ("Habitats", "Wind Chord",       { { "clock", ClockFree }, { "density", 0.25f }, { "root", noteIdx ("E") }, { "scale", scaleIdx ("Aeolian (minor)") },
                                           { "partials", 12 }, { "tilt", -3.5f }, { "noise", 0.75f }, { "decor", 1.0f }, { "attack", 2.0f }, { "decay", 2.0f },
                                           { "sustain", 0.85f }, { "hold", 7.0f }, { "release", 7.0f }, { "voices", 8 }, { "low", 45 }, { "high", 74 },
                                           { "l1_on", 1 }, { "l1_dest", DTilt }, { "l1_shape", LSmooth }, { "l1_rate", 0.2f }, { "l1_depth", 0.35f } });
    add ("Habitats", "Cicada Noon",      { { "clock", ClockFree }, { "density", 0.05f }, { "root", noteIdx ("F") }, { "scale", scaleIdx ("Major pentatonic") },
                                           { "partials", 8 }, { "noise", 0.5f }, { "breath", 8.0f }, { "attack", 4.0f }, { "sustain", 0.8f }, { "hold", 10.0f },
                                           { "release", 10.0f }, { "voices", 3 }, { "low", 48 }, { "high", 72 }, { "atmLevel", -12.0f },
                                           { "hour", 13.0f }, { "temp", 34.0f }, { "insLevel", 4.0f }, { "insTuned", 0.4f }, { "brdTuned", 0.6f },
                                           { "ins1_on", 1 }, { "ins1_seed", 909 }, { "ins1_kind", 2 }, { "ins1_size", 0.1f }, { "ins1_purity", 0.4f }, { "ins1_g1", 0.7f },
                                           { "ins1_count", 3 }, { "ins1_social", SocialAlternate },
                                           { "ins2_on", 1 }, { "ins2_seed", 910 }, { "ins2_kind", 2 }, { "ins2_size", 0.25f }, { "ins2_purity", 0.55f }, { "ins2_g1", 0.35f },
                                           { "ins2_complex", 0.7f }, { "ins2_count", 2 }, { "ins2_dist", 0.8f },
                                           { "brd1_on", 1 }, { "brd1_seed", 911 }, { "brd1_kind", 3 }, { "brd1_count", 2 }, { "brd1_dist", 0.8f } });
    std::stable_partition (banks.begin(), banks.end(), [] (const FactoryBank& b) { return b.name == "Habitats"; });   // habitats first
    return banks;
}

} // namespace bulbul
