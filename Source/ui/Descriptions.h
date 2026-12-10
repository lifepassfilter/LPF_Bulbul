// One plain sentence per control: shown in the hint bar and read by screen readers.
#pragma once
#include <juce_core/juce_core.h>
#include <map>

namespace bulbului
{
inline juce::String describe (juce::String id)
{
    // the four LFOs share their sentences: l3_rate -> lfo_rate
    if (id.length() > 3 && id[0] == 'l' && juce::String ("1234").containsChar (id[1]) && id[2] == '_')
        id = "lfo" + id.fromFirstOccurrenceOf ("_", true, false);

    static const std::map<juce::String, juce::String> d
    {
        // play
        { "drone",     "On: Bulbul sounds all the time; a note retunes it. Off: it sounds only while MIDI notes are held." },
        { "droneNote", "The note the drone plays before you play any note." },
        { "voices",    "How many notes can sound together. The 128 partials are shared: more voices, fewer partials each." },
        { "attack",    "How long a note takes to open." },
        { "release",   "How long a note takes to fade after it ends." },
        { "porta",     "How long the pitch slides from one note to the next. 0 = it jumps." },
        { "glide",     "How long every change of setting takes to arrive: recalled sounds, pad moves, your own moves. 0 = at once." },
        { "padX",      "The pad dot, left to right. Automate it to move between the corner sounds." },
        { "padY",      "The pad dot, bottom to top. Automate it to move between the corner sounds." },
        { "lockSpace", "While on, the pad and sounds leave the space settings alone; everything else still changes." },
        { "lockPitch", "While on, the pad and sounds leave the pitch settings alone (transpose, interval, tuning, stretch, shift)." },
        { "bendRange", "How far the pitch wheel bends, in semitones. The mod wheel lengthens the Leash; aftertouch pushes the Syrinx." },
        { "out",       "Output level. Recalling a sound never moves it." },
        // source
        { "source",    "Where the partials come from. Series: a harmonic series you shape. Sample: the partials of a loaded sound. Live input: the partials of the track's audio, in real time." },
        { "partials",  "How many partials sound per note (up to 128 shared by the voices). The last one fades in, so this can glide." },
        { "tilt",      "The slope of the spectrum: how much quieter each octave up is. Right = brighter." },
        { "oddEven",   "Left: keeps the even harmonics only (hollow, an octave up). Right: keeps the odd ones only (like a reed). Centre: all." },
        { "stretch",   "Pulls the partials apart (right) or squeezes them (left), like a piano string or a bell. 0 = exact." },
        { "shift",     "Adds the same number of hertz to every partial: harmonic sounds turn metallic." },
        { "air",       "Breath: each partial becomes a narrow band of noise around its pitch." },
        { "bloom",     "The higher partials open later than the low ones, so each note blooms upward." },
        { "keyMode",   "Sample and Live: Transpose plays the sound at the note's pitch. Region: the note lets only the partials near its pitch sing (a spectral keyboard). Fixed: notes only start and stop." },
        { "root",      "The note the sample sounds at (guessed when you load it). A note on this key plays the sample at its own pitch." },
        { "position",  "Where in the sample the partials are read." },
        { "scan",      "How fast the reading point travels through the sample, in times real speed. 0 = frozen, left = backwards." },
        { "transpose", "Moves every partial up or down, in semitones." },
        { "regionWidth", "Region keys: how wide the band of partials each note lets through, in semitones." },
        // leash
        { "leash",     "The main control. 0: every partial stays exactly in place. Up: they drift, leap, flicker and wander. Above 70 %, partials may escape the spectrum altogether." },
        { "drift",     "How much the partials' pitch wanders under the Leash." },
        { "leaps",     "How often partials jump away (and escape, past 70 % Leash)." },
        { "flicker",   "How much the partials' levels shimmer under the Leash." },
        { "wander",    "How much the partials move in the room under the Leash." },
        { "seed",      "The number behind every random choice. The same seed always gives the same wild behaviour. MUTATE picks the next one." },
        { "mutate",    "A new seed: the same settings, a new wild behaviour." },
        { "tuning",    "Pulls the partials to a scale: 12-TET, just intonation, pentatonic, whole tone, or back to the harmonic series. Free: no pull." },
        { "snap",      "How hard the Tuning pulls. With a long Leash and full Snap, partials leap from note to note of the scale." },
        // lenses
        { "mirror",    "Turns the spectrum upside down around the Pivot: at 100 % the harmonic series becomes an undertone series. Half way, everything gathers at the Pivot." },
        { "pivot",     "The frequency the Mirror turns around." },
        { "fold",      "Partials above this frequency fold back down. Right end = off." },
        { "shuffle",   "Gives each partial the level of another one: the same notes, a scrambled colour." },
        { "crush",     "A coarse grid for frequencies and levels: the spectrum turns digital and grainy." },
        { "life",      "A cellular automaton switches the partials on and off, one generation at a time." },
        { "lifeRule",  "The automaton's rule. 30: chaotic. 90: fractal triangles. 110: complex structures. 150: symmetric. 184: traffic, things flow." },
        { "lifeRate",  "How many generations per second." },
        // song
        { "song",      "How much the partials sing bird-like phrases: syllables repeated in motifs, then a rest." },
        { "songStyle", "Which syllables the phrases use: mixed, nightingale (repeated notes, trills, clicks), trills, whistles, chirps or insects (buzz and clicks)." },
        { "songRate",  "How fast the birds sing." },
        { "songRange", "How far the song's pitch moves, in semitones." },
        { "chorus",    "0: one singer for the whole spectrum. Up: each band of partials sings its own phrases, taking turns like a dawn chorus." },
        { "songSync",  "Syllables and rests fall on the host's sixteenth notes." },
        // syrinx
        { "syrinx",    "Two voices, like the two sides of a bird's syrinx, pushed through the regimes of animal voices: two voices, locked, subharmonics, biphonation, then chaos." },
        { "interval",  "The second voice's interval, in semitones. Locking pulls it to the nearest simple ratio." },
        // niches
        { "nicheMode", "Niches listen to the track's input. Duck: partials go quiet where the input is loud. Seek: they move to free frequencies. Polite: everything waits while the input sounds." },
        { "niche",     "How strongly the Niches act." },
        { "nicheSens", "How quiet an input still counts as occupied." },
        // space
        { "placeBy",   "What decides where each partial is heard: its frequency (low in the middle, high around), its rank (odd left, even right), bands around the room, random places, or one place per voice." },
        { "spread",    "How wide the partials spread around you. 0 = all in front." },
        { "height",    "With height speakers or Ambisonics: flat, dome, by pitch (low below, high above) or sphere." },
        { "swarm",     "The partials fly around their places like a flock: gusts pull them away, a spring pulls them back." },
        { "orbit",     "Turns the whole picture around you, in degrees per second." },
        { "orbitByPitch", "High partials orbit faster than low ones: a spectral vortex." },
        { "roomSize",  "The size of the room, in metres: in a larger room the same moves are faster, so the Doppler is stronger." },
        { "doppler",   "Partials moving toward you sound higher, moving away lower, like a passing car." },
        { "dopplerWild", "Exaggerates the Doppler (from x 0.05 to x 20)." },
        { "scatter",   "Turns each partial to its own fixed random direction." },
        { "output",    "Output format: stereo, rings of speakers, Ambisonics (AmbiX), 5.1 to 9.1.6, mix + nine band stems, or one band per channel. Set the track's channel count to match." },
        { "frontCentre", "Rings: speaker 1 straight ahead (otherwise the first pair straddles the front)." },
        { "useCentre", "Surround: use the centre speaker for panning." },
        { "lfe",       "Surround: send the low end of the mix to the LFE channel." },
        // LFOs
        { "lfo_on",    "This LFO on or off." },
        { "lfo_shape", "The LFO's wave: sine, triangle, saw, square, sample and hold, or smooth random." },
        { "lfo_dest",  "What this LFO moves." },
        { "lfo_rate",  "How fast the LFO swings." },
        { "lfo_depth", "How far it swings, as a share of the destination's range. Negative turns the wave upside down." },
        // views
        { "spectrum",  "The partials: left to right is pitch (low to high), up is level. Colour tells the voice. With a sample, the strip on top is the sample and its reading point." },
        { "room",      "Where each partial is heard. Stereo: left to right. Other formats: the room seen from above, you in the middle." },
        { "regime",    "The five regimes of the Syrinx and where the voice is now." },
        { "pad",       "The XY pad: each corner holds a sound, the dot blends between them. Arrows move the dot (Shift for fine steps); 1 to 4 jump to a corner." }
    };
    const auto it = d.find (id);
    return it != d.end() ? it->second : juce::String();
}
}
