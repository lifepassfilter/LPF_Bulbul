// Bulbul (Life Pass Filter) — the creatures. Included inside bulbul::Engine.
// Each species is turned into a call model (carrier, band, pulses, phrases, rhythm); each of its
// individuals has its own place, its own timing and its own voice: a narrow band of noise
// following a pitch contour (insects, birds) or a pulsed harmonic voice with a formant (frogs).
// Calls are scheduled at control rate; the sound is made sample by sample. Original implementation.

public:
    // Display state for the creatures
    std::array<std::atomic<float>, kIndiv> viewIndAz, viewIndEl, viewIndDist, viewIndAmp;
    std::array<std::atomic<int>, kIndiv>   viewIndFam;          // -1: nobody there
    struct CallEntry { std::atomic<float> t0, t1, hz; std::atomic<int> fam; };
    std::array<CallEntry, kCallLog> calls;
    std::atomic<int>   callHead { 0 }, viewIndivs { 0 };
    std::array<std::atomic<int>, kFamilies> viewCalling;
    std::array<std::atomic<float>, kFamilies> viewActivity;
    std::atomic<float> viewHour { 5.5f };

private:
    struct Syllable { int shape = 0; float d = 0.1f, r1 = 1, r2 = 1, sub = 20, vib = 30; };
    struct Model
    {
        bool on = false;
        int fam = 0, kind = 0, count = 0, social = 0, pulses = 1, songLen = 4, nSyl = 3, seed = 1;
        float fc = 3000, f0 = 200, formant = 1200, bw = 20, pulseRate = 30, duty = 0.5f, callDur = 0.2f, period = 1.0f;
        float jitter = 0.2f, shapeExp = 1.0f, fmDepth = 0.0f, amRate = 0.0f, harm2 = 0.1f, noiseMix = 0.1f;
        float speed = 1.0f, gain = 0.3f, tuned = 0, repeat = 0.3f, gap = 0.05f, base = 2000, span = 1.5f, quackDur = 0.1f;
        float dist = 0.5f, hourShift = 0.0f;
        std::array<Syllable, kSyllables> syl {};
    };
    struct Indiv
    {
        bool calling = false;
        float t = 0, dur = 0, wait = -1;
        // voice
        uint32_t ph = 0, phF = 0, amPh = 0;
        float inc = 0, dInc = 0, incF = 0, amInc = 0, amp = 0, dAmp = 0, bwA = 0, I = 0, Q = 0, IF = 0, QF = 0, lp = 0, lpA = 0.5f;
        uint32_t nr = 1;
        Rng rng;
        float carrier = 1000, f0 = 200;
        std::array<float, 12> w {};
        int nH = 1;
        // song
        int cur = 0, left = 0; float sylT = 0, gapLeft = 0, f1 = 1000, f2 = 1000;
        // place
        float az0 = 0, el0 = 0, d = 0.5f, drift = 0, x = 0, y = 1, z = 0;
        float g[kMaxOut] {}, dg[kMaxOut] {};
        bool placed = false;
        int band = 0, midiNote = -1, midiCh = 1, logIdx = -1, family = 0;
        uint32_t key = 0;
    };
    std::array<Model, kSpecies> models;
    std::array<Indiv, kIndiv> ind;
    std::array<float, kSpecies> syncPh {};
    float hourNow = 5.5f;
    int creaturePublish = 0;

    void resetCreatures()
    {
        for (auto& i : ind) { i = Indiv(); }
        for (auto& v : viewIndFam) v.store (-1);
        for (auto& v : viewIndAmp) v.store (0.0f);
        for (auto& v : viewCalling) v.store (0);
        for (auto& v : viewActivity) v.store (0.0f);
        for (auto& c : calls) { c.t0.store (-1.0f); c.t1.store (-1.0f); c.hz.store (0.0f); c.fam.store (0); }
        for (auto& s : syncPh) s = 0.0f;
    }

    //--------------------------------------------------------------------------
    // From the genes to a call model
    Model buildModel (const SpeciesP& s, int fam, const Params& p) const
    {
        Model m;
        m.on = s.on && s.count > 0;
        m.fam = fam; m.kind = juce::jlimit (0, 3, s.kind); m.count = juce::jlimit (0, kMaxIndiv, s.count); m.social = s.social; m.seed = s.seed;
        const float strange = juce::jlimit (0.0f, 1.0f, cur.famStrange[fam]);
        const float sT = 1.0f + 3.0f * strange, sP = std::pow (2.0f, -2.2f * strange), sB = 1.0f + 4.0f * strange;
        const float q10 = fam == FBirds ? 1.4f : 2.0f;
        m.speed = std::pow (q10, (cur.temp - 22.0f) / 10.0f) / sT;
        m.tuned = juce::jlimit (0.0f, 1.0f, cur.famTuned[fam]);
        m.jitter = 0.55f * (1.0f - s.regular);
        m.dist = s.dist;
        m.hourShift = (hash01 (s.seed, fam, 313) * 2.0f - 1.0f) * 1.2f;
        const float lvl = (s.levelDb <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (s.levelDb))
                        * (cur.famLevel[fam] <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (cur.famLevel[fam]));
        const bool heard = p.famOn[fam] && (p.solo == SoloNone || p.solo == SoloInsects + fam);
        static const float base[] = { 0.12f, 0.15f, 0.15f };
        m.gain = heard ? base[fam] * lvl : 0.0f;
        const float tempo = s.tempo, cx = s.complexity;

        if (fam == FInsects)
        {
            m.fc = 2000.0f * std::pow (2.0f, (1.0f - s.size) * 2.2f) * sP;
            m.bw = (6.0f + m.fc * 0.05f * (1.0f - s.purity) * (1.0f - s.purity)) * sB;
            m.pulseRate = 10.0f + 60.0f * s.g1;
            m.duty = 0.2f + 0.6f * s.g2;
            m.shapeExp = 0.4f + 2.6f * (1.0f - s.temper);
            m.fmDepth = 0.08f * s.temper;
            m.harm2 = 0.08f + 0.2f * s.temper;
            switch (m.kind)
            {
                case 1: m.callDur = 0.5f + 5.5f * cx; m.period = 0.3f + 4.0f * (1.0f - tempo); break;                                   // trill
                case 2: m.callDur = 1.2f + 5.0f * cx; m.amRate = 70.0f + 230.0f * s.g1; m.period = 0.6f + 5.0f * (1.0f - tempo);       // buzz
                        m.bw = m.bw * 3.0f + 150.0f; break;
                case 3: m.pulses = 1 + (int) std::lround (cx * 2.0f); m.pulseRate *= 0.6f; m.duty = 0.12f;                               // tick
                        m.callDur = (float) m.pulses / m.pulseRate; m.period = 0.08f + 2.0f * (1.0f - tempo); m.jitter = juce::jmin (0.9f, m.jitter + 0.3f); break;
                default: m.pulses = 1 + (int) std::lround (cx * 7.0f); m.callDur = (float) m.pulses / m.pulseRate;                       // chirp
                         m.period = 0.12f + 2.2f * std::pow (1.0f - tempo, 1.5f); break;
            }
        }
        else if (fam == FFrogs)
        {
            m.f0 = 85.0f * std::pow (2.0f, (1.0f - s.size) * 2.7f) * sP;
            m.formant = (450.0f + 2200.0f * s.g1) * std::sqrt (sP);
            m.pulseRate = 8.0f + 62.0f * s.g2;
            m.noiseMix = 0.45f * (1.0f - s.purity);
            m.shapeExp = 0.6f + 3.0f * (1.0f - s.temper);
            m.bw = 150.0f * sB;
            switch (m.kind)
            {
                case 1: m.fc = (700.0f + 2200.0f * (1.0f - s.size)) * sP; m.callDur = 0.05f + 0.3f * cx;                                  // whistle
                        m.period = 0.5f + 3.5f * (1.0f - tempo); m.bw = (2.0f + 30.0f * (1.0f - s.purity)) * sB; break;
                case 2: m.pulses = 2 + (int) std::lround (cx * 8.0f); m.quackDur = 0.1f;                                                  // quack
                        m.callDur = (float) m.pulses / (2.0f + 6.0f * s.g2); m.period = 1.0f + 5.0f * (1.0f - tempo); break;
                case 3: m.callDur = 0.8f + 6.0f * cx; m.period = 0.5f + 5.0f * (1.0f - tempo); break;                                      // purr
                default: m.pulses = 3 + (int) std::lround (cx * 24.0f); m.callDur = (float) m.pulses / m.pulseRate;                         // croak
                         m.period = 0.4f + 4.0f * (1.0f - tempo); break;
            }
        }
        else
        {
            m.base = 1300.0f * std::pow (2.0f, (1.0f - s.size) * 2.0f) * sP;
            m.span = 1.15f + 1.1f * cx;
            m.bw = (2.0f + 45.0f * (1.0f - s.purity) * (1.0f - s.purity)) * sB;
            m.harm2 = 0.05f + 0.3f * s.temper;
            m.shapeExp = 0.6f + 2.0f * (1.0f - s.temper);
            m.repeat = s.g1;
            m.songLen = 2 + (int) std::lround (s.g2 * 12.0f);
            m.gap = 0.015f + 0.09f * (1.0f - tempo);
            m.period = 0.8f + 9.0f * std::pow (1.0f - tempo, 1.3f);
            m.nSyl = juce::jlimit (1, kSyllables, 2 + (int) std::lround (cx * 5.0f));
            if (m.kind == 1) { m.repeat = juce::jmax (m.repeat, 0.9f); m.nSyl = juce::jmin (m.nSyl, 2); }
            if (m.kind == 2) { m.gap *= 0.3f; m.songLen = juce::jmin (24, m.songLen * 2); }
            if (m.kind == 3) { m.songLen = 1 + (int) std::lround (s.g2 * 2.0f); m.period *= 0.5f; }
            int allowed[6]; int na = 0;
            for (int b = 0; b < 6; ++b) if ((s.shapes >> b) & 1) allowed[na++] = b;
            if (na == 0) { for (int b = 0; b < 6; ++b) allowed[b] = b; na = 6; }
            for (int k = 0; k < kSyllables; ++k)
            {
                auto& y = m.syl[(size_t) k];
                auto h = [&] (int salt) { return hash01 (s.seed, k, 500 + salt); };
                y.shape = allowed[juce::jlimit (0, na - 1, (int) (h (1) * (float) na))];
                y.d = 0.05f + 0.28f * h (2);
                y.r1 = std::pow (m.span, h (3)); y.r2 = std::pow (m.span, h (4));
                y.sub = 10.0f + 22.0f * h (5); y.vib = 12.0f + 35.0f * h (6);
            }
        }
        return m;
    }

    float snapTo (float f, float tuned) const
    {
        if (tuned <= 0.001f) return f;
        const float t = nearestScaleHz (f);
        return std::exp (std::log (f) + (std::log (t) - std::log (f)) * tuned);
    }
    float uni (Indiv& i) { return i.rng.uni(); }
    float bi (Indiv& i)  { return i.rng.bi(); }

    //--------------------------------------------------------------------------
    void startCall (Indiv& iv, const Model& m, const Params& p, int pos, int fam)
    {
        iv.calling = true; iv.t = 0.0f;
        iv.dur = m.callDur * (1.0f + 0.25f * m.jitter * bi (iv));
        iv.amInc = 0.0f;
        float shown = 0.0f;
        if (fam == FInsects)
        {
            iv.carrier = snapTo (m.fc * (1.0f + 0.03f * bi (iv)), m.tuned);
            iv.bwA = 1.0f - std::exp (-juce::MathConstants<float>::pi * m.bw / (float) sr);
            if (m.kind == 2) iv.amInc = (float) ((double) m.amRate * (1.0f + 0.1f * bi (iv)) / sr * 4294967296.0);
            shown = iv.carrier;
        }
        else if (fam == FFrogs)
        {
            if (m.kind == 1)
            {
                iv.f0 = snapTo (m.fc * (1.0f + 0.03f * bi (iv)), m.tuned);
                iv.nH = 1; iv.w[0] = 1.0f;
            }
            else
            {
                iv.f0 = snapTo (m.f0 * (1.0f + 0.04f * bi (iv)), m.tuned);
                float sum = 0.0f; iv.nH = 0;
                for (int h = 1; h <= 12; ++h)
                {
                    if ((float) h * iv.f0 > 9000.0f) break;
                    const float x = ((float) h * iv.f0 - m.formant) / (0.5f * m.formant);
                    const float wv = std::exp (-0.5f * x * x) + (h == 1 ? 0.25f : 0.0f);
                    iv.w[(size_t) (h - 1)] = wv; sum += wv * wv; iv.nH = h;
                }
                const float nrm = 1.0f / std::sqrt (juce::jmax (1.0e-6f, sum));
                for (int h = 0; h < iv.nH; ++h) iv.w[(size_t) h] *= nrm;
            }
            iv.incF = (float) ((double) m.formant / sr * 4294967296.0);
            iv.bwA = 1.0f - std::exp (-juce::MathConstants<float>::pi * m.bw / (float) sr);
            shown = iv.f0;
        }
        else
        {
            iv.left = juce::jmax (1, m.songLen + (int) std::lround (bi (iv) * 1.4f));
            iv.cur = (int) (uni (iv) * (float) m.nSyl) % m.nSyl;
            iv.gapLeft = 0.0f; iv.sylT = 0.0f;
            const auto& y = m.syl[(size_t) iv.cur];
            iv.f1 = snapTo (m.base * y.r1, m.tuned); iv.f2 = snapTo (m.base * y.r2, m.tuned);
            iv.bwA = 1.0f - std::exp (-juce::MathConstants<float>::pi * m.bw / (float) sr);
            iv.dur = 0.0f;
            shown = iv.f1;
        }
        iv.band = juce::jlimit (0, kFlocks - 1, (int) bandFromHz (shown));
        if (p.midiOut)
        {
            iv.midiCh = ((p.midiChannel - 1 + 1 + fam) % 16) + 1;
            iv.midiNote = juce::jlimit (0, 127, (int) std::lround (69.0f + 12.0f * std::log2 (juce::jmax (8.0f, shown) / 440.0f)));
            sendMidi (juce::MidiMessage::noteOn (iv.midiCh, iv.midiNote, (juce::uint8) 90), pos);
        }
        const int h = (callHead.load() + 1) % kCallLog;
        auto& e = calls[(size_t) h];
        e.t0.store ((float) time); e.t1.store (-1.0f); e.hz.store (shown); e.fam.store (fam);
        iv.logIdx = h;
        callHead.store (h);
    }

    void endCall (Indiv& iv, const Model& m, int pos)
    {
        iv.calling = false;
        iv.wait = m.period * (1.0f + m.jitter * bi (iv) * 0.9f);
        if (iv.midiNote >= 0) sendMidi (juce::MidiMessage::noteOff (iv.midiCh, iv.midiNote), pos);
        iv.midiNote = -1;
        if (iv.logIdx >= 0) calls[(size_t) iv.logIdx].t1.store ((float) time);
        iv.logIdx = -1;
    }

    // The sound target for this control tick: pitch and level
    void callTargets (Indiv& iv, const Model& m, int fam, float dtL, float& fOut, float& gOut, int pos)
    {
        iv.t += dtL;
        float f = iv.carrier, gate = 0.0f;
        auto env = [] (float x, float a, float r) { return juce::jlimit (0.0f, 1.0f, x / a) * juce::jlimit (0.0f, 1.0f, (1.0f - x) / r); };
        if (fam == FInsects)
        {
            if (m.kind == 2)
            {
                const float x = iv.t / juce::jmax (0.05f, iv.dur);
                gate = juce::jlimit (0.0f, 1.0f, x / 0.6f); gate *= gate;
                gate *= juce::jlimit (0.0f, 1.0f, (iv.dur - iv.t) / 0.03f);
            }
            else
            {
                const float pp = 1.0f / m.pulseRate;
                const int k = (int) (iv.t / pp);
                const bool inRange = m.kind == 1 || k < m.pulses;
                const float frac = (iv.t - (float) k * pp) / pp;
                if (inRange && frac < m.duty) gate = std::pow (std::sin (juce::MathConstants<float>::pi * frac / m.duty), m.shapeExp);
                if (m.kind == 1) gate *= juce::jmin (1.0f, 0.25f + 0.25f * (float) k) * juce::jlimit (0.0f, 1.0f, (iv.dur - iv.t) / 0.05f);
                f = iv.carrier * (1.0f - m.fmDepth * frac);
            }
            if (iv.t >= iv.dur) { endCall (iv, m, pos); gate = 0.0f; }
        }
        else if (fam == FFrogs)
        {
            f = iv.f0;
            const float x = iv.t / juce::jmax (0.02f, iv.dur);
            if (m.kind == 1) gate = env (x, 0.2f, 0.4f);
            else if (m.kind == 2)
            {
                const float spacing = iv.dur / (float) juce::jmax (1, m.pulses);
                const int q = (int) (iv.t / spacing);
                const float y = (iv.t - (float) q * spacing) / m.quackDur;
                if (y < 1.0f && q < m.pulses) { gate = env (y, 0.08f, 0.5f); f = iv.f0 * (1.08f - 0.18f * y); }
            }
            else
            {
                const float ph = iv.t * m.pulseRate;
                gate = std::pow (0.5f - 0.5f * std::cos (6.2831853f * ph), m.shapeExp) * env (x, m.kind == 3 ? 0.3f : 0.1f, 0.3f);
            }
            if (iv.t >= iv.dur) { endCall (iv, m, pos); gate = 0.0f; }
        }
        else
        {
            f = iv.inc > 0.0f ? (float) ((double) iv.inc * sr / 4294967296.0) : iv.f1;
            if (iv.gapLeft > 0.0f)
            {
                iv.gapLeft -= dtL;
                gate = 0.0f;
                if (iv.gapLeft <= 0.0f)
                {
                    if (uni (iv) > m.repeat) iv.cur = (int) (uni (iv) * (float) m.nSyl) % m.nSyl;
                    const auto& y = m.syl[(size_t) iv.cur];
                    iv.f1 = snapTo (m.base * y.r1, m.tuned); iv.f2 = snapTo (m.base * y.r2, m.tuned);
                    iv.sylT = 0.0f;
                }
            }
            else
            {
                const auto& y = m.syl[(size_t) iv.cur];
                iv.sylT += dtL;
                const float x = iv.sylT / y.d;
                if (x >= 1.0f)
                {
                    if (--iv.left <= 0) { endCall (iv, m, pos); gate = 0.0f; }
                    else iv.gapLeft = m.gap * (0.7f + 0.6f * uni (iv));
                }
                else
                {
                    const float a = iv.f1, b = iv.f2;
                    switch (y.shape)
                    {
                        case 1: f = a * std::pow (b * 1.4f / a, x); break;                                                    // up
                        case 2: f = b * 1.4f * std::pow (a / (b * 1.4f), x); break;                                           // down
                        case 3: f = a * std::pow (b * 1.3f / a, 1.0f - std::abs (2.0f * x - 1.0f)); break;                    // chevron
                        case 4: f = (std::fmod (x * y.d * y.sub, 1.0f) < 0.5f) ? a : b; break;                                // trill
                        case 5: f = a * std::pow (2.0f, 0.12f * std::sin (6.2831853f * y.vib * x * y.d)); break;              // warble
                        default: f = a; break;                                                                                 // flat
                    }
                    gate = std::pow (env (x, 0.12f, 0.3f), m.shapeExp * 0.6f);
                    if (y.shape == 4) gate *= 0.4f + 0.6f * std::abs (std::sin (juce::MathConstants<float>::pi * x * y.d * y.sub));
                }
            }
        }
        fOut = f; gOut = gate;
    }

    //--------------------------------------------------------------------------
    void creaturesTick (const Params& p, float dt, int pos)
    {
        // the hour: fixed, or running with the project
        if (p.dayFollow)
        {
            const double bpm = p.bpm > 1.0 ? p.bpm : 120.0;
            const double secs = p.hasHostClock && p.playing ? (blockPpq + (time - blockStartTime) * bpm / 60.0) * 60.0 / bpm : freeTime;
            hourNow = hourWrap (p.hour + (float) (secs / (juce::jmax (0.1, (double) p.dayMinutes) * 60.0) * 24.0));
        }
        else hourNow = hourWrap (p.hour);
        viewHour.store (hourNow);

        const bool stereo = format.kind == Spatial::Kind::stereo || p.output == kStemsChoice || p.output == kPerChannelChoice;
        int calling[kFamilies] {}, present = 0;
        const bool publish = ++creaturePublish >= 8;
        if (publish) creaturePublish = 0;

        for (int si = 0; si < kSpecies; ++si)
        {
            const int fam = si / kSlots;
            models[(size_t) si] = buildModel (p.sp[(size_t) si], fam, p);
            const auto& m = models[(size_t) si];
            const float activity = m.on ? familyActivity (fam, hourNow + m.hourShift) : 0.0f;
            if (si % kSlots == 0) viewActivity[(size_t) fam].store (familyActivity (fam, hourNow));
            const float dtL = dt * m.speed;

            // Sync: the species keeps one pulse that its individuals follow
            bool syncFire = false;
            if (m.on && m.social == SocialSync)
            {
                syncPh[(size_t) si] += dtL / juce::jmax (0.05f, m.callDur + m.period);
                if (syncPh[(size_t) si] >= 1.0f) { syncPh[(size_t) si] -= std::floor (syncPh[(size_t) si]); syncFire = true; }
            }
            bool anyCalling = false;
            for (int k = 0; k < kMaxIndiv; ++k) if (ind[(size_t) (si * kMaxIndiv + k)].calling) anyCalling = true;

            for (int k = 0; k < kMaxIndiv; ++k)
            {
                auto& iv = ind[(size_t) (si * kMaxIndiv + k)];
                const bool exists = m.on && k < m.count;
                const uint32_t key = hash32 ((uint32_t) m.seed * 2654435761u + (uint32_t) k * 7919u + (uint32_t) lastSeed * 31u + (uint32_t) fam);
                if (exists && iv.key != key)
                {
                    // a new individual: its own place and timing
                    const bool wasCalling = iv.calling;
                    if (wasCalling) endCall (iv, m, pos);
                    iv.key = key;
                    iv.rng.s = key | 1u; iv.nr = hash32 (key + 5u) | 1u;
                    iv.family = fam;
                    iv.az0 = (uni (iv) * 2.0f - 1.0f) * 180.0f;
                    iv.el0 = fam == FBirds ? 10.0f + 45.0f * uni (iv) : fam == FFrogs ? -12.0f + 8.0f * uni (iv) : -5.0f + 30.0f * uni (iv);
                    iv.drift = uni (iv) * 6.28f;
                    iv.wait = uni (iv) * (m.period + m.callDur) + 0.05f;
                    iv.placed = false;
                }
                if (! exists)
                {
                    if (iv.calling) endCall (iv, m, pos);
                    iv.key = 0;
                    if (iv.amp > 0.0f || std::abs (iv.dAmp) > 0.0f) iv.dAmp = (0.0f - iv.amp) / (float) kControl;
                    if (publish) viewIndFam[(size_t) (si * kMaxIndiv + k)].store (-1);
                    continue;
                }
                ++present;
                iv.d = juce::jlimit (0.05f, 1.0f, m.dist * 0.8f + 0.2f + 0.22f * hash01 ((int) key, 3, 77) - 0.11f);

                float f = iv.carrier, gate = 0.0f;
                if (! iv.calling)
                {
                    if (m.social == SocialSync)
                    {
                        // calls only on the species' pulse; a little spread when Regularity is low
                        if (syncFire) iv.wait = uni (iv) < activity ? 0.002f + 0.025f * uni (iv) * (1.0f - p.sp[(size_t) si].regular) : 9.0e9f;
                        else if (iv.wait > 0.03f) iv.wait = 9.0e9f;
                    }
                    iv.wait -= dtL;
                    if (iv.wait <= 0.0f)
                    {
                        if (m.social == SocialAlternate && anyCalling) iv.wait = 0.15f + 0.4f * uni (iv);
                        else if (m.social == SocialSync || uni (iv) < activity)
                        {
                            startCall (iv, m, p, pos, fam);
                            anyCalling = true;
                            iv.wait = 9.0e9f;
                        }
                        else iv.wait = (m.period + m.callDur) * (0.25f + 0.35f * uni (iv));    // quiet for now: try again soon
                    }
                }
                if (iv.calling) callTargets (iv, m, fam, dtL, f, gate, pos);
                if (iv.calling) ++calling[fam];

                // level and pitch for the next block
                const float distGain = 1.0f / (0.6f + 1.4f * iv.d);
                const float a = iv.calling ? gate * m.gain * distGain : 0.0f;
                const float nyq = (float) sr * 0.45f;
                const float fl = juce::jlimit (20.0f, nyq, f);
                const float incT = (float) ((double) fl / sr * 4294967296.0);
                if (iv.amp <= 1.0e-7f && a > 0.0f) iv.inc = incT;
                iv.dInc = (incT - iv.inc) / (float) kControl;
                iv.dAmp = (a - iv.amp) / (float) kControl;
                const float cut = 16000.0f * (1.0f - iv.d) + 1500.0f * iv.d;
                iv.lpA = 1.0f - std::exp (-6.2831853f * juce::jmin (cut, nyq) / (float) sr);

                // place: a slow drift around its perch
                iv.drift += dt * 0.07f;
                const float az = (stereo ? iv.az0 * 0.45f : iv.az0) + 9.0f * std::sin (iv.drift);
                const float el = stereo ? 0.0f : iv.el0;
                const float rr = 0.4f + 0.6f * iv.d;
                const float azr = juce::degreesToRadians (az), elr = juce::degreesToRadians (el);
                iv.x = rr * std::sin (azr) * std::cos (elr); iv.y = rr * std::cos (azr) * std::cos (elr); iv.z = rr * std::sin (elr);
                if (a > 0.0f || iv.amp > 0.0f)
                {
                    float tg[kMaxOut];
                    gainsAt (iv.x, iv.y, iv.z, iv.band, p, tg);
                    if (! iv.placed) { for (int c = 0; c < kMaxOut; ++c) { iv.g[c] = tg[c]; iv.dg[c] = 0.0f; } iv.placed = true; }
                    else for (int c = 0; c < kMaxOut; ++c) iv.dg[c] = (tg[c] - iv.g[c]) / (float) kControl;
                }
                else for (int c = 0; c < kMaxOut; ++c) iv.dg[c] = 0.0f;

                if (publish)
                {
                    const int vi = si * kMaxIndiv + k;
                    viewIndFam[(size_t) vi].store (fam);
                    viewIndAz[(size_t) vi].store (az);
                    viewIndEl[(size_t) vi].store (el);
                    viewIndDist[(size_t) vi].store (rr);
                    viewIndAmp[(size_t) vi].store (iv.calling ? juce::jmax (0.15f, gate) : 0.0f);
                }
            }
        }
        for (int f = 0; f < kFamilies; ++f) viewCalling[(size_t) f].store (calling[f]);
        viewIndivs.store (present);
    }

    //--------------------------------------------------------------------------
    void creaturesRender (float* const* out, int len)
    {
        const float* tab = sine.data();
        float tmp[kControl];
        auto sinAt = [tab] (uint32_t ph)
        {
            const uint32_t idx = ph >> 20; const float fr = (float) (ph & 0xfffffu) * (1.0f / 1048576.0f);
            return tab[idx] + (tab[idx + 1] - tab[idx]) * fr;
        };
        for (int si = 0; si < kSpecies; ++si)
        {
            const auto& m = models[(size_t) si];
            const int fam = si / kSlots;
            for (int k = 0; k < kMaxIndiv; ++k)
            {
                auto& iv = ind[(size_t) (si * kMaxIndiv + k)];
                if (iv.amp <= 1.0e-7f && iv.dAmp <= 0.0f) { iv.amp = 0.0f; continue; }
                uint32_t ph = iv.ph, phF = iv.phF, amPh = iv.amPh, r = iv.nr;
                float inc = iv.inc, amp = iv.amp, I = iv.I, Q = iv.Q, IF = iv.IF, QF = iv.QF, lp = iv.lp;
                const float dInc = iv.dInc, dAmp = iv.dAmp, a = iv.bwA, lpA = iv.lpA, amI = iv.amInc;
                const float kk = std::sqrt (juce::jmax (0.0f, 2.0f * a - a * a)) * 1.7320508f;
                auto white = [&r] { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (float) (int32_t) r * (1.0f / 2147483648.0f); };
                for (int s = 0; s < len; ++s)
                {
                    float x;
                    if (fam == FFrogs)
                    {
                        x = 0.0f;
                        for (int h = 0; h < iv.nH; ++h) x += iv.w[(size_t) h] * sinAt (ph * (uint32_t) (h + 1));
                        if (m.noiseMix > 0.01f)
                        {
                            IF += -a * IF + kk * white(); QF += -a * QF + kk * white();
                            x = x * (1.0f - m.noiseMix) + m.noiseMix * 0.7071f * (IF * sinAt (phF + 0x40000000u) + QF * sinAt (phF));
                        }
                        phF += (uint32_t) (int64_t) iv.incF;
                        x *= 0.7071f;
                    }
                    else
                    {
                        I += -a * I + kk * white(); Q += -a * Q + kk * white();
                        const float c1 = sinAt (ph + 0x40000000u), s1 = sinAt (ph);
                        x = (I * c1 + Q * s1) * 0.7071f;
                        if (m.harm2 > 0.01f) x += m.harm2 * 0.7071f * (I * sinAt (ph * 2u + 0x40000000u) + Q * sinAt (ph * 2u));
                        if (amI > 0.0f)
                        {
                            const float am = 0.5f + 0.5f * sinAt (amPh);
                            x *= am * am * am * am * 1.5f;
                            amPh += (uint32_t) (int64_t) amI;
                        }
                    }
                    lp += lpA * (x * amp - lp);
                    tmp[s] = lp;
                    ph += (uint32_t) (int64_t) inc; inc += dInc; amp += dAmp;
                }
                iv.ph = ph; iv.phF = phF; iv.amPh = amPh; iv.nr = r; iv.inc = inc; iv.amp = juce::jmax (0.0f, amp);
                iv.I = I; iv.Q = Q; iv.IF = IF; iv.QF = QF; iv.lp = lp;
                if (iv.amp <= 1.0e-7f) iv.dAmp = 0.0f;
                for (int c = 0; c < nOut; ++c)
                {
                    float g = iv.g[c]; const float dg = iv.dg[c];
                    if (std::abs (g) < 1.0e-6f && std::abs (dg) < 1.0e-8f) continue;
                    float* o = out[c];
                    for (int s = 0; s < len; ++s) { o[s] += tmp[s] * g; g += dg; }
                    iv.g[c] = g;
                }
            }
        }
    }
