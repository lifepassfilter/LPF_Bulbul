// Renders the editor to PNG files (every page, a few themes) for a visual check. Not part of the plugin.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/bulbul_shots");
    outDir.createDirectory();
    const juce::File sample (argc > 2 ? argv[2] : "/home/claude/demos/00_source_guitar_phrase.wav");

    BulbulProcessor proc;
    proc.setPlayConfigDetails (0, bulbul::kMaxOut, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    proc.loadSample (sample);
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
    run (4.0, 2);
    proc.storeCorner (0); proc.chooseFactory (proc.findFactory ("Feral Swarm")); proc.storeCorner (3);
    proc.chooseFactory (proc.findFactory ("Pentatonic Rain"));
    proc.setParam ("l1_on", 1.0f); proc.setParam ("l2_on", 1.0f);
    run (2.0, 2);
    const char* pages[] = { "1_source", "2_leash", "3_song", "4_niches", "5_space" };
    for (int i = 0; i < 5; ++i) { content->showTab (i); run (0.5, 2); shot (pages[i]); }
    proc.chooseFactory (proc.findFactory ("Sample Ghost")); content->showTab (0); run (2.0, 2); shot ("1b_sample");
    proc.chooseFactory (proc.findFactory ("Syrinx Sweep")); proc.setParam ("syrinx", 0.62f); content->showTab (2); run (2.0, 2); shot ("3b_syrinx");
    proc.chooseFactory (proc.findFactory ("Slow Vortex"));
    proc.setParam ("output", 17.0f); proc.setParam ("height", 2.0f);
    content->showTab (4); run (3.0, 12); shot ("5b_space_714");
    proc.setParam ("output", 0.0f);
    for (int th = 1; th < 4; ++th) { settings->theme = th; settings->changed(); content->showTab (1); run (0.3, 2); shot ("theme" + juce::String (th)); }
    settings->theme = 0; settings->changed();
    content->openHelp(); shot ("help");
    content->closePanels(); content->openDisplay(); shot ("display");
    return 0;
}
