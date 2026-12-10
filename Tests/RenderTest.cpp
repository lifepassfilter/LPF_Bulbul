// Bulbul — offline render test: every factory sound, every output format, MIDI gating,
// determinism, extremes, and a rough CPU figure. Exits non-zero on failure.
// With "--demos <folder>" it renders the listening demos (stereo WAV) instead.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include <iostream>
#include <functional>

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

int renderDemos (const juce::File& dir)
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
    };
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
    if (argc >= 3 && juce::String (argv[1]) == "--demos")
    {
        const int f = renderDemos (juce::File (juce::String (argv[2])));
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
                    if (id == "out" || id == "padX" || id == "padY") continue;
                    rp->setValueNotifyingHost (pass == 0 ? 1.0f : pass == 1 ? 0.0f : (float) ((id.hashCode() & 0xff) / 255.0));
                }
            auto r = render (*p, 3.0, bulbul::kMaxOut);
            check (r.finite && r.peak < 1.0f, "every setting at " + juce::String (pass == 0 ? "maximum" : pass == 1 ? "minimum" : "random") + ": peak " + juce::String (r.peak, 3));
        }
    }

    std::cout << "CPU (one core, 48 kHz)" << std::endl;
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
