// Bulbul — offline render test: every factory sound, every output format, MIDI gating,
// determinism, extremes, and a rough CPU figure. Exits non-zero on failure.
// With "--demos <folder>" it renders the listening demos (stereo WAV) instead.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include <iostream>
#include <functional>
#include <algorithm>

namespace
{
int failures = 0;
void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "  ok   " : "  FAIL ") << what << std::endl;
    if (! ok) ++failures;
}

constexpr double kRate = 48000.0;
constexpr int kBlock = 256;

struct Result { float peak = 0; std::vector<double> rms; bool finite = true; };

// Renders, with an optional per-block hook (automation, MIDI) and an optional input signal.
Result render (BulbulProcessor& p, double seconds, int channels,
               std::function<void (int block, juce::MidiBuffer&)> hook = nullptr,
               juce::AudioBuffer<float>* keep = nullptr)
{
    const int blocks = (int) (seconds * kRate / kBlock);
    const int width = juce::jmax (channels, 2);
    juce::AudioBuffer<float> buf (width, kBlock);
    Result r; r.rms.assign ((size_t) channels, 0.0);
    if (keep) keep->setSize (channels, blocks * kBlock);
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        if (hook) hook (b, midi);
        buf.clear();
        p.processBlock (buf, midi);
        for (int c = 0; c < channels; ++c)
        {
            const float* d = buf.getReadPointer (c);
            for (int i = 0; i < kBlock; ++i)
            {
                if (! std::isfinite (d[i])) r.finite = false;
                r.peak = juce::jmax (r.peak, std::abs (d[i]));
                r.rms[(size_t) c] += (double) d[i] * d[i];
            }
            if (keep) keep->copyFrom (c, b * kBlock, buf, c, 0, kBlock);
        }
    }
    for (auto& v : r.rms) v = std::sqrt (v / juce::jmax (1, blocks * kBlock));
    return r;
}

int sounding (const Result& r, double thr = 1.0e-4) { int n = 0; for (auto v : r.rms) if (v > thr) ++n; return n; }
void setP (BulbulProcessor& p, const juce::String& id, float v) { p.setParam (id, v, false); }

std::unique_ptr<BulbulProcessor> fresh (int outChannels = 2)
{
    auto p = std::make_unique<BulbulProcessor>();
    p->setPlayConfigDetails (0, outChannels, kRate, kBlock);
    p->prepareToPlay (kRate, kBlock);
    p->forceFreeClock = true;
    return p;
}

bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& b)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    auto os = f.createOutputStream();
    if (os == nullptr) return false;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), kRate, (unsigned) b.getNumChannels(), 24, {}, 0));
    if (w == nullptr) return false;
    os.release();
    return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

void normalise (juce::AudioBuffer<float>& b, float target = 0.8f)
{
    const float pk = b.getMagnitude (0, b.getNumSamples());
    if (pk > 1.0e-6f) b.applyGain (target / pk);
    // short fades
    const int f = (int) (kRate * 0.05);
    b.applyGainRamp (0, f, 0.0f, 1.0f);
    b.applyGainRamp (b.getNumSamples() - f * 4, f * 4, 1.0f, 0.0f);
}

int blocksFor (double sec) { return (int) (sec * kRate / kBlock); }
void note (juce::MidiBuffer& m, int n, bool on, float vel = 0.8f)
{
    if (on) m.addEvent (juce::MidiMessage::noteOn (1, n, vel), 0);
    else    m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
}

//==============================================================================
struct Demo { const char* file; const char* sound; double seconds; std::function<void (BulbulProcessor&, int)> hook; };

int renderDemos (const juce::File& dir, const juce::String& only = {})
{
    dir.createDirectory();
    const int B = blocksFor (1.0);
    std::vector<Demo> demos {
        { "01_morning_glass.wav", "Morning Glass", 40.0, nullptr },
        { "02_dawn_chorus_stagger_low_first.wav", "Dawn Chorus", 64.0, nullptr },
        { "03_very_slow_light_release_infinite.wav", "Very Slow Light", 90.0, [B] (BulbulProcessor& p, int b) { if (b == 0) p.setParam ("density", 0.04f, false); } },
        { "04_infinite_organ.wav", "Infinite Organ", 60.0, nullptr },
        { "05_turing_dorian_lock.wav", "Turing Dorian", 32.0, [B] (BulbulProcessor& p, int b) { p.setParam ("lock", b < B * 12 ? 0.2f : 1.0f, false); } },
        { "06_locked_bells.wav", "Locked Bells", 32.0, nullptr },
        { "07_19edo_rain.wav", "19-EDO Rain", 30.0, nullptr },
        { "08_bohlen_pierce_ice.wav", "Bohlen-Pierce Ice", 40.0, nullptr },
        { "09_maqam_rast.wav", "Maqam Rast", 30.0, nullptr },
        { "10_harmonic_choir.wav", "Harmonic Choir", 45.0, nullptr },
        { "11_swell_of_insects.wav", "Swell of Insects", 40.0, nullptr },
        { "12_forest_call_and_reply.wav", "Forest Call and Reply", 35.0, nullptr },
        { "13_undertone_bells.wav", "Undertone Bells", 35.0, nullptr },
        { "14_doppler_flock.wav", "Doppler Flock", 35.0, nullptr },
        { "15_kumoi_mist.wav", "Kumoi Mist", 45.0, nullptr },
        { "20_breathing_marsh.wav", "Breathing Marsh", 60.0, nullptr },
        { "21_island_dawn_night_to_morning.wav", "Island Dawn", 90.0, nullptr },
        { "22_cricket_choir_in_d.wav", "Cricket Choir in D", 40.0, nullptr },
        { "23_frog_pond.wav", "Frog Pond", 45.0, nullptr },
        { "24_bird_garden.wav", "Bird Garden", 45.0, nullptr },
        { "25_strange_planet.wav", "Strange Planet", 60.0, nullptr },
        { "26_wind_chord.wav", "Wind Chord", 40.0, nullptr },
        { "27_cicada_noon.wav", "Cicada Noon", 40.0, nullptr },
        { "28_bird_seed_then_three_branches.wav", "Bird Garden", 40.0, [B] (BulbulProcessor& p, int b)
          {
              const int si = BulbulProcessor::speciesIndex (bulbul::FBirds, 0);
              if (b == 0)
              {
                  for (auto id : { "brd2_on", "brd3_on" }) p.setParam (id, 0.0f, false);
                  p.setParam ("brd1_count", 2.0f, false); p.setParam ("brd1_tempo", 0.8f, false); p.setParam ("hour", 8.0f, false);
                  p.growBranches (si, 0.9f);
              }
              if (b == B * 10) p.auditionBranch (si, 1);
              if (b == B * 20) p.auditionBranch (si, 4);
              if (b == B * 30) p.auditionBranch (si, 7);
          } },
    };
    if (only.isNotEmpty())
        demos.erase (std::remove_if (demos.begin(), demos.end(), [&only] (const Demo& d) { return ! juce::String (d.file).startsWith (only); }), demos.end());
    for (auto& d : demos)
    {
        auto p = fresh (2);
        const int idx = p->findFactory (d.sound);
        if (idx < 0) { std::cout << "  missing sound " << d.sound << std::endl; ++failures; continue; }
        p->chooseFactory (idx);
        if (juce::String (d.sound) == "Dawn Chorus") p->setParam ("cycle", 16.0f, false);   // a 32 s dawn at 2 s a bar
        juce::AudioBuffer<float> out;
        BulbulProcessor& pr = *p;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto r = render (pr, d.seconds, 2, [&] (int b, juce::MidiBuffer&) { if (d.hook) d.hook (pr, b); }, &out);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        normalise (out, 0.8f);
        writeWav (dir.getChildFile (d.file), out);
        std::cout << "  " << d.file << "  peak " << r.peak << "  cpu " << juce::String (100.0 * ms / (d.seconds * 1000.0), 1) << " %" << std::endl;
        check (r.finite && r.peak > 1.0e-3f, juce::String ("demo sounds: ") + d.file);
    }
    return failures;
}

// Note-ons per MIDI channel (the creatures send on channel + 1 + family)
std::array<int, 17> notesByChannel (BulbulProcessor& p, double seconds, std::vector<std::pair<int, int>>* notes = nullptr)
{
    std::array<int, 17> n {};
    const int blocks = (int) (seconds * kRate / kBlock);
    juce::AudioBuffer<float> buf (2, kBlock);
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        buf.clear();
        p.processBlock (buf, midi);
        for (const auto m : midi)
            if (m.getMessage().isNoteOn())
            {
                ++n[(size_t) m.getMessage().getChannel()];
                if (notes) notes->push_back ({ m.getMessage().getChannel(), m.getMessage().getNoteNumber() });
            }
    }
    return n;
}

float correlation (const juce::AudioBuffer<float>& b)
{
    double xy = 0, xx = 0, yy = 0;
    for (int i = 0; i < b.getNumSamples(); ++i) { const double x = b.getSample (0, i), y = b.getSample (1, i); xy += x * y; xx += x * x; yy += y * y; }
    return (float) (xy / std::sqrt (juce::jmax (1.0e-20, xx * yy)));
}

int countNoteOns (BulbulProcessor& p, double seconds, std::vector<int>* notes = nullptr)
{
    int count = 0;
    const int blocks = (int) (seconds * kRate / kBlock);
    juce::AudioBuffer<float> buf (2, kBlock);
    for (int b = 0; b < blocks; ++b)
    {
        juce::MidiBuffer midi;
        buf.clear();
        p.processBlock (buf, midi);
        for (const auto m : midi) if (m.getMessage().isNoteOn()) { ++count; if (notes) notes->push_back (m.getMessage().getNoteNumber()); }
    }
    return count;
}
} // namespace

//==============================================================================
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc >= 2 && juce::String (argv[1]) == "--levels")
    {
        // each layer of each habitat alone: peak and RMS (for balancing the factory sounds)
        for (auto name : { "Breathing Marsh", "Island Dawn", "Cricket Choir in D", "Frog Pond", "Bird Garden", "Strange Planet", "Wind Chord", "Cicada Noon" })
        {
            juce::String line (name); line << ":";
            for (int solo = 0; solo <= 4; ++solo)
            {
                auto p = fresh (2);
                p->chooseFactory (p->findFactory (name));
                setP (*p, "dayFollow", 0.0f);
                setP (*p, "solo", (float) solo);
                auto r = render (*p, 30.0, 2);
                line << "  " << bulbul::soloNames()[solo] << " " << juce::String (r.peak, 2) << "/" << juce::String (juce::Decibels::gainToDecibels ((float) r.rms[0]), 0) << "dB";
            }
            std::cout << line << std::endl;
        }
        return 0;
    }
    if (argc >= 3 && juce::String (argv[1]) == "--demos")
    {
        const int f = renderDemos (juce::File (juce::String (argv[2])), argc >= 4 ? juce::String (argv[3]) : juce::String());
        std::cout << (f == 0 ? "DEMOS OK" : "DEMOS FAILED") << std::endl;
        return f == 0 ? 0 : 1;
    }

    std::cout << "Output formats" << std::endl;
    for (int o = 0; o < bulbul::kNumOutputChoices; ++o)
    {
        const int ch = bulbul::outputChannels (o);
        auto p = fresh (bulbul::kMaxOut);
        p->chooseFactory (p->findFactory ("Spectral Vortex"));
        setP (*p, "density", 4.0f); setP (*p, "attack", 0.05f);
        setP (*p, "output", (float) o);
        auto r = render (*p, 3.0, bulbul::kMaxOut);
        int beyond = 0; for (int c = ch; c < bulbul::kMaxOut; ++c) if (r.rms[(size_t) c] > 1.0e-6) ++beyond;
        check (r.finite && r.peak < 1.0f && sounding (r) >= juce::jmin (ch, 2) && beyond == 0,
               bulbul::outputNames()[o] + ": " + juce::String (sounding (r)) + " of " + juce::String (ch) + " ch sound, peak " + juce::String (r.peak, 3));
    }

    std::cout << "Factory sounds" << std::endl;
    {
        auto p = fresh (2);
        for (int i = 0; i < p->numFactorySounds(); ++i)
        {
            p->chooseFactory (i);
            auto r = render (*p, 6.0, 2);
            check (r.finite && r.peak < 1.0f && r.peak > 1.0e-3f, p->factoryCell (i).name + ": peak " + juce::String (r.peak, 3));
        }
    }

    std::cout << "Clock and density" << std::endl;
    {
        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Morning Glass"));
        setP (*p, "clock", (float) bulbul::ClockFree); setP (*p, "density", 5.0f); setP (*p, "turns", 0.0f); setP (*p, "burst", 0.0f);
        const int n = countNoteOns (*p, 20.0);
        check (n > 70 && n < 130, "Free at 5 / s: " + juce::String (n) + " events in 20 s (about 100)");
        setP (*p, "density", 0.001f); setP (*p, "startNote", 0.0f);
        auto q = fresh (2);
        q->chooseFactory (q->findFactory ("Morning Glass"));
        setP (*q, "clock", (float) bulbul::ClockFree); setP (*q, "density", 0.001f);
        const int m = countNoteOns (*q, 20.0);
        check (m <= 2, "Free at 1 every 17 min: " + juce::String (m) + " event(s) in 20 s, the first from Start with a note");
        auto s = fresh (2);
        s->chooseFactory (s->findFactory ("Turing Dorian"));
        setP (*s, "density", 30.0f); setP (*s, "grid", 1.0f); setP (*s, "lock", 0.0f);
        const int k = countNoteOns (*s, 10.0);
        check (k >= 75 && k <= 82, "Sync, 1/16 at 120 BPM, full density: " + juce::String (k) + " events in 10 s (80 steps)");
    }

    std::cout << "Lock" << std::endl;
    {
        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Turing Dorian"));
        setP (*p, "density", 30.0f); setP (*p, "lock", 1.0f); setP (*p, "steps", 1.0f);   // 8 steps, always fires
        std::vector<int> notes;
        countNoteOns (*p, 12.0, &notes);
        bool loops = notes.size() > 40;
        for (size_t i = 16; i + 8 < notes.size(); ++i) if (notes[i] != notes[i + 8]) loops = false;
        check (loops, "Lock 100 %, 8 steps: the notes repeat every 8 events");
        auto q = fresh (2);
        q->chooseFactory (q->findFactory ("Turing Dorian"));
        setP (*q, "density", 30.0f); setP (*q, "lock", 0.0f);
        std::vector<int> n2; countNoteOns (*q, 12.0, &n2);
        int same = 0; for (size_t i = 16; i + 8 < n2.size(); ++i) if (n2[i] == n2[i + 8]) ++same;
        check (same < (int) n2.size() / 2, "Lock 0 %: no fixed loop (" + juce::String (same) + " repeats)");
    }

    std::cout << "Scales" << std::endl;
    {
        int bad = 0;
        for (int sc = 0; sc < (int) bulbul::scales().size(); ++sc)
        {
            auto p = fresh (2);
            p->chooseFactory (p->findFactory ("Turing Dorian"));
            setP (*p, "scale", (float) sc); setP (*p, "density", 20.0f); setP (*p, "detune", 0.0f); setP (*p, "octaves", 0.0f);
            auto r = render (*p, 2.0, 2);
            if (! r.finite || r.peak <= 1.0e-3f || r.peak >= 1.0f) { ++bad; std::cout << "    " << bulbul::scales()[(size_t) sc].name << " peak " << r.peak << std::endl; }
        }
        check (bad == 0, "every scale (" + juce::String ((int) bulbul::scales().size()) + ") sounds safely");
        // 12-TET scale notes stay in the scale (MIDI out): D Dorian has no C#, D#, F#, G#, A#
        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Turing Dorian"));
        setP (*p, "density", 30.0f); setP (*p, "detune", 0.0f); setP (*p, "octaves", 0.0f);
        std::vector<int> notes; countNoteOns (*p, 8.0, &notes);
        int out = 0; for (int nn : notes) { const int pc = nn % 12; if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10) ++out; }
        check (! notes.empty() && out == 0, "D Dorian: " + juce::String ((int) notes.size()) + " notes, " + juce::String (out) + " outside the scale");
        setP (*p, "invert", 1.0f);
        std::vector<int> inv; countNoteOns (*p, 8.0, &inv);
        int inside = 0; for (int nn : inv) { const int pc = nn % 12; if (! (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10)) ++inside; }
        check (! inv.empty() && inside == 0, "Invert: " + juce::String ((int) inv.size()) + " notes, all outside D Dorian");
    }

    std::cout << "Envelope" << std::endl;
    {
        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Morning Glass"));
        setP (*p, "clock", (float) bulbul::ClockFree); setP (*p, "density", 0.001f);
        setP (*p, "attack", 0.01f); setP (*p, "hold", 0.2f); setP (*p, "release", bulbul::kReleaseInfinite); setP (*p, "envVary", 0.0f);
        render (*p, 1.0, 2);
        auto r = render (*p, 20.0, 2);
        check (r.rms[0] > 1.0e-3, "Release infinite: the first note still sounds 20 s later");
        setP (*p, "release", 0.2f);
        auto q = fresh (2);
        q->chooseFactory (q->findFactory ("Morning Glass"));
        setP (*q, "clock", (float) bulbul::ClockFree); setP (*q, "density", 0.001f);
        setP (*q, "attack", 0.01f); setP (*q, "hold", 0.2f); setP (*q, "release", 0.2f); setP (*q, "envVary", 0.0f);
        render (*q, 2.0, 2);
        auto r2 = render (*q, 1.0, 2);
        check (r2.peak < 1.0e-4f, "Release 0.2 s: silence after the note");
        auto v = fresh (2);
        v->chooseFactory (v->findFactory ("Morning Glass"));
        setP (*v, "clock", (float) bulbul::ClockFree); setP (*v, "density", 20.0f); setP (*v, "voices", 4.0f);
        setP (*v, "release", bulbul::kReleaseInfinite); setP (*v, "stealFade", 0.1f);
        auto r3 = render (*v, 4.0, 2);
        check (r3.finite && r3.peak < 1.0f && v->engine.viewVoices.load() <= 5, "Voices 4, infinite release, 20 / s: at most 4 voices plus one fading (" + juce::String (v->engine.viewVoices.load()) + ")");
    }

    std::cout << "Determinism" << std::endl;
    {
        juce::AudioBuffer<float> a, b;
        for (auto* out : { &a, &b })
        {
            auto p = fresh (2);
            p->chooseFactory (p->findFactory ("Dawn Chorus"));
            render (*p, 4.0, 2, nullptr, out);
        }
        float diff = 0.0f;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) diff = juce::jmax (diff, std::abs (a.getSample (c, i) - b.getSample (c, i)));
        check (diff < 1.0e-6f, "same settings and seed give the same sound (max diff " + juce::String (diff) + ")");
        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Dawn Chorus"));
        p->mutate();
        juce::AudioBuffer<float> c;
        render (*p, 4.0, 2, nullptr, &c);
        float d2 = 0.0f;
        for (int i = 0; i < a.getNumSamples(); ++i) d2 = juce::jmax (d2, std::abs (a.getSample (0, i) - c.getSample (0, i)));
        check (d2 > 1.0e-3f, "New seed changes the draws");
    }

    std::cout << "Extremes" << std::endl;
    {
        auto p = fresh (bulbul::kMaxOut);
        for (int pass = 0; pass < 3; ++pass)
        {
            for (auto* prm : p->getParameters())
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
                {
                    const auto id = rp->getParameterID();
                    if (id == "out" || id == "padX" || id == "padY" || id == "solo") continue;
                    rp->setValueNotifyingHost (pass == 0 ? 1.0f : pass == 1 ? 0.0f : (float) ((id.hashCode() & 0xff) / 255.0));
                }
            auto r = render (*p, 3.0, bulbul::kMaxOut);
            check (r.finite && r.peak < 1.0f, "every setting at " + juce::String (pass == 0 ? "maximum" : pass == 1 ? "minimum" : "random") + ": peak " + juce::String (r.peak, 3));
        }
    }

    std::cout << "Habitats" << std::endl;
    {
        using namespace bulbul;
        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Island Dawn"));
        setP (*p, "dayFollow", 0.0f); setP (*p, "hour", 6.2f);
        const auto n = notesByChannel (*p, 30.0);
        check (n[2] > 5 && n[3] > 2 && n[4] > 2, "Island Dawn at 06:12: insects " + juce::String (n[2]) + ", frogs " + juce::String (n[3]) + ", birds " + juce::String (n[4]) + " calls in 30 s");
        // the hour wakes and sends to sleep
        auto day = fresh (2);
        day->chooseFactory (day->findFactory ("Island Dawn"));
        setP (*day, "dayFollow", 0.0f); setP (*day, "hour", 13.0f);
        const auto nd = notesByChannel (*day, 30.0);
        auto night = fresh (2);
        night->chooseFactory (night->findFactory ("Island Dawn"));
        setP (*night, "dayFollow", 0.0f); setP (*night, "hour", 1.0f);
        const auto nn = notesByChannel (*night, 30.0);
        check (nd[3] < nn[3] / 3 + 1 && nn[4] < nd[4] / 3 + 1, "the hour: frogs at 13:00 " + juce::String (nd[3]) + " vs 01:00 " + juce::String (nn[3])
                                                                + "; birds at 01:00 " + juce::String (nn[4]) + " vs 13:00 " + juce::String (nd[4]));
        // temperature
        auto cold = fresh (2), warm = fresh (2);
        for (auto* q : { cold.get(), warm.get() })
        {
            q->chooseFactory (q->findFactory ("Cricket Choir in D"));
            setP (*q, "temp", q == cold.get() ? 10.0f : 34.0f);
        }
        const int c1 = notesByChannel (*cold, 20.0)[2], c2 = notesByChannel (*warm, 20.0)[2];
        check (c2 > c1 * 1.6, "temperature: crickets call " + juce::String (c1) + " times at 10 degrees, " + juce::String (c2) + " at 34");
        // solo and family switches
        auto s = fresh (2);
        s->chooseFactory (s->findFactory ("Breathing Marsh"));
        setP (*s, "solo", (float) SoloAtmosphere); setP (*s, "atmOn", 0.0f);
        render (*s, 1.0, 2);
        auto rs = render (*s, 4.0, 2);
        check (rs.peak < 1.0e-4f, "Solo atmosphere with the atmosphere off: silence (peak " + juce::String (rs.peak, 5) + ")");
        setP (*s, "solo", (float) SoloInsects);
        auto ri = render (*s, 6.0, 2);
        check (ri.peak > 1.0e-3f && ri.finite, "Solo insects: the insects alone (peak " + juce::String (ri.peak, 3) + ")");
        // Tuned: frogs' and birds' calls land on D Dorian
        auto t = fresh (2);
        t->chooseFactory (t->findFactory ("Island Dawn"));
        setP (*t, "dayFollow", 0.0f); setP (*t, "hour", 6.0f);
        std::vector<std::pair<int, int>> notes;
        notesByChannel (*t, 25.0, &notes);
        int out = 0, total = 0;
        for (auto [ch, nn2] : notes) if (ch == 3 || ch == 4) { ++total; const int pc = nn2 % 12; if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10) ++out; }
        check (total > 5 && out == 0, "Tuned 100 %: " + juce::String (total) + " frog and bird calls, " + juce::String (out) + " outside D Dorian");
        // Decorrelate: the two sides of the atmosphere differ
        juce::AudioBuffer<float> wa, wb;
        for (int pass = 0; pass < 2; ++pass)
        {
            auto w = fresh (2);
            w->chooseFactory (w->findFactory ("Wind Chord"));
            setP (*w, "decor", pass == 0 ? 1.0f : 0.0f); setP (*w, "placeBy", (float) PlaceVoice); setP (*w, "spread", 0.0f);
            render (*w, 3.0, 2);
            render (*w, 6.0, 2, nullptr, pass == 0 ? &wa : &wb);
        }
        const float ca = correlation (wa), cb = correlation (wb);
        check (ca < cb - 0.5f && ca > -0.2f && cb > 0.9f, "Decorrelate: left/right correlation " + juce::String (ca, 2) + " (100 %) vs " + juce::String (cb, 2) + " (0 %)");
        // Noise bands stay safe at every width, Focus and Breath
        bool safe = true;
        for (float nz : { 0.0f, 0.3f, 1.0f })
            for (float br : { 0.0f, 3.0f })
            {
                auto w = fresh (2);
                w->chooseFactory (w->findFactory ("Wind Chord"));
                setP (*w, "noise", nz); setP (*w, "breath", br); setP (*w, "focus", br); setP (*w, "density", 4.0f);
                auto r = render (*w, 3.0, 2);
                if (! r.finite || r.peak >= 1.0f || r.peak < 1.0e-3f) safe = false;
            }
        check (safe, "noise bands: every width, Focus and Breath sound safely");
        // branches: eight mutations, locked genes never move
        auto b = fresh (2);
        b->chooseFactory (b->findFactory ("Bird Garden"));
        const int si = BulbulProcessor::speciesIndex (FBirds, 0);
        b->setGeneLocked (si, "size", true);
        const float size0 = b->getParam ("brd1_size");
        b->growBranches (si, 1.0f);
        int differ = 0; bool lockHeld = true;
        for (int k = 0; k < 8; ++k)
        {
            if (b->branches[(size_t) si][(size_t) k] != b->seedSound[(size_t) si]) ++differ;
            if (std::abs (b->branches[(size_t) si][(size_t) k]["brd1_size"] - size0) > 1.0e-6f) lockHeld = false;
        }
        b->auditionBranch (si, 7);
        const bool heard = std::abs (b->getParam ("brd1_tempo") - b->seedSound[(size_t) si]["brd1_tempo"]) > 1.0e-6f
                         || (int) b->getParam ("brd1_seed") != (int) b->seedSound[(size_t) si]["brd1_seed"];
        b->backToSeed (si);
        const bool back = std::abs (b->getParam ("brd1_tempo") - b->seedSound[(size_t) si]["brd1_tempo"]) < 1.0e-4f;
        check (differ == 8 && lockHeld && heard && back, "branches: " + juce::String (differ) + " of 8 differ from the seed, locked Size held, audition and back to the seed work");
        check (latinName (FBirds, 2201) == latinName (FBirds, 2201) && latinName (FBirds, 2201) != latinName (FBirds, 2202),
               "names: " + latinName (FBirds, 2201) + ", " + latinName (FInsects, 31) + ", " + latinName (FFrogs, 404));
        // determinism with creatures
        juce::AudioBuffer<float> d1, d2;
        for (auto* o : { &d1, &d2 })
        {
            auto q = fresh (2);
            q->chooseFactory (q->findFactory ("Island Dawn"));
            render (*q, 5.0, 2, nullptr, o);
        }
        float diff = 0.0f;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < d1.getNumSamples(); ++i) diff = juce::jmax (diff, std::abs (d1.getSample (c, i) - d2.getSample (c, i)));
        check (diff < 1.0e-6f, "creatures: same settings and seed give the same sound (max diff " + juce::String (diff) + ")");
    }

    std::cout << "CPU (one core, 48 kHz)" << std::endl;
    for (int out : { 0, 11, bulbul::kStemsChoice })
    {
        // the worst case: every species present with 8 individuals, quick and complex, and a noisy atmosphere of 16 voices
        auto p = fresh (bulbul::kMaxOut);
        p->chooseFactory (p->findFactory ("Island Dawn"));
        setP (*p, "dayFollow", 0.0f); setP (*p, "hour", 6.0f);
        for (int si = 0; si < bulbul::kSpecies; ++si)
        {
            const int f = si / bulbul::kSlots, sl = si % bulbul::kSlots;
            setP (*p, bulbul::speciesID (f, sl, "on"), 1.0f); setP (*p, bulbul::speciesID (f, sl, "count"), 8.0f);
            setP (*p, bulbul::speciesID (f, sl, "tempo"), 1.0f); setP (*p, bulbul::speciesID (f, sl, "complex"), 1.0f);
            setP (*p, bulbul::speciesID (f, sl, "kind"), (float) (si % 4));
        }
        setP (*p, "partials", 128); setP (*p, "voices", 16); setP (*p, "density", 20.0f); setP (*p, "release", 10.0f); setP (*p, "noise", 0.6f);
        setP (*p, "output", (float) out);
        render (*p, 2.0, bulbul::kMaxOut);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto r = render (*p, 5.0, bulbul::kMaxOut);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "  72 creatures + 16 noisy voices, " << bulbul::outputNames()[out] << ": " << juce::String (ms / 50.0, 1) << " %  (peak " << juce::String (r.peak, 2) << ")" << std::endl;
        check (r.finite && r.peak < 1.0f, "worst case stays safe");
    }
    for (auto [name, out] : { std::pair<const char*, int> { "Island Dawn", 0 }, { "Breathing Marsh", 11 } })
    {
        auto p = fresh (bulbul::kMaxOut);
        p->chooseFactory (p->findFactory (name));
        setP (*p, "output", (float) out);
        render (*p, 2.0, bulbul::kMaxOut);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        render (*p, 5.0, bulbul::kMaxOut);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "  " << name << ", " << bulbul::outputNames()[out] << ": " << juce::String (ms / 50.0, 1) << " %" << std::endl;
    }
    std::cout << "CPU, v0.2 sounds" << std::endl;
    for (auto [name, out] : { std::pair<const char*, int> { "Swell of Insects", 0 }, { "Spectral Vortex", 11 }, { "Swell of Insects", bulbul::kStemsChoice } })
    {
        auto p = fresh (bulbul::kMaxOut);
        p->chooseFactory (p->findFactory (name));
        setP (*p, "partials", 128); setP (*p, "voices", 16); setP (*p, "density", 20.0f); setP (*p, "release", 10.0f);
        setP (*p, "output", (float) out);
        render (*p, 2.0, bulbul::kMaxOut);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        render (*p, 5.0, bulbul::kMaxOut);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "  " << name << ", 16 voices x 7 partials (pool of 128), " << bulbul::outputNames()[out] << ": " << juce::String (ms / 50.0, 1) << " %" << std::endl;
    }

    std::cout << (failures == 0 ? "ALL OK" : juce::String (failures) + " FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
