#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "BulbulEngine.h"
#include "Library.h"
#include "Factory.h"

class BulbulProcessor : public juce::AudioProcessor,
                        private juce::Timer
{
public:
    BulbulProcessor();
    ~BulbulProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==========================================================================
    // Used by the editor (message thread)
    bool forceFreeClock = false;     // tests and demos: ignore the host transport

    // Sounds: everything a sound holds, as parameter ID -> value
    using Sound = bulbul::Sound;
    Sound captureSound() const;
    void  applySound (const Sound&, bool respectLocks = false, bool asPadBlend = false);
    const juce::StringArray& soundParamIDs() const { return soundIDs; }
    static bool isSoundParam (const juce::String& id);

    // the sound browser (factory sounds)
    void  stepSound (int direction);
    void  chooseFactory (int index);
    void  chooseSound (const Sound&, const juce::String& name, int factoryIndex = -1);
    void  browserUndo();
    bool  canBrowserUndo() const { return ! previousSound.empty(); }
    int   currentFactory = 0;
    juce::String currentName;
    std::vector<bulbul::FactoryBank> factory;
    std::vector<std::pair<int, int>> factoryFlat;     // bank, cell for each factory sound
    int   numFactorySounds() const { return (int) factoryFlat.size(); }
    const bulbul::Cell& factoryCell (int index) const;
    int   findFactory (const juce::String& name) const;

    // XY pad: four corners, each a whole sound
    std::array<Sound, 4> corners;
    std::array<juce::String, 4> cornerNames;
    std::array<bool, 4> cornerStored { false, false, false, false };
    void setCorner (int corner, const Sound&, const juce::String& name);
    void storeCorner (int corner);
    void renameCorner (int corner, const juce::String&);
    void clearCorners();
    bool anyCornerStored() const;
    juce::String cornerLabel (int corner) const;
    void savePadSet (const juce::String& name);
    void loadPadSet (int index);
    int  currentUserBank = -1, currentUserCell = -1;
    void padBack();
    bool padHasOffsets() const { return offsetsExist; }
    juce::String padReadout() const;
    std::array<float, 4> padWeights() const;
    bool padMoving() const { return padMovingNow; }
    void updatePadNow() { applyPad (false); }

    // actions
    void mutate();                                  // a new seed: new draws for every event
    void setParam (const juce::String& id, float realValue, bool gesture = true);
    float getParam (const juce::String& id) const;
    juce::String describeNow() const;               // plain-language summary (screen readers, status)

    // MIDI learn
    void startMidiLearn (const juce::String& paramID);
    void clearMidiLearn (const juce::String& paramID);
    juce::String midiLearnInfo (const juce::String& paramID) const;
    bool isLearning (const juce::String& paramID) const;

    // The bestiary: species tools (message thread)
    static int speciesIndex (int family, int slot) { return family * bulbul::kSlots + slot; }
    juce::String speciesName (int si) const;                    // "Mugraornis muruaris"
    juce::String speciesSummary (int si) const;                 // one plain sentence
    Sound speciesSound (int si) const;                          // its genes, as parameter ID -> value
    void  applySpeciesSound (const Sound&);
    void  growBranches (int si, float length);                  // eight mutations around the seed
    void  auditionBranch (int si, int branch);                  // hear a branch (the seed is kept)
    void  backToSeed (int si);
    void  adoptBranch (int si);                                 // the branch becomes the new seed
    void  randomSpecies (int si);                               // a brand new species in this slot
    void  goToLineage (int si, int index);
    bool  geneLocked (int si, const juce::String& gene) const;
    void  setGeneLocked (int si, const juce::String& gene, bool locked);
    std::array<std::array<Sound, 8>, bulbul::kSpecies> branches;
    std::array<Sound, bulbul::kSpecies> seedSound;
    std::array<int, bulbul::kSpecies> auditioning {};
    std::array<std::vector<Sound>, bulbul::kSpecies> lineage;
    std::array<uint32_t, bulbul::kSpecies> locks {};
    juce::String branchName (int si, int branch) const;
    float branchLength (int si, int branch) const;
    std::array<float, bulbul::kSpecies> lastLength {};

    juce::AudioProcessorValueTreeState apvts;
    bulbul::Engine engine;
    bulbul::Library library;
    std::function<void()> onSoundChanged;        // editor refresh

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void readParams (bulbul::Params&);
    int  paramIndex (const juce::String& id) const;
    void timerCallback() override;
    void applyPad (bool force);
    Sound blendCorners (float x, float y) const;

    juce::MidiBuffer midiOut;
    juce::StringArray soundIDs;
    bulbul::Params params;
    std::vector<std::pair<juce::String, std::atomic<float>*>> raw;
    std::array<std::array<std::atomic<float>*, 4>, bulbul::kFamilies> famRaw {};
    std::array<std::array<std::atomic<float>*, 16>, bulbul::kSpecies> spRaw {};

    std::vector<Sound> previousSound;
    std::vector<juce::String> previousName;

    float lastPadX = -1.0f, lastPadY = -1.0f;
    Sound lastBlend;
    bool  offsetsExist = false, padMovingNow = false, padDirty = true;
    int   padIdleTicks = 0;

    std::array<std::atomic<int>, 128> ccMap;
    std::atomic<int> learnIndex { -1 };
    juce::AbstractFifo ccFifo { 512 };
    std::array<std::pair<int, float>, 512> ccQueue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BulbulProcessor)
};
