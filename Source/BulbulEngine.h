// Bulbul (Life Pass Filter) — spectral engine. Every sound is a population of partials (sine
// oscillators). Each partial has its own pitch, level and place in the room, and its own
// behaviour: the Leash lets it wander, leap and escape; lenses bend the whole spectrum;
// Song sings bird-like phrases; Syrinx couples two voices through the non-linear regimes of
// animal voices; Niches make the partials sing where the input leaves room.
// Output from stereo to 20 channels. Original implementation. Header-only.
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include "Spatial.h"
#include "SpectralModel.h"

namespace bulbul
{
constexpr int kPartials = 128;
constexpr int kFlocks   = 9;                                   // frequency bands, for stems
constexpr int kVoices   = 8;
constexpr int kLfos     = 4;
constexpr int kMaxOut   = 20;                                  // mix 1-2 + nine band pairs
constexpr int kControl  = 32;                                  // samples per control tick
constexpr int kStemsChoice      = Spatial::numOutputChoices;   // mix on 1-2 + band stems on 3-20
constexpr int kPerChannelChoice = kStemsChoice + 1;            // one band per channel (9 ch)
constexpr int kNumOutputChoices = kStemsChoice + 2;
constexpr int kSineSize = 4096;

enum Source    { SrcSeries = 0, SrcSample, SrcLive };
enum KeyMode   { KeyTranspose = 0, KeyRegion, KeyFixed };
enum Tuning    { TuneFree = 0, Tune12, TuneJust, TunePenta, TuneWhole, TuneHarmonic };
enum SongStyle { StyleMixed = 0, StyleNightingale, StyleTrills, StyleWhistles, StyleChirps, StyleInsects };
enum NicheMode { NicheOff = 0, NicheDuck, NicheSeek, NichePolite };
enum PlaceBy   { PlaceFrequency = 0, PlaceRank, PlaceBands, PlaceRandom, PlaceVoice };
enum Height    { HFlat = 0, HDome, HPitch, HSphere };
enum LfoShape  { LSine = 0, LTriangle, LSaw, LSquare, LSampleHold, LSmooth };
enum LfoDest   { DLeash = 0, DTilt, DStretch, DShift, DMirror, DShuffle, DCrush, DAir, DSong, DSyrinx,
                 DSpread, DOrbit, DSwarm, DPosition, DPitch, DNiche, DNumDests };

inline juce::StringArray sourceNames()    { return { "Series", "Sample", "Live input" }; }
inline juce::StringArray keyModeNames()   { return { "Transpose", "Region", "Fixed" }; }
inline juce::StringArray tuningNames()    { return { "Free", "12-TET", "Just", "Pentatonic", "Whole tone", "Harmonic" }; }
inline juce::StringArray lifeRuleNames()  { return { "Rule 30", "Rule 90", "Rule 110", "Rule 150", "Rule 184" }; }
inline juce::StringArray songStyleNames() { return { "Mixed", "Nightingale", "Trills", "Whistles", "Chirps", "Insects" }; }
inline juce::StringArray nicheModeNames() { return { "Off", "Duck", "Seek", "Polite" }; }
inline juce::StringArray placeByNames()   { return { "Frequency", "Rank", "Bands", "Random", "Voice" }; }
inline juce::StringArray heightNames()    { return { "Flat", "Dome", "Pitch", "Sphere" }; }
inline juce::StringArray lfoShapeNames()  { return { "sine", "triangle", "saw", "square", "s/h", "smooth" }; }
inline juce::StringArray lfoDestNames()
{
    return { "Leash", "Tilt", "Stretch", "Shift", "Mirror", "Shuffle", "Crush", "Air", "Song", "Syrinx",
             "Spread", "Orbit", "Swarm", "Position", "Pitch", "Niche" };
}
inline juce::StringArray regimeNames()    { return { "Off", "Two voices", "Subharmonics", "Biphonation", "Chaos" }; }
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
inline float bandFromHz (float hz)     // 0..kFlocks-1, log spaced from 50 Hz to 12.8 kHz
{
    if (hz <= 50.0f) return 0.0f;
    return juce::jlimit (0.0f, (float) kFlocks - 0.001f, std::log2 (hz / 50.0f) / 8.0f * (float) kFlocks);
}

//==============================================================================
// Everything that glides (Glide time) is a float in here.
struct Glide
{
    float partials = 32, tilt = -6, oddEven = 0, stretch = 0, shift = 0, air = 0, bloom = 0;
    float position = 0, scan = 1, transpose = 0, regionWidth = 6;
    float leash = 0, drift = 1, leaps = 1, flicker = 1, wander = 1, snap = 0;
    float mirror = 0, pivot = 1000, fold = 20000, shuffle = 0, crush = 0, life = 0, lifeRate = 4;
    float song = 0, songRate = 1, songRange = 7, chorus = 0;
    float syrinx = 0, interval = 7;
    float niche = 0, nicheSens = 0.5f;
    float spread = 0.7f, swarm = 0, orbit = 0, roomSize = 10, doppler = 0, scatter = 0;
    float lfoRate[kLfos] {}, lfoDepth[kLfos] {};
};

struct Params
{
    Glide g;
    int  source = SrcSeries, keyMode = KeyTranspose, tuning = TuneFree, lifeRule = 2, songStyle = StyleMixed;
    int  nicheMode = NicheOff, placeBy = PlaceFrequency, height = HFlat, output = 0, voices = 4, seed = 1;
    int  droneNote = 48, root = 60, bendRange = 2;
    bool drone = true, songSync = false, orbitByPitch = false, dopplerWild = false;
    bool frontCentre = false, useCentre = true, lfe = false;
    float attack = 0.05f, release = 1.0f, glide = 0.3f, porta = 0.0f, outDb = 0.0f;
    bool lfoOn[kLfos] {};
    int  lfoShape[kLfos] {}, lfoDest[kLfos] {};
    double bpm = 120.0;
};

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
        for (auto& v : viewHabitat) v.store (0.0f);
        for (auto& v : viewLfo) v.store (0.0f);
    }

    void prepare (double sampleRate, int)
    {
        sr = sampleRate > 0 ? sampleRate : 48000.0;
        live.prepare (sr);
        for (auto& v : voices) v = {};
        for (auto& p : parts) { p.amp = p.dAmp = 0.0f; p.inc = p.dInc = 0.0f; for (auto& g : p.g) g = 0.0f; for (auto& g : p.dg) g = 0.0f; p.placed = false; }
        snapNext = true;
        tickCounter = 0;
        reseed (lastSeed);
    }

    // Message thread: a newly analysed sample.
    void setModel (std::unique_ptr<SpectralModel> m)
    {
        std::unique_ptr<SpectralModel> old;
        {
            const juce::SpinLock::ScopedLockType sl (modelLock);
            old = std::move (model);
            model = std::move (m);
            playhead = 0.0;
        }
        hasSample.store (model != nullptr);
    }
    const SpectralModel* currentModel() const { return model.get(); }   // message thread only (it owns swaps)

    //--------------------------------------------------------------------------
    void process (juce::AudioBuffer<float>& io, int inputChannels, const juce::MidiBuffer& midi, const Params& p)
    {
        const int n = io.getNumSamples();
        const int nch = io.getNumChannels();

        // the live input: analysed (Live source, Niches), never passed through
        const bool wantInput = (p.source == SrcLive || p.nicheMode != NicheOff) && inputChannels > 0;
        inputActive = wantInput;
        if (wantInput)
        {
            float inPk = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                float x = 0.0f;
                for (int c = 0; c < inputChannels && c < nch; ++c) x += io.getSample (c, i);
                x /= (float) inputChannels;
                inPk = juce::jmax (inPk, std::abs (x));
                live.push (x);
            }
            viewInput.store (juce::jmax (inPk, viewInput.load() * 0.9f));
        }
        io.clear();

        if (p.seed != lastSeed) reseed (p.seed);

        // output format
        if (p.output != lastOutput || p.frontCentre != lastFront || p.useCentre != lastCentre || p.lfe != lastLfe)
        {
            lastOutput = p.output; lastFront = p.frontCentre; lastCentre = p.useCentre; lastLfe = p.lfe;
            for (auto& pt : parts) pt.placed = false;
        }
        const bool stems = p.output == kStemsChoice, perCh = p.output == kPerChannelChoice;
        format = (! stems && ! perCh) ? Spatial::formatFor (p.output, p.frontCentre, p.useCentre, p.lfe) : Spatial::formatFor (0, false);
        const int fmtCh = stems ? 20 : perCh ? 9 : format.channels;
        nOut = juce::jlimit (1, kMaxOut, juce::jmin (fmtCh, nch));
        lfeCh = (! stems && ! perCh && format.kind == Spatial::Kind::surround && format.lfe && format.layout != nullptr)
                    ? format.layout->lfeChannel : -1;
        viewOutChannels.store (fmtCh);
        viewTrackChannels.store (nch);

        const juce::SpinLock::ScopedTryLockType sl (modelLock);
        activeModel = sl.isLocked() ? model.get() : nullptr;

        auto midiIt = midi.begin();
        int i = 0;
        while (i < n)
        {
            if (tickCounter <= 0)
            {
                while (midiIt != midi.end() && (*midiIt).samplePosition <= i) { handleMidi ((*midiIt).getMessage(), p); ++midiIt; }
                controlTick (p);
                tickCounter = kControl;
            }
            const int len = juce::jmin (tickCounter, n - i);
            render (io, i, len);
            tickCounter -= len;
            i += len;
        }
        while (midiIt != midi.end()) { handleMidi ((*midiIt).getMessage(), p); ++midiIt; }
        activeModel = nullptr;

        // output gain, LFE low-pass, safety limiter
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
    }

    //--------------------------------------------------------------------------
    // Display state (written by the audio thread, read by the editor)
    std::array<std::atomic<float>, kPartials> viewFreq, viewAmp, viewAz, viewEl, viewDist;
    std::array<std::atomic<int>, kPartials>   viewVoice;
    std::array<std::atomic<float>, kBands>    viewHabitat;
    std::array<std::atomic<float>, kLfos>     viewLfo;
    std::atomic<float> viewPlayhead { 0 }, viewLeash { 0 }, viewSyrinx { 0 }, viewSong { 0 }, viewInput { 0 }, viewPeak { 0 };
    std::atomic<int>   viewRegime { 0 }, viewActive { 0 }, viewNote { -1 }, viewOutChannels { 2 }, viewTrackChannels { 2 };
    std::atomic<bool>  viewLimiting { false }, hasSample { false }, viewSinging { false };
    bool inputActive = false;

private:
    //--------------------------------------------------------------------------
    struct Rng
    {
        uint32_t s = 1;
        uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
        float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }     // 0..1
        float bi()  { return uni() * 2.0f - 1.0f; }
        float gauss() { const float u = juce::jmax (1e-7f, uni()), v = uni(); return std::sqrt (-2.0f * std::log (u)) * std::cos (6.2831853f * v); }
    };

    struct Partial
    {
        // audio rate (stepped in render)
        uint32_t phase = 0;
        float inc = 0, dInc = 0, amp = 0, dAmp = 0;
        float g[kMaxOut] {}, dg[kMaxOut] {};
        float noise = 0, noiseA = 0.01f, air = 0;
        uint32_t nrng = 1;
        // behaviour
        Rng rng;
        float drift = 0, leap = 0, leapTarget = 0, esc = 0, escTarget = 0, escFade = 1;
        float flick = 1, flickA = 1, flickB = 1, flickT = 1, flickPeriod = 0.2f;
        float niche = 0, dop = 1, prevDist = -1, vr = 0, bandSm = 0;
        float x = 0, y = 1, z = 0, vx = 0, vy = 0, vz = 0;       // place in the room (unit sphere)
        float freqOut = 0, ampOut = 0;
        bool  placed = false;
        float stretchK = 0;                                      // fixed per partial and seed
    };

    struct Voice
    {
        bool  on = false, gate = false, drone = false;
        int   note = 60;
        float vel = 1, env = 0, f0 = 261.63f, f0Target = 261.63f, age = 0, bend = 0;
        uint32_t order = 0;
        // syrinx
        float beatPh = 0, chaosX = 0.4f, chaosJump = 0, chaosJumpT = 0, chaosClock = 0;
    };

    struct Singer   // bird-like phrases: syllables repeated in motifs, then rests
    {
        int   type = 0, motif = 0, repeatsLeft = 0, motifLeft = 0;
        float t = 0, dur = 0.2f, gap = 0.05f, p0 = 0, p1 = 0, rate = 20, depth = 2;
        bool  resting = true;
        float semis = 0, gate = 0;
        struct Syl { int type; float dur, p0, p1, rate, depth; int repeats; };
        std::array<Syl, 3> motifs {};
        Rng rng;
    };

    //--------------------------------------------------------------------------
    void reseed (int seed)
    {
        lastSeed = seed;
        for (int j = 0; j < kPartials; ++j)
        {
            auto& pt = parts[(size_t) j];
            pt.rng.s = hash32 ((uint32_t) seed * 7919u + (uint32_t) j * 104729u + 17u) | 1u;
            pt.nrng = hash32 ((uint32_t) j * 2654435761u + (uint32_t) seed) | 1u;
            pt.stretchK = hash01 (seed, j, 5) * 2.0f - 1.0f;
            pt.drift = pt.leap = pt.leapTarget = pt.esc = pt.escTarget = 0.0f;
        }
        for (int k = 0; k < kFlocks; ++k)
        {
            singers[(size_t) k] = {};
            singers[(size_t) k].rng.s = hash32 ((uint32_t) seed * 31u + (uint32_t) k * 977u + 3u) | 1u;
            singers[(size_t) k].t = 0.0f; singers[(size_t) k].dur = 0.2f + 0.3f * (float) k / kFlocks;
        }
        // shuffle permutation (per rank)
        for (int k = 0; k < kPartials; ++k) perm[(size_t) k] = k;
        Rng r; r.s = hash32 ((uint32_t) seed + 99u) | 1u;
        for (int k = kPartials - 1; k > 0; --k) std::swap (perm[(size_t) k], perm[(size_t) (r.next() % (uint32_t) (k + 1))]);
        // cellular automaton starting row
        for (int k = 0; k < kPartials; ++k) cells[(size_t) k] = hash01 (seed, k, 77) < 0.5f ? 1 : 0;
        lifePhase = 0.0f;
        lfoRng.s = hash32 ((uint32_t) seed + 1234u) | 1u;
        lifeRng.s = hash32 ((uint32_t) seed + 4321u) | 1u;
    }

    //--------------------------------------------------------------------------
    void handleMidi (const juce::MidiMessage& m, const Params& p)
    {
        if (m.isNoteOn())
        {
            const int note = m.getNoteNumber();
            heldOrder.push_back (note);
            lastNote = note;
            viewNote.store (note);
            const int maxV = juce::jlimit (1, kVoices, p.voices);
            // Drone: voice 0 follows the last note
            if (p.drone && (maxV == 1 || countGated() == 0))
            {
                auto& v = voices[0];
                startVoice (v, note, m.getFloatVelocity(), p, ! v.on);
                v.drone = true;
                return;
            }
            int best = -1;
            for (int k = 0; k < maxV; ++k) if (! voices[(size_t) k].on) { best = k; break; }
            if (best < 0)
            {
                uint32_t oldest = 0xffffffffu;
                for (int k = 0; k < maxV; ++k)
                    if (! voices[(size_t) k].drone && voices[(size_t) k].order < oldest) { oldest = voices[(size_t) k].order; best = k; }
                if (best < 0) best = 0;
            }
            startVoice (voices[(size_t) best], note, m.getFloatVelocity(), p, ! voices[(size_t) best].on);
        }
        else if (m.isNoteOff())
        {
            const int note = m.getNoteNumber();
            heldOrder.erase (std::remove (heldOrder.begin(), heldOrder.end(), note), heldOrder.end());
            for (auto& v : voices)
                if (v.on && v.gate && v.note == note && ! v.drone) v.gate = false;
            if (heldOrder.empty()) viewNote.store (-1);
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            heldOrder.clear();
            for (auto& v : voices) if (! v.drone) v.gate = false;
        }
        else if (m.isPitchWheel())
            bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * (float) p.bendRange;
        else if (m.isController() && m.getControllerNumber() == 1)
            modWheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isChannelPressure())
            pressure = (float) m.getChannelPressureValue() / 127.0f;
        else if (m.isAftertouch())
            pressure = (float) m.getAfterTouchValue() / 127.0f;
    }

    int countGated() const { int c = 0; for (auto& v : voices) if (v.on && v.gate && ! v.drone) ++c; return c; }

    void startVoice (Voice& v, int note, float vel, const Params& p, bool fresh)
    {
        v.note = note;
        v.vel = 0.35f + 0.65f * vel;
        v.gate = true;
        v.f0Target = noteHz (note, p);
        if (fresh || p.porta <= 0.0005f) v.f0 = v.f0Target;
        if (fresh) { v.env = 0.0f; v.age = 0.0f; }
        v.on = true;
        v.order = ++voiceClock;
    }

    float noteHz (int note, const Params& p) const
    {
        const float semis = (float) (note - 69) + cur.transpose;
        if (p.source == SrcSeries) return 440.0f * std::pow (2.0f, semis / 12.0f);
        return std::pow (2.0f, ((float) (note - p.root) + cur.transpose) / 12.0f);   // a ratio for Sample / Live
    }

    //--------------------------------------------------------------------------
    // Control tick: everything is decided here, then render() ramps to it.
    void controlTick (const Params& p)
    {
        const float dt = (float) kControl / (float) sr;

        // glide every continuous setting
        {
            const float a = snapNext ? 1.0f : 1.0f - std::exp (-dt / juce::jmax (0.02f, p.glide));
            const float* src = reinterpret_cast<const float*> (&p.g);
            float* dst = reinterpret_cast<float*> (&cur);
            for (size_t k = 0; k < sizeof (Glide) / sizeof (float); ++k) dst[k] += (src[k] - dst[k]) * a;
            if (std::abs (p.g.position - lastPosition) > 1e-4f || snapNext)
            {
                lastPosition = p.g.position;
                if (activeModel != nullptr) playhead = (double) p.g.position * activeModel->frames;
            }
            snapNext = false;
        }

        // drone voice
        const int maxV = juce::jlimit (1, kVoices, p.voices);
        if (p.drone)
        {
            auto& v = voices[0];
            if (! v.on || ! v.drone)
            {
                const int note = lastNote >= 0 ? lastNote : p.droneNote;
                startVoice (v, note, 0.8f, p, ! v.on);
                v.drone = true;
            }
            v.gate = true;
        }
        else if (voices[0].drone) { voices[0].drone = false; voices[0].gate = heldNotesContain (voices[0].note); }
        if (p.source == SrcLive)
        {
            // an effect: always open, notes transpose it
            auto& v = voices[0];
            if (! v.on) startVoice (v, lastNote >= 0 ? lastNote : p.root, 0.8f, p, true);
            v.gate = true; v.drone = true;
        }
        for (int k = maxV; k < kVoices; ++k) if (voices[(size_t) k].on && voices[(size_t) k].gate) voices[(size_t) k].gate = false;

        // LFOs and performance controls on top of the settings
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
        const float leashE   = juce::jlimit (0.0f, 1.0f, cur.leash + mod[DLeash] + modWheel);
        const float tiltE    = cur.tilt + mod[DTilt] * 12.0f;
        const float stretchE = juce::jlimit (-1.0f, 1.0f, cur.stretch + mod[DStretch]);
        const float shiftE   = cur.shift + mod[DShift] * 500.0f;
        const float mirrorE  = juce::jlimit (0.0f, 1.0f, cur.mirror + mod[DMirror]);
        const float shuffleE = juce::jlimit (0.0f, 1.0f, cur.shuffle + mod[DShuffle]);
        const float crushE   = juce::jlimit (0.0f, 1.0f, cur.crush + mod[DCrush]);
        const float airE     = juce::jlimit (0.0f, 1.0f, cur.air + mod[DAir]);
        const float songE    = juce::jlimit (0.0f, 1.0f, cur.song + mod[DSong]);
        const float syrinxE  = juce::jlimit (0.0f, 1.0f, cur.syrinx + mod[DSyrinx] + pressure);
        const float spreadE  = juce::jlimit (0.0f, 1.0f, cur.spread + mod[DSpread]);
        const float orbitE   = cur.orbit + mod[DOrbit] * 180.0f;
        const float swarmE   = juce::jlimit (0.0f, 1.0f, cur.swarm + mod[DSwarm]);
        const float pitchE   = mod[DPitch] * 12.0f + bend;
        const float nicheE   = juce::jlimit (0.0f, 1.0f, cur.niche + mod[DNiche]);
        viewLeash.store (leashE); viewSyrinx.store (syrinxE); viewSong.store (songE);

        // sample playhead
        const SpectralModel* m = p.source == SrcSample ? activeModel : nullptr;
        double ph = 0.0;
        if (m != nullptr && m->frames > 1)
        {
            playhead += (double) cur.scan * dt / m->hopSeconds;
            const double F = (double) m->frames;
            playhead = std::fmod (playhead, F); if (playhead < 0) playhead += F;
            ph = std::fmod (playhead + (double) mod[DPosition] * 0.5 * F + F * 4.0, F);
            viewPlayhead.store ((float) (ph / F));
        }

        orbitAngle = std::fmod (orbitAngle + orbitE * dt, 360.0f);
        updateSingers (p, dt);
        updateLife (p, dt, maxV);

        // habitat (Niches)
        std::array<float, kBands> occ {};
        float polite = 0.0f;
        if (p.nicheMode != NicheOff && inputActive)
        {
            const float thr = -75.0f + 55.0f * (1.0f - cur.nicheSens);
            for (int b = 0; b < kBands; ++b)
            {
                occ[(size_t) b] = juce::jlimit (0.0f, 1.0f, (live.bands[(size_t) b] - thr) / 24.0f);
                viewHabitat[(size_t) b].store (occ[(size_t) b]);
            }
            polite = juce::jlimit (0.0f, 1.0f, (live.level - thr) / 24.0f);
        }
        else for (auto& h : viewHabitat) h.store (0.0f);

        // regime of the syrinx (for the display)
        viewRegime.store (syrinxE < 0.02f ? 0 : syrinxE < 0.25f ? 1 : syrinxE < 0.5f ? 2 : syrinxE < 0.75f ? 3 : 4);

        const int perVoice = kPartials / maxV;
        const float nWanted = juce::jlimit (1.0f, (float) perVoice, cur.partials);
        const float nyq = (float) sr * 0.46f;
        int active = 0;
        std::array<float, kPartials> base {};

        for (int vi = 0; vi < kVoices; ++vi)
        {
            auto& v = voices[(size_t) vi];
            const int j0 = vi * perVoice;
            if (! v.on || vi >= maxV)
            {
                for (int k = 0; k < perVoice && vi < maxV; ++k) silence (parts[(size_t) (j0 + k)]);
                if (vi >= maxV) v.on = false;
                continue;
            }
            // voice envelope and portamento
            // attack and release: the time to get within 60 dB of the goal
            if (v.gate) v.env += (1.0f - v.env) * (1.0f - std::exp (-dt * 4.0f / juce::jmax (0.002f, p.attack)));
            else        v.env *= std::exp (-dt * 6.9f / juce::jmax (0.01f, p.release));
            v.age += dt;
            if (! v.gate && v.env < 1.0e-4f) { v.on = false; for (int k = 0; k < perVoice; ++k) silence (parts[(size_t) (j0 + k)]); continue; }
            v.f0Target = noteHz (v.note, p);
            v.f0 += (v.f0Target - v.f0) * (p.porta <= 0.0005f ? 1.0f : 1.0f - std::exp (-dt / p.porta));

            // --- syrinx regime, per voice
            const float S = syrinxE;
            const float lockAmt = juce::jlimit (0.0f, 1.0f, (S - 0.04f) / 0.21f);
            const float subAmt  = juce::jlimit (0.0f, 1.0f, (S - 0.25f) / 0.25f);
            const float bipAmt  = juce::jlimit (0.0f, 1.0f, (S - 0.5f) / 0.25f);
            const float chaos   = juce::jlimit (0.0f, 1.0f, (S - 0.75f) / 0.25f);
            float ratioB = std::pow (2.0f, cur.interval / 12.0f);
            {
                static const float simple[] = { 0.25f, 1.0f / 3, 0.5f, 2.0f / 3, 0.75f, 1.0f, 1.25f, 4.0f / 3, 1.5f, 5.0f / 3, 2.0f, 2.5f, 3.0f, 4.0f };
                float best = 1.0f, bd = 99.0f;
                for (float r : simple) { const float d = std::abs (std::log (r / ratioB)); if (d < bd) { bd = d; best = r; } }
                if (S > 0.04f) ratioB = std::exp (std::log (ratioB) + (std::log (best) - std::log (ratioB)) * lockAmt);
                ratioB *= std::pow (2.0f, bipAmt * 0.37f / 12.0f * 3.0f);        // biphonation: drifts off the lock
            }
            float voicePitch = pitchE, voiceAmp = 1.0f;
            if (bipAmt > 0.0f)
            {
                v.beatPh += dt * (4.0f + 36.0f * bipAmt);
                v.beatPh -= std::floor (v.beatPh);
                voiceAmp *= 1.0f - 0.55f * bipAmt * (0.5f + 0.5f * std::sin (6.2831853f * v.beatPh));
            }
            if (chaos > 0.0f)
            {
                v.chaosClock += dt * (30.0f + 170.0f * chaos);
                while (v.chaosClock >= 1.0f)
                {
                    v.chaosClock -= 1.0f;
                    const float r = 3.6f + 0.4f * chaos;
                    v.chaosX = juce::jlimit (0.001f, 0.999f, r * v.chaosX * (1.0f - v.chaosX));
                    if (v.chaosX > 0.985f) { v.chaosJump = (v.chaosX > 0.993f ? 12.0f : 7.0f) * (parts[(size_t) j0].rng.uni() < 0.5f ? -1.0f : 1.0f); v.chaosJumpT = 0.05f + 0.25f * chaos; }
                }
                voicePitch += (v.chaosX - 0.5f) * 3.0f * chaos;
                voiceAmp *= 1.0f - 0.7f * chaos * v.chaosX;
            }
            if (v.chaosJumpT > 0.0f) { v.chaosJumpT -= dt; voicePitch += v.chaosJump; }
            else v.chaosJump = 0.0f;

            // --- base spectrum of this voice
            const int nv = juce::jmin (perVoice, (int) std::ceil (nWanted));
            const float* mf = nullptr; const float* ma = nullptr; const float* mf2 = nullptr; const float* ma2 = nullptr;
            float frac = 0.0f;
            if (m != nullptr && m->frames > 0)
            {
                const int f0i = (int) ph, f1i = (f0i + 1) % m->frames;
                frac = (float) (ph - f0i);
                mf = m->f (f0i); ma = m->a (f0i); mf2 = m->f (f1i); ma2 = m->a (f1i);
            }
            const float ratio = v.f0;                     // Sample / Live: transposition ratio
            const float refHz = p.source == SrcSeries ? v.f0 : (m != nullptr ? m->rootHz : 261.63f) * ratio;
            float sumSq = 0.0f;
            std::array<float, kPartials> bf {};
            for (int k = 0; k < nv; ++k)
            {
                float f = 0.0f, a = 0.0f;
                if (p.source == SrcSeries)
                {
                    const float r = (float) (k + 1);
                    f = v.f0 * r;
                    a = std::pow (r, tiltE / 6.0206f);
                    if (k > 0) a *= (k % 2 == 0) ? 1.0f - juce::jmax (0.0f, -cur.oddEven) : 1.0f - juce::jmax (0.0f, cur.oddEven);
                    sumSq += a * a;
                }
                else if (p.source == SrcSample && mf != nullptr)
                {
                    const int s = m->rank[(size_t) k];
                    const float fa = mf[s], fb = mf2[s], aa = ma[s], ab = ma2[s];
                    f = (aa > 0 && ab > 0) ? fa + (fb - fa) * frac : (aa > 0 ? fa : fb);
                    a = aa + (ab - aa) * frac;
                    if (f > 0.0f) a *= std::pow (juce::jmax (0.05f, f / juce::jmax (20.0f, m->rootHz)), (tiltE + 6.0f) / 6.0206f * 0.5f);
                    if (p.keyMode == KeyTranspose) f *= ratio;
                    else if (p.keyMode == KeyRegion)
                    {
                        const float noteF = 440.0f * std::pow (2.0f, ((float) v.note - 69.0f) / 12.0f);
                        const float d = f > 0 ? 12.0f * std::log2 (f / noteF) / juce::jmax (0.5f, cur.regionWidth) : 99.0f;
                        a *= std::exp (-0.5f * d * d) * 2.0f;
                    }
                }
                else if (p.source == SrcLive)
                {
                    const auto& sl = live.tracker.slots[(size_t) k];
                    f = sl.freq; a = sl.amp * 4.0f;
                    if (p.keyMode == KeyTranspose) f *= ratio;
                }
                if (f > 0.0f && std::abs (stretchE + leashE * 0.35f * parts[(size_t) (j0 + k)].stretchK) > 1.0e-6f)
                {
                    const float e = 1.0f + 0.5f * stretchE + leashE * 0.35f * parts[(size_t) (j0 + k)].stretchK;
                    f = refHz * std::pow (juce::jmax (1.0e-3f, f / refHz), e);
                }
                f += shiftE;
                bf[(size_t) k] = f;
                base[(size_t) k] = a;
            }
            const float norm = p.source == SrcSeries ? 0.32f / std::sqrt (juce::jmax (1.0e-6f, sumSq)) : 0.45f;

            for (int k = 0; k < perVoice; ++k)
            {
                auto& pt = parts[(size_t) (j0 + k)];
                if (k >= nv) { silence (pt); continue; }
                float f = bf[(size_t) k];
                float a = base[(size_t) k] + (base[(size_t) (perm[(size_t) k] % nv)] - base[(size_t) k]) * shuffleE;
                a *= norm;
                if (k == nv - 1) a *= juce::jlimit (0.0f, 1.0f, nWanted - (float) (nv - 1));   // the last partial fades in
                if (f <= 0.0f || a <= 1.0e-7f) { setTargets (pt, 0.0f, pt.freqOut, p, vi, k, nv); continue; }

                // syrinx: odd partials are the second voice
                if (S > 0.0f && (k % 2 == 1))
                {
                    const float fb = f * std::exp (std::log (ratioB) * juce::jlimit (0.0f, 1.0f, S / 0.04f));
                    const float fsub = v.f0 * ((float) ((k - 1) / 2) + 0.5f) * (p.source == SrcSeries ? 1.0f : refHz / juce::jmax (1.0f, v.f0));
                    f = std::exp (std::log (fb) + (std::log (juce::jmax (1.0f, fsub)) - std::log (fb)) * subAmt * (1.0f - bipAmt));
                }

                // song
                const int band = juce::jlimit (0, kFlocks - 1, (int) ((float) kFlocks * std::log2 ((float) k + 1.0f) / std::log2 ((float) nv + 1.0f)));
                const int si = (cur.chorus > 0.0f && hash01 (lastSeed, k, 9) < cur.chorus) ? band : 0;
                const auto& sg = singers[(size_t) si];
                float semis = voicePitch + sg.semis * songE;
                a *= 1.0f - songE + songE * sg.gate;

                // leash: drift, leaps, escape, flicker
                behave (pt, leashE, dt);
                semis += pt.drift + pt.leap + pt.esc;
                a *= pt.escFade * pt.flick * voiceAmp;

                f *= std::pow (2.0f, semis / 12.0f);

                // lenses
                if (mirrorE > 0.0f) f = std::exp (std::log (f) + (2.0f * std::log (cur.pivot) - 2.0f * std::log (f)) * mirrorE);
                if (cur.fold < 19999.0f)
                    for (int it = 0; it < 3 && (f > cur.fold || f < 20.0f); ++it)
                        f = f > cur.fold ? 2.0f * cur.fold - f : 40.0f - f;
                if (crushE > 0.0f)
                {
                    const float grid = 2.0f + 400.0f * crushE * crushE;
                    f = juce::jmax (grid, std::round (f / grid) * grid);
                    const float steps = 2.0f + 60.0f * (1.0f - crushE) * (1.0f - crushE);
                    a = std::round (a / norm * steps) / steps * norm;
                }
                if (p.tuning != TuneFree && cur.snap > 0.0f) f = snapTo (f, p.tuning, refHz, cur.snap);

                // life: the cellular automaton gates partials
                if (cur.life > 0.0f) a *= 1.0f - cur.life * (cells[(size_t) k] ? 0.0f : 1.0f);

                // niches
                if (p.nicheMode != NicheOff && nicheE > 0.0f && inputActive)
                {
                    const int b = bandOf (f);
                    const float o = occ[(size_t) b];
                    if (p.nicheMode == NicheDuck) a *= 1.0f - nicheE * o;
                    else if (p.nicheMode == NichePolite) a *= 1.0f - nicheE * polite;
                    else
                    {
                        const float lo = occ[(size_t) juce::jmax (0, b - 1)], hi = occ[(size_t) juce::jmin (kBands - 1, b + 1)];
                        const float dir = hi < lo ? 1.0f : -1.0f;
                        pt.niche += dt * 12.0f * nicheE * (o > 0.1f ? dir * o : -pt.niche * 0.5f);
                        pt.niche = juce::jlimit (-12.0f, 12.0f, pt.niche);
                        f *= std::pow (2.0f, pt.niche / 12.0f);
                        a *= 1.0f - 0.5f * nicheE * o;
                    }
                }
                else pt.niche *= 0.98f;

                // bloom: higher ranks open later
                if (cur.bloom > 0.0f)
                {
                    const float delay = cur.bloom * 4.0f * (float) k / (float) juce::jmax (1, nv);
                    a *= juce::jlimit (0.0f, 1.0f, (v.age - delay) / juce::jmax (0.05f, cur.bloom));
                }
                a *= v.env * v.vel;

                // space, then Doppler
                move (pt, p, f, k, nv, vi, maxV, spreadE, swarmE, leashE, dt);
                f *= pt.dop;

                // keep under Nyquist, fade near it
                if (f >= nyq || f < 15.0f) a = 0.0f;
                else if (f > nyq * 0.85f) a *= (nyq - f) / (nyq * 0.15f);
                pt.air = airE;
                setTargets (pt, a, f, p, vi, k, nv);
                if (a > 1.0e-5f) ++active;
            }
        }
        viewActive.store (active);
        bool singing = false;
        for (auto& s : singers) singing = singing || (! s.resting);
        viewSinging.store (singing && songE > 0.01f);

        // publish the partials for the display (about 190 times a second)
        if (++publishCount < 8) return;
        publishCount = 0;
        for (int j = 0; j < kPartials; ++j)
        {
            const auto& pt = parts[(size_t) j];
            const int vi = j / perVoice;
            const bool on = vi < maxV && voices[(size_t) vi].on && pt.ampOut > 1.0e-5f;
            viewVoice[(size_t) j].store (on ? vi : -1);
            if (! on) continue;
            viewFreq[(size_t) j].store (pt.freqOut);
            viewAmp[(size_t) j].store (pt.ampOut);
            viewAz[(size_t) j].store (juce::radiansToDegrees (std::atan2 (pt.x, pt.y)));
            viewEl[(size_t) j].store (juce::radiansToDegrees (std::atan2 (pt.z, std::sqrt (pt.x * pt.x + pt.y * pt.y))));
            viewDist[(size_t) j].store (std::sqrt (pt.x * pt.x + pt.y * pt.y + pt.z * pt.z));
        }
    }

    bool heldNotesContain (int note) const { return std::find (heldOrder.begin(), heldOrder.end(), note) != heldOrder.end(); }

    void silence (Partial& pt)
    {
        pt.dAmp = (0.0f - pt.amp) / (float) kControl;
        pt.dInc = 0.0f;
        for (int c = 0; c < kMaxOut; ++c) pt.dg[c] = 0.0f;
        pt.ampOut = 0.0f;
    }

    //--------------------------------------------------------------------------
    void behave (Partial& pt, float L, float dt)
    {
        // drift: a wandering pitch that comes home on a short leash
        const float sigma = cur.drift * L * L * 7.0f;
        const float theta = 0.4f + (1.0f - L) * 5.0f;
        pt.drift += -theta * pt.drift * dt + sigma * std::sqrt (dt) * pt.rng.gauss();
        pt.drift = juce::jlimit (-36.0f, 36.0f, pt.drift);
        if (L <= 0.0f) pt.drift *= 0.9f;

        // leaps: sudden jumps, that return home unless the leash is fully off
        const float leapRate = cur.leaps * L * L * L * 1.8f;
        if (pt.rng.uni() < leapRate * dt)
        {
            const float size = 2.0f + 22.0f * L;
            pt.leapTarget = pt.rng.uni() < 0.35f ? (pt.rng.uni() < 0.5f ? -12.0f : 12.0f) * (L > 0.7f ? 2.0f : 1.0f) : pt.rng.bi() * size;
        }
        pt.leap += (pt.leapTarget - pt.leap) * (1.0f - std::exp (-dt / 0.03f));
        pt.leapTarget *= std::exp (-dt * (1.0f - L) * 2.5f);

        // escape: past 70 % the partial may leave its place in the spectrum altogether
        const float escRate = cur.leaps * juce::jmax (0.0f, (L - 0.7f) / 0.3f) * 0.6f;
        if (pt.rng.uni() < escRate * dt) { pt.escTarget = pt.rng.bi() * 30.0f; pt.escFade = 0.0f; }
        if (L < 0.7f) pt.escTarget *= std::exp (-dt * 2.0f);
        if (pt.escFade < 1.0f) { pt.esc = pt.escTarget; }
        else pt.esc += (pt.escTarget - pt.esc) * (1.0f - std::exp (-dt / 0.5f));
        pt.escFade = juce::jmin (1.0f, pt.escFade + dt / 0.15f);

        // flicker: the level shimmers, faster and deeper as the leash lengthens
        const float depth = juce::jlimit (0.0f, 1.0f, cur.flicker * L);
        if (depth <= 0.0001f) { pt.flick = 1.0f; return; }
        pt.flickT += dt / pt.flickPeriod;
        if (pt.flickT >= 1.0f)
        {
            pt.flickT = 0.0f; pt.flickA = pt.flickB;
            pt.flickB = pt.rng.uni();
            pt.flickB = pt.flickB * pt.flickB;
            pt.flickPeriod = 1.0f / (1.5f + 25.0f * L * L) * (0.5f + pt.rng.uni());
        }
        const float s = pt.flickT * pt.flickT * (3.0f - 2.0f * pt.flickT);
        const float n = pt.flickA + (pt.flickB - pt.flickA) * s;
        pt.flick = 1.0f - depth + depth * n * 1.6f;
    }

    static float snapTo (float f, int tuning, float refHz, float amount)
    {
        float q = f;
        if (tuning == TuneHarmonic)
            q = juce::jmax (refHz, std::round (f / refHz) * refHz);
        else
        {
            static const float just[]  = { 1.0f, 16.0f / 15, 9.0f / 8, 6.0f / 5, 5.0f / 4, 4.0f / 3, 45.0f / 32, 3.0f / 2, 8.0f / 5, 5.0f / 3, 9.0f / 5, 15.0f / 8 };
            static const int penta[]   = { 0, 2, 4, 7, 9 };
            static const int whole[]   = { 0, 2, 4, 6, 8, 10 };
            const float rel = 12.0f * std::log2 (f / refHz);
            const float oct = std::floor (rel / 12.0f);
            const float in = rel - oct * 12.0f;
            float best = 0.0f, bd = 99.0f;
            auto test = [&] (float s) { const float d = std::abs (in - s); if (d < bd) { bd = d; best = s; } };
            if (tuning == Tune12) for (int s = 0; s <= 12; ++s) test ((float) s);
            else if (tuning == TuneJust) { for (float r : just) test (12.0f * std::log2 (r)); test (12.0f); }
            else if (tuning == TunePenta) { for (int s : penta) test ((float) s); test (12.0f); }
            else { for (int s : whole) test ((float) s); test (12.0f); }
            q = refHz * std::pow (2.0f, (oct * 12.0f + best) / 12.0f);
        }
        return std::exp (std::log (f) + (std::log (q) - std::log (f)) * amount);
    }

    //--------------------------------------------------------------------------
    // Song: phrases made of 2-3 syllable kinds, each repeated, then a rest.
    void updateSingers (const Params& p, float dt)
    {
        const float rate = juce::jmax (0.05f, cur.songRate);
        const int count = cur.chorus > 0.0f ? kFlocks : 1;
        const float beat = p.bpm > 1.0 ? (float) (60.0 / p.bpm) : 0.5f;
        auto q = [&] (float d) { return p.songSync ? juce::jmax (beat / 4.0f, std::round (d / (beat / 4.0f)) * (beat / 4.0f)) : d; };
        for (int i = 0; i < count; ++i)
        {
            auto& s = singers[(size_t) i];
            s.t += dt * rate;
            if (s.t >= s.dur + s.gap)
            {
                s.t = 0.0f;
                if (s.resting || s.motifLeft <= 0)
                {
                    if (! s.resting)
                    {
                        // a rest between phrases (longer when singers take turns)
                        s.resting = true;
                        s.dur = q ((0.6f + 2.2f * s.rng.uni()) * (1.0f + cur.chorus)); s.gap = 0.0f;
                        continue;
                    }
                    newPhrase (s, p);
                }
                // next syllable of the phrase
                if (s.repeatsLeft <= 0)
                {
                    s.motif = (s.motif + 1) % 3;
                    --s.motifLeft;
                    if (s.motifLeft <= 0) { s.resting = true; s.dur = q ((0.6f + 2.2f * s.rng.uni()) * (1.0f + cur.chorus)); s.gap = 0.0f; continue; }
                    s.repeatsLeft = s.motifs[(size_t) s.motif].repeats;
                }
                const auto& sy = s.motifs[(size_t) s.motif];
                s.type = sy.type; s.dur = q (sy.dur); s.p0 = sy.p0; s.p1 = sy.p1; s.rate = sy.rate; s.depth = sy.depth;
                s.gap = q (sy.type == 5 ? 0.004f : 0.03f + 0.05f * s.rng.uni());
                --s.repeatsLeft;
                s.resting = false;
            }
            // value now
            if (s.resting || s.t > s.dur) { s.gate += (0.0f - s.gate) * 0.5f; continue; }
            const float x = s.t / juce::jmax (1e-4f, s.dur);
            const float edge = juce::jlimit (0.0f, 1.0f, juce::jmin (s.t, s.dur - s.t) / 0.006f);
            float semis = s.p0, gate = edge;
            const float range = cur.songRange;
            switch (s.type)
            {
                case 1: semis = s.p0 + (s.p1 - s.p0) * x * x; break;                                      // chirp up / down
                case 2: semis = s.p0 + s.depth * std::sin (6.2831853f * s.rate * s.t / rate); break;      // trill
                case 3: gate *= 0.55f + 0.45f * std::sin (6.2831853f * s.rate * 5.0f * s.t / rate); break; // buzz
                case 4: semis = s.p0 + (s.p1 - s.p0) * x; gate *= 1.0f - 0.6f * x; break;                  // slur
                case 5: gate = x < 0.5f ? 1.0f : 0.0f; break;                                              // click
                default: break;                                                                             // whistle
            }
            s.semis = juce::jlimit (-range * 1.5f - 12.0f, range * 1.5f + 12.0f, semis * range / 7.0f);
            s.gate = gate;
        }
    }

    void newPhrase (Singer& s, const Params& p)
    {
        // syllable kinds: 0 whistle, 1 chirp, 2 trill, 3 buzz, 4 slur, 5 click
        static const float w[6][6] = {
            { 1.0f, 1.0f, 1.0f, 0.4f, 0.7f, 0.4f },   // mixed
            { 1.2f, 0.6f, 1.4f, 0.2f, 0.8f, 0.9f },   // nightingale: repeated notes, trills, clicks
            { 0.3f, 0.3f, 2.5f, 0.2f, 0.2f, 0.2f },   // trills
            { 2.5f, 0.3f, 0.2f, 0.0f, 1.2f, 0.0f },   // whistles
            { 0.4f, 2.5f, 0.3f, 0.1f, 0.5f, 0.3f },   // chirps
            { 0.0f, 0.2f, 0.8f, 2.5f, 0.0f, 1.5f } }; // insects
        const auto& ww = w[juce::jlimit (0, 5, p.songStyle)];
        auto pick = [&] ()
        {
            float tot = 0.0f; for (float x : ww) tot += x;
            float r = s.rng.uni() * tot;
            for (int k = 0; k < 6; ++k) { r -= ww[k]; if (r <= 0.0f) return k; }
            return 0;
        };
        for (auto& sy : s.motifs)
        {
            sy.type = pick();
            const float a = s.rng.bi() * 7.0f, b = s.rng.bi() * 7.0f;
            sy.p0 = a; sy.p1 = b;
            sy.rate = 12.0f + 24.0f * s.rng.uni();
            sy.depth = 0.5f + 2.5f * s.rng.uni();
            switch (sy.type)
            {
                case 1:  sy.dur = 0.03f + 0.12f * s.rng.uni(); sy.repeats = 2 + (int) (s.rng.uni() * 5); break;
                case 2:  sy.dur = 0.25f + 0.8f * s.rng.uni();  sy.repeats = 1; break;
                case 3:  sy.dur = 0.12f + 0.5f * s.rng.uni();  sy.repeats = 1 + (int) (s.rng.uni() * 3); break;
                case 4:  sy.dur = 0.15f + 0.35f * s.rng.uni(); sy.repeats = 1 + (int) (s.rng.uni() * 2); break;
                case 5:  sy.dur = 0.012f + 0.02f * s.rng.uni(); sy.repeats = 4 + (int) (s.rng.uni() * 8); break;
                default: sy.dur = 0.08f + 0.35f * s.rng.uni(); sy.repeats = 1 + (int) (s.rng.uni() * 4); break;
            }
        }
        s.motif = 0;
        s.motifLeft = 2 + (int) (s.rng.uni() * 3);
        s.repeatsLeft = s.motifs[0].repeats;
        s.resting = false;
    }

    //--------------------------------------------------------------------------
    void updateLife (const Params& p, float dt, int maxV)
    {
        if (cur.life <= 0.0f) return;
        lifePhase += dt * cur.lifeRate;
        if (lifePhase < 1.0f) return;
        lifePhase -= std::floor (lifePhase);
        const int n = kPartials / maxV;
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

        const float agitation = swarm + cur.wander * L * 0.8f;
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
        const float r = std::sqrt (pt.x * pt.x + pt.y * pt.y + pt.z * pt.z);
        const int band = juce::jlimit (0, kFlocks - 1, (int) pt.bandSm);
        if (p.output == kPerChannelChoice)
        {
            if (band < nOut) tg[band] = 1.0f;
        }
        else
        {
            Spatial::Place pl;
            pl.az = juce::radiansToDegrees (std::atan2 (pt.x, pt.y));
            pl.el = juce::radiansToDegrees (std::atan2 (pt.z, std::sqrt (pt.x * pt.x + pt.y * pt.y)));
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
        if (! pt.placed)
        {
            for (int c = 0; c < kMaxOut; ++c) { pt.g[c] = tg[c]; pt.dg[c] = 0.0f; }
            pt.placed = true;
        }
        else
            for (int c = 0; c < kMaxOut; ++c) pt.dg[c] = (tg[c] - pt.g[c]) / (float) kControl;
    }

    //--------------------------------------------------------------------------
    void render (juce::AudioBuffer<float>& io, int start, int len)
    {
        float tmp[kControl];
        float* out[kMaxOut] {};
        for (int c = 0; c < nOut; ++c) out[c] = io.getWritePointer (c, start);
        const float* tab = sine.data();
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
    }

    //--------------------------------------------------------------------------
    double sr = 48000.0;
    std::array<float, kSineSize + 1> sine {};
    std::array<Partial, kPartials> parts;
    std::array<Voice, kVoices> voices;
    std::array<Singer, kFlocks> singers;
    std::array<int, kPartials> perm {};
    std::array<uint8_t, kPartials> cells {};
    std::vector<int> heldOrder;
    Glide cur;
    Rng lfoRng, lifeRng;
    std::array<float, kLfos> lfoPh {}, lfoPrev {}, lfoNext {};

    juce::SpinLock modelLock;
    std::unique_ptr<SpectralModel> model;
    const SpectralModel* activeModel = nullptr;
    LiveAnalyser live;

    Spatial::Format format;
    int publishCount = 0;
    int nOut = 2, lfeCh = -1, lastOutput = -1, lastSeed = 1, tickCounter = 0, lastNote = -1;
    bool lastFront = false, lastCentre = true, lastLfe = false, snapNext = true;
    uint32_t voiceClock = 0;
    double playhead = 0.0;
    float lastPosition = -1.0f, orbitAngle = 0.0f, lifePhase = 0.0f;
    float bend = 0.0f, modWheel = 0.0f, pressure = 0.0f;
    float lfeZ1 = 0.0f, lfeZ2 = 0.0f, limGain = 1.0f, peakOut = 0.0f;
};

} // namespace bulbul
