// One plain sentence per control: shown in the hint bar and read by screen readers.
#pragma once
#include <juce_core/juce_core.h>
#include <map>
#include "../Species.h"

namespace bulbului
{
inline juce::String describe (juce::String id)
{
    // the four LFOs share their sentences: l3_rate -> lfo_rate
    if (id.length() > 3 && id[0] == 'l' && juce::String ("1234").containsChar (id[1]) && id[2] == '_')
        id = "lfo" + id.fromFirstOccurrenceOf ("_", true, false);
    // the species share their sentences: brd2_tempo -> gene_tempo (and the two family genes have their own)
    {
        int f = 0, slot = 0; juce::String gene;
        if (bulbul::parseSpeciesID (id, f, slot, gene))
            id = (gene == "g1" || gene == "g2") ? "gene_" + juce::String (bulbul::familyPrefix (f)) + "_" + gene : "gene_" + gene;
        for (auto pre : { "ins", "frg", "brd" })
            for (auto suf : { "On", "Level", "Tuned", "Strange" })
                if (id == juce::String (pre) + suf) id = juce::String ("fam") + suf;
    }

    static const std::map<juce::String, juce::String> d
    {
        // trigger
        { "clock",     "Sync to project: voices land on the host's grid while it plays. Free: they come at irregular moments around the average, like birds, transport or not." },
        { "density",   "How often a new voice starts, on average: from 30 a second down to one every 17 minutes, for very slow ambient." },
        { "grid",      "Sync: the grid the voices land on. Density decides how many of its steps get one." },
        { "voices",    "How many voices sound at once. When a new one comes and all are busy, the oldest fades out." },
        { "stealFade", "How long the oldest voice takes to fade when a new one needs its place." },
        { "startNote", "A voice starts at once when playback starts or a sound is chosen, so slow densities don't keep you waiting." },
        { "lock",      "0: every voice is a new draw. Up: steps of a loop come back more and more often. 100 %: a fixed loop of Steps voices. Density and the scale still act on it." },
        { "steps",     "How many voices the Lock loop holds." },
        { "seed",      "The number behind every random draw. The same seed always gives the same voices." },
        { "mutate",    "A new seed: the same settings, new draws." },
        { "midiOut",   "Each voice also goes out as a MIDI note (rounded to the nearest semitone), to play another instrument." },
        { "midiChannel", "The MIDI channel of the notes sent out." },
        { "keysRoot",  "A MIDI note played into Bulbul sets the root of the scale." },
        // density over time
        { "shape",     "How the density moves over a cycle. Steady: it doesn't. Dawn: it grows. Swell: it grows then fades. Dusk: it fades." },
        { "cycle",     "The length of the cycle, in bars (Free: a bar lasts 2 seconds)." },
        { "amount",    "How much the shape changes the density. 0: no change. 100 %: from silence to full." },
        { "stagger",   "Which registers wake first along the curve: minus, the low ones first; plus, the high ones first; 0, all together. With Steady, it orders the partials inside each voice." },
        { "burst",     "A voice makes the next one come sooner: calls come in bursts." },
        { "turns",     "Voices avoid starting right after another one, like birds taking turns." },
        { "densNotes", "The curve shapes how many voices start." },
        { "densPartials", "The curve shapes how many partials each voice has." },
        // pitch
        { "root",      "The root of the scale." },
        { "scale",     "The notes the voices are drawn from: chromatic, off scale (any pitch), modes, minor family, pentatonic and blues, symmetric, world scales, or microtonal (EDO, just intonation, harmonic series, Bohlen-Pierce)." },
        { "edo",       "Equal divisions of the octave, for the EDO scale: 12 is the piano, 19, 22, 31 and 53 are classic microtonal tunings." },
        { "invert",    "Plays the notes the scale leaves out (12-note scales only)." },
        { "weightRoot", "The root and the fifth come up more often." },
        { "low",       "The lowest pitch a voice may take." },
        { "high",      "The highest pitch a voice may take." },
        { "leap",      "Anywhere: each voice may take any note of the range. Up: each new note stays within that many scale steps of the last, like a melody." },
        { "octaves",   "Sometimes a voice jumps up or down by this many octaves." },
        { "detune",    "A random detune for each voice, in cents." },
        { "glideMs",   "Each voice slides in from the pitch of the one before." },
        // spectrum
        { "partials",  "How many partials each voice has (up to 128 shared by the voices)." },
        { "tilt",      "The slope of each voice's spectrum: how much quieter each octave up is. Right = brighter." },
        { "stretch",   "Pulls the partials apart (right) or squeezes them (left), like a piano string or a bell. 0 = exact." },
        { "oddEven",   "Left: even harmonics only. Right: odd ones only (like a reed). Centre: all." },
        { "air",       "Breath: each partial becomes a narrow band of noise around its pitch." },
        { "tune",      "Pulls the partials onto the scale too: the timbre follows the tuning. Striking with microtonal scales." },
        { "shimmer",   "Partials come and go while a voice sounds." },
        { "vary",      "Each voice draws its own spectrum: number of partials, tilt, stretch and levels." },
        { "mirror",    "Turns the spectrum upside down around the Pivot: the harmonic series becomes an undertone series." },
        { "pivot",     "The frequency the Mirror turns around." },
        { "fold",      "Partials above this frequency fold back down. Right end = off." },
        { "shuffle",   "Gives each partial the level of another one." },
        { "crush",     "A coarse grid for frequencies and levels: the spectrum turns digital and grainy." },
        { "life",      "A cellular automaton switches the partials on and off, one generation at a time." },
        { "lifeRule",  "The automaton's rule. 30: chaotic. 90: fractal. 110: complex. 150: symmetric. 184: flowing." },
        { "lifeRate",  "How many generations per second." },
        // envelope
        { "attack",    "How long a voice takes to open." },
        { "decay",     "How long it takes to settle to the sustain level." },
        { "sustain",   "The level it holds." },
        { "hold",      "How long the voice holds before its release." },
        { "release",   "How long it takes to fade. At the end of the knob: infinite, the voice lasts until a new one takes its place." },
        { "envVary",   "Each voice gets a slightly different envelope." },
        // play
        { "glide",     "How long every change of setting takes to arrive: recalled sounds, pad moves, your own moves. 0 = at once." },
        { "padX",      "The pad dot, left to right. Automate it to move between the corner sounds." },
        { "padY",      "The pad dot, bottom to top. Automate it to move between the corner sounds." },
        { "lockSpace", "While on, the pad and sounds leave the space settings alone." },
        { "lockPitch", "While on, the pad and sounds leave the root, scale and range alone." },
        { "out",       "Output level. Recalling a sound never moves it." },
        // space
        { "placeBy",   "What decides where each partial is heard: its frequency (low in the middle, high around), its rank, bands around the room, random places, or one place per voice." },
        { "spread",    "How wide the partials spread around you. 0 = all in front." },
        { "height",    "With height speakers or Ambisonics: flat, dome, by pitch (low below, high above) or sphere." },
        { "swarm",     "The partials fly around their places like a flock." },
        { "orbit",     "Turns the whole picture around you, in degrees per second." },
        { "orbitByPitch", "High partials orbit faster than low ones: a spectral vortex." },
        { "roomSize",  "The size of the room, in metres: the larger, the stronger the Doppler." },
        { "doppler",   "Partials moving toward you sound higher, moving away lower." },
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
        { "lfo_rate",  "How fast the LFO swings (down to one cycle every 17 minutes)." },
        { "lfo_depth", "How far it swings, as a share of the destination's range. Negative turns the wave upside down." },
        // habitat
        { "hour",      "The time of day. Each family has its hours: insects all night and a little by day, frogs at night, birds at dawn (the chorus), by day and at dusk." },
        { "dayFollow", "On: the day runs with the project (or by itself in Free), from Time of day, one day lasting Day length." },
        { "dayLength", "How long a whole day lasts when it runs with the project." },
        { "temp",      "Warm: the creatures call faster (insects and frogs most of all). Cold: slower." },
        { "solo",      "Hear one layer alone: the atmosphere, the insects, the frogs or the birds." },
        { "atmOn",     "The atmosphere: the note generator (pitch, spectrum, envelope, density pages), on or off." },
        { "atmLevel",  "The level of the atmosphere." },
        { "noise",     "Turns each partial of the atmosphere into a band of noise around its pitch. 0: pure partials. Up: whistling, breathing, then wind." },
        { "focus",     "Each note starts as breath and narrows into a tone over this time. Off: the band stays as wide as Noise." },
        { "breath",    "Each note opens into breath and closes into a tone again, over this cycle; high partials follow the low ones a little later." },
        { "decor",     "Each speaker gets its own noise around the same pitches: the atmosphere surrounds you instead of sitting in the middle." },
        { "famOn",     "This family on or off." },
        { "famLevel",  "The level of this family." },
        { "famTuned",  "0: the creatures call at their own pitches. 100 %: every call lands on the scale (Pitch page), a choir in tune." },
        { "famStrange","Mutates the whole family: slower, lower, breathier, further from anything real." },
        { "gene_on",   "This species lives in the habitat." },
        { "gene_seed", "The species' seed: its name and the small details of its call." },
        { "gene_kind", "The kind of call. Insects: chirp, trill, buzz, tick. Frogs: croak, whistle, quack, purr. Birds: singer, repeater, warbler, caller." },
        { "gene_size", "Small creatures call high, large ones low." },
        { "gene_tempo","How often it calls." },
        { "gene_regular", "100 %: like a clock. Down: more and more irregular." },
        { "gene_purity", "Pure: a clean tone. Down: grainy, then breathy." },
        { "gene_complex", "How elaborate a call is: more pulses, a longer trill, a larger repertoire of syllables." },
        { "gene_temper", "Soft or sharp: the attack of each pulse, its roughness, the edge of the voice." },
        { "gene_ins_g1", "How fast the pulses of a chirp or trill go (for a buzz: how fast it buzzes)." },
        { "gene_ins_g2", "How long each pulse lasts compared with the gap after it." },
        { "gene_frg_g1", "The snout: where the voice resonates, from a low hollow croak to a nasal one." },
        { "gene_frg_g2", "How fast the pulses of a croak or purr go." },
        { "gene_brd_g1", "How often a bird repeats the syllable it has just sung." },
        { "gene_brd_g2", "How many syllables a song has." },
        { "gene_shapes", "Which syllable shapes this bird sings." },
        { "gene_count", "How many individuals of this species live here. Each has its own place and timing." },
        { "gene_dist", "Near or far: far ones are quieter and darker." },
        { "gene_social", "Alone: each calls when it likes. Alternate: they take turns. Sync: they call together, on one pulse." },
        { "gene_level", "The level of this species." },
        // views
        { "field",     "Time runs left to right, pitch goes up. Each voice is a line at its pitch with its partials above; the red line is now, and the dots right of it are the partials sounding. Below: the density curve over its cycle." },
        { "room",      "Where each partial is heard. Stereo: left to right. Other formats: the room seen from above, you in the middle." },
        { "pad",       "The XY pad: each corner holds a sound, the dot blends between them. Arrows move the dot (Shift for fine steps); 1 to 4 jump to a corner." }
    };
    const auto it = d.find (id);
    return it != d.end() ? it->second : juce::String();
}
}
