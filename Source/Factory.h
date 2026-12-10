// Bulbul (Life Pass Filter) — factory sounds. Original settings, grouped by family,
// from the most controlled to the most aberrant.
#pragma once

#include "Library.h"
#include "BulbulEngine.h"

namespace bulbul
{
struct FactoryBank { juce::String name; std::vector<Cell> cells; };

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

    // Strict: tamed spectra
    add ("Strict", "Dawn Organ",       { { "partials", 24 }, { "tilt", -6 }, { "spread", 0.7f }, { "attack", 0.4f }, { "release", 3 } });
    add ("Strict", "Glass Harmonics",  { { "partials", 40 }, { "tilt", -3 }, { "stretch", 0.12f }, { "bloom", 3 }, { "spread", 0.9f }, { "release", 5 } });
    add ("Strict", "Odd Reed",         { { "partials", 30 }, { "tilt", -4 }, { "oddEven", 1 }, { "spread", 0.5f }, { "placeBy", PlaceRank } });
    add ("Strict", "Undertones",       { { "partials", 28 }, { "tilt", -5 }, { "mirror", 1 }, { "pivot", 700 }, { "spread", 0.8f }, { "release", 4 } });
    add ("Strict", "Tempered Bells",   { { "partials", 36 }, { "tilt", -2 }, { "stretch", 0.38f }, { "tuning", Tune12 }, { "snap", 0.8f },
                                         { "attack", 0.003f }, { "release", 7 }, { "voices", 6 }, { "placeBy", PlaceRandom } });
    add ("Strict", "Pentatonic Rain",  { { "partials", 40 }, { "tilt", -4 }, { "leash", 0.5f }, { "drift", 0.3f }, { "leaps", 2 }, { "flicker", 1.5f },
                                         { "tuning", TunePenta }, { "snap", 1 }, { "spread", 1 }, { "placeBy", PlaceRandom } });

    // Alive: a little freedom
    add ("Alive", "Breathing Choir",   { { "partials", 48 }, { "tilt", -7 }, { "air", 0.35f }, { "leash", 0.22f }, { "swarm", 0.2f }, { "attack", 1.2f }, { "release", 4 } });
    add ("Alive", "Shimmer Field",     { { "partials", 64 }, { "tilt", -3 }, { "leash", 0.3f }, { "flicker", 2 }, { "drift", 0.4f }, { "spread", 1 }, { "orbit", 20 } });
    add ("Alive", "Slow Vortex",       { { "partials", 48 }, { "tilt", -5 }, { "orbit", 45 }, { "orbitByPitch", 1 }, { "doppler", 0.5f }, { "swarm", 0.3f },
                                         { "placeBy", PlaceBands }, { "spread", 1 }, { "leash", 0.15f } });
    add ("Alive", "Wind Harp",         { { "partials", 36 }, { "tilt", -2 }, { "air", 0.6f }, { "leash", 0.25f }, { "flicker", 2 }, { "stretch", 0.05f },
                                         { "l1_on", 1 }, { "l1_dest", DAir }, { "l1_shape", LSmooth }, { "l1_rate", 0.15f }, { "l1_depth", 0.35f } });
    add ("Alive", "Doppler Flock",     { { "partials", 40 }, { "tilt", -6 }, { "swarm", 0.75f }, { "doppler", 1 }, { "roomSize", 40 }, { "spread", 1 },
                                         { "placeBy", PlaceBands }, { "leash", 0.1f } });

    // Song: bird-like phrases
    add ("Song", "Nightingale",        { { "partials", 8 }, { "tilt", -14 }, { "transpose", 24 }, { "song", 1 }, { "songStyle", StyleNightingale },
                                         { "songRange", 10 }, { "attack", 0.01f }, { "air", 0.1f }, { "spread", 0.3f } });
    add ("Song", "Dawn Chorus",        { { "partials", 64 }, { "tilt", -8 }, { "transpose", 19 }, { "song", 1 }, { "chorus", 1 }, { "songRange", 9 },
                                         { "placeBy", PlaceBands }, { "spread", 1 }, { "swarm", 0.3f }, { "air", 0.1f } });
    add ("Song", "Whistled Thrush",    { { "partials", 6 }, { "tilt", -18 }, { "transpose", 24 }, { "song", 1 }, { "songStyle", StyleWhistles }, { "songRange", 8 } });
    add ("Song", "Insect Night",       { { "partials", 48 }, { "tilt", 0 }, { "transpose", 31 }, { "song", 1 }, { "songStyle", StyleInsects }, { "chorus", 1 },
                                         { "crush", 0.15f }, { "air", 0.3f }, { "placeBy", PlaceRandom }, { "spread", 1 } });
    add ("Song", "Trill Machine",      { { "partials", 16 }, { "tilt", -9 }, { "transpose", 12 }, { "song", 1 }, { "songStyle", StyleTrills }, { "songSync", 1 },
                                         { "songRange", 5 }, { "tuning", TunePenta }, { "snap", 1 } });
    add ("Song", "Chirp Grid",         { { "partials", 24 }, { "tilt", -6 }, { "transpose", 12 }, { "song", 1 }, { "songStyle", StyleChirps }, { "songSync", 1 },
                                         { "chorus", 0.5f }, { "placeBy", PlaceRank }, { "spread", 1 } });

    // Syrinx: two voices, then their non-linear regimes
    add ("Syrinx", "Two Throats",      { { "partials", 24 }, { "tilt", -7 }, { "syrinx", 0.12f }, { "interval", 7 }, { "placeBy", PlaceRank } });
    add ("Syrinx", "Subharmonic Crow", { { "partials", 32 }, { "tilt", -5 }, { "syrinx", 0.42f }, { "interval", 5 }, { "air", 0.2f } });
    add ("Syrinx", "Biphonic Wolf",    { { "partials", 28 }, { "tilt", -8 }, { "syrinx", 0.62f }, { "interval", 12 }, { "transpose", 12 }, { "attack", 0.6f } });
    add ("Syrinx", "Chaotic Corvid",   { { "partials", 32 }, { "tilt", -4 }, { "syrinx", 0.9f }, { "song", 0.4f }, { "songStyle", StyleChirps }, { "transpose", 12 } });
    add ("Syrinx", "Syrinx Sweep",     { { "partials", 32 }, { "tilt", -6 }, { "syrinx", 0.5f }, { "l1_on", 1 }, { "l1_dest", DSyrinx }, { "l1_shape", LTriangle },
                                         { "l1_rate", 0.04f }, { "l1_depth", 0.5f } });

    // Feral: off the leash
    add ("Feral", "Unleashed",         { { "partials", 48 }, { "tilt", -5 }, { "leash", 0.8f }, { "spread", 1 }, { "placeBy", PlaceRandom } });
    add ("Feral", "Feral Swarm",       { { "partials", 64 }, { "tilt", -4 }, { "leash", 1 }, { "swarm", 1 }, { "doppler", 0.6f }, { "dopplerWild", 1 },
                                         { "spread", 1 }, { "roomSize", 25 } });
    add ("Feral", "Escaped Spectrum",  { { "partials", 40 }, { "tilt", -3 }, { "leash", 0.95f }, { "leaps", 2 }, { "flicker", 0.5f } });
    add ("Feral", "Rule 110",          { { "partials", 48 }, { "tilt", -3 }, { "life", 1 }, { "lifeRule", 2 }, { "lifeRate", 8 }, { "placeBy", PlaceRank }, { "spread", 1 } });
    add ("Feral", "Crushed Mirror",    { { "partials", 40 }, { "tilt", -2 }, { "crush", 0.5f }, { "mirror", 0.3f }, { "pivot", 1200 }, { "shuffle", 0.6f }, { "leash", 0.3f } });
    add ("Feral", "Folded Light",      { { "partials", 56 }, { "tilt", 0 }, { "fold", 2400 }, { "stretch", 0.5f }, { "leash", 0.4f }, { "air", 0.15f },
                                         { "l1_on", 1 }, { "l1_dest", DStretch }, { "l1_shape", LSine }, { "l1_rate", 0.07f }, { "l1_depth", 0.4f } });

    // Habitat: plays with the input (Niches)
    add ("Habitat", "Niche Seeker",    { { "partials", 48 }, { "tilt", -4 }, { "nicheMode", NicheSeek }, { "niche", 0.9f }, { "leash", 0.25f }, { "spread", 1 } });
    add ("Habitat", "Gap Singer",      { { "partials", 12 }, { "tilt", -12 }, { "transpose", 24 }, { "song", 1 }, { "nicheMode", NicheDuck }, { "niche", 1 } });
    add ("Habitat", "Polite Drone",    { { "partials", 32 }, { "tilt", -7 }, { "nicheMode", NichePolite }, { "niche", 0.9f }, { "air", 0.2f } });

    // Sample: a loaded sound, rebuilt from its partials
    add ("Sample", "Sample Ghost",     { { "source", SrcSample }, { "partials", 64 }, { "scan", 0.25f }, { "air", 0.2f }, { "spread", 1 }, { "tilt", -6 } });
    add ("Sample", "Sample Leash",     { { "source", SrcSample }, { "partials", 48 }, { "scan", 0.5f }, { "leash", 0.5f }, { "swarm", 0.3f }, { "tilt", -6 } });
    add ("Sample", "Spectral Keys",    { { "source", SrcSample }, { "partials", 96 }, { "scan", 0.1f }, { "keyMode", KeyRegion }, { "regionWidth", 5 }, { "voices", 6 }, { "tilt", -6 } });
    add ("Sample", "Sample Frozen",    { { "source", SrcSample }, { "partials", 80 }, { "scan", 0 }, { "position", 0.3f }, { "placeBy", PlaceBands }, { "orbit", 15 }, { "tilt", -6 } });

    // Live: the input, as a population
    add ("Live", "Live Prism",         { { "source", SrcLive }, { "partials", 48 }, { "spread", 1 }, { "swarm", 0.3f }, { "voices", 1 }, { "attack", 0.01f }, { "tilt", -6 } });
    add ("Live", "Live Feral",         { { "source", SrcLive }, { "partials", 48 }, { "leash", 0.7f }, { "spread", 1 }, { "voices", 1 }, { "tilt", -6 } });
    add ("Live", "Live Undertow",      { { "source", SrcLive }, { "partials", 40 }, { "mirror", 0.6f }, { "pivot", 400 }, { "orbit", 30 }, { "voices", 1 }, { "tilt", -6 } });
    return banks;
}

} // namespace bulbul
