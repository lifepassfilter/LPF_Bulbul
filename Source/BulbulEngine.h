// Bulbul (Life Pass Filter) — a spectral generator. A clock (synced to the project, or free
// with an average rate from 30 a second down to one every 17 minutes) releases voices; each
// voice is a small spectrum of partials on a pitch drawn from a scale, shaped by its own
// envelope, and every partial has its own place in the room. Density follows a slow curve
// (Dawn, Swell, Dusk) with registers waking in turn (Stagger). Lock turns chance into a loop.
// Output from stereo to 20 channels; the events also go out as MIDI. Original implementation.
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Spatial.h"
#include "Scales.h"
#include "Species.h"

namespace bulbul
{
constexpr int kPartials = 128;
constexpr int kFlocks   = 9;                                   // frequency bands, for stems
constexpr int kMaxVoices = 16;
constexpr int kBlocks   = kMaxVoices + 1;                      // one spare block for a voice fading out
constexpr int kLfos     = 4;
constexpr int kMaxOut   = 20;
constexpr int kControl  = 32;
constexpr int kMaxSteps = 64;
constexpr int kStemsChoice      = Spatial::numOutputChoices;
constexpr int kPerChannelChoice = kStemsChoice + 1;
constexpr int kNumOutputChoices = kStemsChoice + 2;
constexpr int kSineSize = 4096;
constexpr int kEventLog = 96;
constexpr float kReleaseInfinite = 60.0f;                      // release at or above: never fades

enum Clock    { ClockSync = 0, ClockFree };
enum Shape    { ShapeSteady = 0, ShapeDawn, ShapeSwell, ShapeDusk };
enum PlaceBy  { PlaceFrequency = 0, PlaceRank, PlaceBands, PlaceRandom, PlaceVoice };
enum Height   { HFlat = 0, HDome, HPitch, HSphere };
enum LfoShape { LSine = 0, LTriangle, LSaw, LSquare, LSampleHold, LSmooth };
enum LfoDest  { DDensity = 0, DPitch, DTilt, DStretch, DAir, DTune, DShimmer, DVary, DMirror, DShuffle, DCrush,
                DSpread, DOrbit, DSwarm, DStagger, DLock, DNumDests };

inline juce::StringArray clockNames()     { return { "Sync to project", "Free" }; }
inline juce::StringArray gridNames()      { return { "1/32", "1/16", "1/8", "1/4", "1/2", "1 bar" }; }
inline double gridBeats (int i)           { static const double b[] = { 0.125, 0.25, 0.5, 1.0, 2.0, 4.0 }; return b[juce::jlimit (0, 5, i)]; }
inline juce::StringArray stepsNames()     { return { "4", "8", "16", "32", "64" }; }
inline int stepsCount (int i)             { static const int s[] = { 4, 8, 16, 32, 64 }; return s[juce::jlimit (0, 4, i)]; }
inline juce::StringArray shapeNames()     { return { "Steady", "Dawn", "Swell", "Dusk" }; }
inline juce::StringArray rootNames()      { return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; }
inline juce::StringArray lifeRuleNames()  { return { "Rule 30", "Rule 90", "Rule 110", "Rule 150", "Rule 184" }; }
inline juce::StringArray placeByNames()   { return { "Frequency", "Rank", "Bands", "Random", "Voice" }; }
inline juce::StringArray heightNames()    { return { "Flat", "Dome", "Pitch", "Sphere" }; }
inline juce::StringArray lfoShapeNames()  { return { "sine", "triangle", "saw", "square", "s/h", "smooth" }; }
inline juce::StringArray lfoDestNames()
{
    return { "Density", "Pitch", "Tilt", "Stretch", "Air", "Tune", "Shimmer", "Vary", "Mirror", "Shuffle", "Crush",
             "Spread", "Orbit", "Swarm", "Stagger", "Lock" };
}
inline juce::StringArray outputNames()
{
    juce::StringArray a;
    for (int i = 0; i < Spatial::numOutputChoices; ++i) a.add (Spatial::outputNames[i]);
    a.add ("Mix + band stems (20 ch)");
    a.add ("One band per channel (9 ch)");
    return a;
}
inline int outputChannels (int choice)
{
    if (choice == kStemsChoice) return 20;
    if (choice == kPerChannelChoice) return 9;
    return Spatial::channelsFor (choice);
}
inline int lifeRuleNumber (int i) { static const int r[] = { 30, 90, 110, 150, 184 }; return r[juce::jlimit (0, 4, i)]; }

inline uint32_t hash32 (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
inline float hash01 (int a, int b, int salt)
{
    return (float) (hash32 ((uint32_t) a * 0x9E3779B9U ^ hash32 ((uint32_t) b * 0x85ebca6bU + (uint32_t) salt * 0xc2b2ae35U)) >> 8)
           * (1.0f / 16777216.0f);
}
inline float bandFromHz (float hz)
{
    if (hz <= 50.0f) return 0.0f;
    return juce::jlimit (0.0f, (float) kFlocks - 0.001f, std::log2 (hz / 50.0f) / 8.0f * (float) kFlocks);
}
inline float shapeValue (int shape, float u)
{
    u = juce::jlimit (0.0f, 1.0f, u);
    switch (shape)
    {
        case ShapeDawn:  return std::pow (u, 1.6f);
        case ShapeSwell: return std::sin (juce::MathConstants<float>::pi * u);
        case ShapeDusk:  return std::pow (1.0f - u, 1.6f);
        default:         return 1.0f;
    }
}
// Density (events per second) as text: "2.5 / s", "1 every 17 min"
inline juce::String densityText (double hz)
{
    if (hz >= 10.0) return juce::String (juce::roundToInt (hz)) + " / s";
    if (hz >= 1.0) return juce::String (hz, 1) + " / s";
    const double t = 1.0 / juce::jmax (1.0e-6, hz);
    if (t < 10.0) return "1 every " + juce::String (t, 1) + " s";
    if (t < 60.0) return "1 every " + juce::String (juce::roundToInt (t)) + " s";
    if (t < 600.0) return "1 every " + juce::String (t / 60.0, 1) + " min";
    return "1 every " + juce::String (juce::roundToInt (t / 60.0)) + " min";
}

//==============================================================================
struct Glide
{
    float density = 0.5f, burst = 0, turns = 0, stagger = 0, amount = 0.8f, lock = 0;
    float low = 48, high = 84, leap = 0, octaves = 0, detune = 0, glideMs = 0;
    float partials = 24, tilt = -6, stretch = 0, oddEven = 0, air = 0, tune = 0, shimmer = 0, vary = 0.3f;
    float mirror = 0, pivot = 800, fold = 20000, shuffle = 0, crush = 0, life = 0, lifeRate = 4;
    float spread = 0.8f, swarm = 0, orbit = 0, roomSize = 12, doppler = 0, scatter = 0;
    float noise = 0, focus = 0, breath = 0, decor = 0.8f;                     // atmosphere: partials as noise bands
    float famLevel[kFamilies] {}, famTuned[kFamilies] {}, famStrange[kFamilies] {}, atmLevel = 0, temp = 22;
    float lfoRate[kLfos] {}, lfoDepth[kLfos] {};
};

struct Params
{
    Glide g;
    int  clock = ClockSync, grid = 1, steps = 1, shape = ShapeSteady, root = 2, scale = 3, edo = 19, voices = 6, seed = 1;
    int  lifeRule = 2, placeBy = PlaceFrequency, height = HFlat, output = 0, midiChannel = 1;
    float cycleBars = 16.0f, attack = 0.5f, decay = 0.8f, sustain = 0.6f, hold = 1.5f, release = 3.0f, envVary = 0.2f, stealFade = 2.0f;
    float outDb = 0.0f, glide = 0.3f;
    bool startNote = true, invert = false, weightRoot = true, densNotes = true, densPartials = true, midiOut = true, keysRoot = true;
    bool orbitByPitch = false, dopplerWild = false, frontCentre = false, useCentre = true, lfe = false;
    bool lfoOn[kLfos] {};
    int  lfoShape[kLfos] {}, lfoDest[kLfos] {};
    // habitat
    std::array<SpeciesP, kSpecies> sp {};
    bool famOn[kFamilies] { true, true, true }, atmOn = true, dayFollow = false;
    int  solo = SoloNone;
    float hour = 5.5f, dayMinutes = 8.0f;
    // host
    double bpm = 120.0, ppq = 0.0;
    bool playing = true, hasHostClock = false;
};

struct EventRecord { float t0 = -1, t1 = -1, hz = 0, reg = 0; int partials = 0, voice = 0; };

//==============================================================================
class Engine
{
public:
    Engine()
    {
        for (int i = 0; i <= kSineSize; ++i)
            sine[(size_t) i] = (float) std::sin (juce::MathConstants<double>::twoPi * i / kSineSize);
        for (auto& v : viewFreq) v.store (0.0f);
        for (auto& v : viewAmp) v.store (0.0f);
        for (auto& v : viewAz) v.store (0.0f);
        for (auto& v : viewEl) v.store (0.0f);
        for (auto& v : viewDist) v.store (1.0f);
        for (auto& v : viewVoice) v.store (-1);
        for (auto& v : viewLfo) v.store (0.0f);
        for (auto& e : log) { e.t0.store (-1.0f); e.t1.store (-1.0f); e.hz.store (0.0f); e.reg.store (0.0f); e.partials.store (0); e.voice.store (0); }
        for (auto& v : viewIndAz) v.store (0.0f);
        for (auto& v : viewIndEl) v.store (0.0f);
        for (auto& v : viewIndDist) v.store (1.0f);
        resetCreatures();
    }

    void prepare (double sampleRate, int)
    {
        sr = sampleRate > 0 ? sampleRate : 48000.0;
        for (auto& v : voices) v = {};
        for (auto& pt : parts) { pt.amp = pt.dAmp = 0.0f; pt.inc = pt.dInc = 0.0f; for (auto& g : pt.g) g = 0.0f; for (auto& g : pt.dg) g = 0.0f; pt.placed = false; }
        snapNext = true;
        tickCounter = 0;
        resetCreatures();
        wasRunning = false;
        time = 0.0;
        reseed (lastSeed);
    }

    //--------------------------------------------------------------------------
    void process (juce::AudioBuffer<float>& io, const juce::MidiBuffer& midiIn, juce::MidiBuffer& midiOut, const Params& p)
    {
        const int n = io.getNumSamples();
        const int nch = io.getNumChannels();
        io.clear();
        midiOutBuf = &midiOut;

        if (p.seed != lastSeed) reseed (p.seed);
        if (p.output != lastOutput || p.frontCentre != lastFront || p.useCentre != lastCentre || p.lfe != lastLfe)
        {
            lastOutput = p.output; lastFront = p.frontCentre; lastCentre = p.useCentre; lastLfe = p.lfe;
            for (auto& pt : parts) pt.placed = false;
        }
        const bool stems = p.output == kStemsChoice, perCh = p.output == kPerChannelChoice;
        format = (! stems && ! perCh) ? Spatial::formatFor (p.output, p.frontCentre, p.useCentre, p.lfe) : Spatial::formatFor (0, false);
        const int fmtCh = stems ? 20 : perCh ? 9 : format.channels;
        nOut = juce::jlimit (1, kMaxOut, juce::jmin (fmtCh, nch));
        lfeCh = (! stems && ! perCh && format.kind == Spatial::Kind::surround && format.lfe && format.layout != nullptr) ? format.layout->lfeChannel : -1;
        viewOutChannels.store (fmtCh);
        viewTrackChannels.store (nch);

        blockPpq = p.ppq;
        blockStartTime = time;
        auto midiIt = midiIn.begin();
        int i = 0;
        while (i < n)
        {
            if (tickCounter <= 0)
            {
                while (midiIt != midiIn.end() && (*midiIt).samplePosition <= i) { handleMidi ((*midiIt).getMessage(), p, i); ++midiIt; }
                controlTick (p, i);
                tickCounter = kControl;
            }
            const int len = juce::jmin (tickCounter, n - i);
            render (io, i, len);
            tickCounter -= len;
            i += len;
            time += (double) len / sr;
        }
        while (midiIt != midiIn.end()) { handleMidi ((*midiIt).getMessage(), p, n - 1); ++midiIt; }
        midiOutBuf = nullptr;

        const float outGain = p.outDb <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (p.outDb);
        const float lfeA = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * 120.0 / sr));
        float* out[kMaxOut] {};
        for (int c = 0; c < nOut; ++c) out[c] = io.getWritePointer (c);
        for (int s = 0; s < n; ++s)
        {
            float pk = 0.0f;
            for (int c = 0; c < nOut; ++c)
            {
                float v = out[c][s] * outGain;
                if (c == lfeCh) { lfeZ1 += (v - lfeZ1) * lfeA; lfeZ2 += (lfeZ1 - lfeZ2) * lfeA; v = lfeZ2; }
                if (! std::isfinite (v)) v = 0.0f;
                out[c][s] = v;
                pk = juce::jmax (pk, std::abs (v));
            }
            const float lt = pk > 0.97f ? 0.97f / pk : 1.0f;
            limGain = lt < limGain ? lt : limGain + (1.0f - limGain) * 0.0005f;
            for (int c = 0; c < nOut; ++c) out[c][s] *= limGain;
            peakOut = juce::jmax (peakOut * 0.99995f, pk);
        }
        viewLimiting.store (limGain < 0.95f);
        viewPeak.store (peakOut);
        viewTime.store ((float) time);
    }

    // Display state
    std::array<std::atomic<float>, kPartials> viewFreq, viewAmp, viewAz, viewEl, viewDist;
    std::array<std::atomic<int>, kPartials>   viewVoice;
    std::array<std::atomic<float>, kLfos>     viewLfo;
    struct LogEntry { std::atomic<float> t0, t1, hz, reg; std::atomic<int> partials, voice; };
    std::array<LogEntry, kEventLog> log;
    std::atomic<int>   logHead { 0 }, viewActive { 0 }, viewVoices { 0 }, viewOutChannels { 2 }, viewTrackChannels { 2 }, viewEvents { 0 };
    std::atomic<float> viewTime { 0 }, viewCycle { 0 }, viewRate { 0 }, viewCurve { 1 }, viewPeak { 0 }, viewLow { 50 }, viewHigh { 2000 };
    std::atomic<bool>  viewLimiting { false }, viewRunning { false };
    std::atomic<bool>  restartRequest { false };     // a new sound: start with a note again

private:
    struct Rng
    {
        uint32_t s = 1;
        uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
        float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
        float bi()  { return uni() * 2.0f - 1.0f; }
        float gauss() { const float u = juce::jmax (1e-7f, uni()), v = uni(); return std::sqrt (-2.0f * std::log (u)) * std::cos (6.2831853f * v); }
    };

    struct Partial
    {
        uint32_t phase = 0;
        float inc = 0, dInc = 0, amp = 0, dAmp = 0;
        float g[kMaxOut] {}, dg[kMaxOut] {};
        float noise = 0, noiseA = 0.01f, air = 0;
        uint32_t nrng = 1;
        float bwA = 0, I1 = 0, Q1 = 0, I2 = 0, Q2 = 0;                       // noise band: 0 = a pure sine
        Rng rng;
        float shGate = 1, shT = 0; bool shOn = true;
        float dop = 1, prevDist = -1, vr = 0, bandSm = 0;
        float x = 0, y = 1, z = 0, vx = 0, vy = 0, vz = 0;
        float freqOut = 0, ampOut = 0;
        bool  placed = false;
    };

    enum VState { VIdle = 0, VOn, VReleased, VFading };
    struct Voice
    {
        int state = VIdle, nPart = 0, midiNote = -1, logIdx = -1;
        float f0 = 220, f0From = 220, f0Cur = 220, vel = 1, env = 0, age = 0, reg = 0;
        float A = 0.5f, D = 0.8f, S = 0.6f, R = 3, hold = 1.5f, tiltV = -6, stretchV = 0;
        uint32_t seed = 1, order = 0;
    };

    // One step of the Lock loop: every random draw an event needs.
    struct Slot
    {
        bool init = false;
        float uFire = 0, uAccept = 0, uTurns = 0, eWait = 1, pitchFrac = 0, uVel = 0, uA = 0, uD = 0, uR = 0, uH = 0, uN = 0, uTilt = 0, uStretch = 0;
        int octShift = 0; float detune = 0; uint32_t seed = 1;
    };

    //--------------------------------------------------------------------------
    void reseed (int seed)
    {
        lastSeed = seed;
        rng.s = hash32 ((uint32_t) seed * 2654435761u + 7u) | 1u;
        for (int j = 0; j < kPartials; ++j)
        {
            auto& pt = parts[(size_t) j];
            pt.rng.s = hash32 ((uint32_t) seed * 7919u + (uint32_t) j * 104729u + 17u) | 1u;
            pt.nrng = hash32 ((uint32_t) j * 2654435761u + (uint32_t) seed) | 1u;
        }
        for (int k = 0; k < kPartials; ++k) perm[(size_t) k] = k;
        Rng r; r.s = hash32 ((uint32_t) seed + 99u) | 1u;
        for (int k = kPartials - 1; k > 0; --k) std::swap (perm[(size_t) k], perm[(size_t) (r.next() % (uint32_t) (k + 1))]);
        for (int k = 0; k < kPartials; ++k) cells[(size_t) k] = hash01 (seed, k, 77) < 0.5f ? 1 : 0;
        for (auto& s : slots) s.init = false;
        lifePhase = 0.0f;
        lfoRng.s = hash32 ((uint32_t) seed + 1234u) | 1u;
        lifeRng.s = hash32 ((uint32_t) seed + 4321u) | 1u;
        prevIdx = -1;
        units = -1.0;
    }

    //--------------------------------------------------------------------------
    void handleMidi (const juce::MidiMessage& m, const Params& p, int pos)
    {
        juce::ignoreUnused (pos);
        if (m.isNoteOn())
        {
            if (p.keysRoot) rootOverride = m.getNoteNumber() % 12;
        }
        else if (m.isController() && m.getControllerNumber() == 1)
            modWheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isPitchWheel())
            bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    }

    void sendMidi (const juce::MidiMessage& m, int pos)
    {
        if (midiOutBuf != nullptr) midiOutBuf->addEvent (m, pos);
    }

    //--------------------------------------------------------------------------
    // The pitches a voice may take: every scale step between Low and High.
    void rebuildPitches (const Params& p)
    {
        const int root = rootOverride >= 0 ? rootOverride : p.root;
        const float lo = juce::jmin (cur.low, cur.high), hi = juce::jmax (cur.low, cur.high) + 0.001f;
        const int scaleIdx = juce::jlimit (0, (int) scales().size() - 1, p.scale);
        const uint32_t key = (uint32_t) root * 131u + (uint32_t) scaleIdx * 7919u + (uint32_t) p.edo * 31u + (p.invert ? 1u : 0u)
                             + (uint32_t) std::lround (lo * 10.0f) * 65537u + (uint32_t) std::lround (hi * 10.0f) * 257u + (p.weightRoot ? 2u : 0u);
        if (key == pitchKey && ! pitchList.empty()) return;
        pitchKey = key;
        const auto& def = scales()[(size_t) scaleIdx];
        freePitch = def.kind == 2;
        steps = stepsFor (def, p.edo, p.invert, period);
        rootHz = 440.0 * std::pow (2.0, (root - 9) / 12.0) / 16.0;        // the root, five octaves under A4's octave
        lowHz = 440.0 * std::pow (2.0, (lo - 69.0) / 12.0);
        highHz = 440.0 * std::pow (2.0, (hi - 69.0) / 12.0);
        viewLow.store ((float) lowHz); viewHigh.store ((float) highHz);
        pitchList.clear(); pitchWeight.clear();
        if (freePitch || steps.empty()) return;
        for (int oct = 0; oct < 30; ++oct)
            for (double c : steps)
            {
                const double f = rootHz * std::pow (2.0, (oct * period + c) / 1200.0);
                if (f < lowHz - 0.01 || f > highHz + 0.01) continue;
                pitchList.push_back ((float) f);
                const bool isRoot = std::abs (c) < 1.0, isFifth = std::abs (c - 702.0) < 25.0;
                pitchWeight.push_back (p.weightRoot ? (isRoot ? 2.5f : isFifth ? 1.6f : 1.0f) : 1.0f);
            }
        if (pitchList.empty()) { pitchList.push_back ((float) lowHz); pitchWeight.push_back (1.0f); }
    }

    float nearestScaleHz (float f) const
    {
        if (freePitch || steps.empty()) return f;
        const double rel = 1200.0 * std::log2 ((double) f / rootHz);
        const double k = std::floor (rel / period);
        const double in = rel - k * period;
        double best = 0.0, bd = 1.0e9;
        for (double c : steps) { const double d = std::abs (in - c); if (d < bd) { bd = d; best = c; } }
        if (std::abs (in - period) < bd) best = period;
        return (float) (rootHz * std::pow (2.0, (k * period + best) / 1200.0));
    }

    //--------------------------------------------------------------------------
    void regenerate (Slot& s, const Params& p)
    {
        s.init = true;
        s.uFire = rng.uni(); s.uAccept = rng.uni(); s.uTurns = rng.uni();
        s.eWait = -std::log (juce::jmax (1.0e-6f, rng.uni()));
        s.uVel = rng.uni(); s.uA = rng.bi(); s.uD = rng.bi(); s.uR = rng.bi(); s.uH = rng.bi(); s.uN = rng.bi();
        s.uTilt = rng.bi(); s.uStretch = rng.bi();
        s.seed = rng.next() | 1u;
        s.detune = rng.bi() * cur.detune;
        s.octShift = 0;
        const int oct = (int) std::lround (cur.octaves);
        if (oct > 0 && rng.uni() < 0.3f) s.octShift = (1 + (int) (rng.uni() * (float) oct * 0.999f)) * (rng.uni() < 0.5f ? -1 : 1);

        // pitch: drawn now, kept as a position in the range so a locked loop replays it exactly
        if (freePitch || pitchList.empty())
        {
            const float lastF = prevFrac;
            float u = rng.uni();
            if (cur.leap > 0.5f && lastF >= 0.0f) u = juce::jlimit (0.0f, 1.0f, lastF + rng.bi() * cur.leap / 48.0f);
            s.pitchFrac = u;
            prevFrac = u;
        }
        else
        {
            const int n = (int) pitchList.size();
            int idx;
            if (cur.leap > 0.5f && prevIdx >= 0 && prevIdx < n)
            {
                const int l = (int) std::lround (cur.leap);
                idx = prevIdx + (int) std::lround (rng.bi() * (float) l);
                if (idx < 0) idx = -idx;
                if (idx >= n) idx = 2 * (n - 1) - idx;
                idx = juce::jlimit (0, n - 1, idx);
            }
            else
            {
                float tot = 0.0f; for (float w : pitchWeight) tot += w;
                float r = rng.uni() * tot; idx = 0;
                for (int k = 0; k < n; ++k) { r -= pitchWeight[(size_t) k]; if (r <= 0.0f) { idx = k; break; } }
            }
            prevIdx = idx;
            s.pitchFrac = ((float) idx + 0.5f) / (float) n;
        }
        juce::ignoreUnused (p);
    }

    Slot& slotFor (int index, const Params& p, float lockE)
    {
        auto& s = slots[(size_t) (index % kMaxSteps)];
        if (! s.init || rng.uni() >= lockE) regenerate (s, p);
        return s;
    }

    float pitchOf (const Slot& s) const
    {
        float f;
        if (freePitch || pitchList.empty()) f = (float) (lowHz * std::pow (highHz / lowHz, (double) s.pitchFrac));
        else f = pitchList[(size_t) juce::jlimit (0, (int) pitchList.size() - 1, (int) (s.pitchFrac * (float) pitchList.size()))];
        return f * std::pow (2.0f, (float) s.octShift + s.detune / 1200.0f);
    }

    // The density curve at the cycle position, for a voice of register r (0 low .. 1 high)
    float curveAt (const Params& p, float u, float r, float staggerE) const
    {
        const float shifted = u + 0.8f * staggerE * (r - 0.5f);
        return 1.0f - cur.amount + cur.amount * shapeValue (p.shape, shifted);
    }

    //--------------------------------------------------------------------------
    void controlTick (const Params& p, int pos)
    {
        const float dt = (float) kControl / (float) sr;
        {
            const float a = snapNext ? 1.0f : 1.0f - std::exp (-dt / juce::jmax (0.02f, p.glide));
            const float* src = reinterpret_cast<const float*> (&p.g);
            float* dst = reinterpret_cast<float*> (&cur);
            for (size_t k = 0; k < sizeof (Glide) / sizeof (float); ++k) dst[k] += (src[k] - dst[k]) * a;
            cur.density = p.g.density;     // density acts at once (it spans 4 decades)
            snapNext = false;
        }
        rebuildPitches (p);

        // LFOs
        float mod[DNumDests] {};
        for (int l = 0; l < kLfos; ++l)
        {
            if (! p.lfoOn[l]) { viewLfo[(size_t) l].store (0.0f); continue; }
            lfoPh[(size_t) l] += cur.lfoRate[l] * dt;
            bool wrapped = false;
            while (lfoPh[(size_t) l] >= 1.0f) { lfoPh[(size_t) l] -= 1.0f; wrapped = true; }
            const float ph = lfoPh[(size_t) l];
            if (wrapped) { lfoPrev[(size_t) l] = lfoNext[(size_t) l]; lfoNext[(size_t) l] = lfoRng.bi(); }
            float v = 0.0f;
            switch (p.lfoShape[l])
            {
                case LTriangle:   v = 1.0f - 4.0f * std::abs (ph - 0.5f); break;
                case LSaw:        v = 2.0f * ph - 1.0f; break;
                case LSquare:     v = ph < 0.5f ? 1.0f : -1.0f; break;
                case LSampleHold: v = lfoNext[(size_t) l]; break;
                case LSmooth:     { const float s = ph * ph * (3.0f - 2.0f * ph); v = lfoPrev[(size_t) l] + (lfoNext[(size_t) l] - lfoPrev[(size_t) l]) * s; break; }
                default:          v = std::sin (6.2831853f * ph); break;
            }
            viewLfo[(size_t) l].store (v);
            mod[juce::jlimit (0, DNumDests - 1, p.lfoDest[l])] += v * cur.lfoDepth[l];
        }
        const float staggerE = juce::jlimit (-1.0f, 1.0f, cur.stagger + mod[DStagger]);
        const float lockE    = juce::jlimit (0.0f, 1.0f, cur.lock + mod[DLock]);
        const float tiltE    = cur.tilt + mod[DTilt] * 12.0f;
        const float stretchE = juce::jlimit (-1.0f, 1.0f, cur.stretch + mod[DStretch]);
        const float airE     = juce::jlimit (0.0f, 1.0f, cur.air + mod[DAir]);
        const float tuneE    = juce::jlimit (0.0f, 1.0f, cur.tune + mod[DTune]);
        const float shimmerE = juce::jlimit (0.0f, 1.0f, cur.shimmer + mod[DShimmer]);
        const float varyE    = juce::jlimit (0.0f, 1.0f, cur.vary + mod[DVary]);
        const float mirrorE  = juce::jlimit (0.0f, 1.0f, cur.mirror + mod[DMirror]);
        const float shuffleE = juce::jlimit (0.0f, 1.0f, cur.shuffle + mod[DShuffle]);
        const float crushE   = juce::jlimit (0.0f, 1.0f, cur.crush + mod[DCrush]);
        const float spreadE  = juce::jlimit (0.0f, 1.0f, cur.spread + mod[DSpread]);
        const float swarmE   = juce::jlimit (0.0f, 1.0f, cur.swarm + mod[DSwarm]);
        const float orbitE   = cur.orbit + mod[DOrbit] * 180.0f;
        const float pitchE   = mod[DPitch] * 12.0f + bend;
        orbitAngle = std::fmod (orbitAngle + orbitE * dt, 360.0f);

        // the atmosphere layer: level, solo, noise bands and how each channel hears them
        {
            const bool heard = p.atmOn && (p.solo == SoloNone || p.solo == SoloAtmosphere);
            const float target = heard ? (cur.atmLevel <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (cur.atmLevel)) : 0.0f;
            atmGain += (target - atmGain) * (1.0f - std::exp (-dt / 0.08f));
            for (int c = 0; c < kMaxOut; ++c)
            {
                // spread over a quarter turn (van der Corput order): left and right 90 degrees apart, so never out of phase
                float v = 0.0f, bit = 0.5f;
                for (int n = c; n > 0; n >>= 1, bit *= 0.5f) if (n & 1) v += bit;
                const float th = cur.decor * v * 2.0f * juce::MathConstants<float>::halfPi;
                decCos[(size_t) c] = std::cos (th); decSin[(size_t) c] = std::sin (th);
            }
        }

        // a new number of voices: the blocks of partials are laid out again
        if (juce::jlimit (1, kMaxVoices, p.voices) + 1 != lastBlocks)
        {
            lastBlocks = juce::jlimit (1, kMaxVoices, p.voices) + 1;
            for (auto& v : voices) if (v.state != VIdle) { if (v.midiNote >= 0) sendMidi (juce::MidiMessage::noteOff (p.midiChannel, v.midiNote), pos); v = {}; }
        }

        // the clock
        const double bpm = p.bpm > 1.0 ? p.bpm : 120.0;
        const bool running = p.clock == ClockFree ? true : (p.playing || ! p.hasHostClock);
        viewRunning.store (running);
        double beat;
        if (p.hasHostClock && p.playing) beat = blockPpq + (time - blockStartTime) * bpm / 60.0;
        else { internalBeat += (double) dt * bpm / 60.0; beat = internalBeat; }
        if (p.hasHostClock && p.playing) internalBeat = beat;
        freeTime += dt;
        const double cycleBeats = juce::jmax (1.0, (double) p.cycleBars * 4.0);
        const double cyclePos = p.clock == ClockSync ? beat : freeTime * 2.0;       // Free: a bar lasts 2 s
        const float u = (float) (std::fmod (cyclePos, cycleBeats) / cycleBeats);
        viewCycle.store (u);
        viewCurve.store (curveAt (p, u, 0.5f, 0.0f));

        const float burstBoost = 1.0f + cur.burst * 6.0f * std::exp (-sinceEvent / 0.5f);
        const double rate = (double) cur.density * (1.0 + modWheel * 9.0) * std::pow (2.0, (double) mod[DDensity] * 4.0) * burstBoost;
        viewRate.store ((float) rate);
        sinceEvent += dt;

        const int nSteps = stepsCount (p.steps);
        auto tryFire = [&] (Slot& s, bool forced)
        {
            const float f = pitchOf (s);
            const float reg = (float) juce::jlimit (0.0, 1.0, std::log (f / lowHz) / std::log (juce::jmax (1.01, highHz / lowHz)));
            if (! forced)
            {
                if (p.densNotes && s.uAccept > curveAt (p, u, reg, staggerE)) return;
                if (cur.turns > 0.0f && sinceEvent < 0.35f && s.uTurns < cur.turns) return;
            }
            spawn (s, p, f, reg, u, staggerE, varyE, pos);
        };

        const bool restart = restartRequest.exchange (false);
        if (running && (! wasRunning || restart))
        {
            stepIndexLast = (int64_t) std::floor (beat / gridBeats (p.grid)) - 1;
            if (p.startNote) { auto& s = slotFor (eventCounter++, p, lockE); tryFire (s, true); }
            units = -std::log (juce::jmax (1.0e-6f, rng.uni()));
        }
        if (! running && wasRunning)
            for (auto& v : voices) if (v.state == VOn) { v.hold = juce::jmin (v.hold, v.age); }
        wasRunning = running;

        if (running)
        {
            if (p.clock == ClockSync)
            {
                const double g = gridBeats (p.grid);
                const auto step = (int64_t) std::floor (beat / g);
                if (step != stepIndexLast)
                {
                    stepIndexLast = step;
                    const double stepSeconds = g * 60.0 / bpm;
                    const float prob = (float) juce::jmin (1.0, rate * stepSeconds);
                    auto& s = slotFor ((int) (((step % nSteps) + nSteps) % nSteps), p, lockE);
                    if (s.uFire < prob) tryFire (s, false);
                }
            }
            else
            {
                if (units < 0.0) units = -std::log (juce::jmax (1.0e-6f, rng.uni()));
                units -= rate * dt;
                if (units <= 0.0)
                {
                    auto& s = slotFor (eventCounter++ % nSteps, p, lockE);
                    tryFire (s, false);
                    units = s.eWait;
                }
            }
        }

        updateLife (p, dt);

        // voices
        const int maxV = juce::jlimit (1, kMaxVoices, p.voices);
        const int blocks = maxV + 1;
        const int perBlock = kPartials / blocks;
        int active = 0, sounding = 0;
        const float nyq = (float) sr * 0.46f;

        for (int vi = 0; vi < kBlocks; ++vi)
        {
            auto& v = voices[(size_t) vi];
            const int j0 = vi * perBlock;
            if (vi >= blocks) { continue; }
            if (v.state == VIdle) { for (int k = 0; k < perBlock; ++k) silence (parts[(size_t) (j0 + k)]); continue; }
            ++active;

            // envelope
            v.age += dt;
            if (v.state == VOn)
            {
                if (v.age < v.A) v.env = juce::jmax (v.env, v.age / juce::jmax (0.002f, v.A));
                else v.env += (v.S - v.env) * (1.0f - std::exp (-dt * 4.0f / juce::jmax (0.01f, v.D)));
                if (v.age >= v.hold)
                {
                    v.state = VReleased;
                    if (v.midiNote >= 0 && p.midiOut) sendMidi (juce::MidiMessage::noteOff (p.midiChannel, v.midiNote), pos);
                    v.midiNote = -1;
                }
            }
            else if (v.state == VReleased)
            {
                if (v.R < kReleaseInfinite) v.env *= std::exp (-dt * 6.9f / juce::jmax (0.01f, v.R));
            }
            else v.env *= std::exp (-dt * 6.9f / juce::jmax (0.02f, p.stealFade));
            if (v.state != VOn && v.env < 1.0e-4f)
            {
                endVoice (v, pos, p);
                for (int k = 0; k < perBlock; ++k) silence (parts[(size_t) (j0 + k)]);
                continue;
            }
            if (p.g.glideMs > 0.5f) v.f0Cur = v.f0 + (v.f0Cur - v.f0) * std::exp (-dt * 4000.0f / p.g.glideMs);
            else v.f0Cur = v.f0;

            // this voice's spectrum
            const int nv = juce::jlimit (1, perBlock, v.nPart);
            const float f0 = v.f0Cur * std::pow (2.0f, pitchE / 12.0f);
            float sumSq = 0.0f;
            std::array<float, kPartials> base {};
            for (int k = 0; k < nv; ++k)
            {
                const float r = (float) (k + 1);
                float a = std::pow (r, (tiltE + v.tiltV) / 6.0206f);
                if (k > 0) a *= (k % 2 == 0) ? 1.0f - juce::jmax (0.0f, -cur.oddEven) : 1.0f - juce::jmax (0.0f, cur.oddEven);
                a *= 1.0f - varyE * 0.7f * hash01 ((int) v.seed, k, 11);
                base[(size_t) k] = a;
                sumSq += a * a;
            }
            const float norm = 0.30f / std::sqrt (juce::jmax (1.0e-6f, sumSq)) * 1.6f / std::sqrt ((float) maxV + 0.6f);
            const float stretchV = 1.0f + 0.5f * juce::jlimit (-1.0f, 1.0f, stretchE + v.stretchV);
            for (int k = 0; k < perBlock; ++k)
            {
                auto& pt = parts[(size_t) (j0 + k)];
                if (k >= nv) { silence (pt); continue; }
                float f = f0 * std::pow ((float) (k + 1), stretchV);
                float a = base[(size_t) k] + (base[(size_t) (perm[(size_t) k] % nv)] - base[(size_t) k]) * shuffleE;
                a *= norm;
                if (tuneE > 0.0f && k > 0) f = std::exp (std::log (f) + (std::log (nearestScaleHz (f)) - std::log (f)) * tuneE);
                if (mirrorE > 0.0f) f = std::exp (std::log (f) + (2.0f * std::log (cur.pivot) - 2.0f * std::log (f)) * mirrorE);
                if (cur.fold < 19999.0f)
                    for (int it = 0; it < 3 && (f > cur.fold || f < 20.0f); ++it)
                        f = f > cur.fold ? 2.0f * cur.fold - f : 40.0f - f;
                if (crushE > 0.0f)
                {
                    const float gridHz = 2.0f + 400.0f * crushE * crushE;
                    f = juce::jmax (gridHz, std::round (f / gridHz) * gridHz);
                    const float steps2 = 2.0f + 60.0f * (1.0f - crushE) * (1.0f - crushE);
                    a = std::round (a / norm * steps2) / steps2 * norm;
                }
                if (cur.life > 0.0f) a *= 1.0f - cur.life * (cells[(size_t) k] ? 0.0f : 1.0f);

                // shimmer: partials come and go during the note
                if (k > 0 && shimmerE > 0.0f)
                {
                    pt.shT -= dt * (0.3f + 8.0f * shimmerE * shimmerE);
                    if (pt.shT <= 0.0f) { pt.shT = 0.5f + pt.rng.uni(); pt.shOn = pt.rng.uni() > 0.65f * shimmerE; }
                    pt.shGate += ((pt.shOn ? 1.0f : 0.0f) - pt.shGate) * (1.0f - std::exp (-dt / 0.06f));
                    a *= pt.shGate;
                }
                else pt.shGate = 1.0f;

                // stagger inside the note: low partials first (minus) or high first (plus)
                if (std::abs (staggerE) > 0.01f && nv > 1)
                {
                    const float frac = (float) k / (float) (nv - 1);
                    const float order = staggerE < 0.0f ? frac : 1.0f - frac;
                    const float delay = std::abs (staggerE) * (v.A + 0.4f) * 1.5f * order;
                    a *= juce::jlimit (0.0f, 1.0f, (v.age - delay) / juce::jmax (0.05f, v.A * 0.5f + 0.05f));
                }
                a *= v.env * v.vel * atmGain;

                // noise band: Noise sets how wide it gets, Focus narrows it during the note, Breath opens and closes it
                if (cur.noise > 0.001f)
                {
                    float w = 1.0f;
                    if (cur.focus > 0.05f) w *= std::exp (-v.age / cur.focus);
                    if (cur.breath > 0.05f)
                    {
                        const float delay = cur.breath * 0.25f * (float) k / (float) juce::jmax (1, nv);
                        w *= 0.5f + 0.5f * std::cos (6.2831853f * (v.age - delay) / cur.breath);
                    }
                    const float bMax = f * (0.004f + 0.26f * cur.noise * cur.noise);
                    const float bMin = 0.5f + f * 0.0004f;
                    const float bw = bMin + (juce::jmax (bMin, bMax) - bMin) * w;
                    pt.bwA = 1.0f - std::exp (-juce::MathConstants<float>::pi * bw / (float) sr);
                }
                else pt.bwA = 0.0f;

                move (pt, p, f, k, nv, vi, blocks, spreadE, swarmE, 0.0f, dt);
                f *= pt.dop;
                if (f >= nyq || f < 15.0f) a = 0.0f;
                else if (f > nyq * 0.85f) a *= (nyq - f) / (nyq * 0.15f);
                pt.air = airE;
                setTargets (pt, a, f, p, vi, k, nv);
                if (a > 1.0e-5f) ++sounding;
            }
        }
        viewActive.store (sounding);
        viewVoices.store (active);

        creaturesTick (p, dt, pos);

        if (++publishCount < 8) return;
        publishCount = 0;
        for (int j = 0; j < kPartials; ++j)
        {
            const auto& pt = parts[(size_t) j];
            const int vi = j / perBlock;
            const bool on = vi < blocks && voices[(size_t) vi].state != VIdle && pt.ampOut > 1.0e-5f;
            viewVoice[(size_t) j].store (on ? (int) (voices[(size_t) vi].order % 64) : -1);
            if (! on) continue;
            viewFreq[(size_t) j].store (pt.freqOut);
            viewAmp[(size_t) j].store (pt.ampOut);
            viewAz[(size_t) j].store (juce::radiansToDegrees (std::atan2 (pt.x, pt.y)));
            viewEl[(size_t) j].store (juce::radiansToDegrees (std::atan2 (pt.z, std::sqrt (pt.x * pt.x + pt.y * pt.y))));
            viewDist[(size_t) j].store (std::sqrt (pt.x * pt.x + pt.y * pt.y + pt.z * pt.z));
        }
    }

    //--------------------------------------------------------------------------
    void spawn (const Slot& s, const Params& p, float f, float reg, float u, float staggerE, float varyE, int pos)
    {
        juce::ignoreUnused (staggerE);
        const int maxV = juce::jlimit (1, kMaxVoices, p.voices);
        const int blocks = maxV + 1;
        int count = 0;
        for (int vi = 0; vi < blocks; ++vi) if (voices[(size_t) vi].state == VOn || voices[(size_t) vi].state == VReleased) ++count;
        if (count >= maxV)
        {
            // the oldest voice makes way, fading over Steal fade
            int victim = -1; uint32_t oldest = 0xffffffffu;
            for (int vi = 0; vi < blocks; ++vi)
            {
                const auto& v = voices[(size_t) vi];
                if ((v.state == VOn || v.state == VReleased) && v.order < oldest) { oldest = v.order; victim = vi; }
            }
            if (victim >= 0)
            {
                auto& v = voices[(size_t) victim];
                if (v.midiNote >= 0 && p.midiOut) sendMidi (juce::MidiMessage::noteOff (p.midiChannel, v.midiNote), pos);
                v.midiNote = -1;
                v.state = VFading;
            }
        }
        int slot = -1;
        for (int vi = 0; vi < blocks; ++vi) if (voices[(size_t) vi].state == VIdle) { slot = vi; break; }
        if (slot < 0)
        {
            uint32_t oldest = 0xffffffffu;
            for (int vi = 0; vi < blocks; ++vi) if (voices[(size_t) vi].order < oldest) { oldest = voices[(size_t) vi].order; slot = vi; }
            endVoice (voices[(size_t) slot], pos, p);
        }
        auto& v = voices[(size_t) slot];
        const float prevF = lastEventHz > 0.0f ? lastEventHz : f;
        v = {};
        v.state = VOn;
        v.order = ++voiceClock;
        v.f0 = f; v.f0From = prevF; v.f0Cur = p.g.glideMs > 0.5f ? prevF : f;
        v.vel = 0.55f + 0.45f * s.uVel;
        v.reg = reg;
        const float ev = p.envVary;
        v.A = juce::jmax (0.002f, p.attack * (1.0f + ev * s.uA));
        v.D = juce::jmax (0.01f, p.decay * (1.0f + ev * s.uD));
        v.S = p.sustain;
        v.R = p.release >= kReleaseInfinite - 0.05f ? kReleaseInfinite + 1.0f : juce::jmax (0.01f, p.release * (1.0f + ev * s.uR));
        v.hold = juce::jmax (0.01f, p.hold * (1.0f + ev * s.uH));
        v.tiltV = varyE * 6.0f * s.uTilt;
        v.stretchV = varyE * 0.25f * s.uStretch;
        v.seed = s.seed;
        float pf = 1.0f;
        if (p.densPartials) pf = 1.0f - cur.amount + cur.amount * (0.2f + 0.8f * shapeValue (p.shape, u + 0.8f * staggerE * (reg - 0.5f)));
        v.nPart = juce::jmax (1, (int) std::lround (cur.partials * pf * (1.0f + 0.5f * varyE * s.uN)));
        lastEventHz = f;
        sinceEvent = 0.0f;

        const int perBlock = kPartials / blocks;
        for (int k = 0; k < perBlock; ++k)
        {
            auto& pt = parts[(size_t) (slot * perBlock + k)];
            pt.shOn = true; pt.shGate = 1.0f; pt.shT = pt.rng.uni();
        }
        if (p.midiOut)
        {
            v.midiNote = juce::jlimit (0, 127, (int) std::lround (69.0f + 12.0f * std::log2 (f / 440.0f)));
            sendMidi (juce::MidiMessage::noteOn (p.midiChannel, v.midiNote, (juce::uint8) juce::jlimit (1, 127, (int) (v.vel * 127.0f))), pos);
        }
        // log, for the display
        const int h = (logHead.load() + 1) % kEventLog;
        auto& e = log[(size_t) h];
        e.t0.store ((float) time); e.t1.store (-1.0f); e.hz.store (f); e.reg.store (reg); e.partials.store (v.nPart); e.voice.store ((int) (v.order % 64));
        v.logIdx = h;
        logHead.store (h);
        viewEvents.store (viewEvents.load() + 1);
    }

    void endVoice (Voice& v, int pos, const Params& p)
    {
        if (v.midiNote >= 0 && p.midiOut) sendMidi (juce::MidiMessage::noteOff (p.midiChannel, v.midiNote), pos);
        if (v.logIdx >= 0) log[(size_t) v.logIdx].t1.store ((float) time);
        v = {};
    }

    void silence (Partial& pt)
    {
        pt.dAmp = (0.0f - pt.amp) / (float) kControl;
        pt.dInc = 0.0f;
        for (int c = 0; c < kMaxOut; ++c) pt.dg[c] = 0.0f;
        pt.ampOut = 0.0f;
    }

    void updateLife (const Params& p, float dt)
    {
        if (cur.life <= 0.0f) return;
        lifePhase += dt * cur.lifeRate;
        if (lifePhase < 1.0f) return;
        lifePhase -= std::floor (lifePhase);
        const int n = 32;
        const int rule = lifeRuleNumber (p.lifeRule);
        std::array<uint8_t, kPartials> next {};
        int alive = 0;
        for (int k = 0; k < n; ++k)
        {
            const int l = cells[(size_t) ((k + n - 1) % n)], c = cells[(size_t) k], r = cells[(size_t) ((k + 1) % n)];
            next[(size_t) k] = (uint8_t) ((rule >> (l * 4 + c * 2 + r)) & 1);
            alive += next[(size_t) k];
        }
        if (alive == 0 || alive == n) for (int k = 0; k < n; ++k) next[(size_t) k] = lifeRng.uni() < 0.4f ? 1 : 0;
        for (int k = 0; k < n; ++k) cells[(size_t) k] = next[(size_t) k];
        for (int k = n; k < kPartials; ++k) cells[(size_t) k] = cells[(size_t) (k % n)];
    }

    //--------------------------------------------------------------------------
    // Where a partial wants to be, and how it gets there.
    void move (Partial& pt, const Params& p, float f, int k, int nv, int vi, int maxV, float spread, float swarm, float L, float dt)
    {
        pt.bandSm += (bandFromHz (f) - pt.bandSm) * (pt.placed ? 0.05f : 1.0f);
        const bool stereo = format.kind == Spatial::Kind::stereo || p.output == kStemsChoice || p.output == kPerChannelChoice;
        float az = 0.0f, el = 0.0f, dist = 1.0f;
        const float side = (k % 2 == 0) ? -1.0f : 1.0f;
        switch (p.placeBy)
        {
            case PlaceRank:
            {
                const float u = std::sqrt ((float) k / (float) juce::jmax (1, nv - 1));
                az = side * u * 180.0f * spread * (stereo ? 0.5f : 1.0f);
                break;
            }
            case PlaceBands:
            {
                const float b = pt.bandSm / (float) kFlocks;
                az = stereo ? (b * 2.0f - 1.0f) * 90.0f * spread : (b * 360.0f - 180.0f) * spread;
                break;
            }
            case PlaceRandom:
                az = (hash01 (lastSeed, k + vi * 131, 41) * 2.0f - 1.0f) * 180.0f * spread * (stereo ? 0.5f : 1.0f);
                el = (hash01 (lastSeed, k + vi * 131, 43) * 2.0f - 1.0f) * 60.0f * spread;
                break;
            case PlaceVoice:
                az = (maxV > 1 ? ((float) vi / (float) (maxV - 1) * 2.0f - 1.0f) : 0.0f) * (stereo ? 80.0f : 150.0f) * spread
                   + side * 10.0f * spread;
                break;
            default:   // Frequency: low near the centre, high around and wide
            {
                const float b = pt.bandSm / (float) kFlocks;
                az = side * b * (stereo ? 90.0f : 180.0f) * spread;
                dist = 0.35f + 0.65f * b;
                break;
            }
        }
        if (! stereo)
        {
            const float b = pt.bandSm / (float) kFlocks;
            switch (p.height)
            {
                case HDome:   el += 70.0f * hash01 (lastSeed, k, 51) * spread; break;
                case HPitch:  el = (b * 2.0f - 1.0f) * 75.0f; break;
                case HSphere: el += (hash01 (lastSeed, k, 53) * 2.0f - 1.0f) * 80.0f * spread; break;
                default: break;
            }
            el = juce::jlimit (-85.0f, 85.0f, el);
        }
        az += (hash01 (lastSeed, k, 61) * 2.0f - 1.0f) * cur.scatter * 180.0f;
        az += orbitAngle * (p.orbitByPitch ? std::sqrt (juce::jmax (0.25f, pt.bandSm)) : 1.0f);
        const float azr = juce::degreesToRadians (az), elr = juce::degreesToRadians (el);
        const float hx = dist * std::sin (azr) * std::cos (elr), hy = dist * std::cos (azr) * std::cos (elr), hz = dist * std::sin (elr);

        const float agitation = swarm + 0.0f * L;
        if (! pt.placed || agitation <= 0.0001f)
        {
            const float a = pt.placed ? 1.0f - std::exp (-dt / 0.05f) : 1.0f;
            pt.x += (hx - pt.x) * a; pt.y += (hy - pt.y) * a; pt.z += (hz - pt.z) * a;
            pt.vx = pt.vy = pt.vz = 0.0f;
        }
        else
        {
            // a bird on a spring: pulled home, pushed by gusts, slowed by the air
            const float spring = 6.0f * (1.1f - juce::jmin (1.0f, agitation));
            const float gust = 2.5f + 14.0f * agitation;
            pt.vx += ((hx - pt.x) * spring + pt.rng.gauss() * gust) * dt;
            pt.vy += ((hy - pt.y) * spring + pt.rng.gauss() * gust) * dt;
            pt.vz += ((hz - pt.z) * spring + pt.rng.gauss() * gust * (stereo ? 0.0f : 0.6f)) * dt;
            const float damp = std::exp (-dt * 2.2f);
            pt.vx *= damp; pt.vy *= damp; pt.vz *= damp;
            pt.x += pt.vx * dt; pt.y += pt.vy * dt; pt.z += pt.vz * dt;
            const float r = std::sqrt (pt.x * pt.x + pt.y * pt.y + pt.z * pt.z);
            if (r > 1.6f) { pt.x *= 1.6f / r; pt.y *= 1.6f / r; pt.z *= 1.6f / r; }
        }

        // Doppler from the change of distance
        const float distM = std::sqrt (pt.x * pt.x + pt.y * pt.y + pt.z * pt.z) * cur.roomSize;
        if (pt.prevDist >= 0.0f && pt.placed)
        {
            const float vr = (distM - pt.prevDist) / dt;
            pt.vr += (vr - pt.vr) * 0.2f;
        }
        else pt.vr = 0.0f;
        pt.prevDist = distM;
        if (cur.doppler > 0.0001f)
        {
            const float lo = p.dopplerWild ? 0.05f : 0.25f, hi = p.dopplerWild ? 20.0f : 4.0f;
            const float fac = juce::jlimit (lo, hi, 343.0f / juce::jmax (17.0f, 343.0f + pt.vr * (p.dopplerWild ? 4.0f : 1.0f)));
            pt.dop = std::pow (fac, cur.doppler);
        }
        else pt.dop = 1.0f;
    }

    //--------------------------------------------------------------------------
    void setTargets (Partial& pt, float a, float f, const Params& p, int vi, int k, int nv)
    {
        juce::ignoreUnused (vi, nv, k);
        const float incT = (float) ((double) f / sr * 4294967296.0);
        if (pt.amp <= 1.0e-7f && a > 0.0f) pt.inc = incT;      // starts at its own pitch
        pt.dInc = (incT - pt.inc) / (float) kControl;
        pt.dAmp = (a - pt.amp) / (float) kControl;
        pt.freqOut = f; pt.ampOut = a;
        pt.noiseA = 1.0f - std::exp (-6.2831853f * juce::jlimit (20.0f, 600.0f, 0.03f * f) / (float) sr);

        // gains for every output channel
        float tg[kMaxOut] {};
        gainsAt (pt.x, pt.y, pt.z, juce::jlimit (0, kFlocks - 1, (int) pt.bandSm), p, tg);
        if (! pt.placed)
        {
            for (int c = 0; c < kMaxOut; ++c) { pt.g[c] = tg[c]; pt.dg[c] = 0.0f; }
            pt.placed = true;
        }
        else
            for (int c = 0; c < kMaxOut; ++c) pt.dg[c] = (tg[c] - pt.g[c]) / (float) kControl;
    }

    // Gains for every output channel, for a source at x, y, z (y ahead, x right, z up; 1 = the speakers)
    void gainsAt (float x, float y, float z, int band, const Params& p, float* tg) const
    {
        for (int c = 0; c < kMaxOut; ++c) tg[c] = 0.0f;
        const float r = std::sqrt (x * x + y * y + z * z);
        if (p.output == kPerChannelChoice)
        {
            if (band < nOut) tg[band] = 1.0f;
        }
        else
        {
            Spatial::Place pl;
            pl.az = juce::radiansToDegrees (std::atan2 (x, y));
            pl.el = juce::radiansToDegrees (std::atan2 (z, std::sqrt (x * x + y * y)));
            pl.dist = juce::jlimit (0.0f, 1.0f, r * 1.4f);
            pl.ambiDist = pl.dist;
            float gl[Spatial::maxChannels], gr[Spatial::maxChannels];
            Spatial::gains (format, pl, false, gl, gr);
            const int fch = (p.output == kStemsChoice || format.kind == Spatial::Kind::stereo) ? 2 : juce::jmin (Spatial::maxChannels, nOut);
            const float distGain = 1.0f / (0.6f + 0.4f * juce::jmax (0.5f, r));
            for (int c = 0; c < fch; ++c) tg[c] = gl[c] * distGain;
            if (p.output == kStemsChoice)
            {
                const int cl = 2 + 2 * band, cr = cl + 1;
                if (cr < nOut) { tg[cl] = tg[0]; tg[cr] = tg[1]; }
            }
        }
    }

    //--------------------------------------------------------------------------
    void render (juce::AudioBuffer<float>& io, int start, int len)
    {
        float tmp[kControl], tmp2[kControl];
        float* out[kMaxOut] {};
        for (int c = 0; c < nOut; ++c) out[c] = io.getWritePointer (c, start);
        const float* tab = sine.data();
        const bool decorOn = cur.decor > 0.01f && nOut > 1;
        for (auto& pt : parts)
        {
            if (pt.amp <= 1.0e-7f && pt.dAmp <= 0.0f)
            {
                pt.phase += (uint32_t) (int64_t) (pt.inc * (float) len);
                pt.inc += pt.dInc * (float) len;
                for (int c = 0; c < nOut; ++c) pt.g[c] += pt.dg[c] * (float) len;
                pt.amp = 0.0f;
                continue;
            }
            uint32_t ph = pt.phase;
            float inc = pt.inc, amp = pt.amp;
            const float dInc = pt.dInc, dAmp = pt.dAmp;
            const float air = pt.air;
            if (pt.bwA > 0.0f)
            {
                // a narrow band of noise around the partial: two independent bands, so channels can differ
                float i1 = pt.I1, q1 = pt.Q1, i2 = pt.I2, q2 = pt.Q2; uint32_t r = pt.nrng;
                const float a = pt.bwA, kk = std::sqrt (juce::jmax (0.0f, 2.0f * a - a * a)) * 1.7320508f;
                const bool two = decorOn;
                for (int s = 0; s < len; ++s)
                {
                    const uint32_t idx = ph >> 20; const float fr = (float) (ph & 0xfffffu) * (1.0f / 1048576.0f);
                    const float sn = tab[idx] + (tab[idx + 1] - tab[idx]) * fr;
                    const uint32_t pc = ph + 0x40000000u;
                    const uint32_t ic = pc >> 20; const float fc = (float) (pc & 0xfffffu) * (1.0f / 1048576.0f);
                    const float cs = tab[ic] + (tab[ic + 1] - tab[ic]) * fc;
                    r ^= r << 13; r ^= r >> 17; r ^= r << 5; i1 += -a * i1 + kk * ((float) (int32_t) r * (1.0f / 2147483648.0f));
                    r ^= r << 13; r ^= r >> 17; r ^= r << 5; q1 += -a * q1 + kk * ((float) (int32_t) r * (1.0f / 2147483648.0f));
                    tmp[s] = (i1 * cs + q1 * sn) * 0.7071f * amp;
                    if (two)
                    {
                        r ^= r << 13; r ^= r >> 17; r ^= r << 5; i2 += -a * i2 + kk * ((float) (int32_t) r * (1.0f / 2147483648.0f));
                        r ^= r << 13; r ^= r >> 17; r ^= r << 5; q2 += -a * q2 + kk * ((float) (int32_t) r * (1.0f / 2147483648.0f));
                        tmp2[s] = (i2 * cs + q2 * sn) * 0.7071f * amp;
                    }
                    ph += (uint32_t) (int64_t) inc; inc += dInc; amp += dAmp;
                }
                pt.I1 = i1; pt.Q1 = q1; pt.I2 = i2; pt.Q2 = q2; pt.nrng = r;
                pt.phase = ph; pt.inc = inc; pt.amp = juce::jmax (0.0f, amp);
                for (int c = 0; c < nOut; ++c)
                {
                    float g = pt.g[c]; const float dg = pt.dg[c];
                    if (std::abs (g) < 1.0e-6f && std::abs (dg) < 1.0e-8f) continue;
                    float* o = out[c];
                    if (two)
                    {
                        const float ca = decCos[(size_t) c], sb = decSin[(size_t) c];
                        for (int s = 0; s < len; ++s) { o[s] += (tmp[s] * ca + tmp2[s] * sb) * g; g += dg; }
                    }
                    else for (int s = 0; s < len; ++s) { o[s] += tmp[s] * g; g += dg; }
                    pt.g[c] = g;
                }
                continue;
            }
            if (air > 0.0005f)
            {
                float nz = pt.noise; uint32_t r = pt.nrng; const float na = pt.noiseA;
                const float k = air * 3.2f, keep = 1.0f - air * 0.85f;
                for (int s = 0; s < len; ++s)
                {
                    const uint32_t idx = ph >> 20; const float fr = (float) (ph & 0xfffffu) * (1.0f / 1048576.0f);
                    const float x = tab[idx] + (tab[idx + 1] - tab[idx]) * fr;
                    r ^= r << 13; r ^= r >> 17; r ^= r << 5;
                    nz += na * ((float) (int32_t) r * (1.0f / 2147483648.0f) - nz);
                    tmp[s] = x * amp * (keep + k * nz);
                    ph += (uint32_t) (int64_t) inc; inc += dInc; amp += dAmp;
                }
                pt.noise = nz; pt.nrng = r;
            }
            else
            {
                for (int s = 0; s < len; ++s)
                {
                    const uint32_t idx = ph >> 20; const float fr = (float) (ph & 0xfffffu) * (1.0f / 1048576.0f);
                    tmp[s] = (tab[idx] + (tab[idx + 1] - tab[idx]) * fr) * amp;
                    ph += (uint32_t) (int64_t) inc; inc += dInc; amp += dAmp;
                }
            }
            pt.phase = ph; pt.inc = inc; pt.amp = juce::jmax (0.0f, amp);
            for (int c = 0; c < nOut; ++c)
            {
                float g = pt.g[c]; const float dg = pt.dg[c];
                if (std::abs (g) < 1.0e-6f && std::abs (dg) < 1.0e-8f) continue;
                float* o = out[c];
                for (int s = 0; s < len; ++s) { o[s] += tmp[s] * g; g += dg; }
                pt.g[c] = g;
            }
        }
        creaturesRender (out, len);
    }

    //--------------------------------------------------------------------------

    //--------------------------------------------------------------------------
    double sr = 48000.0;
    std::array<float, kSineSize + 1> sine {};
    std::array<Partial, kPartials> parts;
    std::array<Voice, kBlocks> voices;
    std::array<Slot, kMaxSteps> slots;
    std::array<int, kPartials> perm {};
    std::array<uint8_t, kPartials> cells {};
    Glide cur;
    Rng rng, lfoRng, lifeRng;
    std::array<float, kLfos> lfoPh {}, lfoPrev {}, lfoNext {};

    // pitches
    std::vector<float> pitchList, pitchWeight;
    std::vector<double> steps;
    double period = 1200.0, rootHz = 16.35, lowHz = 65.0, highHz = 1000.0;
    uint32_t pitchKey = 0;
    bool freePitch = false;
    int prevIdx = -1, rootOverride = -1;
    float prevFrac = -1.0f, lastEventHz = 0.0f;

    // clock
    double time = 0.0, freeTime = 0.0, internalBeat = 0.0, blockPpq = 0.0, blockStartTime = 0.0, units = -1.0;
    int64_t stepIndexLast = -1;
    int eventCounter = 0;
    bool wasRunning = false;
    float sinceEvent = 99.0f;

    juce::MidiBuffer* midiOutBuf = nullptr;
    Spatial::Format format;
    int publishCount = 0, lastBlocks = -1;
    int nOut = 2, lfeCh = -1, lastOutput = -1, lastSeed = 1, tickCounter = 0;
    bool lastFront = false, lastCentre = true, lastLfe = false, snapNext = true;
    uint32_t voiceClock = 0;
    float orbitAngle = 0.0f, lifePhase = 0.0f, bend = 0.0f, modWheel = 0.0f;
    float lfeZ1 = 0.0f, lfeZ2 = 0.0f, limGain = 1.0f, peakOut = 0.0f;
    float atmGain = 1.0f;
    std::array<float, kMaxOut> decCos {}, decSin {};

   #include "Creatures.inc"
};

} // namespace bulbul
