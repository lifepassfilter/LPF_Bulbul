// Bulbul (Life Pass Filter) — spectral analysis: peaks of a short-time Fourier transform,
// followed from frame to frame into partial "tracks" (slots). Used offline for a loaded
// sample, and in real time for the live input (with the habitat bands for Niches).
// Original implementation. Header-only; depends on juce_dsp.
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace bulbul
{
constexpr int kSlots = 128;      // partial tracks
constexpr int kBands = 32;       // habitat bands (Niches), 40 Hz .. 16 kHz

inline float bandLowHz (int b) { return 40.0f * std::pow (400.0f, (float) b / (float) kBands); }
inline int   bandOf (float hz)
{
    if (hz <= 40.0f) return 0;
    const int b = (int) (std::log (hz / 40.0f) / std::log (400.0f) * (float) kBands);
    return juce::jlimit (0, kBands - 1, b);
}

struct Peak { float freq, amp; };

//==============================================================================
// Peak picking on a magnitude spectrum (bins 0..n/2), parabolic interpolation in dB.
inline void findPeaks (const float* mag, int half, double sr, int fftSize, float floorAmp,
                       std::vector<Peak>& out, int maxPeaks)
{
    out.clear();
    const double binHz = sr / fftSize;
    for (int k = 2; k < half - 2; ++k)
    {
        const float m = mag[k];
        if (m < floorAmp || m <= mag[k - 1] || m < mag[k + 1]) continue;
        const float a = 20.0f * std::log10 (mag[k - 1] + 1e-12f), b = 20.0f * std::log10 (m + 1e-12f),
                    c = 20.0f * std::log10 (mag[k + 1] + 1e-12f);
        const float den = a - 2.0f * b + c;
        const float d = std::abs (den) > 1e-9f ? juce::jlimit (-0.5f, 0.5f, 0.5f * (a - c) / den) : 0.0f;
        const float db = b - 0.25f * (a - c) * d;
        const float f = (float) ((k + d) * binHz);
        if (f < 25.0f || f > 18000.0f) continue;
        out.push_back ({ f, std::pow (10.0f, db / 20.0f) });
    }
    if ((int) out.size() > maxPeaks)
    {
        std::nth_element (out.begin(), out.begin() + maxPeaks, out.end(), [] (const Peak& x, const Peak& y) { return x.amp > y.amp; });
        out.resize ((size_t) maxPeaks);
    }
}

//==============================================================================
// Follows peaks from frame to frame. Strong peaks are matched first, so they keep the low slots.
struct Tracker
{
    struct Slot { float freq = 0, amp = 0; int silent = 99; bool matched = false; };
    std::array<Slot, kSlots> slots;

    void reset() { for (auto& s : slots) s = {}; }

    void update (std::vector<Peak>& peaks)
    {
        for (auto& s : slots) s.matched = false;
        std::sort (peaks.begin(), peaks.end(), [] (const Peak& a, const Peak& b) { return a.amp > b.amp; });
        for (auto& pk : peaks)
        {
            int best = -1; float bestD = 0.035f;
            for (int i = 0; i < kSlots; ++i)
            {
                auto& s = slots[(size_t) i];
                if (s.matched || s.silent > 2) continue;
                const float d = std::abs (std::log (pk.freq / s.freq));
                if (d < bestD) { bestD = d; best = i; }
            }
            if (best < 0)
                for (int i = 0; i < kSlots; ++i)
                    if (! slots[(size_t) i].matched && slots[(size_t) i].silent > 2) { best = i; break; }
            if (best < 0) continue;
            auto& s = slots[(size_t) best];
            s.freq = pk.freq; s.amp = pk.amp; s.silent = 0; s.matched = true;
        }
        for (auto& s : slots)
            if (! s.matched) { ++s.silent; s.amp *= 0.4f; if (s.silent > 2) s.amp = 0.0f; }
    }
};

//==============================================================================
// A whole sample, analysed: frames x slots of (frequency, amplitude).
struct SpectralModel
{
    int frames = 0;
    double hopSeconds = 0.01;
    std::vector<float> freq, amp;          // frames * kSlots
    std::array<int, kSlots> rank {};       // slots by total energy, strongest first
    float rootHz = 261.63f;                // a guess at the sample's pitch
    float seconds = 0.0f;
    std::vector<float> energy, centroid;   // per frame, for the display

    const float* f (int frame) const { return freq.data() + (size_t) frame * kSlots; }
    const float* a (int frame) const { return amp.data()  + (size_t) frame * kSlots; }
};

inline std::unique_ptr<SpectralModel> analyse (const juce::AudioBuffer<float>& data, double sr, double maxSeconds = 300.0)
{
    auto m = std::make_unique<SpectralModel>();
    const int len = juce::jmin (data.getNumSamples(), (int) (maxSeconds * sr));
    const int order = sr > 60000.0 ? 13 : 12;
    const int n = 1 << order, half = n / 2;
    const int hop = n / 8;
    juce::dsp::FFT fft (order);
    std::vector<float> win ((size_t) n), buf ((size_t) n * 2), mag ((size_t) half + 1);
    float wsum = 0.0f;
    for (int i = 0; i < n; ++i) { win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) n); wsum += win[(size_t) i]; }
    const float norm = 2.0f / wsum;

    m->hopSeconds = hop / sr;
    m->seconds = (float) (len / sr);
    m->frames = juce::jmax (1, len / hop);
    m->freq.assign ((size_t) m->frames * kSlots, 0.0f);
    m->amp.assign ((size_t) m->frames * kSlots, 0.0f);
    m->energy.assign ((size_t) m->frames, 0.0f);
    m->centroid.assign ((size_t) m->frames, 0.0f);

    Tracker tr;
    std::vector<Peak> peaks;
    std::array<double, kSlots> total {};
    const int nch = data.getNumChannels();
    float maxRms = 1e-9f;
    std::vector<float> lowF;    // lowest strong peak per frame, for the root guess

    for (int fr = 0; fr < m->frames; ++fr)
    {
        const int start = fr * hop - n / 2;
        std::fill (buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < n; ++i)
        {
            const int s = start + i;
            if (s < 0 || s >= len) continue;
            float v = 0.0f;
            for (int c = 0; c < nch; ++c) v += data.getSample (c, s);
            buf[(size_t) i] = v / (float) juce::jmax (1, nch) * win[(size_t) i];
        }
        fft.performFrequencyOnlyForwardTransform (buf.data(), true);
        float mx = 0.0f;
        for (int k = 0; k <= half; ++k) { mag[(size_t) k] = buf[(size_t) k] * norm; mx = juce::jmax (mx, mag[(size_t) k]); }
        findPeaks (mag.data(), half, sr, n, juce::jmax (1.0e-5f, mx * 0.0015f), peaks, 96);

        if (! peaks.empty())
        {
            float strongest = 0.0f, lowest = 1e9f;
            for (auto& p : peaks) strongest = juce::jmax (strongest, p.amp);
            for (auto& p : peaks) if (p.amp > strongest * 0.25f) lowest = juce::jmin (lowest, p.freq);
            if (lowest < 1e8f && strongest > 1e-3f) lowF.push_back (lowest);
        }

        tr.update (peaks);
        float e = 0.0f, cw = 0.0f;
        for (int s = 0; s < kSlots; ++s)
        {
            const auto& sl = tr.slots[(size_t) s];
            m->freq[(size_t) fr * kSlots + (size_t) s] = sl.freq;
            m->amp[(size_t) fr * kSlots + (size_t) s] = sl.amp;
            e += sl.amp * sl.amp;
            cw += sl.amp * sl.freq;
            total[(size_t) s] += sl.amp * sl.amp;
        }
        const float rms = std::sqrt (e);
        maxRms = juce::jmax (maxRms, rms);
        m->energy[(size_t) fr] = rms;
        float asum = 0.0f;
        for (int s = 0; s < kSlots; ++s) asum += tr.slots[(size_t) s].amp;
        m->centroid[(size_t) fr] = asum > 1e-9f ? cw / asum : 0.0f;
    }

    // loudest moment at 1
    const float g = 1.0f / maxRms;
    for (auto& v : m->amp) v *= g;
    for (auto& v : m->energy) v *= g;

    std::array<int, kSlots> idx {};
    for (int i = 0; i < kSlots; ++i) idx[(size_t) i] = i;
    std::stable_sort (idx.begin(), idx.end(), [&total] (int x, int y) { return total[(size_t) x] > total[(size_t) y]; });
    m->rank = idx;

    if (! lowF.empty())
    {
        std::nth_element (lowF.begin(), lowF.begin() + (long) lowF.size() / 2, lowF.end());
        m->rootHz = lowF[lowF.size() / 2];
    }
    return m;
}

//==============================================================================
// Real-time analysis of the input: partial tracks (Live source) and habitat bands (Niches).
class LiveAnalyser
{
public:
    static constexpr int order = 11, n = 1 << order, half = n / 2, hop = n / 4;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        fifo.assign ((size_t) n, 0.0f);
        buf.assign ((size_t) n * 2, 0.0f);
        mag.assign ((size_t) half + 1, 0.0f);
        win.resize ((size_t) n);
        float wsum = 0.0f;
        for (int i = 0; i < n; ++i) { win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) n); wsum += win[(size_t) i]; }
        norm = 2.0f / wsum;
        pos = 0; sinceHop = 0;
        tracker.reset();
        bands.fill (-120.0f);
        level = 0.0f;
    }

    // returns true when a new analysis frame is ready
    bool push (float x)
    {
        fifo[(size_t) pos] = x;
        pos = (pos + 1) % n;
        if (++sinceHop < hop) return false;
        sinceHop = 0;
        for (int i = 0; i < n; ++i) buf[(size_t) i] = fifo[(size_t) ((pos + i) % n)] * win[(size_t) i];
        std::fill (buf.begin() + n, buf.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform (buf.data(), true);
        float mx = 0.0f;
        for (int k = 0; k <= half; ++k) { mag[(size_t) k] = buf[(size_t) k] * norm; mx = juce::jmax (mx, mag[(size_t) k]); }

        // habitat bands, in dB, fast up and slow down
        std::array<float, kBands> e {};
        const double binHz = sr / n;
        for (int k = 1; k <= half; ++k) { const int b = bandOf ((float) (k * binHz)); e[(size_t) b] += mag[(size_t) k] * mag[(size_t) k]; }
        float tot = 0.0f;
        for (int b = 0; b < kBands; ++b)
        {
            tot += e[(size_t) b];
            const float db = 10.0f * std::log10 (e[(size_t) b] + 1e-12f);
            auto& v = bands[(size_t) b];
            v = db > v ? db : v + (db - v) * 0.12f;
        }
        const float lv = 10.0f * std::log10 (tot + 1e-12f);
        level = lv > level ? lv : level + (lv - level) * 0.12f;

        findPeaks (mag.data(), half, sr, n, juce::jmax (2.0e-5f, mx * 0.003f), peaks, 64);
        tracker.update (peaks);
        return true;
    }

    Tracker tracker;
    std::array<float, kBands> bands {};    // dB
    float level = -120.0f;                 // dB

private:
    double sr = 48000.0;
    juce::dsp::FFT fft { order };
    std::vector<float> fifo, buf, mag, win;
    std::vector<Peak> peaks;
    float norm = 1.0f;
    int pos = 0, sinceHop = 0;
};

} // namespace bulbul
