// Bulbul (Life Pass Filter) — the tunings the generator draws its pitches from.
// Each scale is a list of steps in cents above the root, repeating every `period` cents.
#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace bulbul
{
struct ScaleDef
{
    const char* family;
    const char* name;
    std::vector<double> cents;   // empty: see kind
    double period = 1200.0;
    int kind = 0;                // 0 = list, 1 = chromatic, 2 = off scale (free pitch), 3 = EDO (uses the EDO setting)
};

inline const std::vector<ScaleDef>& scales()
{
    static const std::vector<ScaleDef> s
    {
        { "Chromatic", "Chromatic", {}, 1200.0, 1 },
        { "Off scale", "Off scale (free pitch)", {}, 1200.0, 2 },

        { "Modes", "Ionian (major)", { 0, 200, 400, 500, 700, 900, 1100 } },
        { "Modes", "Dorian",         { 0, 200, 300, 500, 700, 900, 1000 } },
        { "Modes", "Phrygian",       { 0, 100, 300, 500, 700, 800, 1000 } },
        { "Modes", "Lydian",         { 0, 200, 400, 600, 700, 900, 1100 } },
        { "Modes", "Mixolydian",     { 0, 200, 400, 500, 700, 900, 1000 } },
        { "Modes", "Aeolian (minor)",{ 0, 200, 300, 500, 700, 800, 1000 } },
        { "Modes", "Locrian",        { 0, 100, 300, 500, 600, 800, 1000 } },

        { "Minor family", "Harmonic minor",    { 0, 200, 300, 500, 700, 800, 1100 } },
        { "Minor family", "Phrygian dominant", { 0, 100, 400, 500, 700, 800, 1000 } },
        { "Minor family", "Lydian #2",         { 0, 300, 400, 600, 700, 900, 1100 } },
        { "Minor family", "Melodic minor",     { 0, 200, 300, 500, 700, 900, 1100 } },
        { "Minor family", "Dorian b2",         { 0, 100, 300, 500, 700, 900, 1000 } },
        { "Minor family", "Lydian augmented",  { 0, 200, 400, 600, 800, 900, 1100 } },
        { "Minor family", "Lydian dominant",   { 0, 200, 400, 600, 700, 900, 1000 } },
        { "Minor family", "Mixolydian b6",     { 0, 200, 400, 500, 700, 800, 1000 } },
        { "Minor family", "Locrian natural 2", { 0, 200, 300, 500, 600, 800, 1000 } },
        { "Minor family", "Altered",           { 0, 100, 300, 400, 600, 800, 1000 } },
        { "Minor family", "Harmonic major",    { 0, 200, 400, 500, 700, 800, 1100 } },
        { "Minor family", "Double harmonic",   { 0, 100, 400, 500, 700, 800, 1100 } },

        { "Pentatonic and blues", "Major pentatonic", { 0, 200, 400, 700, 900 } },
        { "Pentatonic and blues", "Minor pentatonic", { 0, 300, 500, 700, 1000 } },
        { "Pentatonic and blues", "Blues",            { 0, 300, 500, 600, 700, 1000 } },
        { "Pentatonic and blues", "Major blues",      { 0, 200, 300, 400, 700, 900 } },
        { "Pentatonic and blues", "Egyptian",         { 0, 200, 500, 700, 1000 } },
        { "Pentatonic and blues", "Man gong",         { 0, 300, 500, 800, 1000 } },

        { "Symmetric", "Whole tone",              { 0, 200, 400, 600, 800, 1000 } },
        { "Symmetric", "Diminished (half-whole)", { 0, 100, 300, 400, 600, 700, 900, 1000 } },
        { "Symmetric", "Diminished (whole-half)", { 0, 200, 300, 500, 600, 800, 900, 1100 } },
        { "Symmetric", "Augmented",               { 0, 300, 400, 700, 800, 1100 } },
        { "Symmetric", "Tritone",                 { 0, 100, 400, 600, 700, 1000 } },

        { "World", "Hirajoshi",          { 0, 200, 300, 700, 800 } },
        { "World", "In (Miyako-bushi)",  { 0, 100, 500, 700, 800 } },
        { "World", "Iwato",              { 0, 100, 500, 600, 1000 } },
        { "World", "Kumoi",              { 0, 200, 300, 700, 900 } },
        { "World", "Yo",                 { 0, 200, 500, 700, 900 } },
        { "World", "Ryukyu",             { 0, 400, 500, 700, 1100 } },
        { "World", "Pelog (approx.)",    { 0, 120, 270, 540, 670, 785, 950 } },
        { "World", "Slendro (approx.)",  { 0, 240, 480, 720, 960 } },
        { "World", "Hijaz",              { 0, 100, 400, 500, 700, 800, 1000 } },
        { "World", "Bhairav",            { 0, 100, 400, 500, 700, 800, 1100 } },
        { "World", "Hungarian minor",    { 0, 200, 300, 600, 700, 800, 1100 } },
        { "World", "Neapolitan minor",   { 0, 100, 300, 500, 700, 800, 1100 } },
        { "World", "Persian",            { 0, 100, 400, 500, 600, 800, 1100 } },
        { "World", "Enigmatic",          { 0, 100, 400, 600, 800, 1000, 1100 } },
        { "World", "Maqam Rast (quarter tones)",   { 0, 200, 350, 500, 700, 900, 1050 } },
        { "World", "Maqam Bayati (quarter tones)", { 0, 150, 300, 500, 700, 800, 1000 } },

        { "Microtonal", "Equal divisions (EDO)", {}, 1200.0, 3 },
        { "Microtonal", "Just major (5-limit)",  { 0, 203.91, 386.31, 498.04, 701.96, 884.36, 1088.27 } },
        { "Microtonal", "Just chromatic (5-limit)", { 0, 111.73, 203.91, 315.64, 386.31, 498.04, 590.22, 701.96, 813.69, 884.36, 1017.6, 1088.27 } },
        { "Microtonal", "Harmonic series 8-16",  { 0, 203.91, 386.31, 551.32, 701.96, 840.53, 968.83, 1088.27 } },
        { "Microtonal", "Subharmonic series 8-16", { 0, 111.73, 231.17, 359.47, 498.04, 648.68, 813.69, 996.09 } },
        { "Microtonal", "Bohlen-Pierce (tritave)", { 0, 146.3, 292.6, 438.9, 585.2, 731.5, 877.8, 1024.1, 1170.4, 1316.7, 1463.0, 1609.3, 1755.7 }, 1901.955 },
    };
    return s;
}

inline juce::StringArray scaleChoiceNames()
{
    juce::StringArray a;
    for (auto& s : scales()) a.add (s.name);
    return a;
}

inline int defaultScaleIndex()
{
    const auto& s = scales();
    for (int i = 0; i < (int) s.size(); ++i) if (juce::String (s[(size_t) i].name) == "Dorian") return i;
    return 0;
}

// A 12-note scale (all steps on the semitone grid) can be inverted.
inline bool invertible (const ScaleDef& d)
{
    if (d.kind != 0 || d.period != 1200.0) return false;
    for (double c : d.cents) if (std::abs (c / 100.0 - std::round (c / 100.0)) > 1.0e-6) return false;
    return true;
}

// The steps actually used, in cents within one period.
inline std::vector<double> stepsFor (const ScaleDef& d, int edo, bool invert, double& period)
{
    period = d.period;
    std::vector<double> out;
    if (d.kind == 1) { for (int i = 0; i < 12; ++i) out.push_back (100.0 * i); return out; }
    if (d.kind == 3) { const int n = juce::jlimit (5, 72, edo); for (int i = 0; i < n; ++i) out.push_back (1200.0 * i / n); return out; }
    if (d.kind == 2) return out;
    if (invert && invertible (d))
    {
        for (int i = 0; i < 12; ++i)
        {
            bool inScale = false;
            for (double c : d.cents) if (std::abs (c - 100.0 * i) < 1.0) inScale = true;
            if (! inScale) out.push_back (100.0 * i);
        }
        if (! out.empty()) return out;
    }
    return d.cents;
}

} // namespace bulbul
