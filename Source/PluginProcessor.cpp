#include "PluginProcessor.h"
#if ! BULBUL_NO_EDITOR
 #include "PluginEditor.h"
#endif

using namespace bulbul;

namespace
{
    using APF = juce::AudioParameterFloat;
    using APC = juce::AudioParameterChoice;
    using APB = juce::AudioParameterBool;
    using API = juce::AudioParameterInt;
    using NR  = juce::NormalisableRange<float>;

    NR skewed (float lo, float hi, float centre, float step = 0.0f)
    {
        NR r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    }
    NR symmetric (float lo, float hi, float skew, float step = 0.0f)
    {
        NR r (lo, hi, step);
        r.skew = skew; r.symmetricSkew = true;
        return r;
    }
    juce::ParameterID pid (const juce::String& s) { return { s, 1 }; }

    juce::String secondsText (float v, int)
    {
        const float a = std::abs (v);
        if (a < 1.0f) return juce::String (juce::roundToInt (v * 1000.0f)) + " ms";
        return juce::String (v, a < 10.0f ? 2 : 1) + " s";
    }
    auto secAttr()  { return juce::AudioParameterFloatAttributes().withStringFromValueFunction (secondsText).withLabel ("s"); }
    auto pctAttr()  { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }); }
    auto bipctAttr(){ return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0.0005f ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + " %"; }); }
    auto xAttr()    { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " x"; }); }
    auto hzAttr()   { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return std::abs (v) >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (v, std::abs (v) < 10 ? 2 : 1) + " Hz"; }); }
    auto dbAttr()   { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v <= -59.9f ? juce::String ("-inf dB") : juce::String (v, 1) + " dB"; }); }
    auto dbOctAttr(){ return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB/oct"; }); }
    auto numAttr (int d) { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([d] (float v, int) { return juce::String (v, d); }); }
    auto stAttr()   { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " st"; }); }
    auto mAttr()    { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " m"; }); }
    auto degsAttr() { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + juce::String::fromUTF8 ("\xc2\xb0/s"); }); }
    auto partialsAttr() { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, v < 10 ? 1 : 0); }); }
    auto densAttr() { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return densityText (v); }); }
    auto relAttr()
    {
        return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            if (v >= kReleaseInfinite - 0.05f) return juce::String::fromUTF8 ("\xe2\x88\x9e (never fades)");
            return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, v < 10.0f ? 2 : 1) + " s";
        });
    }
    auto bipolarPct() { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0.0005f ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)); }); }
    auto staggerAttr()
    {
        return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            const int n = juce::roundToInt (v * 100.0f);
            return n == 0 ? juce::String ("0 (together)") : (n > 0 ? "+" + juce::String (n) + " (high first)" : juce::String (n) + " (low first)");
        });
    }
    auto centsAttr() { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " ct"; }); }
    auto msAttr() { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; }); }
    auto noteFAttr() { return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::MidiMessage::getMidiNoteName (juce::roundToInt (v), true, true, 4); }); }
    auto noteAttr() { return juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::MidiMessage::getMidiNoteName (v, true, true, 4); }); }

    // Parameters that do not belong to a sound: kept with the session only.
    const juce::StringArray& sessionOnlyIDs()
    {
        static const juce::StringArray ids { "glide", "out", "padX", "padY", "lockSpace", "lockPitch", "midiOut", "midiChannel", "keysRoot",
                                             "output", "frontCentre", "useCentre", "lfe", "solo" };
        return ids;
    }
    bool isLocationParam (const juce::String& id)     // "Lock space" keeps these
    {
        static const juce::StringArray a { "placeBy", "spread", "height", "swarm", "orbit", "orbitByPitch", "roomSize", "doppler", "dopplerWild", "scatter" };
        return a.contains (id);
    }
    bool isPitchParam (const juce::String& id)        // "Lock pitch" keeps these
    {
        static const juce::StringArray a { "root", "scale", "edo", "invert", "weightRoot", "low", "high" };
        return a.contains (id);
    }
}


//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BulbulProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p] (auto* x) { p.emplace_back (x); };
    const NR unit (0.0f, 1.0f, 0.001f);

    // Trigger
    add (new APC (pid ("clock"), "Clock", clockNames(), ClockSync));
    add (new APF (pid ("density"), "Density", skewed (0.001f, 30.0f, 0.5f, 0.0f), 0.5f, densAttr()));
    add (new APC (pid ("grid"), "Grid", gridNames(), 1));
    add (new API (pid ("voices"), "Voices", 1, kMaxVoices, 6));
    add (new APF (pid ("stealFade"), "Steal Fade", skewed (0.02f, 30.0f, 2.0f, 0.001f), 2.0f, secAttr()));
    add (new APB (pid ("startNote"), "Start With A Note", true));
    add (new APF (pid ("lock"), "Lock", unit, 0.0f, pctAttr()));
    add (new APC (pid ("steps"), "Lock Steps", stepsNames(), 1));
    add (new API (pid ("seed"), "Seed", 1, 9999, 1));
    add (new APB (pid ("midiOut"), "MIDI Out", true));
    add (new API (pid ("midiChannel"), "MIDI Channel", 1, 16, 1));
    add (new APB (pid ("keysRoot"), "Keys Set The Root", true));

    // Density over time
    add (new APC (pid ("shape"), "Density Shape", shapeNames(), ShapeSteady));
    add (new APF (pid ("cycle"), "Cycle", skewed (1.0f, 256.0f, 16.0f, 1.0f), 16.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " bars"; })));
    add (new APF (pid ("amount"), "Curve Amount", unit, 0.85f, pctAttr()));
    add (new APF (pid ("burst"), "Bursts", unit, 0.0f, pctAttr()));
    add (new APF (pid ("turns"), "Take Turns", unit, 0.0f, pctAttr()));
    add (new APF (pid ("stagger"), "Stagger", NR (-1.0f, 1.0f, 0.01f), 0.0f, staggerAttr()));
    add (new APB (pid ("densNotes"), "Curve Shapes Notes", true));
    add (new APB (pid ("densPartials"), "Curve Shapes Partials", true));

    // Pitch
    add (new APC (pid ("root"), "Root", rootNames(), 2));
    add (new APC (pid ("scale"), "Scale", scaleChoiceNames(), defaultScaleIndex()));
    add (new API (pid ("edo"), "EDO", 5, 72, 19));
    add (new APB (pid ("invert"), "Invert Scale", false));
    add (new APB (pid ("weightRoot"), "Weight Root And Fifth", true));
    add (new APF (pid ("low"), "Low", NR (12.0f, 120.0f, 1.0f), 50.0f, noteFAttr()));
    add (new APF (pid ("high"), "High", NR (12.0f, 120.0f, 1.0f), 81.0f, noteFAttr()));
    add (new APF (pid ("leap"), "Leap", NR (0.0f, 24.0f, 1.0f), 0.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 0.5f ? juce::String ("anywhere") : "up to " + juce::String (juce::roundToInt (v)) + " steps"; })));
    add (new APF (pid ("octaves"), "Octaves", NR (0.0f, 3.0f, 1.0f), 0.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 0.5f ? juce::String ("none") : juce::String::fromUTF8 ("\xc2\xb1") + juce::String (juce::roundToInt (v)); })));
    add (new APF (pid ("detune"), "Detune", NR (0.0f, 100.0f, 0.1f), 0.0f, centsAttr()));
    add (new APF (pid ("glideMs"), "Pitch Glide", skewed (0.0f, 4000.0f, 300.0f, 1.0f), 0.0f, msAttr()));

    // Spectrum
    add (new APF (pid ("partials"), "Partials", skewed (1.0f, (float) kPartials, 16.0f, 1.0f), 16.0f, numAttr (0)));
    add (new APF (pid ("tilt"), "Tilt", NR (-24.0f, 12.0f, 0.1f), -6.0f, dbOctAttr()));
    add (new APF (pid ("stretch"), "Stretch", NR (-1.0f, 1.0f, 0.001f), 0.0f, numAttr (2)));
    add (new APF (pid ("oddEven"), "Odd / Even", NR (-1.0f, 1.0f, 0.001f), 0.0f, numAttr (2)));
    add (new APF (pid ("air"), "Air", unit, 0.0f, pctAttr()));
    add (new APF (pid ("tune"), "Tune", unit, 0.0f, pctAttr()));
    add (new APF (pid ("shimmer"), "Shimmer", unit, 0.0f, pctAttr()));
    add (new APF (pid ("vary"), "Vary", unit, 0.3f, pctAttr()));
    add (new APF (pid ("mirror"), "Mirror", unit, 0.0f, pctAttr()));
    add (new APF (pid ("pivot"), "Pivot", skewed (40.0f, 8000.0f, 800.0f, 0.1f), 800.0f, hzAttr()));
    add (new APF (pid ("fold"), "Fold", skewed (200.0f, 20000.0f, 3000.0f, 1.0f), 20000.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v >= 19999.0f ? juce::String ("off") : juce::String (v / 1000.0f, 2) + " kHz"; })));
    add (new APF (pid ("shuffle"), "Shuffle", unit, 0.0f, pctAttr()));
    add (new APF (pid ("crush"), "Crush", unit, 0.0f, pctAttr()));
    add (new APF (pid ("life"), "Life", unit, 0.0f, pctAttr()));
    add (new APC (pid ("lifeRule"), "Life Rule", lifeRuleNames(), 2));
    add (new APF (pid ("lifeRate"), "Life Rate", skewed (0.1f, 40.0f, 4.0f, 0.01f), 4.0f, hzAttr()));

    // Envelope
    add (new APF (pid ("attack"), "Attack", skewed (0.002f, 30.0f, 0.6f, 0.001f), 0.5f, secAttr()));
    add (new APF (pid ("decay"), "Decay", skewed (0.01f, 30.0f, 1.0f, 0.001f), 0.8f, secAttr()));
    add (new APF (pid ("sustain"), "Sustain", unit, 0.6f, pctAttr()));
    add (new APF (pid ("hold"), "Hold", skewed (0.02f, 120.0f, 2.0f, 0.001f), 1.5f, secAttr()));
    add (new APF (pid ("release"), "Release", skewed (0.01f, kReleaseInfinite, 4.0f, 0.001f), 3.0f, relAttr()));
    add (new APF (pid ("envVary"), "Envelope Vary", unit, 0.2f, pctAttr()));

    // Space
    add (new APC (pid ("placeBy"), "Place By", placeByNames(), PlaceFrequency));
    add (new APF (pid ("spread"), "Spread", unit, 0.8f, pctAttr()));
    add (new APC (pid ("height"), "Height", heightNames(), HFlat));
    add (new APF (pid ("swarm"), "Swarm", unit, 0.0f, pctAttr()));
    add (new APF (pid ("orbit"), "Orbit", symmetric (-720.0f, 720.0f, 0.4f, 0.1f), 0.0f, degsAttr()));
    add (new APB (pid ("orbitByPitch"), "Orbit By Pitch", false));
    add (new APF (pid ("roomSize"), "Room Size", skewed (1.0f, 200.0f, 12.0f, 0.1f), 12.0f, mAttr()));
    add (new APF (pid ("doppler"), "Doppler", unit, 0.0f, pctAttr()));
    add (new APB (pid ("dopplerWild"), "Doppler Wild", false));
    add (new APF (pid ("scatter"), "Scatter", unit, 0.0f, pctAttr()));
    add (new APC (pid ("output"), "Output", outputNames(), 0));
    add (new APB (pid ("frontCentre"), "Speaker 1 In Front", false));
    add (new APB (pid ("useCentre"), "Use Centre Speaker", true));
    add (new APB (pid ("lfe"), "Feed The LFE", false));

    // Play / session
    add (new APF (pid ("glide"), "Glide", skewed (0.0f, 30.0f, 3.0f, 0.001f), 0.3f, secAttr()));
    add (new APF (pid ("padX"), "Pad X", NR (0.0f, 1.0f, 0.0001f), 1.0f, numAttr (2)));
    add (new APF (pid ("padY"), "Pad Y", NR (0.0f, 1.0f, 0.0001f), 1.0f, numAttr (2)));
    add (new APB (pid ("lockSpace"), "Lock Space", false));
    add (new APB (pid ("lockPitch"), "Lock Pitch", false));
    add (new APF (pid ("out"), "Out", NR (-60.0f, 6.0f, 0.1f), 0.0f, dbAttr()));

    // Habitat: the world
    add (new APF (pid ("hour"), "Time Of Day", NR (0.0f, 24.0f, 0.01f), 5.5f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return hourText (v); })));
    add (new APB (pid ("dayFollow"), "Day Follows The Project", false));
    add (new APF (pid ("dayLength"), "Length Of A Day", skewed (0.5f, 240.0f, 8.0f, 0.01f), 8.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? juce::String (v, 1) + " min" : juce::String (juce::roundToInt (v)) + " min"; })));
    add (new APF (pid ("temp"), "Temperature", NR (0.0f, 40.0f, 0.1f), 22.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + juce::String::fromUTF8 (" \xc2\xb0""C"); })));
    add (new APC (pid ("solo"), "Solo", soloNames(), SoloNone));

    // Atmosphere: the note generator, its partials as noise bands
    add (new APB (pid ("atmOn"), "Atmosphere On", true));
    add (new APF (pid ("atmLevel"), "Atmosphere Level", NR (-60.0f, 6.0f, 0.1f), 0.0f, dbAttr()));
    add (new APF (pid ("noise"), "Noise", unit, 0.0f, pctAttr()));
    add (new APF (pid ("focus"), "Focus", skewed (0.0f, 30.0f, 3.0f, 0.001f), 0.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 0.05f ? juce::String ("off") : secondsText (v, 0); })));
    add (new APF (pid ("breath"), "Breath", skewed (0.0f, 60.0f, 10.0f, 0.001f), 0.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 0.05f ? juce::String ("off") : secondsText (v, 0); })));
    add (new APF (pid ("decor"), "Decorrelate", unit, 0.8f, pctAttr()));

    // The three families and their species
    for (int f = 0; f < kFamilies; ++f)
    {
        const juce::String pre (familyPrefix (f)), fn = familyName (f);
        add (new APB (pid (pre + "On"), fn + " On", true));
        add (new APF (pid (pre + "Level"), fn + " Level", NR (-60.0f, 6.0f, 0.1f), 0.0f, dbAttr()));
        add (new APF (pid (pre + "Tuned"), fn + " Tuned", unit, 0.6f, pctAttr()));
        add (new APF (pid (pre + "Strange"), fn + " Strange", unit, 0.0f, pctAttr()));
        for (int s = 0; s < kSlots; ++s)
        {
            const juce::String n = familySingular (f) + " " + juce::String (s + 1) + " ";
            auto id = [&] (const char* g) { return pid (speciesID (f, s, g)); };
            const float d = (float) s / 2.0f;
            add (new APB (id ("on"), n + "Present", false));
            add (new API (id ("seed"), n + "Seed", 1, 9999, 100 + f * 37 + s * 11));
            add (new APC (id ("kind"), n + "Call", kindNames (f), s % 4));
            add (new APF (id ("size"), n + "Size", unit, 0.3f + 0.3f * d, pctAttr()));
            add (new APF (id ("tempo"), n + "Tempo", unit, 0.55f, pctAttr()));
            add (new APF (id ("regular"), n + "Regularity", unit, 0.6f, pctAttr()));
            add (new APF (id ("purity"), n + "Purity", unit, 0.7f, pctAttr()));
            add (new APF (id ("complex"), n + "Complexity", unit, 0.5f, pctAttr()));
            add (new APF (id ("temper"), n + "Temper", unit, 0.35f, pctAttr()));
            add (new APF (id ("g1"), n + familyGeneName (f, 0), unit, 0.5f, pctAttr()));
            add (new APF (id ("g2"), n + familyGeneName (f, 1), unit, 0.5f, pctAttr()));
            add (new API (id ("shapes"), n + "Syllables", 0, 63, 63));
            add (new API (id ("count"), n + "Individuals", 0, kMaxIndiv, 3));
            add (new APF (id ("dist"), n + "Distance", unit, 0.5f, pctAttr()));
            add (new APC (id ("social"), n + "Sociability", socialNames(), SocialAlone));
            add (new APF (id ("level"), n + "Level", NR (-30.0f, 6.0f, 0.1f), 0.0f, dbAttr()));
        }
    }

    // LFOs
    static const int defDest[] = { DDensity, DTilt, DOrbit, DShimmer };
    for (int i = 1; i <= kLfos; ++i)
    {
        const juce::String id = "l" + juce::String (i) + "_";
        const juce::String n = "LFO " + juce::String (i) + " ";
        add (new APB (pid (id + "on"), n + "On", false));
        add (new APC (pid (id + "shape"), n + "Shape", lfoShapeNames(), 0));
        add (new APC (pid (id + "dest"), n + "Destination", lfoDestNames(), defDest[i - 1]));
        add (new APF (pid (id + "rate"), n + "Rate", skewed (0.001f, 40.0f, 0.5f, 0.0f), 0.05f, hzAttr()));
        add (new APF (pid (id + "depth"), n + "Depth", NR (-1.0f, 1.0f, 0.001f), 0.3f, bipctAttr()));
    }
    return { p.begin(), p.end() };
}

static juce::AudioChannelSet defaultOutputBus (int channels)
{
    if (juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_VST3)
        for (int order = 1; order <= 7; ++order)
            if ((order + 1) * (order + 1) >= channels)
                return juce::AudioChannelSet::ambisonic (order);
    return juce::AudioChannelSet::discreteChannels (channels);
}

//==============================================================================
BulbulProcessor::BulbulProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", defaultOutputBus (kMaxOut), true)),
      apvts (*this, nullptr, "BULBUL", createLayout())
{
    for (auto& c : ccMap) c.store (-1);
    for (int fam = 0; fam < kFamilies; ++fam)
    {
        const juce::String pre (familyPrefix (fam));
        const char* suf[] = { "Level", "Tuned", "Strange", "On" };
        for (int k = 0; k < 4; ++k) famRaw[(size_t) fam][(size_t) k] = apvts.getRawParameterValue (pre + suf[k]);
        for (int s = 0; s < kSlots; ++s)
            for (int k = 0; k < geneIDs().size(); ++k)
                spRaw[(size_t) (fam * kSlots + s)][(size_t) k] = apvts.getRawParameterValue (speciesID (fam, s, geneIDs()[k]));
    }
    for (int si = 0; si < kSpecies; ++si) auditioning[(size_t) si] = -1;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            raw.push_back ({ rp->getParameterID(), apvts.getRawParameterValue (rp->getParameterID()) });
            if (isSoundParam (rp->getParameterID())) soundIDs.add (rp->getParameterID());
        }

    Sound defaults;
    for (auto& id : soundParamIDs())
        if (auto* prm = apvts.getParameter (id)) defaults[id] = prm->convertFrom0to1 (prm->getDefaultValue());
    factory = buildFactory (defaults);
    for (int b = 0; b < (int) factory.size(); ++b)
        for (int c = 0; c < (int) factory[(size_t) b].cells.size(); ++c) factoryFlat.push_back ({ b, c });

    for (int c = 0; c < 4; ++c) { cornerNames[(size_t) c] = {}; cornerStored[(size_t) c] = false; }

    chooseFactory (juce::jmax (0, findFactory ("Breathing Marsh")));
    previousSound.clear(); previousName.clear();
    lastPadX = getParam ("padX"); lastPadY = getParam ("padY");
    lastBlend.clear();
    padDirty = false;

    startTimerHz (30);
}

const bulbul::Cell& BulbulProcessor::factoryCell (int index) const
{
    const auto [b, c] = factoryFlat[(size_t) juce::jlimit (0, (int) factoryFlat.size() - 1, index)];
    return factory[(size_t) b].cells[(size_t) c];
}

int BulbulProcessor::findFactory (const juce::String& name) const
{
    for (int i = 0; i < numFactorySounds(); ++i) if (factoryCell (i).name == name) return i;
    return -1;
}

bool BulbulProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out.isDisabled() || out.size() > 25) return false;
    if (wrapperType == wrapperType_VST3 && out != defaultOutputBus (kMaxOut)) return false;
    return true;
}

void BulbulProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
}

//==============================================================================
void BulbulProcessor::readParams (Params& p)
{
    auto f = [this] (const char* id) -> float
    {
        if (auto* v = apvts.getRawParameterValue (id)) return v->load();
        jassertfalse; return 0.0f;
    };
    auto b = [&f] (const char* id) { return f (id) > 0.5f; };
    auto i = [&f] (const char* id) { return (int) std::lround (f (id)); };

    auto& g = p.g;
    g.density = f ("density"); g.burst = f ("burst"); g.turns = f ("turns"); g.stagger = f ("stagger"); g.amount = f ("amount"); g.lock = f ("lock");
    g.low = f ("low"); g.high = f ("high"); g.leap = f ("leap"); g.octaves = f ("octaves"); g.detune = f ("detune"); g.glideMs = f ("glideMs");
    g.partials = f ("partials"); g.tilt = f ("tilt"); g.stretch = f ("stretch"); g.oddEven = f ("oddEven"); g.air = f ("air");
    g.tune = f ("tune"); g.shimmer = f ("shimmer"); g.vary = f ("vary");
    g.mirror = f ("mirror"); g.pivot = f ("pivot"); g.fold = f ("fold"); g.shuffle = f ("shuffle"); g.crush = f ("crush");
    g.life = f ("life"); g.lifeRate = f ("lifeRate");
    g.spread = f ("spread"); g.swarm = f ("swarm"); g.orbit = f ("orbit"); g.roomSize = f ("roomSize"); g.doppler = f ("doppler"); g.scatter = f ("scatter");

    static const char* on[]    = { "l1_on", "l2_on", "l3_on", "l4_on" };
    static const char* shape[] = { "l1_shape", "l2_shape", "l3_shape", "l4_shape" };
    static const char* dest[]  = { "l1_dest", "l2_dest", "l3_dest", "l4_dest" };
    static const char* rate[]  = { "l1_rate", "l2_rate", "l3_rate", "l4_rate" };
    static const char* depth[] = { "l1_depth", "l2_depth", "l3_depth", "l4_depth" };
    for (int l = 0; l < kLfos; ++l)
    {
        p.lfoOn[l] = b (on[l]); p.lfoShape[l] = i (shape[l]); p.lfoDest[l] = i (dest[l]);
        g.lfoRate[l] = f (rate[l]); g.lfoDepth[l] = f (depth[l]);
    }

    p.clock = i ("clock"); p.grid = i ("grid"); p.steps = i ("steps"); p.shape = i ("shape"); p.root = i ("root"); p.scale = i ("scale");
    p.edo = i ("edo"); p.voices = i ("voices"); p.seed = i ("seed"); p.lifeRule = i ("lifeRule"); p.placeBy = i ("placeBy");
    p.height = i ("height"); p.output = i ("output"); p.midiChannel = juce::jlimit (1, 16, i ("midiChannel"));
    p.cycleBars = f ("cycle"); p.attack = f ("attack"); p.decay = f ("decay"); p.sustain = f ("sustain"); p.hold = f ("hold");
    p.release = f ("release"); p.envVary = f ("envVary"); p.stealFade = f ("stealFade"); p.outDb = f ("out"); p.glide = f ("glide");
    p.startNote = b ("startNote"); p.invert = b ("invert"); p.weightRoot = b ("weightRoot"); p.densNotes = b ("densNotes");
    p.densPartials = b ("densPartials"); p.midiOut = b ("midiOut"); p.keysRoot = b ("keysRoot");
    p.orbitByPitch = b ("orbitByPitch"); p.dopplerWild = b ("dopplerWild"); p.frontCentre = b ("frontCentre"); p.useCentre = b ("useCentre"); p.lfe = b ("lfe");

    // habitat
    g.noise = f ("noise"); g.focus = f ("focus"); g.breath = f ("breath"); g.decor = f ("decor");
    g.atmLevel = f ("atmLevel"); g.temp = f ("temp");
    p.atmOn = b ("atmOn"); p.solo = i ("solo"); p.hour = f ("hour"); p.dayFollow = b ("dayFollow"); p.dayMinutes = f ("dayLength");
    for (int fam = 0; fam < kFamilies; ++fam)
    {
        g.famLevel[fam] = *famRaw[(size_t) fam][0];
        g.famTuned[fam] = *famRaw[(size_t) fam][1];
        g.famStrange[fam] = *famRaw[(size_t) fam][2];
        p.famOn[fam] = *famRaw[(size_t) fam][3] > 0.5f;
    }
    for (int si = 0; si < kSpecies; ++si)
    {
        auto& sp = p.sp[(size_t) si];
        const auto& r = spRaw[(size_t) si];
        auto v = [&r] (int k) { return r[(size_t) k]->load(); };
        sp.on = v (0) > 0.5f; sp.seed = (int) std::lround (v (1)); sp.kind = (int) std::lround (v (2));
        sp.size = v (3); sp.tempo = v (4); sp.regular = v (5); sp.purity = v (6); sp.complexity = v (7); sp.temper = v (8);
        sp.g1 = v (9); sp.g2 = v (10); sp.shapes = (int) std::lround (v (11)); sp.count = (int) std::lround (v (12));
        sp.dist = v (13); sp.social = (int) std::lround (v (14)); sp.levelDb = v (15);
    }

    p.bpm = 120.0; p.ppq = 0.0; p.playing = true; p.hasHostClock = false;
    if (! forceFreeClock)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto bpm = pos->getBpm()) p.bpm = *bpm;
                if (auto ppq = pos->getPpqPosition()) { p.ppq = *ppq; p.hasHostClock = true; }
                p.playing = pos->getIsPlaying();
                if (! p.hasHostClock) p.playing = true;
            }
}

void BulbulProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (! msg.isController()) continue;
        const int cc = msg.getControllerNumber();
        const int learn = learnIndex.exchange (-1);
        if (learn >= 0)
        {
            for (auto& c : ccMap) if (c.load() == learn) c.store (-1);
            ccMap[(size_t) cc].store (learn);
        }
        const int target = ccMap[(size_t) cc].load();
        if (target >= 0)
        {
            const auto scope = ccFifo.write (1);
            if (scope.blockSize1 > 0) ccQueue[(size_t) scope.startIndex1] = { target, msg.getControllerValue() / 127.0f };
        }
    }
    readParams (params);
    midiOut.clear();
    engine.process (buffer, midi, midiOut, params);
    midi.swapWith (midiOut);
}

//==============================================================================
// Sounds
//==============================================================================
bool BulbulProcessor::isSoundParam (const juce::String& id)
{
    return ! sessionOnlyIDs().contains (id);
}

BulbulProcessor::Sound BulbulProcessor::captureSound() const
{
    Sound s;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (isSoundParam (rp->getParameterID()))
                s[rp->getParameterID()] = rp->convertFrom0to1 (rp->getValue());
    return s;
}

void BulbulProcessor::applySound (const Sound& s, bool respectLocks, bool asPadBlend)
{
    juce::ignoreUnused (asPadBlend);
    const bool lockLoc = getParam ("lockSpace") > 0.5f, lockPitch = getParam ("lockPitch") > 0.5f;
    for (auto* prm : getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm);
        if (rp == nullptr) continue;
        const auto id = rp->getParameterID();
        if (! isSoundParam (id)) continue;
        if (respectLocks && ((lockLoc && isLocationParam (id)) || (lockPitch && isPitchParam (id)))) continue;
        const auto it = s.find (id);
        const float real = it != s.end() ? it->second : rp->convertFrom0to1 (rp->getDefaultValue());
        const float norm = rp->convertTo0to1 (real);
        if (std::abs (norm - rp->getValue()) > 1.0e-6f)
            rp->setValueNotifyingHost (norm);
    }
}

void BulbulProcessor::chooseSound (const Sound& s, const juce::String& name, int factoryIndex)
{
    engine.restartRequest.store (true);
    currentUserBank = currentUserCell = -1;
    previousSound = { captureSound() };
    previousName = { currentName };
    applySound (s);
    currentName = name;
    if (factoryIndex >= 0) currentFactory = factoryIndex;
    for (int si = 0; si < kSpecies; ++si)                      // new species: their branches grow again when asked
    {
        auditioning[(size_t) si] = -1;
        seedSound[(size_t) si].clear();
        for (auto& b : branches[(size_t) si]) b.clear();
        lineage[(size_t) si].clear();
    }
    if (onSoundChanged) onSoundChanged();
}

void BulbulProcessor::chooseFactory (int index)
{
    index = juce::jlimit (0, numFactorySounds() - 1, index);
    const auto& c = factoryCell (index);
    chooseSound (c.sound, c.name, index);
}

void BulbulProcessor::stepSound (int direction)
{
    const int n = numFactorySounds();
    chooseFactory (((currentFactory + direction) % n + n) % n);
}

void BulbulProcessor::browserUndo()
{
    if (previousSound.empty()) return;
    const auto back = previousSound.front();
    const auto backName = previousName.front();
    previousSound = { captureSound() };
    previousName = { currentName };
    applySound (back);
    currentName = backName;
    if (onSoundChanged) onSoundChanged();
}

//==============================================================================
// XY pad
//==============================================================================
std::array<float, 4> BulbulProcessor::padWeights() const
{
    const float x = getParam ("padX"), y = getParam ("padY");
    return { (1 - x) * (1 - y), x * (1 - y), (1 - x) * y, x * y };   // A bottom left, B bottom right, C top left, D top right
}

BulbulProcessor::Sound BulbulProcessor::blendCorners (float x, float y) const
{
    const float w[4] = { (1 - x) * (1 - y), x * (1 - y), (1 - x) * y, x * y };
    int strongest = 0;
    for (int c = 1; c < 4; ++c) if (w[c] > w[strongest]) strongest = c;
    Sound out;
    for (auto* prm : getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm);
        if (rp == nullptr || ! isSoundParam (rp->getParameterID())) continue;
        const auto id = rp->getParameterID();
        auto valueOf = [&] (int c)
        {
            const auto it = corners[(size_t) c].find (id);
            return it != corners[(size_t) c].end() ? it->second : rp->convertFrom0to1 (rp->getDefaultValue());
        };
        const bool discrete = dynamic_cast<juce::AudioParameterChoice*> (rp) != nullptr
                           || dynamic_cast<juce::AudioParameterBool*> (rp) != nullptr
                           || (dynamic_cast<juce::AudioParameterInt*> (rp) != nullptr && ! isPitchParam (id));
        if (discrete) { out[id] = valueOf (strongest); continue; }
        // blend in the dial's own scale (so rates blend musically)
        float norm = 0.0f;
        for (int c = 0; c < 4; ++c) norm += w[c] * rp->convertTo0to1 (valueOf (c));
        out[id] = rp->convertFrom0to1 (juce::jlimit (0.0f, 1.0f, norm));
    }
    return out;
}

void BulbulProcessor::applyPad (bool force)
{
    const float x = getParam ("padX"), y = getParam ("padY");
    const bool moved = std::abs (x - lastPadX) > 1.0e-5f || std::abs (y - lastPadY) > 1.0e-5f;
    if (! anyCornerStored()) { lastPadX = x; lastPadY = y; padMovingNow = false; offsetsExist = false; return; }
    if (moved || force)
    {
        lastPadX = x; lastPadY = y;
        lastBlend = blendCorners (x, y);
        applySound (lastBlend, true, true);
        padMovingNow = true;
        padIdleTicks = 0;
        offsetsExist = false;
        return;
    }
    if (++padIdleTicks > 15) padMovingNow = false;

    // offsets: the sound has been moved away from what the blend gives
    if (padIdleTicks % 10 == 0 && ! lastBlend.empty())
    {
        const bool lockLoc = getParam ("lockSpace") > 0.5f, lockPitch = getParam ("lockPitch") > 0.5f;
        bool diff = false;
        for (auto& [id, v] : lastBlend)
        {
            if ((lockLoc && isLocationParam (id)) || (lockPitch && isPitchParam (id))) continue;
            if (auto* rp = apvts.getParameter (id))
                if (std::abs (rp->getValue() - rp->convertTo0to1 (v)) > 0.002f) { diff = true; break; }
        }
        offsetsExist = diff;
    }
}

void BulbulProcessor::padBack()
{
    if (! anyCornerStored()) return;
    lastBlend = blendCorners (getParam ("padX"), getParam ("padY"));
    applySound (lastBlend, true, true);
    offsetsExist = false;
    currentName = "Pad blend";
    if (onSoundChanged) onSoundChanged();
}

void BulbulProcessor::setCorner (int corner, const Sound& s, const juce::String& name)
{
    corner = juce::jlimit (0, 3, corner);
    if (! anyCornerStored())
        for (int c = 0; c < 4; ++c) corners[(size_t) c] = s;     // the first store fills every corner
    corners[(size_t) corner] = s;
    cornerNames[(size_t) corner] = name;
    cornerStored[(size_t) corner] = true;
    lastPadX = getParam ("padX"); lastPadY = getParam ("padY");
    lastBlend = blendCorners (lastPadX, lastPadY);
    offsetsExist = false;
}

void BulbulProcessor::storeCorner (int corner)
{
    // named after the sound; the time is added when another corner already has that name
    juce::String name = currentName.isNotEmpty() && currentName != "Pad blend" ? currentName : juce::String ("Stored");
    for (int c = 0; c < 4; ++c)
        if (c != corner && cornerStored[(size_t) c] && cornerNames[(size_t) c] == name)
            name << " " << juce::Time::getCurrentTime().formatted ("%H:%M:%S");
    setCorner (corner, captureSound(), name);
}

void BulbulProcessor::renameCorner (int corner, const juce::String& name)
{
    corner = juce::jlimit (0, 3, corner);
    if (cornerStored[(size_t) corner] && name.trim().isNotEmpty()) cornerNames[(size_t) corner] = name.trim();
}

void BulbulProcessor::clearCorners()
{
    for (int c = 0; c < 4; ++c) { corners[(size_t) c].clear(); cornerNames[(size_t) c] = {}; cornerStored[(size_t) c] = false; }
    lastBlend.clear();
    offsetsExist = false;
}

bool BulbulProcessor::anyCornerStored() const
{
    for (auto b : cornerStored) if (b) return true;
    return false;
}

juce::String BulbulProcessor::cornerLabel (int c) const
{
    return cornerStored[(size_t) c] ? cornerNames[(size_t) c] : juce::String ("empty");
}

void BulbulProcessor::savePadSet (const juce::String& name)
{
    PadSet ps;
    ps.name = library.uniquePadSetName (name);
    for (int c = 0; c < 4; ++c) ps.corners[(size_t) c] = { cornerStored[(size_t) c] ? cornerNames[(size_t) c] : juce::String(), cornerStored[(size_t) c] ? corners[(size_t) c] : Sound() };
    library.remember ("Save pad set");
    library.padSets.push_back (ps);
    library.save();
}

void BulbulProcessor::loadPadSet (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) library.padSets.size())) return;
    const auto ps = library.padSets[(size_t) index];
    clearCorners();
    for (int c = 0; c < 4; ++c)
        if (! ps.corners[(size_t) c].sound.empty()) setCorner (c, ps.corners[(size_t) c].sound, ps.corners[(size_t) c].name);
    padDirty = true;        // play the blend where the dot is
}

juce::String BulbulProcessor::padReadout() const
{
    if (! anyCornerStored()) return "STORE a sound in A-D to morph";
    if (getParam ("lockSpace") > 0.5f && getParam ("lockPitch") > 0.5f && ! padMovingNow) return "space and pitch held";
    if (padMovingNow) return "moving";
    if (offsetsExist) return "offsets: Back returns to the blend";
    auto w = padWeights();
    int a = 0; for (int c = 1; c < 4; ++c) if (w[(size_t) c] > w[(size_t) a]) a = c;
    int b = a == 0 ? 1 : 0; for (int c = 0; c < 4; ++c) if (c != a && w[(size_t) c] > w[(size_t) b]) b = c;
    static const char* L = "ABCD";
    juce::String s; s << L[a] << " " << juce::roundToInt (w[(size_t) a] * 100.0f) << " %";
    if (w[(size_t) b] > 0.01f) s << "  " << L[b] << " " << juce::roundToInt (w[(size_t) b] * 100.0f) << " %";
    return s;
}

//==============================================================================
// Actions
//==============================================================================
float BulbulProcessor::getParam (const juce::String& id) const
{
    if (auto* v = apvts.getRawParameterValue (id)) return v->load();
    return 0.0f;
}

void BulbulProcessor::setParam (const juce::String& id, float real, bool gesture)
{
    if (auto* prm = apvts.getParameter (id))
    {
        if (gesture) prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (real));
        if (gesture) prm->endChangeGesture();
    }
}

void BulbulProcessor::mutate()
{
    setParam ("seed", (float) ((int) getParam ("seed") % 9999 + 1));
}

juce::String BulbulProcessor::describeNow() const
{
    juce::String s;
    const int sc = juce::jlimit (0, (int) scales().size() - 1, (int) getParam ("scale"));
    s << rootNames()[(int) getParam ("root")] << " " << scales()[(size_t) sc].name;
    s << ". " << ((int) getParam ("clock") == ClockSync ? "Synced, " : "Free, ") << densityText (engine.viewRate.load());
    if (! engine.viewRunning.load()) s << " (waiting for the transport)";
    s << ". " << engine.viewVoices.load() << " voices, " << engine.viewActive.load() << " partials sounding";
    if (getParam ("lock") > 0.0f) s << ". Lock " << juce::roundToInt (getParam ("lock") * 100.0f) << " %";
    if ((int) getParam ("shape") != ShapeSteady) s << ". " << shapeNames()[(int) getParam ("shape")] << " at " << juce::roundToInt (engine.viewCycle.load() * 100.0f) << " % of its cycle";
    // the habitat
    int species = 0;
    for (int si = 0; si < kSpecies; ++si) if (getParam (speciesID (si / kSlots, si % kSlots, "on")) > 0.5f) ++species;
    if (species > 0)
    {
        s << ". " << hourText (engine.viewHour.load()) << ", " << juce::String (getParam ("temp"), 0) << " degrees";
        s << ". " << species << (species == 1 ? " species, " : " species, ") << engine.viewIndivs.load() << " individuals";
        juce::StringArray now;
        for (int f = 0; f < kFamilies; ++f)
            if (const int n = engine.viewCalling[(size_t) f].load(); n > 0) now.add (juce::String (n) + " " + familyName (f).toLowerCase());
        s << (now.isEmpty() ? juce::String (", all quiet") : ", calling now: " + now.joinIntoString (", "));
    }
    if (getParam ("noise") > 0.0f) s << ". Atmosphere noise " << juce::roundToInt (getParam ("noise") * 100.0f) << " %";
    return s;
}

//==============================================================================
// The bestiary
//==============================================================================
juce::String BulbulProcessor::speciesName (int si) const
{
    const int f = si / kSlots, s = si % kSlots;
    return latinName (f, (int) getParam (speciesID (f, s, "seed")));
}

juce::String BulbulProcessor::speciesSummary (int si) const
{
    const int f = si / kSlots, s = si % kSlots;
    auto g = [&] (const char* id) { return getParam (speciesID (f, s, id)); };
    if (g ("on") < 0.5f) return familySingular (f) + " " + juce::String (s + 1) + ": empty";
    const auto kind = kindNames (f)[juce::jlimit (0, 3, (int) g ("kind"))];
    auto word = [] (float v, const char* lo, const char* mid, const char* hi) { return juce::String (v < 0.33f ? lo : v < 0.66f ? mid : hi); };
    juce::String t;
    t << speciesName (si) << ": " << kind.toLowerCase() << ", " << word (g ("size"), "high", "middle", "low") << " voice, "
      << word (g ("tempo"), "slow", "steady", "quick") << ", " << word (g ("purity"), "breathy", "grainy", "pure") << ". "
      << (int) g ("count") << " individuals, " << socialNames()[(int) g ("social")].toLowerCase() << ".";
    return t;
}

BulbulProcessor::Sound BulbulProcessor::speciesSound (int si) const
{
    const int f = si / kSlots, s = si % kSlots;
    Sound out;
    for (auto& gene : geneIDs()) { const auto id = speciesID (f, s, gene); out[id] = getParam (id); }
    return out;
}

void BulbulProcessor::applySpeciesSound (const Sound& snd)
{
    for (auto& [id, v] : snd) setParam (id, v, true);
}

bool BulbulProcessor::geneLocked (int si, const juce::String& gene) const
{
    const int k = mutableGenes().indexOf (gene);
    return k >= 0 && ((locks[(size_t) si] >> k) & 1u) != 0;
}

void BulbulProcessor::setGeneLocked (int si, const juce::String& gene, bool on)
{
    const int k = mutableGenes().indexOf (gene);
    if (k < 0) return;
    if (on) locks[(size_t) si] |= (1u << k); else locks[(size_t) si] &= ~(1u << k);
}

float BulbulProcessor::branchLength (int si, int b) const
{
    juce::ignoreUnused (si);
    return 0.35f + 0.65f * (float) b / 7.0f;
}

juce::String BulbulProcessor::branchName (int si, int b) const
{
    const int f = si / kSlots;
    const auto& br = branches[(size_t) si][(size_t) juce::jlimit (0, 7, b)];
    const auto it = br.find (speciesID (f, si % kSlots, "seed"));
    if (it == br.end()) return {};
    const auto name = latinName (f, (int) it->second);
    static const char* var[] = { "alba", "nocturna", "mirabilis", "lenta", "aurea", "minor", "errans", "obscura" };
    const auto seedIt = seedSound[(size_t) si].find (speciesID (f, si % kSlots, "seed"));
    const bool sameSeed = seedIt != seedSound[(size_t) si].end() && (int) seedIt->second == (int) it->second;
    return sameSeed ? name.upToFirstOccurrenceOf (" ", false, false) + " var. " + var[b] : name;
}

void BulbulProcessor::growBranches (int si, float length)
{
    const int f = si / kSlots, s = si % kSlots;
    lastLength[(size_t) si] = length;
    if (auditioning[(size_t) si] < 0) seedSound[(size_t) si] = speciesSound (si);
    const auto& base = seedSound[(size_t) si];
    juce::Random rnd ((juce::int64) juce::Time::getHighResolutionTicks());
    auto gauss = [&rnd] { float u = juce::jmax (1.0e-6f, rnd.nextFloat()), v = rnd.nextFloat(); return std::sqrt (-2.0f * std::log (u)) * std::cos (6.2831853f * v); };
    for (int b = 0; b < 8; ++b)
    {
        Sound br = base;
        const float d = juce::jlimit (0.02f, 1.5f, length * branchLength (si, b));
        for (auto& gene : mutableGenes())
        {
            if (geneLocked (si, gene)) continue;
            const auto id = speciesID (f, s, gene);
            float v = br[id];
            if (gene == "kind") { if (rnd.nextFloat() < d * 0.45f) v = (float) rnd.nextInt (4); }
            else if (gene == "shapes")
            {
                int m = (int) v;
                for (int k = 0; k < 6; ++k) if (rnd.nextFloat() < d * 0.3f) m ^= (1 << k);
                if (m == 0) m = 1 << rnd.nextInt (6);
                v = (float) m;
            }
            else
            {
                v += gauss() * d * 0.32f;
                if (v < 0.0f) v = -v;
                if (v > 1.0f) v = 2.0f - v;
                v = juce::jlimit (0.0f, 1.0f, v);
            }
            br[id] = v;
        }
        if (d > 0.45f) br[speciesID (f, s, "seed")] = (float) (1 + rnd.nextInt (9999));
        br[speciesID (f, s, "on")] = 1.0f;
        branches[(size_t) si][(size_t) b] = br;
    }
}

void BulbulProcessor::auditionBranch (int si, int b)
{
    if (branches[(size_t) si][0].empty()) growBranches (si, 0.5f);
    if (auditioning[(size_t) si] < 0) seedSound[(size_t) si] = speciesSound (si);
    auditioning[(size_t) si] = juce::jlimit (0, 7, b);
    applySpeciesSound (branches[(size_t) si][(size_t) auditioning[(size_t) si]]);
}

void BulbulProcessor::backToSeed (int si)
{
    if (auditioning[(size_t) si] >= 0 && ! seedSound[(size_t) si].empty()) applySpeciesSound (seedSound[(size_t) si]);
    auditioning[(size_t) si] = -1;
}

void BulbulProcessor::adoptBranch (int si)
{
    if (! seedSound[(size_t) si].empty())
    {
        auto& l = lineage[(size_t) si];
        l.push_back (seedSound[(size_t) si]);
        if (l.size() > 12) l.erase (l.begin());
    }
    auditioning[(size_t) si] = -1;
    seedSound[(size_t) si] = speciesSound (si);
    growBranches (si, lastLength[(size_t) si] > 0.0f ? lastLength[(size_t) si] : 0.5f);
}

void BulbulProcessor::goToLineage (int si, int index)
{
    auto& l = lineage[(size_t) si];
    if (! juce::isPositiveAndBelow (index, (int) l.size())) return;
    const auto snd = l[(size_t) index];
    l.erase (l.begin() + index, l.end());
    auditioning[(size_t) si] = -1;
    applySpeciesSound (snd);
    seedSound[(size_t) si] = snd;
    growBranches (si, lastLength[(size_t) si] > 0.0f ? lastLength[(size_t) si] : 0.5f);
}

void BulbulProcessor::randomSpecies (int si)
{
    const int f = si / kSlots, s = si % kSlots;
    juce::Random rnd ((juce::int64) juce::Time::getHighResolutionTicks());
    Sound snd = speciesSound (si);
    if (! seedSound[(size_t) si].empty() && getParam (speciesID (f, s, "on")) > 0.5f)
    {
        auto& l = lineage[(size_t) si];
        l.push_back (speciesSound (si));
        if (l.size() > 12) l.erase (l.begin());
    }
    for (auto& gene : mutableGenes())
    {
        if (geneLocked (si, gene)) continue;
        const auto id = speciesID (f, s, gene);
        if (gene == "kind") snd[id] = (float) rnd.nextInt (4);
        else if (gene == "shapes") snd[id] = (float) (1 + rnd.nextInt (63));
        else snd[id] = rnd.nextFloat();
    }
    snd[speciesID (f, s, "seed")] = (float) (1 + rnd.nextInt (9999));
    snd[speciesID (f, s, "on")] = 1.0f;
    if (getParam (speciesID (f, s, "count")) < 0.5f) snd[speciesID (f, s, "count")] = 3.0f;
    auditioning[(size_t) si] = -1;
    applySpeciesSound (snd);
    seedSound[(size_t) si] = snd;
    growBranches (si, lastLength[(size_t) si] > 0.0f ? lastLength[(size_t) si] : 0.5f);
}

//==============================================================================
// Timer: MIDI-learned CCs, the pad, the shared library
//==============================================================================
void BulbulProcessor::timerCallback()
{
    const auto scope = ccFifo.read (ccFifo.getNumReady());
    auto apply = [this] (int start, int size)
    {
        auto& ps = getParameters();
        for (int i = 0; i < size; ++i)
        {
            const auto [idx, v] = ccQueue[(size_t) (start + i)];
            if (juce::isPositiveAndBelow (idx, ps.size()))
                ps[idx]->setValueNotifyingHost (v);
        }
    };
    apply (scope.startIndex1, scope.blockSize1);
    apply (scope.startIndex2, scope.blockSize2);

    applyPad (padDirty);
    padDirty = false;

    static int libTicks = 0;
    if (++libTicks >= 60)
    {
        libTicks = 0;
        if (library.reloadIfChanged() && onSoundChanged) onSoundChanged();
    }
}

//==============================================================================
// MIDI learn
//==============================================================================
int BulbulProcessor::paramIndex (const juce::String& id) const
{
    if (auto* p = apvts.getParameter (id)) return p->getParameterIndex();
    return -1;
}
void BulbulProcessor::startMidiLearn (const juce::String& id) { learnIndex.store (paramIndex (id)); }
void BulbulProcessor::clearMidiLearn (const juce::String& id)
{
    const int idx = paramIndex (id);
    for (auto& c : ccMap) if (c.load() == idx) c.store (-1);
}
bool BulbulProcessor::isLearning (const juce::String& id) const
{
    return learnIndex.load() >= 0 && learnIndex.load() == paramIndex (id);
}
juce::String BulbulProcessor::midiLearnInfo (const juce::String& id) const
{
    const int idx = paramIndex (id);
    for (int cc = 0; cc < 128; ++cc) if (ccMap[(size_t) cc].load() == idx) return "CC " + juce::String (cc);
    return {};
}

//==============================================================================
// State
//==============================================================================
void BulbulProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("soundName", currentName, nullptr);
    state.setProperty ("soundIndex", currentFactory, nullptr);
    juce::Array<juce::var> cs;
    for (int c = 0; c < 4; ++c)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name", cornerNames[(size_t) c]);
        o->setProperty ("stored", cornerStored[(size_t) c]);
        o->setProperty ("sound", soundToVar (corners[(size_t) c]));
        cs.add (juce::var (o));
    }
    state.setProperty ("corners", juce::JSON::toString (cs, true), nullptr);

    juce::ValueTree map ("MIDIMAP");
    auto& ps = getParameters();
    for (int cc = 0; cc < 128; ++cc)
    {
        const int idx = ccMap[(size_t) cc].load();
        if (idx < 0 || idx >= ps.size()) continue;
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (ps[idx]))
        {
            juce::ValueTree e ("CC");
            e.setProperty ("cc", cc, nullptr);
            e.setProperty ("param", rp->getParameterID(), nullptr);
            map.appendChild (e, nullptr);
        }
    }
    juce::StringArray lk;
    for (auto l : locks) lk.add (juce::String ((int) l));
    state.setProperty ("geneLocks", lk.joinIntoString (","), nullptr);
    state.removeChild (state.getChildWithName ("MIDIMAP"), nullptr);
    state.appendChild (map, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void BulbulProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);

    for (auto& c : ccMap) c.store (-1);
    for (const auto& e : state.getChildWithName ("MIDIMAP"))
    {
        const int cc = e.getProperty ("cc");
        const int idx = paramIndex (e.getProperty ("param").toString());
        if (juce::isPositiveAndBelow (cc, 128) && idx >= 0) ccMap[(size_t) cc].store (idx);
    }

    const auto cornerVar = juce::JSON::parse (state.getProperty ("corners").toString());
    if (auto* arr = cornerVar.getArray())
        for (int c = 0; c < juce::jmin (4, arr->size()); ++c)
        {
            corners[(size_t) c] = varToSound ((*arr)[c]["sound"]);
            cornerNames[(size_t) c] = (*arr)[c]["name"].toString();
            cornerStored[(size_t) c] = (bool) (*arr)[c].getProperty ("stored", true) && ! corners[(size_t) c].empty();
        }
    {
        const auto lk = juce::StringArray::fromTokens (state.getProperty ("geneLocks").toString(), ",", "");
        for (int si = 0; si < kSpecies; ++si) locks[(size_t) si] = si < lk.size() ? (uint32_t) lk[si].getIntValue() : 0u;
    }
    currentName = state.getProperty ("soundName", currentName).toString();
    currentFactory = (int) state.getProperty ("soundIndex", currentFactory);

    apvts.replaceState (state);
    // the session keeps the sound that plays: the pad does not overwrite it on load
    lastPadX = getParam ("padX"); lastPadY = getParam ("padY");
    if (anyCornerStored()) lastBlend = blendCorners (lastPadX, lastPadY); else lastBlend.clear();
    padDirty = false;

    if (onSoundChanged) onSoundChanged();
}

juce::AudioProcessorEditor* BulbulProcessor::createEditor()
{
   #if BULBUL_NO_EDITOR
    return nullptr;
   #else
    return new BulbulEditor (*this);
   #endif
}

#if ! BULBUL_NO_EDITOR
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BulbulProcessor(); }
#endif
