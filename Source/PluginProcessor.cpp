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
    auto leashAttr()
    {
        return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            const char* w = v < 0.05f ? "strict" : v < 0.3f ? "alive" : v < 0.6f ? "wandering" : v < 0.85f ? "wild" : "feral";
            return juce::String (juce::roundToInt (v * 100.0f)) + " % (" + w + ")";
        });
    }
    auto syrinxAttr()
    {
        return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            const int r = v < 0.02f ? 0 : v < 0.25f ? 1 : v < 0.5f ? 2 : v < 0.75f ? 3 : 4;
            return juce::String (juce::roundToInt (v * 100.0f)) + " % (" + regimeNames()[r].toLowerCase() + ")";
        });
    }
    auto noteAttr() { return juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::MidiMessage::getMidiNoteName (v, true, true, 4); }); }

    // Parameters that do not belong to a sound: kept with the session only.
    const juce::StringArray& sessionOnlyIDs()
    {
        static const juce::StringArray ids { "drone", "droneNote", "glide", "out", "padX", "padY", "bendRange", "lockSpace", "lockPitch",
                                             "output", "frontCentre", "useCentre", "lfe", "root" };
        return ids;
    }
    bool isLocationParam (const juce::String& id)     // "Lock space" keeps these
    {
        static const juce::StringArray a { "placeBy", "spread", "height", "swarm", "orbit", "orbitByPitch", "roomSize", "doppler", "dopplerWild", "scatter" };
        return a.contains (id);
    }
    bool isPitchParam (const juce::String& id)        // "Lock pitch" keeps these
    {
        static const juce::StringArray a { "transpose", "interval", "tuning", "snap", "stretch", "shift" };
        return a.contains (id);
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BulbulProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p] (auto* x) { p.emplace_back (x); };
    const NR unit (0.0f, 1.0f, 0.001f);

    // Play
    add (new APB (pid ("drone"), "Drone", true));
    add (new API (pid ("droneNote"), "Drone Note", 12, 108, 48, noteAttr()));
    add (new API (pid ("voices"), "Voices", 1, kVoices, 4));
    add (new APF (pid ("attack"), "Attack", skewed (0.002f, 20.0f, 0.5f, 0.001f), 0.05f, secAttr()));
    add (new APF (pid ("release"), "Release", skewed (0.01f, 30.0f, 2.0f, 0.001f), 1.5f, secAttr()));
    add (new APF (pid ("porta"), "Portamento", skewed (0.0f, 5.0f, 0.4f, 0.001f), 0.0f, secAttr()));
    add (new APF (pid ("glide"), "Glide", skewed (0.0f, 30.0f, 3.0f, 0.001f), 0.3f, secAttr()));
    add (new APF (pid ("padX"), "Pad X", NR (0.0f, 1.0f, 0.0001f), 1.0f, numAttr (2)));
    add (new APF (pid ("padY"), "Pad Y", NR (0.0f, 1.0f, 0.0001f), 1.0f, numAttr (2)));
    add (new APB (pid ("lockSpace"), "Lock Space", false));
    add (new APB (pid ("lockPitch"), "Lock Pitch", false));
    add (new API (pid ("bendRange"), "Bend Range", 0, 24, 2));
    add (new APF (pid ("out"), "Out", NR (-60.0f, 6.0f, 0.1f), 0.0f, dbAttr()));

    // Source
    add (new APC (pid ("source"), "Source", sourceNames(), SrcSeries));
    add (new APF (pid ("partials"), "Partials", skewed (1.0f, (float) kPartials, 24.0f, 0.01f), 32.0f, partialsAttr()));
    add (new APF (pid ("tilt"), "Tilt", NR (-24.0f, 12.0f, 0.1f), -6.0f, dbOctAttr()));
    add (new APF (pid ("oddEven"), "Odd / Even", NR (-1.0f, 1.0f, 0.001f), 0.0f, numAttr (2)));
    add (new APF (pid ("stretch"), "Stretch", NR (-1.0f, 1.0f, 0.001f), 0.0f, numAttr (2)));
    add (new APF (pid ("shift"), "Shift", symmetric (-1000.0f, 1000.0f, 0.4f, 0.1f), 0.0f, hzAttr()));
    add (new APF (pid ("air"), "Air", unit, 0.0f, pctAttr()));
    add (new APF (pid ("bloom"), "Bloom", skewed (0.0f, 10.0f, 1.0f, 0.001f), 0.0f, secAttr()));
    add (new APC (pid ("keyMode"), "Keys", keyModeNames(), KeyTranspose));
    add (new API (pid ("root"), "Sample Root", 0, 127, 60, noteAttr()));
    add (new APF (pid ("position"), "Position", unit, 0.0f, pctAttr()));
    add (new APF (pid ("scan"), "Scan", symmetric (-4.0f, 4.0f, 0.5f, 0.001f), 1.0f, xAttr()));
    add (new APF (pid ("transpose"), "Transpose", NR (-24.0f, 24.0f, 0.01f), 0.0f, stAttr()));
    add (new APF (pid ("regionWidth"), "Region Width", skewed (0.5f, 36.0f, 6.0f, 0.01f), 6.0f, stAttr()));

    // Leash
    add (new APF (pid ("leash"), "Leash", unit, 0.0f, leashAttr()));
    add (new APF (pid ("drift"), "Drift", NR (0.0f, 2.0f, 0.001f), 1.0f, xAttr()));
    add (new APF (pid ("leaps"), "Leaps", NR (0.0f, 2.0f, 0.001f), 1.0f, xAttr()));
    add (new APF (pid ("flicker"), "Flicker", NR (0.0f, 2.0f, 0.001f), 1.0f, xAttr()));
    add (new APF (pid ("wander"), "Wander", NR (0.0f, 2.0f, 0.001f), 1.0f, xAttr()));
    add (new API (pid ("seed"), "Seed", 1, 9999, 1));
    add (new APC (pid ("tuning"), "Tuning", tuningNames(), TuneFree));
    add (new APF (pid ("snap"), "Snap", unit, 1.0f, pctAttr()));

    // Lenses
    add (new APF (pid ("mirror"), "Mirror", unit, 0.0f, pctAttr()));
    add (new APF (pid ("pivot"), "Pivot", skewed (40.0f, 8000.0f, 800.0f, 0.1f), 800.0f, hzAttr()));
    add (new APF (pid ("fold"), "Fold", skewed (200.0f, 20000.0f, 3000.0f, 1.0f), 20000.0f,
                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v >= 19999.0f ? juce::String ("off") : juce::String (v / 1000.0f, 2) + " kHz"; })));
    add (new APF (pid ("shuffle"), "Shuffle", unit, 0.0f, pctAttr()));
    add (new APF (pid ("crush"), "Crush", unit, 0.0f, pctAttr()));
    add (new APF (pid ("life"), "Life", unit, 0.0f, pctAttr()));
    add (new APC (pid ("lifeRule"), "Life Rule", lifeRuleNames(), 2));
    add (new APF (pid ("lifeRate"), "Life Rate", skewed (0.1f, 40.0f, 4.0f, 0.01f), 4.0f, hzAttr()));

    // Song
    add (new APF (pid ("song"), "Song", unit, 0.0f, pctAttr()));
    add (new APC (pid ("songStyle"), "Song Style", songStyleNames(), StyleMixed));
    add (new APF (pid ("songRate"), "Song Rate", skewed (0.25f, 4.0f, 1.0f, 0.001f), 1.0f, xAttr()));
    add (new APF (pid ("songRange"), "Song Range", NR (0.0f, 24.0f, 0.1f), 7.0f, stAttr()));
    add (new APF (pid ("chorus"), "Chorus", unit, 0.0f, pctAttr()));
    add (new APB (pid ("songSync"), "Song Sync", false));

    // Syrinx
    add (new APF (pid ("syrinx"), "Syrinx", unit, 0.0f, syrinxAttr()));
    add (new APF (pid ("interval"), "Interval", NR (-24.0f, 24.0f, 0.01f), 7.0f, stAttr()));

    // Niches
    add (new APC (pid ("nicheMode"), "Niche Mode", nicheModeNames(), NicheOff));
    add (new APF (pid ("niche"), "Niche", unit, 0.7f, pctAttr()));
    add (new APF (pid ("nicheSens"), "Niche Sensitivity", unit, 0.5f, pctAttr()));

    // Space
    add (new APC (pid ("placeBy"), "Place By", placeByNames(), PlaceFrequency));
    add (new APF (pid ("spread"), "Spread", unit, 0.7f, pctAttr()));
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

    // LFOs
    static const int defDest[] = { DLeash, DSyrinx, DOrbit, DTilt };
    for (int i = 1; i <= kLfos; ++i)
    {
        const juce::String id = "l" + juce::String (i) + "_";
        const juce::String n = "LFO " + juce::String (i) + " ";
        add (new APB (pid (id + "on"), n + "On", false));
        add (new APC (pid (id + "shape"), n + "Shape", lfoShapeNames(), 0));
        add (new APC (pid (id + "dest"), n + "Destination", lfoDestNames(), defDest[i - 1]));
        add (new APF (pid (id + "rate"), n + "Rate", skewed (0.01f, 40.0f, 1.0f, 0.001f), 0.2f, hzAttr()));
        add (new APF (pid (id + "depth"), n + "Depth", NR (-1.0f, 1.0f, 0.001f), 0.3f, bipctAttr()));
    }
    return { p.begin(), p.end() };
}

// VST3 cannot describe a bus of "N discrete channels", so a host such as Reaper falls back to
// stereo. An Ambisonics bus of the same size (or the next size up) is describable and gives the
// host plain channels 1..N, in order. AU and the standalone app keep plain discrete channels.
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
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", defaultOutputBus (kMaxOut), true)),
      apvts (*this, nullptr, "BULBUL", createLayout())
{
    formatManager.registerBasicFormats();
    for (auto& c : ccMap) c.store (-1);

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

    chooseFactory (juce::jmax (0, findFactory ("Dawn Organ")));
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
    const auto in  = layouts.getMainInputChannelSet();
    if (out.isDisabled() || out.size() > 25) return false;
    if (! in.isDisabled() && in.size() > 2) return false;
    // VST3: keep the full-width output bus (see defaultOutputBus).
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
    g.partials = f ("partials"); g.tilt = f ("tilt"); g.oddEven = f ("oddEven"); g.stretch = f ("stretch");
    g.shift = f ("shift"); g.air = f ("air"); g.bloom = f ("bloom");
    g.position = f ("position"); g.scan = f ("scan"); g.transpose = f ("transpose"); g.regionWidth = f ("regionWidth");
    g.leash = f ("leash"); g.drift = f ("drift"); g.leaps = f ("leaps"); g.flicker = f ("flicker"); g.wander = f ("wander");
    g.snap = f ("snap");
    g.mirror = f ("mirror"); g.pivot = f ("pivot"); g.fold = f ("fold"); g.shuffle = f ("shuffle"); g.crush = f ("crush");
    g.life = f ("life"); g.lifeRate = f ("lifeRate");
    g.song = f ("song"); g.songRate = f ("songRate"); g.songRange = f ("songRange"); g.chorus = f ("chorus");
    g.syrinx = f ("syrinx"); g.interval = f ("interval");
    g.niche = f ("niche"); g.nicheSens = f ("nicheSens");
    g.spread = f ("spread"); g.swarm = f ("swarm"); g.orbit = f ("orbit"); g.roomSize = f ("roomSize");
    g.doppler = f ("doppler"); g.scatter = f ("scatter");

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

    p.source = i ("source"); p.keyMode = i ("keyMode"); p.tuning = i ("tuning"); p.lifeRule = i ("lifeRule");
    p.songStyle = i ("songStyle"); p.nicheMode = i ("nicheMode"); p.placeBy = i ("placeBy"); p.height = i ("height");
    p.output = i ("output"); p.voices = i ("voices"); p.seed = i ("seed");
    p.droneNote = i ("droneNote"); p.root = i ("root"); p.bendRange = i ("bendRange");
    p.drone = b ("drone"); p.songSync = b ("songSync"); p.orbitByPitch = b ("orbitByPitch"); p.dopplerWild = b ("dopplerWild");
    p.frontCentre = b ("frontCentre"); p.useCentre = b ("useCentre"); p.lfe = b ("lfe");
    p.attack = f ("attack"); p.release = f ("release"); p.glide = f ("glide"); p.porta = f ("porta"); p.outDb = f ("out");

    p.bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) p.bpm = *bpm;
}

void BulbulProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // MIDI learn / CC mapping (CC 1 also feeds the Leash inside the engine)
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
    engine.process (buffer, getTotalNumInputChannels(), midi, params);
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
    currentUserBank = currentUserCell = -1;
    previousSound = { captureSound() };
    previousName = { currentName };
    applySound (s);
    currentName = name;
    if (factoryIndex >= 0) currentFactory = factoryIndex;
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
    const int src = (int) getParam ("source");
    s << sourceNames()[src];
    if (src == SrcSample) s << (engine.hasSample.load() ? " (" + sampleName + ")" : " (no sample loaded)");
    s << ", " << engine.viewActive.load() << " partials sounding";
    const float L = engine.viewLeash.load();
    s << ". Leash " << juce::roundToInt (L * 100.0f) << " %";
    if (getParam ("syrinx") > 0.0f) s << ". Syrinx: " << regimeNames()[engine.viewRegime.load()].toLowerCase();
    if (getParam ("song") > 0.0f) s << ". Song " << (engine.viewSinging.load() ? "singing" : "resting");
    if ((int) getParam ("nicheMode") != NicheOff) s << ". Niches: " << nicheModeNames()[(int) getParam ("nicheMode")].toLowerCase();
    return s;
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
// Sample: read, analysed into partial tracks, handed to the engine
//==============================================================================
bool BulbulProcessor::loadSample (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 64) return false;
    const auto maxLen = (juce::int64) (300.0 * reader->sampleRate);     // up to 5 minutes
    const int len = (int) juce::jmin (reader->lengthInSamples, maxLen);
    juce::AudioBuffer<float> data ((int) juce::jlimit (1u, 2u, reader->numChannels), len);
    reader->read (&data, 0, len, 0, true, data.getNumChannels() > 1);
    modelReady (analyse (data, reader->sampleRate), file.getFileName(), file.getFullPathName());
    return true;
}

bool BulbulProcessor::loadSampleBuffer (const juce::AudioBuffer<float>& data, double rate, const juce::String& name)
{
    if (data.getNumSamples() < 64) return false;
    modelReady (analyse (data, rate), name, {});
    return true;
}

void BulbulProcessor::modelReady (std::unique_ptr<SpectralModel> m, const juce::String& name, const juce::String& path)
{
    // display strip: energy and brightness per column
    const int cols = 512;
    overviewEnergy.assign ((size_t) cols, 0.0f);
    overviewCentroid.assign ((size_t) cols, 0.0f);
    for (int c = 0; c < cols; ++c)
    {
        const int f0 = c * m->frames / cols, f1 = juce::jmax (f0 + 1, (c + 1) * m->frames / cols);
        float e = 0.0f, ce = 0.0f; int n = 0;
        for (int f = f0; f < juce::jmin (f1, m->frames); ++f) { e = juce::jmax (e, m->energy[(size_t) f]); ce += m->centroid[(size_t) f]; ++n; }
        overviewEnergy[(size_t) c] = e;
        overviewCentroid[(size_t) c] = n > 0 ? ce / (float) n : 0.0f;
    }
    sampleSeconds = m->seconds;
    const int rootNote = juce::jlimit (0, 127, juce::roundToInt (69.0f + 12.0f * std::log2 (juce::jmax (8.0f, m->rootHz) / 440.0f)));
    engine.setModel (std::move (m));
    setParam ("root", (float) rootNote, false);
    sampleName = name;
    samplePath = path;
    apvts.state.setProperty ("samplePath", samplePath, nullptr);
    if (onSoundChanged) onSoundChanged();
}

//==============================================================================
// State
//==============================================================================
void BulbulProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("samplePath", samplePath, nullptr);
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
    currentName = state.getProperty ("soundName", currentName).toString();
    currentFactory = (int) state.getProperty ("soundIndex", currentFactory);

    apvts.replaceState (state);
    // the session keeps the sound that plays: the pad does not overwrite it on load
    lastPadX = getParam ("padX"); lastPadY = getParam ("padY");
    if (anyCornerStored()) lastBlend = blendCorners (lastPadX, lastPadY); else lastBlend.clear();
    padDirty = false;

    const juce::File f (state.getProperty ("samplePath").toString());
    if (f.existsAsFile())
    {
        const float savedRoot = getParam ("root");      // the session's root wins over the guess
        loadSample (f);
        setParam ("root", savedRoot, false);
    }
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
