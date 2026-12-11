// Bulbul (Life Pass Filter) — editor. Accessibility first: themes, colour-blind palettes,
// readable fonts, UI size, full keyboard control, screen-reader titles / descriptions /
// announcements, plain-language hints for every control.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <optional>
#include <set>
#include "PluginProcessor.h"
#include "ui/Theme.h"
#include "ui/Descriptions.h"

namespace bulbului
{
class Content;

//==============================================================================
class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    explicit LookAndFeel (Settings& s) : settings (s) { refresh(); }
    void refresh();
    const Theme& theme() const { return t; }
    Settings& settings;

    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override        { return settings.body (14.0f); }
    juce::Font getLabelFont (juce::Label& l) override              { return l.getFont().getHeight() > 0 ? settings.body (l.getFont().getHeight()) : settings.body (13.0f); }
    juce::Font getPopupMenuFont() override                         { return settings.body (15.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return settings.display (15.0f); }
    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
    void drawListBoxBackground (juce::Graphics& g, int w, int h);

private:
    Theme t;
};

//==============================================================================
template <class Base>
class Focusable : public Base
{
public:
    using Base::Base;
    std::function<void (bool)> onFocusChange;
    void focusGained (juce::Component::FocusChangeType c) override { Base::focusGained (c); if (onFocusChange) onFocusChange (true); }
    void focusLost   (juce::Component::FocusChangeType c) override { Base::focusLost (c);   if (onFocusChange) onFocusChange (false); }
};

class Control : public juce::Component
{
public:
    Control (const juce::String& paramID, const juce::String& label, const juce::String& a11y = {});
    void mouseEnter (const juce::MouseEvent&) override;
    void paintOverChildren (juce::Graphics&) override;
protected:
    void focusChanged (bool);
    void showHint();
    juce::String id, labelText, hint, a11yTitle;
    bool focused = false;
};

class Knob : public Control, private juce::Timer
{
public:
    Knob (BulbulProcessor&, const juce::String& paramID, const juce::String& label, const juce::String& a11y = {}, bool compact = false);
    void resized() override;
    void paint (juce::Graphics&) override;
    void setDimmed (bool d) { if (d != dimmed) { dimmed = d; slider.setAlpha (d ? 0.4f : 1.0f); repaint(); } }
private:
    class S : public Focusable<juce::Slider>
    {
    public:
        std::function<void()> onMenu, onLearn;
        bool keyPressed (const juce::KeyPress&) override;
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() && onMenu) onMenu();
            else juce::Slider::mouseDown (e);
        }
    };
    void timerCallback() override;
    void showMenu();
    BulbulProcessor& proc;
    S slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    bool learning = false, compact = false, dimmed = false;
    juce::String lastMapping;
};

class Action : public Control
{
public:
    Action (const juce::String& id, const juce::String& label, const juce::String& buttonText,
            const juce::String& a11y, const juce::String& description);
    void resized() override;
    void paint (juce::Graphics&) override;
    Focusable<juce::TextButton> button;
};

class Choice : public Control
{
public:
    Choice (BulbulProcessor&, const juce::String& paramID, const juce::String& label, const juce::String& a11y = {});
    void setDimmed (bool d) { setAlpha (d ? 0.45f : 1.0f); }
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    Focusable<juce::ComboBox> box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

class Toggle : public Control
{
public:
    Toggle (BulbulProcessor&, const juce::String& paramID, const juce::String& label, const juce::String& a11y = {});
    void setDimmed (bool d) { setAlpha (d ? 0.45f : 1.0f); }
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    Focusable<juce::ToggleButton> btn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

class Section : public juce::Component
{
public:
    Section (juce::String num, juce::String t, int columns, int cellW, int cellH)
        : number (std::move (num)), title (std::move (t)), cols (columns), cw (cellW), ch (cellH)
    {
        setTitle (title);
        setFocusContainerType (FocusContainerType::focusContainer);
        setAccessible (true);
    }
    template <typename C, typename... A> C& add (A&&... args)
    {
        auto* c = new C (std::forward<A> (args)...);
        cells.emplace_back (c);
        addAndMakeVisible (c);
        return *c;
    }
    void addGap() { cells.emplace_back (nullptr); }
    void clear() { for (auto& c : cells) if (c != nullptr) removeChildComponent (c.get()); cells.clear(); }
    void setNote (const juce::String& n) { if (n != note) { note = n; repaint(); } }
    void setTitleText (const juce::String& t) { title = t; setTitle (t); repaint(); }
    int preferredWidth() const  { return cols * cw + 20; }
    int preferredHeight() const { return ((int) cells.size() + cols - 1) / cols * ch + 38; }
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::Rectangle<int> freeArea;      // right of the grid, for a view
private:
    juce::String number, title, note;
    int cols, cw, ch;
    std::vector<std::unique_ptr<juce::Component>> cells;
};

//==============================================================================
// XY pad: four corners hold four sounds; the dot blends between them.
class XYPad : public juce::Component, private juce::Timer
{
public:
    explicit XYPad (BulbulProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override;
    void focusLost (FocusChangeType) override { repaint(); }
    juce::String valueText() const;
    void goToCorner (int c);
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
private:
    void timerCallback() override { repaint(); }
    juce::Rectangle<float> padArea() const;
    juce::Rectangle<float> cornerBox (int c) const;
    int cornerAt (juce::Point<float>) const;
    void set (const juce::MouseEvent&);
    void nudge (float dx, float dy);
    BulbulProcessor& proc;
    juce::RangedAudioParameter& px;
    juce::RangedAudioParameter& py;
    juce::Point<float> shown { 1.0f, 1.0f };
    bool gesture = false;
};

//==============================================================================
// The field: time left to right, frequency up (log). Each generated voice is a line at its
// pitch, from its start to its end; the partials sounding now are dots on the "now" line.
// Below, the density curve over its cycle and where the cycle is.
class FieldView : public juce::Component, private juce::Timer
{
public:
    explicit FieldView (BulbulProcessor&);
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    int displayRate = 0;   // 0 full, 1 eco, 2 off
private:
    void timerCallback() override;
    float yFor (float hz, juce::Rectangle<float> r) const;
    float window = 20.0f;
    BulbulProcessor& proc;
};

// Where the partials are: stereo lane, or the room from above.
class RoomView : public juce::Component, private juce::Timer
{
public:
    explicit RoomView (BulbulProcessor&);
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override;
private:
    void drawCreatures (juce::Graphics&, const Theme&, juce::Rectangle<float> area, juce::Point<float> centre, float radius, bool lane);
    void timerCallback() override { repaint(); }
    BulbulProcessor& proc;
};

// The envelope a generated voice follows (attack, decay, sustain, hold, release).
class EnvView : public juce::Component, private juce::Timer
{
public:
    explicit EnvView (BulbulProcessor& p) : proc (p) { setAccessible (false); startTimerHz (10); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { repaint(); }
    BulbulProcessor& proc;
};

class LfoTrace : public juce::Component, private juce::Timer
{
public:
    LfoTrace (BulbulProcessor& p, int index) : proc (p), k (index) { setAccessible (false); startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    BulbulProcessor& proc;
    int k;
    std::array<float, 120> hist {};
    int head = 0;
};

//==============================================================================
// Seed and branches: one species in the middle, eight mutations around it. Every branch is a
// button (Tab reaches them; Enter plays it). Branch length, Grow and Adopt below.
class Garden : public juce::Component, private juce::Timer
{
public:
    explicit Garden (BulbulProcessor&);
    void setSpecies (int si);
    int  species() const { return si; }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override;
    std::function<void (const juce::String&)> onAnnounce;
private:
    struct Hit : public juce::Button
    {
        Hit() : juce::Button ({}) { setWantsKeyboardFocus (true); }
        void paintButton (juce::Graphics&, bool, bool) override;
    };
    void timerCallback() override;
    juce::Point<float> nodeCentre (int b) const;
    juce::Point<float> seedCentre() const;
    void drawGlyph (juce::Graphics&, const bulbul::Sound& genes, juce::Point<float> c, float w, juce::Colour) const;
    void refreshTitles();
    BulbulProcessor& proc;
    int si = bulbul::kSlots * bulbul::FBirds;
    Hit seedHit;
    std::array<Hit, 8> hits;
    juce::Slider length;
    juce::TextButton growBtn { "GROW NEW BRANCHES" }, adoptBtn { "ADOPT AS SEED" }, newBtn { "NEW SPECIES" };
    juce::String lastTitles;
    int checkTicks = 0;
};

//==============================================================================
class Panel : public juce::Component
{
public:
    Panel (juce::String t) : title (std::move (t)) { setTitle (title); setFocusContainerType (FocusContainerType::keyboardFocusContainer); setWantsKeyboardFocus (true); }
    std::function<void()> onClose;
    void paint (juce::Graphics&) override;
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey && onClose) { onClose(); return true; }
        return false;
    }
    juce::Rectangle<int> card() const { return getLocalBounds().withSizeKeepingCentre (cardW, cardH); }
protected:
    juce::String title;
    int cardW = 560, cardH = 440;
};

class DisplayPanel : public Panel, private Settings::Listener
{
public:
    explicit DisplayPanel (Settings&);
    ~DisplayPanel() override { settings.removeListener (this); }
    void resized() override;
    void paint (juce::Graphics&) override;
    void focusFirst() { themeBox.grabKeyboardFocus(); }
    std::function<void (int)> onDisplayRate;
    int displayRate = 0;
private:
    void displaySettingsChanged() override { sync(); repaint(); }
    void sync();
    Settings& settings;
    juce::ComboBox themeBox, paletteBox, fontBox, scaleBox, rateBox;
    juce::ToggleButton styledBtn { "Styled headings" }, motionBtn { "Reduce motion" }, hintsBtn { "Show hints bar" };
    juce::TextButton closeBtn { "DONE" };
};

class HelpPanel : public Panel
{
public:
    explicit HelpPanel (Settings&);
    void resized() override;
    void paint (juce::Graphics&) override;
    void focusFirst() { startBtn.grabKeyboardFocus(); }
private:
    Settings& settings;
    juce::ToggleButton onStartBtn { "Show this on start" };
    juce::TextButton startBtn { "START" };
};

//==============================================================================
class Content : public juce::Component, private juce::Timer, private Settings::Listener
{
public:
    Content (BulbulProcessor&, Settings&);
    ~Content() override;
    static constexpr int baseW = 1280, baseH = 836;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    void showHint (const juce::String& title, const juce::String& text);
    void announce (const juce::String& text);
    void openDisplay();
    void openHelp();
    void closePanels();
    void showTab (int);
    void soundChanged();
    void showPresetMenu();

    // dialogs, for the preset menu and the pad
    void askText (const juce::String& title, const juce::String& message, const juce::String& initial,
                  std::function<void (const juce::String&)> done, const juce::StringArray& choices = {},
                  int initialChoice = 0, std::function<void (const juce::String&, int)> doneWithChoice = nullptr);
    void confirmThen (const juce::String& title, const juce::String& message, std::function<void()> done);

private:
    void timerCallback() override;
    void displaySettingsChanged() override;
    juce::String statusText() const;

    BulbulProcessor& proc;
    Settings& settings;

    juce::Component main;
    FieldView field;
    RoomView room;

    // top bar
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, keepBtn { "KEEP" }, undoSoundBtn { "UNDO" },
                     mutateBtn { "NEW SEED" }, displayBtn { "DISPLAY" }, helpBtn { "HELP" };
    juce::TextButton soundBtn;                         // the sound's name: opens the preset menu

    // trigger column
    Section trigS { "01", "TRIGGER", 3, 90, 96 };

    // pages
    static constexpr int kTabs = 7;
    juce::TextButton tabHabitat { "HABITAT" }, tabSpecies { "SPECIES" },
                     tabPitch { "PITCH" }, tabSpec { "SPECTRUM & LENSES" }, tabEnv { "ENVELOPE & DENSITY" },
                     tabSpace { "SPACE & OUT" }, tabLfo { "LFOS & MORPH" };
    std::array<juce::TextButton*, kTabs> tabButtons() { return { &tabHabitat, &tabSpecies, &tabPitch, &tabSpec, &tabEnv, &tabSpace, &tabLfo }; }

    // HABITAT
    Section worldS { "11", "WORLD", 3, 92, 96 };
    Section atmS { "12", "ATMOSPHERE", 3, 92, 96 };
    std::array<std::unique_ptr<Section>, bulbul::kFamilies> famS;
    Knob* dayLenK = nullptr; Knob* focusK = nullptr; Knob* breathK = nullptr; Knob* decorK = nullptr;

    // SPECIES
    std::array<juce::TextButton, bulbul::kFamilies> famBtns;
    std::array<juce::TextButton, bulbul::kSlots> slotBtns;
    Garden garden;
    Section genesS { "16", "GENES", 7, 84, 96 };
    std::vector<std::unique_ptr<juce::TextButton>> lockBtns, sylBtns;
    juce::Label lockLabel, sylLabel;
    int specFamily = bulbul::FBirds, specSlot = 0, builtSpecies = -1;
    void selectSpecies (int family, int slot);
    void buildGenes();
    void syncSpeciesUi();
    Section pitchS { "02", "PITCH", 6, 118, 96 };
    Section specS { "03", "SPECTRUM", 4, 100, 96 };
    Section lensS { "04", "LENSES", 4, 100, 96 };
    Section envS { "05", "ENVELOPE", 3, 100, 96 };
    EnvView envView;
    Section densS { "06", "DENSITY OVER TIME", 4, 104, 96 };
    Section spaceS { "07", "SPACE", 5, 100, 96 };
    Section multiS { "08", "MULTICHANNEL / OUT", 3, 112, 96 };
    Section lfoS { "09", "LFOS", 1, 100, 96 };
    struct LfoRow
    {
        std::unique_ptr<Toggle> on;
        std::unique_ptr<Choice> shape, dest;
        std::unique_ptr<Knob> rate, depth;
        std::unique_ptr<LfoTrace> trace;
    };
    std::array<LfoRow, bulbul::kLfos> lfoRows;
    Section morphS { "10", "MORPH", 1, 100, 96 };
    XYPad pad;
    Toggle lockSpaceT, lockPitchT;
    Knob xK, yK, glideK;
    juce::TextButton backBtn { "BACK" };
    std::array<juce::TextButton, 4> storeBtns;

    Knob* gridK = nullptr; Knob* edoK = nullptr; Knob* pivotK = nullptr; Knob* lifeRateK = nullptr;
    Knob* cycleK = nullptr; Knob* amountK = nullptr; Knob* staggerK = nullptr; Knob* stealK = nullptr;
    Choice* gridC = nullptr; Toggle* invertT = nullptr;

    DisplayPanel displayPanel;
    HelpPanel helpPanel;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::String hintTitle, hintText, lastStatus, lastSpoken;
    int tab = 0;
};
} // namespace bulbului

//==============================================================================
class BulbulEditor : public juce::AudioProcessorEditor,
                       public juce::FileDragAndDropTarget,
                       private bulbului::Settings::Listener
{
public:
    explicit BulbulEditor (BulbulProcessor&);
    ~BulbulEditor() override;

    void resized() override;
    void paintOverChildren (juce::Graphics&) override;

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragging = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override             { dragging = false; repaint(); }

private:
    void displaySettingsChanged() override;
    void applyScale();

    BulbulProcessor& proc;
    juce::SharedResourcePointer<bulbului::Settings> settings;
    bulbului::LookAndFeel lnf;
    bulbului::Content content;
    bool dragging = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BulbulEditor)
};
