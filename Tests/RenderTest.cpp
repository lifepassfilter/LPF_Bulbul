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

// A plucked-string phrase (Karplus-Strong), standing in for a guitar recording.
juce::AudioBuffer<float> guitarPhrase (double sr, double seconds)
{
    const int len = (int) (sr * seconds);
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    juce::Random r (11);
    static const int notes[] = { 40, 47, 52, 55, 59, 64, 59, 55, 45, 52, 57, 60, 64, 69, 64, 60 };
    const double step = 0.55;
    for (int k = 0; k * step < seconds - 1.0; ++k)
    {
        const double hz = 440.0 * std::pow (2.0, (notes[k % 16] - 69) / 12.0);
        const int period = juce::jmax (2, (int) (sr / hz));
        std::vector<float> line ((size_t) period);
        for (auto& v : line) v = r.nextFloat() * 2.0f - 1.0f;
        const int start = (int) (k * step * sr);
        float prev = 0.0f;
        for (int i = 0; start + i < len && i < (int) (sr * 3.0); ++i)
        {
            const size_t idx = (size_t) (i % period);
            const float cur = line[idx];
            line[idx] = 0.996f * 0.5f * (cur + prev);
            prev = cur;
            const float v = cur * 0.25f;
            b.addSample (0, start + i, v);
            b.addSample (1, start + i, v * 0.9f);
        }
    }
    return b;
}

struct Result { float peak = 0; std::vector<double> rms; bool finite = true; };

// Renders, with an optional per-block hook (automation, MIDI) and an optional input signal.
Result render (BulbulProcessor& p, double seconds, int channels,
               std::function<void (int block, juce::MidiBuffer&)> hook = nullptr,
               juce::AudioBuffer<float>* keep = nullptr, const juce::AudioBuffer<float>* input = nullptr)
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
        if (input != nullptr)
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < kBlock; ++i)
                {
                    const int s = b * kBlock + i;
                    buf.setSample (c, i, s < input->getNumSamples() ? input->getSample (juce::jmin (c, input->getNumChannels() - 1), s) : 0.0f);
                }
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
    p->setPlayConfigDetails (2, outChannels, kRate, kBlock);
    p->prepareToPlay (kRate, kBlock);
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
int renderDemos (const juce::File& dir)
{
    dir.createDirectory();
    const auto guitar = guitarPhrase (kRate, 26.0);
    writeWav (dir.getChildFile ("00_source_guitar_phrase.wav"), guitar);

    struct Demo { const char* file; const char* sound; double seconds; std::function<void (BulbulProcessor&, int, juce::MidiBuffer&)> hook; bool useGuitar = false; float inputMix = 0.0f; };
    const int B = blocksFor (1.0);
    // slow chords: (block, notes)
    auto chords = [B] (BulbulProcessor&, int b, juce::MidiBuffer& m, std::vector<std::vector<int>> seq, double every)
    {
        const int len = (int) (every * B);
        if (b % len != 0) return;
        const int k = b / len;
        if (k > 0) for (int n : seq[(size_t) ((k - 1) % seq.size())]) note (m, n, false);
        for (int n : seq[(size_t) (k % seq.size())]) note (m, n, true);
    };
    const std::vector<std::vector<int>> prog { { 48, 55, 64 }, { 45, 52, 60 }, { 41, 48, 57 }, { 43, 50, 59 } };

    std::vector<Demo> demos {
        { "01_leash_strict_to_feral.wav", "Dawn Organ", 36.0, [&] (BulbulProcessor& p, int b, juce::MidiBuffer& m)
            {
                if (b == 0) { setP (p, "drone", 0); setP (p, "voices", 3); setP (p, "release", 2.5f); setP (p, "partials", 40); setP (p, "spread", 1.0f); }
                chords (p, b, m, prog, 6.0);
                setP (p, "leash", juce::jlimit (0.0f, 1.0f, (float) b / (float) (B * 30)));
            } },
        { "02_nightingale.wav", "Nightingale", 28.0, nullptr },
        { "03_dawn_chorus.wav", "Dawn Chorus", 30.0, nullptr },
        { "04_syrinx_regimes_sweep.wav", "Two Throats", 40.0, [&] (BulbulProcessor& p, int b, juce::MidiBuffer&)
            { setP (p, "syrinx", juce::jlimit (0.0f, 1.0f, (float) b / (float) (B * 36))); } },
        { "05_pentatonic_rain.wav", "Pentatonic Rain", 28.0, nullptr },
        { "06_feral_swarm.wav", "Feral Swarm", 26.0, nullptr },
        { "07_rule_110.wav", "Rule 110", 24.0, nullptr },
        { "08_doppler_flock.wav", "Doppler Flock", 26.0, nullptr },
        { "09_tempered_bells.wav", "Tempered Bells", 30.0, [&] (BulbulProcessor& p, int b, juce::MidiBuffer& m)
            {
                if (b == 0) setP (p, "drone", 0);
                static const int mel[] = { 72, 76, 79, 74, 77, 81, 72, 67, 69, 76, 84, 79 };
                const int len = (int) (2.2 * B);
                if (b % len == 0) { const int k = b / len; note (m, mel[k % 12], true, 0.9f); note (m, mel[k % 12] - 12, true, 0.6f); }
            } },
        { "10_sample_ghost_guitar.wav", "Sample Ghost", 26.0, nullptr, true },
        { "11_sample_leash_guitar.wav", "Sample Leash", 26.0, [&] (BulbulProcessor& p, int b, juce::MidiBuffer&)
            { setP (p, "leash", juce::jlimit (0.0f, 1.0f, 0.2f + 0.8f * (float) b / (float) (B * 22))); }, true },
        { "12_niche_seeker_with_guitar.wav", "Niche Seeker", 26.0, nullptr, false, 0.6f },
        { "13_crushed_mirror.wav", "Crushed Mirror", 24.0, nullptr },
        { "14_folded_light.wav", "Folded Light", 30.0, nullptr },
        { "15_chaotic_corvid.wav", "Chaotic Corvid", 24.0, nullptr },
    };

    for (auto& d : demos)
    {
        auto p = fresh (2);
        const int idx = p->findFactory (d.sound);
        if (idx < 0) { std::cout << "  missing sound " << d.sound << std::endl; ++failures; continue; }
        p->chooseFactory (idx);
        setP (*p, "droneNote", 48);
        if (d.useGuitar) p->loadSampleBuffer (guitar, kRate, "guitar phrase");
        const bool feedInput = d.inputMix > 0.0f || juce::String (d.sound).startsWith ("Niche");
        juce::AudioBuffer<float> out;
        BulbulProcessor& pr = *p;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto r = render (pr, d.seconds, 2, [&] (int b, juce::MidiBuffer& m) { if (d.hook) d.hook (pr, b, m); }, &out, feedInput ? &guitar : nullptr);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        normalise (out, d.inputMix > 0.0f ? 0.6f : 0.8f);
        if (d.inputMix > 0.0f)
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < out.getNumSamples() && i < guitar.getNumSamples(); ++i)
                    out.addSample (c, i, guitar.getSample (c, i) * d.inputMix);
        writeWav (dir.getChildFile (d.file), out);
        std::cout << "  " << d.file << "  peak " << r.peak << "  cpu " << juce::String (100.0 * ms / (d.seconds * 1000.0), 1) << " %" << std::endl;
        check (r.finite && r.peak > 1.0e-3f, juce::String ("demo sounds: ") + d.file);
    }
    return failures;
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

    const auto guitar = guitarPhrase (44100.0, 6.0);

    std::cout << "Output formats" << std::endl;
    for (int o = 0; o < bulbul::kNumOutputChoices; ++o)
    {
        const int ch = bulbul::outputChannels (o);
        auto p = fresh (bulbul::kMaxOut);
        p->chooseFactory (p->findFactory ("Slow Vortex"));
        setP (*p, "output", (float) o);
        auto r = render (*p, 2.0, bulbul::kMaxOut);
        int beyond = 0; for (int c = ch; c < bulbul::kMaxOut; ++c) if (r.rms[(size_t) c] > 1.0e-6) ++beyond;
        check (r.finite && r.peak < 1.0f && sounding (r) >= juce::jmin (ch, 2) && beyond == 0,
               bulbul::outputNames()[o] + ": " + juce::String (sounding (r)) + " of " + juce::String (ch) + " ch sound, peak " + juce::String (r.peak, 3));
    }

    std::cout << "Factory sounds" << std::endl;
    {
        auto p = fresh (2);
        p->loadSampleBuffer (guitar, 44100.0, "guitar");
        for (int i = 0; i < p->numFactorySounds(); ++i)
        {
            p->chooseFactory (i);
            const bool needsInput = (int) p->getParam ("source") == bulbul::SrcLive || (int) p->getParam ("nicheMode") != bulbul::NicheOff;
            auto r = render (*p, 3.0, 2, nullptr, nullptr, needsInput ? &guitar : nullptr);
            check (r.finite && r.peak < 1.0f && r.peak > 1.0e-3f, p->factoryCell (i).name + ": peak " + juce::String (r.peak, 3));
        }
    }

    std::cout << "Determinism" << std::endl;
    {
        juce::AudioBuffer<float> a, b;
        for (auto* out : { &a, &b })
        {
            auto p = fresh (2);
            p->chooseFactory (p->findFactory ("Feral Swarm"));
            setP (*p, "song", 0.5f);
            render (*p, 3.0, 2, nullptr, out);
        }
        float diff = 0.0f;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) diff = juce::jmax (diff, std::abs (a.getSample (c, i) - b.getSample (c, i)));
        check (diff < 1.0e-6f, "same settings and seed give the same sound (max diff " + juce::String (diff) + ")");

        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Feral Swarm"));
        setP (*p, "song", 0.5f);
        p->mutate();
        juce::AudioBuffer<float> c;
        render (*p, 3.0, 2, nullptr, &c);
        float d2 = 0.0f;
        for (int i = 0; i < a.getNumSamples(); ++i) d2 = juce::jmax (d2, std::abs (a.getSample (0, i) - c.getSample (0, i)));
        check (d2 > 1.0e-3f, "Mutate (a new seed) changes the wild behaviour");
    }

    std::cout << "Notes" << std::endl;
    {
        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Dawn Organ"));
        setP (*p, "drone", 0); setP (*p, "release", 0.2f);
        auto r = render (*p, 2.0, 2, [] (int b, juce::MidiBuffer& m) { if (b == 5) note (m, 60, true); if (b == 100) note (m, 60, false); });
        auto r2 = render (*p, 1.0, 2);
        check (r.peak > 0.01f && r2.peak < 1.0e-4f, "a note sounds, then rests after its release");
        auto r3 = render (*p, 1.0, 2, [] (int b, juce::MidiBuffer& m) { if (b == 0) for (int n = 48; n < 60; ++n) note (m, n, true); });
        check (r3.finite && r3.peak < 1.0f, "twelve notes at once (voice stealing) stay safe");
    }

    std::cout << "Extremes" << std::endl;
    {
        auto p = fresh (bulbul::kMaxOut);
        p->loadSampleBuffer (guitar, 44100.0, "guitar");
        for (int pass = 0; pass < 3; ++pass)
        {
            for (auto* prm : p->getParameters())
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
                {
                    const auto id = rp->getParameterID();
                    if (id == "out" || id == "padX" || id == "padY" || id == "attack" || id == "release") continue;
                    rp->setValueNotifyingHost (pass == 0 ? 1.0f : pass == 1 ? 0.0f : (float) ((id.hashCode() & 0xff) / 255.0));
                }
            auto r = render (*p, 2.0, bulbul::kMaxOut, [] (int b, juce::MidiBuffer& m) { if (b == 1) { note (m, 30, true); note (m, 100, true); } }, nullptr, &guitar);
            check (r.finite && r.peak < 1.0f, "every setting at " + juce::String (pass == 0 ? "maximum" : pass == 1 ? "minimum" : "random") + ": peak " + juce::String (r.peak, 3));
        }
    }

    std::cout << "Leash" << std::endl;
    {
        // strict: the series stays exactly harmonic (no partial moves)
        auto p = fresh (2);
        p->chooseFactory (p->findFactory ("Dawn Organ"));
        render (*p, 1.0, 2);
        float maxDev = 0.0f;
        for (int j = 0; j < 24; ++j)
        {
            const float f = p->engine.viewFreq[(size_t) j].load();
            const float f0 = p->engine.viewFreq[0].load();
            if (f0 > 0) maxDev = juce::jmax (maxDev, std::abs (f / f0 - std::round (f / f0)));
        }
        check (maxDev < 0.01f, "Leash 0: partials stay on the harmonic series (deviation " + juce::String (maxDev, 4) + ")");
        setP (*p, "leash", 1.0f);
        render (*p, 3.0, 2);
        float dev2 = 0.0f;
        for (int j = 1; j < 24; ++j)
        {
            const float f = p->engine.viewFreq[(size_t) j].load(), f0 = p->engine.viewFreq[0].load();
            if (f0 > 0 && f > 0) dev2 = juce::jmax (dev2, std::abs (f / f0 - std::round (f / f0)));
        }
        check (dev2 > 0.05f, "Leash 100 %: partials leave the series (deviation " + juce::String (dev2, 3) + ")");
    }

    std::cout << "CPU (one core, 48 kHz)" << std::endl;
    for (auto [name, out] : { std::pair<const char*, int> { "Feral Swarm", 0 }, { "Dawn Chorus", 11 }, { "Feral Swarm", bulbul::kStemsChoice } })
    {
        auto p = fresh (bulbul::kMaxOut);
        p->chooseFactory (p->findFactory (name));
        setP (*p, "partials", 128); setP (*p, "voices", 1);
        setP (*p, "output", (float) out);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        render (*p, 5.0, bulbul::kMaxOut);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "  " << name << ", 128 partials, " << bulbul::outputNames()[out] << ": " << juce::String (ms / 50.0, 1) << " %" << std::endl;
    }

    std::cout << (failures == 0 ? "ALL OK" : juce::String (failures) + " FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
