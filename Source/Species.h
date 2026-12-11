// Bulbul (Life Pass Filter) — the bestiary: three families of invented creatures (insects,
// frogs, birds). Each species is a handful of genes (host parameters, so they are saved,
// automated and morphed like everything else); from them come its call, its rhythm and its
// place. Names are made up from the species' seed. Original implementation.
#pragma once

#include <juce_core/juce_core.h>
#include <array>

namespace bulbul
{
constexpr int kFamilies = 3;
constexpr int kSlots    = 3;                         // species per family
constexpr int kSpecies  = kFamilies * kSlots;
constexpr int kMaxIndiv = 8;                         // individuals per species
constexpr int kIndiv    = kSpecies * kMaxIndiv;
constexpr int kCallLog  = 256;
constexpr int kSyllables = 8;

enum Family { FInsects = 0, FFrogs, FBirds };
enum Social { SocialAlone = 0, SocialAlternate, SocialSync };
enum Solo   { SoloNone = 0, SoloAtmosphere, SoloInsects, SoloFrogs, SoloBirds };

inline const char* familyPrefix (int f)   { static const char* p[] = { "ins", "frg", "brd" }; return p[juce::jlimit (0, 2, f)]; }
inline juce::String familyName (int f)    { static const char* n[] = { "Insects", "Frogs", "Birds" }; return n[juce::jlimit (0, 2, f)]; }
inline juce::String familySingular (int f){ static const char* n[] = { "Insect", "Frog", "Bird" }; return n[juce::jlimit (0, 2, f)]; }
inline juce::StringArray kindNames (int f)
{
    if (f == FInsects) return { "Chirp", "Trill", "Buzz", "Tick" };
    if (f == FFrogs)   return { "Croak", "Whistle", "Quack", "Purr" };
    return { "Singer", "Repeater", "Warbler", "Caller" };
}
inline juce::StringArray socialNames()    { return { "Alone", "Alternate", "Sync" }; }
inline juce::StringArray soloNames()      { return { "None", "Atmosphere", "Insects", "Frogs", "Birds" }; }
inline juce::StringArray syllableNames()  { return { "Flat", "Up", "Down", "Chevron", "Trill", "Warble" }; }

// The two genes that belong to one family only
inline juce::String familyGeneName (int f, int which)
{
    static const char* n[3][2] = { { "Pulse rate", "Duty" }, { "Snout", "Pulse rate" }, { "Repetition", "Song length" } };
    return n[juce::jlimit (0, 2, f)][juce::jlimit (0, 1, which)];
}

// Parameter IDs: "brd2_tempo"
inline juce::String speciesID (int f, int slot, const juce::String& gene)
{
    return juce::String (familyPrefix (f)) + juce::String (slot + 1) + "_" + gene;
}
inline const juce::StringArray& geneIDs()
{
    static const juce::StringArray g { "on", "seed", "kind", "size", "tempo", "regular", "purity", "complex", "temper",
                                       "g1", "g2", "shapes", "count", "dist", "social", "level" };
    return g;
}
// The genes that mutate (and can be locked), in display order
inline const juce::StringArray& mutableGenes()
{
    static const juce::StringArray g { "kind", "size", "tempo", "regular", "purity", "complex", "temper", "g1", "g2", "shapes" };
    return g;
}
inline juce::String geneLabel (int f, const juce::String& gene)
{
    if (gene == "g1") return familyGeneName (f, 0);
    if (gene == "g2") return familyGeneName (f, 1);
    static const std::pair<const char*, const char*> m[] = {
        { "on", "Present" }, { "seed", "Seed" }, { "kind", "Call" }, { "size", "Size" }, { "tempo", "Tempo" }, { "regular", "Regularity" },
        { "purity", "Purity" }, { "complex", "Complexity" }, { "temper", "Temper" }, { "shapes", "Syllables" }, { "count", "Individuals" },
        { "dist", "Distance" }, { "social", "Sociability" }, { "level", "Level" } };
    for (auto& [k, v] : m) if (gene == k) return v;
    return gene;
}
// Parses "brd2_tempo" -> family 2, slot 1, gene "tempo". False if it isn't a species parameter.
inline bool parseSpeciesID (const juce::String& id, int& f, int& slot, juce::String& gene)
{
    if (id.length() < 6 || id[4] != '_') return false;
    const auto pre = id.substring (0, 3);
    f = pre == "ins" ? 0 : pre == "frg" ? 1 : pre == "brd" ? 2 : -1;
    if (f < 0) return false;
    slot = id[3] - '1';
    if (slot < 0 || slot >= kSlots) return false;
    gene = id.substring (5);
    return geneIDs().contains (gene);
}

inline uint32_t speciesHash (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}

// A made-up Latin name from the family and the seed: "Mugraornis muruaris"
inline juce::String latinName (int f, int seed)
{
    static const char* syl[] = { "ri", "ta", "lo", "chi", "mu", "ka", "ne", "su", "pho", "vi", "ru", "xe", "do", "li", "gra", "ny",
                                 "be", "zo", "ma", "ti", "sca", "pe", "qua", "lu", "mi", "dra", "ce", "no", "ha", "ve", "tro", "si" };
    static const char* endG[3][4] = { { "ella", "opsis", "ula", "ina" }, { "hyla", "rana", "phrys", "batrax" }, { "ornis", "pipra", "ulus", "icola" } };
    static const char* endS[] = { "ensis", "ata", "ii", "aris", "osa", "icus", "ina", "ulus" };
    uint32_t h = speciesHash ((uint32_t) seed * 2654435761u + (uint32_t) f * 97u + 11u);
    auto next = [&h] (int n) { h = speciesHash (h + 0x9E3779B9u); return (int) (h % (uint32_t) n); };
    juce::String g;
    const int ng = 1 + next (2);
    for (int i = 0; i < ng; ++i) g << syl[next (32)];
    g << endG[juce::jlimit (0, 2, f)][next (4)];
    juce::String s;
    for (int i = 0; i < 2; ++i) s << syl[next (32)];
    s << endS[next (8)];
    return g.substring (0, 1).toUpperCase() + g.substring (1) + " " + s;
}

// Everything the engine needs to know about one species
struct SpeciesP
{
    bool on = false;
    int kind = 0, seed = 1, shapes = 63, count = 2, social = SocialAlone;
    float size = 0.5f, tempo = 0.5f, regular = 0.6f, purity = 0.7f, complexity = 0.5f, temper = 0.4f, g1 = 0.5f, g2 = 0.5f;
    float dist = 0.5f, levelDb = 0.0f;
};

// When each family is awake, by the hour (0-24)
inline float smooth01 (float a, float b, float x)
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
inline float hourWrap (float h) { h = std::fmod (h, 24.0f); return h < 0.0f ? h + 24.0f : h; }
inline float daylight (float h)  { h = hourWrap (h); return smooth01 (5.0f, 7.0f, h) * (1.0f - smooth01 (18.5f, 20.5f, h)); }
inline float bump (float h, float a, float b, float ramp)
{
    h = hourWrap (h);
    return smooth01 (a - ramp, a, h) * (1.0f - smooth01 (b, b + ramp, h));
}
inline float familyActivity (int f, float hour)
{
    const float day = daylight (hour);
    switch (f)
    {
        case FInsects: return 0.25f + 0.75f * (1.0f - day);
        case FFrogs:   return juce::jlimit (0.0f, 1.0f, (1.0f - day) * (0.75f + 0.25f * bump (hour, 19.0f, 23.5f, 1.0f)));
        default:       return juce::jlimit (0.0f, 1.0f, 0.03f + 0.65f * day + 0.9f * bump (hour, 4.8f, 7.8f, 0.8f) + 0.35f * bump (hour, 17.5f, 19.5f, 0.8f));
    }
}
inline juce::String hourText (float h)
{
    h = hourWrap (h);
    const int hh = (int) h, mm = juce::jlimit (0, 59, (int) ((h - (float) hh) * 60.0f));
    juce::String part = h < 4.5f || h >= 21.0f ? "night" : h < 8.0f ? "dawn" : h < 17.5f ? "day" : "dusk";
    return juce::String (hh).paddedLeft ('0', 2) + ":" + juce::String (mm).paddedLeft ('0', 2) + " " + part;
}
} // namespace bulbul
