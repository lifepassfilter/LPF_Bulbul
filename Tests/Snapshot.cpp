// Renders the editor to PNG files (every page, a few themes) for a visual check. Not part of the plugin.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/bulbul_shots");
    outDir.createDirectory();

    BulbulProcessor proc;
    proc.setPlayConfigDetails (0, bulbul::kMaxOut, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    proc.forceFreeClock = true;
    juce::SharedResourcePointer<bulbului::Settings> settings;
    settings->showHelpOnStart = false;

    auto run = [&proc] (double seconds, int ch)
    {
        juce::AudioBuffer<float> b (ch, 512);
        juce::MidiBuffer m;
        for (int i = 0; i < (int) (seconds * 48000 / 512); ++i) { b.clear(); proc.processBlock (b, m); }
    };

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* content = dynamic_cast<bulbului::Content*> (ed->getChildComponent (0));
    auto shot = [&] (const juce::String& name)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (400);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto f = outDir.getChildFile (name + ".png");
        f.deleteFile();
        if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
    };

    proc.chooseFactory (proc.findFactory ("Dawn Chorus"));
    proc.setParam ("cycle", 16.0f);
    run (22.0, 2);
    proc.storeCorner (0); proc.chooseFactory (proc.findFactory ("Off-scale Swarm")); proc.storeCorner (3);
    proc.chooseFactory (proc.findFactory ("Dawn Chorus"));
    proc.setParam ("cycle", 16.0f);
    proc.setParam ("l1_on", 1.0f); proc.setParam ("l2_on", 1.0f);
    run (20.0, 2);
    const char* pages[] = { "0_habitat", "0b_species", "1_pitch", "2_spectrum", "3_envelope_density", "4_space", "5_lfos_morph" };
    for (int i = 2; i < 7; ++i) { content->showTab (i); run (0.5, 2); shot (pages[i]); }
    proc.chooseFactory (proc.findFactory ("Very Slow Light")); proc.setParam ("density", 0.05f); content->showTab (4); run (30.0, 2); shot ("3b_slow_light");
    proc.chooseFactory (proc.findFactory ("Spectral Vortex"));
    proc.setParam ("output", 17.0f); proc.setParam ("height", 2.0f); proc.setParam ("density", 2.0f);
    content->showTab (5); run (8.0, 12); shot ("4b_space_714");
    proc.setParam ("output", 0.0f);
    // v0.3: the habitat
    proc.chooseFactory (proc.findFactory ("Island Dawn"));
    proc.setParam ("dayFollow", 0.0f); proc.setParam ("hour", 6.3f);
    content->showTab (0); run (20.0, 2); shot ("0_habitat");
    content->showTab (1); proc.auditionBranch (bulbul::kSlots * bulbul::FBirds, 2); run (6.0, 2); shot ("0b_species");
    proc.setParam ("output", 17.0f); content->showTab (0); run (8.0, 12); shot ("0c_habitat_714");
    proc.setParam ("output", 0.0f);
    for (int th = 1; th < 4; ++th) { settings->theme = th; settings->changed(); content->showTab (0); run (0.3, 2); shot ("theme" + juce::String (th)); }
    settings->theme = 0; settings->changed();
    content->openHelp(); shot ("help");
    content->closePanels(); content->openDisplay(); shot ("display");
    return 0;
}
