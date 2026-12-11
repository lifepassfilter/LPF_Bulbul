// Bulbul (Life Pass Filter) — editor. Widgets shared with Facet / Sediments, views of its own.
#include "PluginEditor.h"
#include <map>

using namespace bulbului;

namespace
{
    const Theme& themeOf (juce::Component& c)
    {
        if (auto* l = dynamic_cast<bulbului::LookAndFeel*> (&c.getLookAndFeel())) return l->theme();
        static Theme fallback = Settings().makeTheme();
        return fallback;
    }
    Settings* settingsOf (juce::Component& c)
    {
        if (auto* l = dynamic_cast<bulbului::LookAndFeel*> (&c.getLookAndFeel())) return &l->settings;
        return nullptr;
    }
    juce::Font bodyFont (juce::Component& c, float h, bool bold = false)
    {
        if (auto* s = settingsOf (c)) return s->body (h, bold);
        return juce::Font (juce::FontOptions (h));
    }
    juce::Font displayFont (juce::Component& c, float h)
    {
        if (auto* s = settingsOf (c)) return s->display (h);
        return juce::Font (juce::FontOptions (h, juce::Font::bold));
    }
    // Families: a colour each (and a shape each, so colour is never the only cue)
    juce::Colour familyColour (const Theme& t, int fam)
    {
        if (fam == bulbul::FInsects) return t.mod;
        if (fam == bulbul::FFrogs)   return t.value.interpolatedWith (t.warn, 0.4f).brighter (0.1f);
        return t.warn.interpolatedWith (t.text, 0.45f);
    }
    void focusRing (juce::Graphics& g, juce::Rectangle<float> r, const Theme& t)
    {
        g.setColour (t.focus);
        g.strokePath (chamfer (r.reduced (1.0f), 8.0f), juce::PathStrokeType (2.0f));
    }
}

//==============================================================================
// LookAndFeel
//==============================================================================
void LookAndFeel::refresh()
{
    t = settings.makeTheme();
    setColour (juce::ResizableWindow::backgroundColourId, t.bg);
    setColour (juce::Label::textColourId, t.text);
    setColour (juce::ComboBox::textColourId, t.text);
    setColour (juce::ComboBox::backgroundColourId, t.panel2);
    setColour (juce::ComboBox::outlineColourId, t.line);
    setColour (juce::ComboBox::arrowColourId, t.dim);
    setColour (juce::PopupMenu::backgroundColourId, t.panel2);
    setColour (juce::PopupMenu::textColourId, t.text);
    setColour (juce::PopupMenu::headerTextColourId, t.dim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.value);
    setColour (juce::PopupMenu::highlightedTextColourId, t.light ? t.panel2 : t.bg);
    setColour (juce::TextButton::buttonColourId, t.panel2);
    setColour (juce::TextButton::textColourOffId, t.text);
    setColour (juce::TextButton::textColourOnId, t.bg);
    setColour (juce::ToggleButton::textColourId, t.text);
    setColour (juce::Slider::textBoxTextColourId, t.dim);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::outlineWhenEditingColourId, t.focus);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, t.value.withAlpha (0.4f));
    setColour (juce::TextEditor::textColourId, t.text);
    setColour (juce::TextEditor::backgroundColourId, t.panel2);
    setColour (juce::TextEditor::focusedOutlineColourId, t.focus);
    setColour (juce::CaretComponent::caretColourId, t.value);
    setColour (juce::TooltipWindow::backgroundColourId, t.panel2);
    setColour (juce::TooltipWindow::textColourId, t.text);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float start, float end, juce::Slider& s)
{
    const auto r   = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (5.0f);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
    const auto c   = r.getCentre();
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.0f;
    const float lo = juce::jmin (from, pos), hi = juce::jmax (from, pos);
    const juce::Colour on = s.isEnabled() ? t.value : t.dim;

    // segmented HUD arc
    constexpr int segs = 25;
    const float segAng = (end - start) / (float) segs;
    for (int i = 0; i < segs; ++i)
    {
        const float mid = ((float) i + 0.5f) / (float) segs;
        const bool lit = (mid >= lo && mid <= hi) || (i == 0 && pos <= 0.0f && ! bipolar && false);
        juce::Path seg;
        seg.addCentredArc (c.x, c.y, rad, rad, 0.0f, start + (float) i * segAng + 0.035f, start + (float) (i + 1) * segAng - 0.035f, true);
        g.setColour (lit ? on : t.line);
        g.strokePath (seg, juce::PathStrokeType (lit ? 4.5f : 3.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
    }

    // hub: chamfered square, pointer
    const float hub = rad * 0.52f;
    g.setColour (t.panel2);
    auto hubR = juce::Rectangle<float> (hub * 2.0f, hub * 2.0f).withCentre (c);
    g.fillPath (chamfer (hubR, hub * 0.45f, true, false, true, false));
    g.setColour (t.line);
    g.strokePath (chamfer (hubR, hub * 0.45f, true, false, true, false), juce::PathStrokeType (1.0f));

    const float ang = start + pos * (end - start);
    g.setColour (t.text);
    g.drawLine ({ c.getPointOnCircumference (hub * 0.15f, ang), c.getPointOnCircumference (rad * 0.80f, ang) }, 2.0f);
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    const auto path = chamfer (r, 7.0f);
    g.setColour (on ? t.value : (over ? t.line.brighter (0.15f) : t.panel2));
    g.fillPath (path);
    g.setColour (on ? t.value : t.line);
    g.strokePath (path, juce::PathStrokeType (1.0f));

    // state is also shown as a filled / empty square and ON / OFF, never by colour alone
    const juce::Colour ink = on ? (t.light ? t.panel2 : t.bg) : t.text;
    if (b.getButtonText().isEmpty())
    {
        auto inner = r.withSizeKeepingCentre (54.0f, r.getHeight());
        auto sq = inner.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.3f);
        g.setColour (ink);
        if (on) g.fillRect (sq); else g.drawRect (sq, 1.5f);
        g.setFont (settings.display (15.0f));
        g.drawText (on ? "ON" : "OFF", inner, juce::Justification::centredLeft);
        if (b.hasKeyboardFocus (true)) focusRing (g, b.getLocalBounds().toFloat(), t);
        return;
    }
    auto box = r.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.3f);
    g.setColour (ink);
    if (on) g.fillRect (box); else g.drawRect (box, 1.5f);
    g.setFont (settings.display (14.0f));
    auto stateR = r.removeFromRight (34.0f);
    g.drawText (on ? "ON" : "OFF", stateR, juce::Justification::centred);
    g.setFont (settings.body (13.0f, true));
    g.drawFittedText (b.getButtonText(), r.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);

    if (b.hasKeyboardFocus (true)) focusRing (g, b.getLocalBounds().toFloat(), t);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const auto path = chamfer (r, 8.0f);
    const bool on = b.getToggleState() || down;
    const auto onCol = b.getProperties().contains ("warnWhenOn") ? t.warn : t.value;
    g.setColour (on ? onCol : (over ? t.line : t.panel2));
    g.fillPath (path);
    g.setColour (on ? onCol : t.line);
    g.strokePath (path, juce::PathStrokeType (1.2f));
    if (b.hasKeyboardFocus (false)) focusRing (g, b.getLocalBounds().toFloat(), t);
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    g.setColour ((b.getToggleState() || down) ? (t.light ? t.panel2 : t.bg) : t.text);
    g.setFont (settings.display (15.0f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 2), juce::Justification::centred, 1, 0.8f);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
    const auto path = chamfer (r, 6.0f);
    g.setColour (t.panel2);
    g.fillPath (path);
    const bool f = box.hasKeyboardFocus (false);
    g.setColour (f ? t.focus : t.line);
    g.strokePath (path, juce::PathStrokeType (f ? 2.0f : 1.0f));

    juce::Path arrow;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 5.0f, ay - 2.5f);
    arrow.lineTo (ax, ay + 2.5f);
    arrow.lineTo (ax + 5.0f, ay - 2.5f);
    g.setColour (box.isEnabled() ? t.value : t.dim);
    g.strokePath (arrow, juce::PathStrokeType (2.0f));
}

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (6, 1, box.getWidth() - 28, box.getHeight() - 2);
    l.setFont (settings.body (14.0f));
}

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (t.panel2);
    g.setColour (t.line);
    g.drawRect (0, 0, w, h, 1);
}

//==============================================================================
// Controls
//==============================================================================
Control::Control (const juce::String& paramID, const juce::String& label, const juce::String& a11y)
    : id (paramID), labelText (label), hint (describe (paramID)), a11yTitle (a11y.isEmpty() ? label : a11y)
{
    addMouseListener (this, true);
}

void Control::mouseEnter (const juce::MouseEvent&) { showHint(); }

void Control::focusChanged (bool f)
{
    focused = f;
    repaint();
    if (f) showHint();
}

void Control::showHint()
{
    if (auto* c = findParentComponentOfClass<Content>()) c->showHint (labelText, hint);
}

void Control::paintOverChildren (juce::Graphics& g)
{
    if (focused) focusRing (g, getLocalBounds().toFloat(), themeOf (*this));
}

//------------------------------------------------------------------------------
bool Knob::S::keyPressed (const juce::KeyPress& k)
{
    const int kc = k.getKeyCode();
    const bool fine = k.getModifiers().isShiftDown();
    double d = 0.0;
    if (kc == juce::KeyPress::upKey || kc == juce::KeyPress::rightKey)        d = fine ? 0.002 : 0.01;
    else if (kc == juce::KeyPress::downKey || kc == juce::KeyPress::leftKey)  d = fine ? -0.002 : -0.01;
    else if (kc == juce::KeyPress::pageUpKey)   d = 0.1;
    else if (kc == juce::KeyPress::pageDownKey) d = -0.1;
    else if (kc == juce::KeyPress::homeKey) { setValue (getMinimum(), juce::sendNotificationSync); return true; }
    else if (kc == juce::KeyPress::endKey)  { setValue (getMaximum(), juce::sendNotificationSync); return true; }
    else if (kc == juce::KeyPress::deleteKey || kc == juce::KeyPress::backspaceKey)
    {
        setValue (getDoubleClickReturnValue(), juce::sendNotificationSync);
        return true;
    }
    else if (k.getTextCharacter() == 'm' || k.getTextCharacter() == 'M')
    {
        if (onLearn) onLearn();
        return true;
    }
    else return juce::Slider::keyPressed (k);

    const double cur = getValue();
    double nv = proportionOfLengthToValue (juce::jlimit (0.0, 1.0, valueToProportionOfLength (cur) + d));
    const double interval = getInterval();
    if (interval > 0.0)
    {
        nv = getMinimum() + interval * std::round ((nv - getMinimum()) / interval);
        if (std::abs (nv - cur) < interval * 0.5) nv = cur + (d > 0.0 ? interval : -interval);
    }
    setValue (juce::jlimit (getMinimum(), getMaximum(), nv), juce::sendNotificationSync);
    return true;
}

Knob::Knob (BulbulProcessor& p, const juce::String& paramID, const juce::String& label, const juce::String& a11y, bool isCompact)
    : Control (paramID, label, a11y), proc (p), compact (isCompact)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    if (compact) slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 66, 16);
    else         slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 17);
    slider.setWantsKeyboardFocus (true);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setTitle (a11yTitle);
    slider.setDescription (hint);
    slider.setHelpText ("Arrows adjust, Shift for fine, Page Up and Down for big steps, Delete resets, M for MIDI learn.");
    slider.onFocusChange = [this] (bool f) { focusChanged (f); };
    slider.onMenu  = [this] { showMenu(); };
    slider.onLearn = [this]
    {
        proc.startMidiLearn (id);
        if (auto* c = findParentComponentOfClass<Content>()) c->announce ("MIDI learn for " + labelText + ": move a controller.");
    };
    addAndMakeVisible (slider);

    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, paramID, slider);
    if (auto* prm = p.apvts.getParameter (paramID))
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    lastMapping = proc.midiLearnInfo (id);
    startTimerHz (6);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (compact ? 16 : 19);
    slider.setBounds (r.withTrimmedBottom (2));
}

void Knob::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    auto top = getLocalBounds().removeFromTop (19).toFloat();
    if (learning)
    {
        g.setColour (t.warn);
        g.drawRect (getLocalBounds().toFloat().reduced (1.0f), 1.5f);
        g.setFont (displayFont (*this, 13.0f));
        g.drawText ("MOVE A CONTROL", top, juce::Justification::centred);
        return;
    }
    g.setColour (t.text);
    g.setFont (bodyFont (*this, 13.0f, true));
    g.drawFittedText (labelText, top.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    if (lastMapping.isNotEmpty())
    {
        g.setColour (t.mod);
        g.setFont (bodyFont (*this, 10.0f, true));
        g.drawText (lastMapping.replace ("CC ", "CC"), getLocalBounds().toFloat().removeFromRight (30.0f).removeFromTop (36.0f).withTrimmedTop (18.0f),
                    juce::Justification::centredRight);
    }
}

void Knob::timerCallback()
{
    const bool l = proc.isLearning (id);
    const auto mapping = proc.midiLearnInfo (id);
    if (l != learning || mapping != lastMapping)
    {
        if (learning && ! l && mapping.isNotEmpty() && mapping != lastMapping)
            if (auto* c = findParentComponentOfClass<Content>()) c->announce (labelText + " mapped to " + mapping);
        learning = l;
        lastMapping = mapping;
        repaint();
    }
}

void Knob::showMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader (lastMapping.isEmpty() ? labelText + ": no MIDI mapping" : labelText + ": " + lastMapping);
    m.addItem (1, "MIDI learn (then move a controller)");
    m.addItem (2, "Clear MIDI mapping", lastMapping.isNotEmpty());
    m.addSeparator();
    m.addItem (3, "Reset to default");
    juce::Component::SafePointer<Knob> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&slider), [safe] (int r)
    {
        if (safe == nullptr) return;
        if (r == 1) safe->slider.onLearn();
        if (r == 2) safe->proc.clearMidiLearn (safe->id);
        if (r == 3) safe->slider.setValue (safe->slider.getDoubleClickReturnValue(), juce::sendNotificationSync);
    });
}

//------------------------------------------------------------------------------
Action::Action (const juce::String& paramID, const juce::String& label, const juce::String& buttonText,
                const juce::String& a11y, const juce::String& description)
    : Control (paramID, label, a11y)
{
    hint = description;
    button.setButtonText (buttonText);
    button.setTitle (a11yTitle);
    button.setDescription (description);
    button.setWantsKeyboardFocus (true);
    button.onFocusChange = [this] (bool f) { focusChanged (f); };
    addAndMakeVisible (button);
}

void Action::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (16);
    button.setBounds (r.withSizeKeepingCentre (r.getWidth() - 6, 30).withY (r.getY() + juce::jmax (1, (r.getHeight() - 30) / 2 - 4)));
}

void Action::paint (juce::Graphics& g)
{
    g.setColour (themeOf (*this).text);
    g.setFont (bodyFont (*this, 12.5f, true));
    g.drawFittedText (labelText, getLocalBounds().removeFromTop (16), juce::Justification::centred, 1, 0.8f);
}

//------------------------------------------------------------------------------
Choice::Choice (BulbulProcessor& p, const juce::String& paramID, const juce::String& label, const juce::String& a11y)
    : Control (paramID, label, a11y)
{
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (paramID)))
        box.addItemList (c->choices, 1);
    box.setWantsKeyboardFocus (true);
    box.setTitle (a11yTitle);
    box.setDescription (hint);
    box.onFocusChange = [this] (bool f) { focusChanged (f); };
    addAndMakeVisible (box);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, paramID, box);
}

void Choice::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (19);
    box.setBounds (r.withSizeKeepingCentre (r.getWidth() - 6, 30).withY (r.getY() + juce::jmax (2, (r.getHeight() - 30) / 2 - 8)));
}

void Choice::paint (juce::Graphics& g)
{
    g.setColour (themeOf (*this).text);
    g.setFont (bodyFont (*this, 13.0f, true));
    g.drawFittedText (labelText, getLocalBounds().removeFromTop (19), juce::Justification::centred, 1, 0.8f);
}

Toggle::Toggle (BulbulProcessor& p, const juce::String& paramID, const juce::String& label, const juce::String& a11y)
    : Control (paramID, label, a11y)
{
    btn.setClickingTogglesState (true);
    btn.setWantsKeyboardFocus (true);
    btn.setTitle (a11yTitle);
    btn.setDescription (hint);
    btn.onFocusChange = [this] (bool f) { focusChanged (f); };
    addAndMakeVisible (btn);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, paramID, btn);
}

void Toggle::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (19);
    btn.setBounds (r.withSizeKeepingCentre (r.getWidth() - 6, 32).withY (r.getY() + juce::jmax (2, (r.getHeight() - 32) / 2 - 8)));
}

void Toggle::paint (juce::Graphics& g)
{
    g.setColour (themeOf (*this).text);
    g.setFont (bodyFont (*this, 13.0f, true));
    g.drawFittedText (labelText, getLocalBounds().removeFromTop (19), juce::Justification::centred, 1, 0.8f);
}


//------------------------------------------------------------------------------
void Section::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    const auto path = chamfer (r, 16.0f);
    g.setColour (t.panel);
    g.fillPath (path);
    g.setColour (t.line);
    g.strokePath (path, juce::PathStrokeType (1.0f));

    g.setColour (t.value);
    g.setFont (displayFont (*this, 22.0f));
    g.drawText (number, 12, 6, 34, 24, juce::Justification::left);
    g.fillRect (12.0f, 30.0f, 22.0f, 3.0f);
    g.setColour (t.text);
    g.setFont (displayFont (*this, 18.0f));
    g.drawText (title, 44, 7, getWidth() - 100, 24, juce::Justification::left);
    if (note.isNotEmpty())
    {
        g.setColour (t.warn);
        g.setFont (displayFont (*this, 14.0f));
        g.drawText (note, juce::Rectangle<float> (r.getRight() - 120.0f, 8.0f, 106.0f, 20.0f), juce::Justification::centredRight);
    }
    // (no chevrons: Bulbul keeps the sections quiet)
}

void Section::resized()
{
    for (size_t i = 0; i < cells.size(); ++i)
        if (cells[i] != nullptr)
            cells[i]->setBounds (10 + (int) (i % (size_t) cols) * cw, 36 + (int) (i / (size_t) cols) * ch, cw, ch);
}

//==============================================================================
// Panels
//==============================================================================
void Panel::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    g.fillAll (t.bg.withAlpha (0.86f));
    const auto c = card().toFloat();
    const auto path = chamfer (c, 22.0f);
    g.setColour (t.panel2);
    g.fillPath (path);
    g.setColour (t.value);
    g.strokePath (path, juce::PathStrokeType (1.5f));
    g.setColour (t.text);
    g.setFont (displayFont (*this, 28.0f));
    g.drawText (title, c.reduced (26.0f, 16.0f).removeFromTop (34.0f), juce::Justification::centredLeft);
    g.setColour (t.value);
    g.fillRect (c.getX() + 26.0f, c.getY() + 52.0f, 40.0f, 3.0f);
}

//==============================================================================
// Shared drawing helpers
//==============================================================================
namespace
{
    juce::Colour streamColour (const Theme& t, int k)
    {
        if (! t.decor || t.value.getSaturation() < 0.05f) return t.value;   // high contrast / monochrome
        if (t.value == juce::Colour (0xff7f9cf0))                            // black bulbul: the sheen of its feathers
        {
            static const juce::uint32 sheen[] = { 0xff7f9cf0, 0xff6aaed8, 0xff5fb8aa, 0xff7fbf9a, 0xffa88ae8, 0xffc08ad8 };
            return juce::Colour (sheen[(size_t) (((k % 6) + 6) % 6)]);
        }
        const float h = t.value.getHue();
        return juce::Colour::fromHSV (std::fmod (h + 0.085f * (float) k, 1.0f), juce::jmin (0.85f, t.value.getSaturation()),
                                      t.light ? 0.62f : 0.98f, 1.0f);
    }
}

//==============================================================================
// XY pad
//==============================================================================
XYPad::XYPad (BulbulProcessor& p)
    : proc (p), px (*p.apvts.getParameter ("padX")), py (*p.apvts.getParameter ("padY"))
{
    setTitle ("XY pad");
    setDescription (describe ("pad"));
    setWantsKeyboardFocus (true);
    startTimerHz (30);
}

juce::Rectangle<float> XYPad::padArea() const { return getLocalBounds().toFloat().reduced (2.0f); }
static juce::Rectangle<float> dotArea (juce::Rectangle<float> a) { return a.reduced (9.0f); }

juce::String XYPad::valueText() const
{
    if (! proc.anyCornerStored()) return proc.padReadout();
    return "X " + juce::String (px.convertFrom0to1 (px.getValue()), 2) + ", Y " + juce::String (py.convertFrom0to1 (py.getValue()), 2)
         + ". " + proc.padReadout();
}

namespace
{
    struct PadValue : public juce::AccessibilityTextValueInterface
    {
        explicit PadValue (XYPad& p) : pad (p) {}
        bool isReadOnly() const override { return true; }
        juce::String getCurrentValueAsString() const override { return pad.valueText(); }
        void setValueAsString (const juce::String&) override {}
        XYPad& pad;
    };
}

std::unique_ptr<juce::AccessibilityHandler> XYPad::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::slider,
        juce::AccessibilityActions(), juce::AccessibilityHandler::Interfaces { std::make_unique<PadValue> (*this) });
}

void XYPad::set (const juce::MouseEvent& e)
{
    const auto a = dotArea (padArea());
    const float x = juce::jlimit (0.0f, 1.0f, (e.position.x - a.getX()) / a.getWidth());
    const float y = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - a.getY()) / a.getHeight());
    px.setValueNotifyingHost (x);
    py.setValueNotifyingHost (y);
}

juce::Rectangle<float> XYPad::cornerBox (int c) const
{
    const auto a = padArea();
    const bool right = c % 2 == 1, top = c >= 2;
    return juce::Rectangle<float> (a.getWidth() * 0.5f - 6.0f, 30.0f)
               .withPosition (right ? a.getCentreX() + 2.0f : a.getX() + 4.0f, top ? a.getY() + 3.0f : a.getBottom() - 33.0f);
}

int XYPad::cornerAt (juce::Point<float> pt) const
{
    for (int c = 0; c < 4; ++c)
    {
        auto b = cornerBox (c);
        b = b.withWidth (40.0f).withX (c % 2 ? b.getRight() - 40.0f : b.getX());   // the letter and a little around it
        if (b.contains (pt)) return c;
    }
    return -1;
}

void XYPad::goToCorner (int c)
{
    nudge ((c % 2 ? 1.0f : 0.0f) - px.getValue(), (c >= 2 ? 1.0f : 0.0f) - py.getValue());
    if (auto* ct = findParentComponentOfClass<Content>())
        ct->announce ("Corner " + juce::String::charToString ((juce::juce_wchar) ('A' + c)) + ": " + proc.cornerLabel (c));
}

void XYPad::mouseDown (const juce::MouseEvent& e)
{
    // a click on a corner letter goes to that corner
    if (const int c = cornerAt (e.position); c >= 0 && proc.anyCornerStored()) { goToCorner (c); return; }
    px.beginChangeGesture(); py.beginChangeGesture(); gesture = true; set (e);
}

void XYPad::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int c = cornerAt (e.position);
    if (c < 0 || ! proc.cornerStored[(size_t) c]) return;
    if (auto* ct = findParentComponentOfClass<Content>())
        ct->askText ("Name corner " + juce::String::charToString ((juce::juce_wchar) ('A' + c)), "A name for this corner:",
                     proc.cornerNames[(size_t) c], [this, c] (const juce::String& n) { proc.renameCorner (c, n); repaint(); });
}
void XYPad::mouseDrag (const juce::MouseEvent& e) { if (gesture) set (e); }
void XYPad::mouseUp (const juce::MouseEvent&)    { if (gesture) { px.endChangeGesture(); py.endChangeGesture(); gesture = false; } }
void XYPad::mouseEnter (const juce::MouseEvent&)
{
    if (auto* c = findParentComponentOfClass<Content>()) c->showHint ("XY pad", describe ("pad"));
}
void XYPad::focusGained (FocusChangeType)
{
    repaint();
    if (auto* c = findParentComponentOfClass<Content>()) c->showHint ("XY pad", describe ("pad"));
}

void XYPad::nudge (float dx, float dy)
{
    px.beginChangeGesture(); py.beginChangeGesture();
    px.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, px.getValue() + dx));
    py.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, py.getValue() + dy));
    px.endChangeGesture(); py.endChangeGesture();
    if (auto* h = getAccessibilityHandler()) h->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
}

bool XYPad::keyPressed (const juce::KeyPress& k)
{
    const float s = k.getModifiers().isShiftDown() ? 0.01f : 0.05f;
    if (k.isKeyCode (juce::KeyPress::leftKey))  { nudge (-s, 0); return true; }
    if (k.isKeyCode (juce::KeyPress::rightKey)) { nudge (s, 0);  return true; }
    if (k.isKeyCode (juce::KeyPress::upKey))    { nudge (0, s);  return true; }
    if (k.isKeyCode (juce::KeyPress::downKey))  { nudge (0, -s); return true; }
    const auto ch = k.getTextCharacter();
    if (ch >= '1' && ch <= '4') { goToCorner (ch - '1'); return true; }
    return false;
}

void XYPad::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    const auto a = padArea();
    g.setColour (t.panel2);
    g.fillRect (a);
    g.setColour (t.line);
    for (int i = 1; i < 4; ++i)
    {
        g.drawVerticalLine ((int) (a.getX() + a.getWidth() * (float) i / 4.0f), a.getY(), a.getBottom());
        g.drawHorizontalLine ((int) (a.getY() + a.getHeight() * (float) i / 4.0f), a.getX(), a.getRight());
    }
    g.drawRect (a, 1.0f);

    // corners: A bottom left, B bottom right, C top left, D top right
    const auto w = proc.padWeights();
    g.setFont (bodyFont (*this, 11.5f));
    for (int c = 0; c < 4; ++c)
    {
        const bool right = c % 2 == 1;
        auto box = cornerBox (c);
        const bool stored = proc.cornerStored[(size_t) c];
        g.setColour (stored ? t.value.withAlpha (0.25f + 0.75f * w[(size_t) c]) : t.dim.withAlpha (0.5f));
        g.setFont (displayFont (*this, 15.0f));
        const auto letter = juce::String::charToString ((juce::juce_wchar) ('A' + c));
        g.drawText (letter, box.removeFromTop (15.0f), right ? juce::Justification::topRight : juce::Justification::topLeft);
        g.setColour (t.dim);
        g.setFont (bodyFont (*this, 10.5f));
        g.drawFittedText (proc.cornerLabel (c), box.toNearestInt(), right ? juce::Justification::topRight : juce::Justification::topLeft, 1, 0.7f);
    }

    // the dot (eased toward the value), halo while moving, ring when offsets exist
    const juce::Point<float> target (px.getValue(), py.getValue());
    const auto* s = settingsOf (*this);
    shown = (s != nullptr && s->reducedMotion) ? target : shown + (target - shown) * 0.5f;
    const auto da = dotArea (a);
    const juce::Point<float> pt (da.getX() + shown.x * da.getWidth(), da.getBottom() - shown.y * da.getHeight());
    if (proc.padMoving())
    {
        g.setColour (t.mod.withAlpha (0.25f));
        g.fillEllipse (juce::Rectangle<float> (34.0f, 34.0f).withCentre (pt));
    }
    if (proc.padHasOffsets())
    {
        g.setColour (t.warn);
        g.drawEllipse (juce::Rectangle<float> (24.0f, 24.0f).withCentre (pt), 1.5f);
    }
    g.setColour (t.value);
    g.fillEllipse (juce::Rectangle<float> (13.0f, 13.0f).withCentre (pt));
    g.setColour (t.bg);
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (pt));
    if (hasKeyboardFocus (false)) focusRing (g, getLocalBounds().toFloat(), t);
}

//==============================================================================
// Field view
//==============================================================================
FieldView::FieldView (BulbulProcessor& p) : proc (p)
{
    setTitle ("Field");
    setDescription (describe ("field"));
    setAccessible (true);
    startTimerHz (30);
}

void FieldView::timerCallback()
{
    static int tick = 0;
    ++tick;
    if (displayRate == 2) { if (tick % 30 == 0) repaint(); return; }
    if (displayRate == 1 && tick % 3 != 0) return;
    if (auto* s = settingsOf (*this); s != nullptr && s->reducedMotion && tick % 6 != 0) return;
    repaint();
}

float FieldView::yFor (float hz, juce::Rectangle<float> r) const
{
    const float u = std::log (juce::jlimit (30.0f, 12000.0f, hz) / 30.0f) / std::log (12000.0f / 30.0f);
    return r.getBottom() - u * r.getHeight();
}

void FieldView::mouseEnter (const juce::MouseEvent&)
{
    if (auto* c = findParentComponentOfClass<Content>()) c->showHint ("Field", describe ("field"));
}

void FieldView::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat();
    const auto frame = chamfer (r.reduced (0.5f), 16.0f);
    g.setColour (t.panel);
    g.fillPath (frame);
    g.setColour (t.line);
    g.strokePath (frame, juce::PathStrokeType (1.0f));

    g.setColour (t.text);
    g.setFont (displayFont (*this, 16.0f));
    g.drawText ("FIELD", juce::Rectangle<float> (16.0f, 8.0f, 120.0f, 22.0f), juce::Justification::centredLeft);
    {
        juce::String s;
        s << "now " << bulbul::densityText (proc.engine.viewRate.load()) << "   " << proc.engine.viewVoices.load() << " voices   "
          << proc.engine.viewActive.load() << " partials";
        if (proc.engine.viewIndivs.load() > 0)
            s << "   " << bulbul::hourText (proc.engine.viewHour.load()) << "   "
              << (proc.engine.viewCalling[0].load() + proc.engine.viewCalling[1].load() + proc.engine.viewCalling[2].load()) << " calling";
        if (! proc.engine.viewRunning.load()) s << "   WAITING FOR THE TRANSPORT";
        g.setColour (t.dim);
        g.setFont (bodyFont (*this, 12.0f, true));
        g.drawText (s, juce::Rectangle<float> (120.0f, 8.0f, r.getWidth() - 136.0f, 22.0f), juce::Justification::centredRight);
    }

    auto area = r.reduced (12.0f).withTrimmedTop (26.0f);
    auto strip = area.removeFromBottom (58.0f);
    area.removeFromBottom (8.0f);
    const auto plot = area;
    g.setColour (t.bg);
    g.fillRoundedRectangle (plot, 10.0f);

    // range of the generated pitches
    const float lo = proc.engine.viewLow.load(), hi = proc.engine.viewHigh.load();
    g.setColour (t.value.withAlpha (0.06f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (plot.getX(), yFor (hi, plot), plot.getRight(), yFor (lo, plot)));
    g.setFont (bodyFont (*this, 10.5f));
    for (float hz : { 100.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f })
    {
        const float y = yFor (hz, plot);
        g.setColour (t.line.withAlpha (0.5f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (t.dim);
        g.drawText (hz >= 1000.0f ? juce::String ((int) (hz / 1000.0f)) + "k" : juce::String ((int) hz), juce::Rectangle<float> (plot.getX() + 4.0f, y - 13.0f, 30.0f, 12.0f), juce::Justification::left);
    }

    // time window follows the density: a few events across
    const float now = proc.engine.viewTime.load();
    const float rate = juce::jmax (1.0e-4f, proc.engine.viewRate.load());
    const float want = juce::jlimit (8.0f, 180.0f, 14.0f / rate);
    window += (want - window) * 0.02f;
    const float nowX = plot.getRight() - 70.0f;
    auto xFor = [&] (float time) { return nowX - (now - time) / window * (nowX - plot.getX()); };

    g.saveState();
    g.reduceClipRegion (plot.toNearestInt());
    for (int k = 0; k < bulbul::kEventLog; ++k)
    {
        const auto& e = proc.engine.log[(size_t) k];
        const float t0 = e.t0.load();
        if (t0 < 0.0f || now - t0 > window * 1.2f + 60.0f) continue;
        const float t1v = e.t1.load();
        const float t1 = t1v < 0.0f ? now : t1v;
        const float x0 = xFor (t0), x1 = juce::jmax (x0 + 3.0f, xFor (t1));
        if (x1 < plot.getX()) continue;
        const float hz = e.hz.load();
        const auto c = streamColour (t, e.voice.load());
        const int parts = juce::jlimit (1, 12, e.partials.load());
        for (int h = parts; h >= 1; --h)
        {
            const float y = yFor (hz * (float) h, plot);
            const float a = (h == 1 ? 0.85f : 0.45f / (float) h + 0.08f) * (t1v < 0.0f ? 1.0f : 0.55f);
            g.setColour (c.withAlpha (a));
            g.fillRoundedRectangle (x0, y - (h == 1 ? 2.5f : 1.0f), x1 - x0, h == 1 ? 5.0f : 2.0f, h == 1 ? 2.5f : 1.0f);
        }
    }
    // the creatures' calls: insects as dotted lines, frogs as bars, birds as strokes
    for (int k = 0; k < bulbul::kCallLog; ++k)
    {
        const auto& e = proc.engine.calls[(size_t) k];
        const float t0 = e.t0.load();
        if (t0 < 0.0f || now - t0 > window * 1.2f + 30.0f) continue;
        const float t1v = e.t1.load();
        const float x0 = xFor (t0), x1 = juce::jmax (x0 + 2.0f, xFor (t1v < 0.0f ? now : t1v));
        if (x1 < plot.getX()) continue;
        const int fam = juce::jlimit (0, 2, e.fam.load());
        const float y = yFor (e.hz.load(), plot);
        g.setColour (familyColour (t, fam).withAlpha (t1v < 0.0f ? 0.95f : 0.6f));
        if (fam == bulbul::FInsects)
            for (float x = x0; x <= x1; x += 4.0f) g.fillEllipse (x - 1.5f, y - 1.5f, 3.0f, 3.0f);
        else if (fam == bulbul::FFrogs)
            g.fillRect (x0, y - 4.0f, x1 - x0, 8.0f);
        else
        {
            juce::Path p; p.startNewSubPath (x0, y + 3.0f); p.quadraticTo ((x0 + x1) * 0.5f, y - 6.0f, x1, y + 2.0f);
            g.strokePath (p, juce::PathStrokeType (2.2f));
        }
    }
    g.restoreState();

    // now: the partials sounding
    g.setColour (t.warn.withAlpha (0.85f));
    g.fillRect (nowX - 1.0f, plot.getY(), 2.0f, plot.getHeight());
    for (int j = 0; j < bulbul::kPartials; ++j)
    {
        const int v = proc.engine.viewVoice[(size_t) j].load();
        if (v < 0) continue;
        const float f = proc.engine.viewFreq[(size_t) j].load(), a = proc.engine.viewAmp[(size_t) j].load();
        const float db = juce::jlimit (-72.0f, 0.0f, 20.0f * std::log10 (a * 3.0f + 1.0e-9f));
        const float len = 6.0f + (db + 72.0f) / 72.0f * 54.0f;
        const float y = yFor (f, plot);
        g.setColour (streamColour (t, v).withAlpha (0.8f));
        g.fillRoundedRectangle (nowX + 3.0f, y - 1.5f, len, 3.0f, 1.5f);
    }

    // density over the cycle
    g.setColour (t.bg);
    g.fillRoundedRectangle (strip, 10.0f);
    const int shape = (int) proc.getParam ("shape");
    const float amount = proc.getParam ("amount");
    juce::Path curve;
    for (int i = 0; i <= 60; ++i)
    {
        const float u = (float) i / 60.0f;
        const float v = 1.0f - amount + amount * bulbul::shapeValue (shape, u);
        const float x = strip.getX() + 110.0f + u * (strip.getWidth() - 120.0f);
        const float y = strip.getBottom() - 6.0f - v * (strip.getHeight() - 14.0f);
        if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
    }
    g.setColour (t.mod);
    g.strokePath (curve, juce::PathStrokeType (2.0f));
    const float cx = strip.getX() + 110.0f + proc.engine.viewCycle.load() * (strip.getWidth() - 120.0f);
    g.setColour (t.warn);
    g.fillRect (cx - 1.0f, strip.getY() + 4.0f, 2.0f, strip.getHeight() - 8.0f);
    g.setColour (t.text);
    g.setFont (bodyFont (*this, 12.5f, true));
    g.drawText ("Density", juce::Rectangle<float> (strip.getX() + 10.0f, strip.getY() + 6.0f, 96.0f, 18.0f), juce::Justification::centredLeft);
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 11.0f));
    const float st = proc.getParam ("stagger");
    const juce::String sub = bulbul::shapeNames()[shape] + (std::abs (st) > 0.01f ? (st < 0 ? ", low first" : ", high first") : juce::String());
    g.drawText (sub, juce::Rectangle<float> (strip.getX() + 10.0f, strip.getY() + 26.0f, 100.0f, 16.0f), juce::Justification::centredLeft);

    if (proc.engine.viewLimiting.load())
    {
        g.setColour (t.warn);
        g.setFont (displayFont (*this, 13.0f));
        g.drawText ("LIMITER", plot.reduced (8.0f), juce::Justification::topRight);
    }
}


//==============================================================================
// Families: a colour each (and a shape each, so colour is never the only cue)
//==============================================================================
// (familyColour: see the top of this file)

//==============================================================================
// Garden: seed and branches
//==============================================================================
void Garden::Hit::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    if (hasKeyboardFocus (true)) { g.setColour (t.focus); g.drawEllipse (r, 2.5f); }
    else if (over) { g.setColour (t.text.withAlpha (0.35f)); g.drawEllipse (r, 1.5f); }
}

Garden::Garden (BulbulProcessor& p) : proc (p)
{
    setTitle ("Seed and branches");
    setFocusContainerType (FocusContainerType::focusContainer);
    setAccessible (true);
    seedHit.setTitle ("Seed");
    seedHit.onClick = [this]
    {
        proc.backToSeed (si);
        if (onAnnounce) onAnnounce ("Back to the seed: " + proc.speciesName (si));
        repaint();
    };
    addAndMakeVisible (seedHit);
    for (int b = 0; b < 8; ++b)
    {
        hits[(size_t) b].onClick = [this, b]
        {
            proc.auditionBranch (si, b);
            if (onAnnounce) onAnnounce ("Branch " + juce::String (b + 1) + ": " + proc.branchName (si, b) + ". " + proc.speciesSummary (si));
            repaint();
        };
        addAndMakeVisible (hits[(size_t) b]);
    }
    length.setSliderStyle (juce::Slider::LinearHorizontal);
    length.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    length.setRange (0.05, 1.5, 0.01);
    length.setValue (0.5, juce::dontSendNotification);
    length.setTitle ("Branch length");
    length.setDescription ("How far new branches stray from the seed: from cousins to another planet. Then Grow new branches.");
    addAndMakeVisible (length);
    growBtn.setTitle ("Grow new branches");
    growBtn.setDescription ("Eight new mutations of the seed, at the branch length. Locked genes stay as they are.");
    growBtn.onClick = [this]
    {
        proc.growBranches (si, (float) length.getValue());
        refreshTitles();
        if (onAnnounce) onAnnounce ("Eight new branches. Tab to a branch, Enter to hear it.");
        repaint();
    };
    adoptBtn.setTitle ("Adopt as seed");
    adoptBtn.setDescription ("The branch you hear becomes the seed, and new branches grow around it. The old seed goes to the lineage.");
    adoptBtn.onClick = [this]
    {
        proc.adoptBranch (si);
        refreshTitles();
        if (onAnnounce) onAnnounce ("Adopted: " + proc.speciesName (si) + ". New branches around it.");
        repaint();
    };
    newBtn.setTitle ("New species");
    newBtn.setDescription ("A brand new species in this slot (locked genes kept). The one before goes to the lineage.");
    newBtn.onClick = [this]
    {
        proc.randomSpecies (si);
        refreshTitles();
        if (onAnnounce) onAnnounce ("New species: " + proc.speciesSummary (si));
        repaint();
    };
    adoptBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xfff0644d));
    adoptBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff15181e));
    for (auto* b : { &growBtn, &adoptBtn, &newBtn }) addAndMakeVisible (*b);
    startTimerHz (8);
}

void Garden::setSpecies (int s)
{
    si = juce::jlimit (0, bulbul::kSpecies - 1, s);
    if (proc.branches[(size_t) si][0].empty()) proc.growBranches (si, (float) length.getValue());
    refreshTitles();
    repaint();
}

void Garden::refreshTitles()
{
    juce::String all;
    seedHit.setDescription ("The seed: " + proc.speciesSummary (si) + " Enter: back to it.");
    for (int b = 0; b < 8; ++b)
    {
        const auto name = proc.branchName (si, b);
        hits[(size_t) b].setTitle ("Branch " + juce::String (b + 1) + ", " + name);
        hits[(size_t) b].setDescription ("Mutation " + juce::String (juce::roundToInt (proc.branchLength (si, b) * proc.lastLength[(size_t) si] * 100.0f))
                                         + " %. Enter: hear it. Adopt as seed to keep it.");
        all << name;
    }
    lastTitles = all;
    adoptBtn.setEnabled (proc.auditioning[(size_t) si] >= 0);
}

void Garden::timerCallback()
{
    // the species changed by itself (another sound, a gene moved): it is the new seed, with fresh branches
    if (++checkTicks >= 4)
    {
        checkTicks = 0;
        const auto now = proc.speciesSound (si);
        const int a = proc.auditioning[(size_t) si];
        const auto& ref = a >= 0 ? proc.branches[(size_t) si][(size_t) a] : proc.seedSound[(size_t) si];
        bool same = ! ref.empty();
        for (auto& [id, v] : now) { const auto it = ref.find (id); if (it == ref.end() || std::abs (it->second - v) > 1.0e-4f) { same = false; break; } }
        if (! same)
        {
            proc.auditioning[(size_t) si] = -1;
            proc.growBranches (si, (float) length.getValue());
            refreshTitles();
        }
    }
    adoptBtn.setEnabled (proc.auditioning[(size_t) si] >= 0);
    repaint();
}

void Garden::mouseEnter (const juce::MouseEvent&)
{
    if (auto* c = findParentComponentOfClass<Content>())
        c->showHint ("Seed and branches", "The species in the middle, eight mutations around it. Click a branch to hear it, the seed to come back, Adopt to keep the branch.");
}

juce::Point<float> Garden::seedCentre() const
{
    return { getWidth() * 0.5f, 26.0f + (getHeight() - 26.0f - 64.0f) * 0.5f };
}

juce::Point<float> Garden::nodeCentre (int b) const
{
    const auto c = seedCentre();
    const float a = (float) b / 8.0f * juce::MathConstants<float>::twoPi - juce::MathConstants<float>::halfPi + 0.2f;
    const float L = 0.62f + 0.38f * proc.branchLength (si, b);
    const float rx = getWidth() * 0.5f - 46.0f, ry = (getHeight() - 26.0f - 64.0f) * 0.5f - 30.0f;
    return { c.x + std::cos (a) * rx * L, c.y + std::sin (a) * ry * L };
}

void Garden::resized()
{
    const auto c = seedCentre();
    seedHit.setBounds (juce::Rectangle<int> (0, 0, 92, 92).withCentre (c.toInt()));
    for (int b = 0; b < 8; ++b)
        hits[(size_t) b].setBounds (juce::Rectangle<int> (0, 0, 50, 50).withCentre (nodeCentre (b).toInt()));
    const int y = getHeight() - 60;
    length.setBounds (12, y, getWidth() - 24, 22);
    const int bw = (getWidth() - 24 - 12) / 3;
    newBtn.setBounds (12, y + 26, bw, 28);
    growBtn.setBounds (18 + bw, y + 26, bw, 28);
    adoptBtn.setBounds (24 + bw * 2, y + 26, bw, 28);
}

void Garden::drawGlyph (juce::Graphics& g, const bulbul::Sound& genes, juce::Point<float> c, float w, juce::Colour col) const
{
    const int f = si / bulbul::kSlots, sl = si % bulbul::kSlots;
    auto gene = [&] (const char* id, float def)
    {
        const auto it = genes.find (bulbul::speciesID (f, sl, id));
        return it != genes.end() ? it->second : def;
    };
    const int seed = (int) gene ("seed", 1), kind = (int) gene ("kind", 0);
    const float size = gene ("size", 0.5f), cx = gene ("complex", 0.5f), tempo = gene ("tempo", 0.5f);
    juce::Path p;
    const float x0 = c.x - w * 0.5f, h = w * 0.32f;
    const float yb = c.y + h * (size - 0.5f) * 0.8f;
    if (f == bulbul::FInsects)
    {
        const int n = kind == 2 ? 1 : 2 + (int) (cx * 6.0f);
        const int groups = 2 + (int) (tempo * 2.0f);
        for (int gi = 0; gi < groups; ++gi)
            for (int k = 0; k < n; ++k)
            {
                const float x = x0 + (float) gi * w / (float) groups + (float) k * (kind == 2 ? 0.0f : 2.6f);
                if (kind == 2) { p.addRoundedRectangle (x, yb - h * 0.25f, w / (float) groups * 0.7f, h * 0.5f, 2.0f); break; }
                p.startNewSubPath (x, yb - h * 0.35f); p.lineTo (x, yb + h * 0.35f);
            }
    }
    else if (f == bulbul::FFrogs)
    {
        const int n = kind == 1 ? 3 : 4 + (int) (cx * 8.0f);
        for (int k = 0; k < n; ++k)
        {
            const float x = x0 + (float) k * w / (float) n;
            const float hh = kind == 1 ? h * 0.15f : h * (0.25f + 0.25f * std::sin ((float) k / (float) n * 3.14f));
            p.addRoundedRectangle (x, yb - hh, juce::jmax (1.5f, w / (float) n * 0.45f), hh * 2.0f, 1.0f);
        }
    }
    else
    {
        float x = x0;
        for (int k = 0; k < 4; ++k)
        {
            const int sh = (int) (bulbul::hash01 (seed, k, 501) * 6.0f);
            const float ww = w / 5.0f, y = yb - h * (bulbul::hash01 (seed, k, 503) - 0.5f);
            switch (sh)
            {
                case 1: p.startNewSubPath (x, y + h * 0.3f); p.lineTo (x + ww, y - h * 0.3f); break;
                case 2: p.startNewSubPath (x, y - h * 0.3f); p.lineTo (x + ww, y + h * 0.3f); break;
                case 3: p.startNewSubPath (x, y + h * 0.3f); p.quadraticTo (x + ww * 0.5f, y - h * 0.5f, x + ww, y + h * 0.3f); break;
                case 4: p.startNewSubPath (x, y); for (int q = 1; q <= 4; ++q) p.lineTo (x + ww * (float) q / 4.0f, y + ((q & 1) ? -h * 0.2f : h * 0.2f)); break;
                case 5: p.startNewSubPath (x, y); p.cubicTo (x + ww / 3.0f, y - h * 0.3f, x + ww * 2.0f / 3.0f, y + h * 0.3f, x + ww, y); break;
                default: p.startNewSubPath (x, y); p.lineTo (x + ww, y); break;
            }
            x += ww * 1.25f;
        }
    }
    g.setColour (col);
    if (f == bulbul::FFrogs || (f == bulbul::FInsects && kind == 2)) g.fillPath (p);
    else g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void Garden::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat();
    const auto frame = chamfer (r.reduced (0.5f), 16.0f);
    g.setColour (t.panel);
    g.fillPath (frame);
    g.setColour (t.line);
    g.strokePath (frame, juce::PathStrokeType (1.0f));
    g.setColour (t.text);
    g.setFont (displayFont (*this, 15.0f));
    g.drawText ("SEED AND BRANCHES", juce::Rectangle<float> (14.0f, 6.0f, 240.0f, 20.0f), juce::Justification::centredLeft);
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 11.5f));
    const float len = (float) length.getValue();
    g.drawText ("Branch length: " + juce::String (len < 0.35f ? "cousins" : len < 0.9f ? "new species" : "another planet"),
                juce::Rectangle<float> (200.0f, 6.0f, r.getWidth() - 214.0f, 20.0f), juce::Justification::centredRight);

    const int f = si / bulbul::kSlots;
    const auto col = familyColour (t, f);
    const auto c = seedCentre();
    const int sel = proc.auditioning[(size_t) si];
    const bool present = proc.getParam (bulbul::speciesID (f, si % bulbul::kSlots, "on")) > 0.5f;
    for (int b = 0; b < 8; ++b)
    {
        const auto n = nodeCentre (b);
        g.setColour (b == sel ? col : t.line);
        g.drawLine (c.x, c.y, n.x, n.y, b == sel ? 3.0f : 1.5f);
    }
    // the seed
    g.setColour (t.panel2);
    g.fillEllipse (c.x - 46.0f, c.y - 46.0f, 92.0f, 92.0f);
    g.setColour (sel < 0 ? t.warn : col);
    g.drawEllipse (c.x - 46.0f, c.y - 46.0f, 92.0f, 92.0f, sel < 0 ? 2.5f : 1.5f);
    const auto& seedGenes = sel < 0 || proc.seedSound[(size_t) si].empty() ? proc.speciesSound (si) : proc.seedSound[(size_t) si];
    drawGlyph (g, seedGenes, { c.x, c.y + 14.0f }, 54.0f, col.withAlpha (present ? 1.0f : 0.4f));
    {
        const int seedNum = (int) (seedGenes.count (bulbul::speciesID (f, si % bulbul::kSlots, "seed")) ? seedGenes.at (bulbul::speciesID (f, si % bulbul::kSlots, "seed")) : 1.0f);
        const auto name = bulbul::latinName (f, seedNum);
        g.setColour (t.text);
        g.setFont (bodyFont (*this, 11.5f, true).italicised());
        g.drawFittedText (name.replaceCharacter (' ', '\n'), juce::Rectangle<int> ((int) c.x - 44, (int) c.y - 34, 88, 30), juce::Justification::centred, 2, 0.8f);
        g.setColour (t.dim);
        g.setFont (bodyFont (*this, 10.0f));
        g.drawText (present ? "seed" : "empty slot", juce::Rectangle<float> (c.x - 40.0f, c.y + 26.0f, 80.0f, 12.0f), juce::Justification::centred);
    }
    // the branches
    for (int b = 0; b < 8; ++b)
    {
        const auto n = nodeCentre (b);
        const float rad = b == sel ? 24.0f : 20.0f;
        g.setColour (t.panel2);
        g.fillEllipse (n.x - rad, n.y - rad, rad * 2.0f, rad * 2.0f);
        g.setColour (b == sel ? t.warn : t.line.brighter (0.2f));
        g.drawEllipse (n.x - rad, n.y - rad, rad * 2.0f, rad * 2.0f, b == sel ? 2.5f : 1.2f);
        drawGlyph (g, proc.branches[(size_t) si][(size_t) b], n, rad * 1.4f, col.withAlpha (b == sel ? 1.0f : 0.75f));
        g.setColour (b == sel ? t.text : t.dim);
        g.setFont (bodyFont (*this, 10.0f).italicised());
        const float ty = n.y < c.y ? n.y - rad - 13.0f : n.y + rad + 1.0f;
        g.drawText (proc.branchName (si, b).fromFirstOccurrenceOf (" ", false, false), juce::Rectangle<float> (n.x - 50.0f, ty, 100.0f, 12.0f), juce::Justification::centred);
    }
}

//==============================================================================
// Room view
//==============================================================================
RoomView::RoomView (BulbulProcessor& p) : proc (p)
{
    setTitle ("Room");
    setDescription (describe ("room"));
    setAccessible (true);
    startTimerHz (25);
}

void RoomView::mouseEnter (const juce::MouseEvent&)
{
    if (auto* c = findParentComponentOfClass<Content>()) c->showHint ("Room", describe ("room"));
}

void RoomView::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat();
    const auto frame = chamfer (r.reduced (0.5f), 14.0f);
    g.setColour (t.panel);
    g.fillPath (frame);
    g.setColour (t.line);
    g.strokePath (frame, juce::PathStrokeType (1.0f));
    g.setColour (t.text);
    g.setFont (displayFont (*this, 16.0f));
    g.drawText ("ROOM", juce::Rectangle<float> (14.0f, 6.0f, 120.0f, 22.0f), juce::Justification::centredLeft);

    const int out = (int) proc.getParam ("output");
    const bool stereoLike = out == 0 || out == bulbul::kStemsChoice || out == bulbul::kPerChannelChoice;
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 11.5f));
    g.drawText (bulbul::outputNames()[out], juce::Rectangle<float> (60.0f, 6.0f, r.getWidth() - 74.0f, 22.0f), juce::Justification::centredRight);

    auto area = r.reduced (14.0f).withTrimmedTop (24.0f);
    if (stereoLike)
    {
        // left to right; low partials at the bottom
        g.setColour (t.panel2);
        g.fillRect (area);
        g.setColour (t.line);
        g.drawVerticalLine ((int) area.getCentreX(), area.getY(), area.getBottom());
        g.setColour (t.dim);
        g.drawText ("L", area.removeFromTop (14.0f), juce::Justification::left);
        g.drawText ("R", area.withHeight (14.0f).withY (area.getY() - 14.0f), juce::Justification::right);
        for (int j = 0; j < bulbul::kPartials; ++j)
        {
            const int v = proc.engine.viewVoice[(size_t) j].load();
            if (v < 0) continue;
            const float az = proc.engine.viewAz[(size_t) j].load();
            const float pan = juce::jlimit (-1.0f, 1.0f, std::sin (juce::degreesToRadians (az)));
            const float f = proc.engine.viewFreq[(size_t) j].load();
            const float u = juce::jlimit (0.0f, 1.0f, std::log (juce::jmax (25.0f, f) / 25.0f) / std::log (720.0f));
            const float a = juce::jlimit (0.0f, 1.0f, std::sqrt (proc.engine.viewAmp[(size_t) j].load() * 6.0f));
            const float x = area.getCentreX() + pan * area.getWidth() * 0.47f, y = area.getBottom() - u * area.getHeight();
            g.setColour (streamColour (t, v).withAlpha (0.3f + 0.7f * a));
            g.fillEllipse (x - 2.0f - 3.0f * a, y - 2.0f - 3.0f * a, 4.0f + 6.0f * a, 4.0f + 6.0f * a);
        }
        drawCreatures (g, t, area, {}, 0.0f, true);
        return;
    }

    // the room from above, front at the top
    const float rad = juce::jmin (area.getWidth(), area.getHeight()) * 0.46f;
    const auto c = area.getCentre();
    g.setColour (t.panel2);
    g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
    g.setColour (t.line);
    g.drawEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2, 1.0f);
    g.drawEllipse (c.x - rad * 0.5f, c.y - rad * 0.5f, rad, rad, 0.5f);
    g.setColour (t.dim);
    g.fillEllipse (c.x - 4.0f, c.y - 4.0f, 8.0f, 8.0f);
    g.drawText ("FRONT", juce::Rectangle<float> (c.x - 40.0f, c.y - rad - 16.0f, 80.0f, 14.0f), juce::Justification::centred);
    for (int j = 0; j < bulbul::kPartials; ++j)
    {
        const int v = proc.engine.viewVoice[(size_t) j].load();
        if (v < 0) continue;
        const float az = juce::degreesToRadians (proc.engine.viewAz[(size_t) j].load());
        const float el = juce::degreesToRadians (proc.engine.viewEl[(size_t) j].load());
        const float d = juce::jlimit (0.0f, 1.2f, proc.engine.viewDist[(size_t) j].load()) * std::cos (el);
        const float a = juce::jlimit (0.0f, 1.0f, std::sqrt (proc.engine.viewAmp[(size_t) j].load() * 6.0f));
        const float x = c.x + std::sin (az) * d * rad, y = c.y - std::cos (az) * d * rad;
        g.setColour (streamColour (t, v).withAlpha (0.3f + 0.7f * a));
        const float s = 3.0f + 6.0f * a + (el > 0.2f ? 2.0f : 0.0f);
        g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
    }
    drawCreatures (g, t, area, c, rad, false);
}

// Every individual: a circle (insect), a diamond (frog) or a triangle (bird); bigger while it calls
void RoomView::drawCreatures (juce::Graphics& g, const Theme& t, juce::Rectangle<float> area, juce::Point<float> c, float rad, bool lane)
{
    for (int i = 0; i < bulbul::kIndiv; ++i)
    {
        const int fam = proc.engine.viewIndFam[(size_t) i].load();
        if (fam < 0) continue;
        const float az = juce::degreesToRadians (proc.engine.viewIndAz[(size_t) i].load());
        const float d = juce::jlimit (0.0f, 1.2f, proc.engine.viewIndDist[(size_t) i].load());
        const float amp = proc.engine.viewIndAmp[(size_t) i].load();
        float x, y;
        if (lane)
        {
            x = area.getCentreX() + juce::jlimit (-1.0f, 1.0f, std::sin (az)) * area.getWidth() * 0.47f;
            y = area.getY() + 10.0f + (1.0f - juce::jlimit (0.0f, 1.0f, (d - 0.4f) / 0.6f)) * (area.getHeight() - 20.0f) * 0.25f + (float) fam * area.getHeight() * 0.22f;
        }
        else { x = c.x + std::sin (az) * d * rad; y = c.y - std::cos (az) * d * rad; }
        const float s = amp > 0.0f ? 8.0f + 5.0f * amp : 6.0f;
        g.setColour (familyColour (t, fam).withAlpha (amp > 0.0f ? 1.0f : 0.45f));
        juce::Path p;
        if (fam == bulbul::FInsects) p.addEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
        else if (fam == bulbul::FFrogs) { p.startNewSubPath (x, y - s * 0.6f); p.lineTo (x + s * 0.6f, y); p.lineTo (x, y + s * 0.6f); p.lineTo (x - s * 0.6f, y); p.closeSubPath(); }
        else p.addTriangle (x, y - s * 0.6f, x + s * 0.55f, y + s * 0.45f, x - s * 0.55f, y + s * 0.45f);
        if (amp > 0.0f) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.5f));
    }
}

//==============================================================================
// Envelope view
//==============================================================================
void EnvView::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (4.0f);
    g.setColour (t.bg);
    g.fillRoundedRectangle (r, 10.0f);
    r = r.reduced (10.0f, 12.0f);
    const float A = proc.getParam ("attack"), D = proc.getParam ("decay"), S = proc.getParam ("sustain");
    const float H = proc.getParam ("hold"), R = proc.getParam ("release");
    const bool inf = R >= bulbul::kReleaseInfinite - 0.05f;
    // a compressed time axis, so short and long stages both show
    auto w = [] (float s) { return std::log1p (s * 4.0f); };
    const float holdPart = juce::jmax (0.0f, H - A - D);
    const float total = w (A) + w (D) + w (holdPart) + (inf ? 1.2f : w (R));
    const float k = r.getWidth() / juce::jmax (0.01f, total);
    float x = r.getX();
    juce::Path p;
    p.startNewSubPath (x, r.getBottom());
    x += w (A) * k; p.lineTo (x, r.getY());
    x += w (D) * k; p.lineTo (x, r.getBottom() - S * r.getHeight());
    x += w (holdPart) * k; p.lineTo (x, r.getBottom() - S * r.getHeight());
    const float relStart = x;
    if (inf) p.lineTo (r.getRight(), r.getBottom() - S * r.getHeight());
    else { x += w (R) * k; p.quadraticTo (relStart + (x - relStart) * 0.2f, r.getBottom(), x, r.getBottom()); }
    juce::Path fill (p);
    fill.lineTo (inf ? r.getRight() : x, r.getBottom());
    fill.closeSubPath();
    g.setColour (t.value.withAlpha (0.18f));
    g.fillPath (fill);
    g.setColour (t.value);
    g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 11.5f));
    g.drawText (inf ? juce::String::fromUTF8 ("Release \xe2\x88\x9e: each voice lasts until a new one takes its place") : juce::String ("Attack, decay, sustain, hold, release"),
                r.removeFromTop (16.0f), juce::Justification::centredRight);
    juce::ignoreUnused (relStart);
}

//==============================================================================
// LFO trace
//==============================================================================
void LfoTrace::timerCallback()
{
    hist[(size_t) head] = proc.engine.viewLfo[(size_t) k].load();
    head = (head + 1) % (int) hist.size();
    repaint();
}

void LfoTrace::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (t.panel2);
    g.fillRect (r);
    g.setColour (t.line);
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
    const float last = hist[(size_t) ((head + (int) hist.size() - 1) % (int) hist.size())];
    if (last < -1.5f)
    {
        g.setColour (t.dim);
        g.setFont (bodyFont (*this, 12.0f));
        g.drawText ("off", r, juce::Justification::centred);
        return;
    }
    juce::Path p;
    bool started = false;
    for (int i = 0; i < (int) hist.size(); ++i)
    {
        const float v = hist[(size_t) ((head + i) % (int) hist.size())];
        if (v < -1.5f) { started = false; continue; }
        const juce::Point<float> pt (r.getX() + r.getWidth() * (float) i / (float) (hist.size() - 1), r.getCentreY() - v * r.getHeight() * 0.45f);
        if (! started) { p.startNewSubPath (pt); started = true; } else p.lineTo (pt);
    }
    g.setColour (t.mod);
    g.strokePath (p, juce::PathStrokeType (1.5f));
}

//==============================================================================
// Panels
//==============================================================================
DisplayPanel::DisplayPanel (Settings& s) : Panel ("DISPLAY & ACCESSIBILITY"), settings (s)
{
    cardW = 620; cardH = 520;
    auto setup = [this] (juce::ComboBox& b, const juce::StringArray& items, const juce::String& name, std::function<void (int)> apply)
    {
        b.addItemList (items, 1);
        b.setTitle (name);
        b.setWantsKeyboardFocus (true);
        b.onChange = [this, &b, apply] { apply (b.getSelectedItemIndex()); settings.changed(); };
        addAndMakeVisible (b);
    };
    setup (themeBox,   themeNames(),   "Theme",   [this] (int i) { settings.theme = i; });
    setup (paletteBox, paletteNames(), "Colours", [this] (int i) { settings.palette = i; });
    setup (fontBox,    fontNames(),    "Font",    [this] (int i) { settings.font = i; });
    setup (scaleBox,   scaleNames(),   "Size",    [this] (int i) { settings.scaleIndex = i; });
    rateBox.addItemList ({ "Full", "Eco", "Off" }, 1);
    rateBox.setTitle ("Display rate");
    rateBox.setDescription ("How often the map redraws. Eco and Off save computer power; the sound is the same.");
    rateBox.onChange = [this] { displayRate = rateBox.getSelectedItemIndex(); if (onDisplayRate) onDisplayRate (displayRate); };
    addAndMakeVisible (rateBox);

    auto setupToggle = [this] (juce::ToggleButton& b, const juce::String& desc, std::function<void (bool)> apply)
    {
        b.setClickingTogglesState (true);
        b.setWantsKeyboardFocus (true);
        b.setTitle (b.getButtonText());
        b.setDescription (desc);
        b.onClick = [this, &b, apply] { apply (b.getToggleState()); settings.changed(); };
        addAndMakeVisible (b);
    };
    setupToggle (styledBtn, "Use the condensed display font for headings. Turn off to use your reading font everywhere.", [this] (bool v) { settings.styled = v; });
    setupToggle (motionBtn, "Stops the easing of the pad dot.", [this] (bool v) { settings.reducedMotion = v; });
    setupToggle (hintsBtn,  "Shows what the control under the mouse or keyboard does, at the bottom of the window.", [this] (bool v) { settings.hints = v; });

    closeBtn.setTitle ("Done");
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (closeBtn);
    setDescription ("Display settings apply to every Bulbul window and are remembered.");
    settings.addListener (this);
    sync();
}

void DisplayPanel::sync()
{
    themeBox.setSelectedItemIndex (settings.theme, juce::dontSendNotification);
    paletteBox.setSelectedItemIndex (settings.palette, juce::dontSendNotification);
    fontBox.setSelectedItemIndex (settings.font, juce::dontSendNotification);
    scaleBox.setSelectedItemIndex (settings.scaleIndex, juce::dontSendNotification);
    rateBox.setSelectedItemIndex (displayRate, juce::dontSendNotification);
    styledBtn.setToggleState (settings.styled, juce::dontSendNotification);
    motionBtn.setToggleState (settings.reducedMotion, juce::dontSendNotification);
    hintsBtn.setToggleState (settings.hints, juce::dontSendNotification);
}

void DisplayPanel::resized()
{
    auto c = card().reduced (26, 0);
    c.removeFromTop (72);
    for (auto* b : { &themeBox, &paletteBox, &fontBox, &scaleBox, &rateBox })
        b->setBounds (c.removeFromTop (46).withTrimmedLeft (170).withSizeKeepingCentre (c.getWidth() - 170, 34).withX (c.getX() + 170));
    c.removeFromTop (8);
    for (auto* b : { &styledBtn, &motionBtn, &hintsBtn })
        b->setBounds (c.removeFromTop (44).withTrimmedLeft (170).withSizeKeepingCentre (c.getWidth() - 170, 34).withX (c.getX() + 170));
    closeBtn.setBounds (card().getRight() - 26 - 130, card().getBottom() - 22 - 40, 130, 40);
}

void DisplayPanel::paint (juce::Graphics& g)
{
    Panel::paint (g);
    const auto& t = themeOf (*this);
    auto c = card().reduced (26, 0);
    c.removeFromTop (72);
    g.setFont (settings.body (15.0f, true));
    g.setColour (t.text);
    for (auto* label : { "Theme", "Colours", "Font", "Size", "Display rate" })
        g.drawText (label, c.removeFromTop (46).removeFromLeft (160), juce::Justification::centredLeft);
    c.removeFromTop (8);
    g.setColour (t.dim);
    for (auto* label : { "Headings", "Motion", "Hints" })
        g.drawText (label, c.removeFromTop (44).removeFromLeft (160), juce::Justification::centredLeft);
    g.setFont (settings.body (13.0f));
    g.drawFittedText ("Applies to every Bulbul window. Remembered between sessions (display rate: this window).",
                      card().reduced (26, 22).removeFromBottom (40).withTrimmedRight (150), juce::Justification::centredLeft, 2);
}

namespace
{
    const char* helpQuick[] =
    {
        "1   Put Bulbul on a track and press play. Two worlds sound together: the ATMOSPHERE (a note generator whose partials can breathe as bands of noise) and invented creatures: insects, frogs and birds.",
        "2   HABITAT: the time of day (each family has its hours), the temperature (warm = faster calls), the atmosphere's Noise, Focus and Breath, and each family's level, Tuned (calls on the scale) and Strange.",
        "3   SPECIES: three species per family. The seed sits in the middle, eight mutated branches around it. Click a branch to hear it, Adopt to keep it, lock the genes you love. The genes shape every call.",
        "4   The atmosphere has the earlier pages: PITCH (root and scale, shared with Tuned creatures), SPECTRUM, ENVELOPE & DENSITY (Lock, the dawn curve), SPACE and LFOS.",
        "5   More channels: SPACE & OUT > Output, then set the track's channel count. Notes and calls also go out as MIDI (atmosphere on its channel, insects, frogs and birds on the next three)."
    };
    const char* helpKeys[][2] =
    {
        { "Tab / Shift+Tab", "move between controls" },
        { "Arrows", "adjust (Shift for fine steps)" },
        { "Delete", "back to default" },
        { "M  or right-click", "MIDI learn" },
        { "[  /  ]", "previous / next sound" },
        { "N  /  S", "new seed / say what is happening" },
        { "1 to 7  (with Ctrl)", "open a page" },
        { "P", "preset menu" },
        { "H  /  D  /  Esc", "this help / display / close" }
    };
}

HelpPanel::HelpPanel (Settings& s) : Panel ("QUICK START"), settings (s)
{
    cardW = 760; cardH = 660;
    juce::String all;
    for (auto* l : helpQuick) all << l << "\n";
    for (auto& k : helpKeys) all << k[0] << ": " << k[1] << "\n";
    setDescription (all);
    onStartBtn.setClickingTogglesState (true);
    onStartBtn.setToggleState (settings.showHelpOnStart, juce::dontSendNotification);
    onStartBtn.setTitle ("Show this on start");
    onStartBtn.onClick = [this] { settings.showHelpOnStart = onStartBtn.getToggleState(); settings.changed(); };
    addAndMakeVisible (onStartBtn);
    startBtn.setTitle ("Start");
    startBtn.onClick = [this] { settings.showHelpOnStart = onStartBtn.getToggleState(); settings.changed(); if (onClose) onClose(); };
    addAndMakeVisible (startBtn);
}

void HelpPanel::resized()
{
    const auto c = card();
    startBtn.setBounds (c.getRight() - 26 - 140, c.getBottom() - 22 - 42, 140, 42);
    onStartBtn.setBounds (c.getX() + 26, c.getBottom() - 22 - 40, 260, 36);
}

void HelpPanel::paint (juce::Graphics& g)
{
    Panel::paint (g);
    const auto& t = themeOf (*this);
    auto c = card().reduced (26, 0);
    c.removeFromTop (70);
    g.setFont (settings.body (15.0f));
    for (auto* l : helpQuick)
    {
        g.setColour (t.text);
        g.drawFittedText (l, c.removeFromTop (46), juce::Justification::centredLeft, 2, 1.0f);
        c.removeFromTop (4);
    }
    c.removeFromTop (6);
    g.setColour (t.value);
    g.setFont (settings.display (18.0f));
    g.drawText ("KEYBOARD", c.removeFromTop (26), juce::Justification::centredLeft);
    for (auto& k : helpKeys)
    {
        auto row = c.removeFromTop (22);
        g.setColour (t.text);
        g.setFont (settings.body (14.0f, true));
        g.drawText (k[0], row.removeFromLeft (200), juce::Justification::centredLeft);
        g.setColour (t.dim);
        g.setFont (settings.body (14.0f));
        g.drawText (k[1], row, juce::Justification::centredLeft);
    }
}

//==============================================================================
// Content
//==============================================================================
Content::Content (BulbulProcessor& p, Settings& s)
    : proc (p), settings (s), field (p), room (p), garden (p), envView (p), pad (p),
      lockSpaceT (p, "lockSpace", "Lock space"), lockPitchT (p, "lockPitch", "Lock pitch"),
      xK (p, "padX", "X", "Pad X"), yK (p, "padY", "Y", "Pad Y"), glideK (p, "glide", "Glide"),
      displayPanel (s), helpPanel (s)
{
    setTitle ("Bulbul");
    setWantsKeyboardFocus (true);
    addAndMakeVisible (main);
    main.setFocusContainerType (FocusContainerType::focusContainer);
    main.setTitle ("Bulbul");

    auto button = [this] (juce::TextButton& b, const juce::String& title, const juce::String& desc, std::function<void()> fn)
    {
        b.setTitle (title);
        b.setDescription (desc);
        b.setWantsKeyboardFocus (true);
        b.onClick = std::move (fn);
        b.addMouseListener (this, false);
        main.addAndMakeVisible (b);
    };
    button (prevBtn, "Previous sound", "Step to the previous factory sound.", [this] { proc.stepSound (-1); });
    button (nextBtn, "Next sound", "Step to the next factory sound.", [this] { proc.stepSound (1); });
    button (keepBtn, "Keep", "Notes the sound playing now in the Kept list of the preset menu.", [this]
    {
        auto& lib = proc.library;
        lib.remember ("Keep");
        lib.kept.push_back ({ lib.uniqueName ("Kept " + proc.currentName), proc.captureSound() });
        lib.save();
        announce ("Kept: " + lib.kept.back().name);
    });
    button (undoSoundBtn, "Undo sound", "Goes back to the sound before the last step (again: forward).", [this] { proc.browserUndo(); });
    button (mutateBtn, "New seed", describe ("mutate"), [this] { proc.mutate(); announce ("New seed: " + juce::String ((int) proc.getParam ("seed"))); });
    button (displayBtn, "Display", "Theme, colours, font, size and display rate.", [this] { openDisplay(); });
    button (helpBtn, "Help", "Quick start and keyboard shortcuts.", [this] { openHelp(); });
    button (soundBtn, "Sound", "The sound playing now. Click for the preset menu: factory and User sounds, save, rename, delete, pad sets, export and import.",
            [this] { showPresetMenu(); });
    mutateBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xfff0644d));
    mutateBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff15181e));

    // ---- trigger column
    trigS.add<Choice> (p, "clock", "Clock");
    trigS.add<Knob> (p, "density", "Density");
    gridC = &trigS.add<Choice> (p, "grid", "Grid");
    trigS.add<Knob> (p, "voices", "Voices");
    stealK = &trigS.add<Knob> (p, "stealFade", "Steal fade");
    trigS.add<Toggle> (p, "startNote", "Start note", "Start with a note");
    trigS.add<Knob> (p, "lock", "Lock");
    trigS.add<Choice> (p, "steps", "Steps", "Lock steps");
    trigS.add<Toggle> (p, "midiOut", "MIDI out");
    main.addAndMakeVisible (trigS);

    main.addAndMakeVisible (field);
    main.addAndMakeVisible (room);

    auto tabs = tabButtons();
    for (int i = 0; i < kTabs; ++i)
    {
        tabs[(size_t) i]->setClickingTogglesState (false);
        tabs[(size_t) i]->setRadioGroupId (101);
        button (*tabs[(size_t) i], tabs[(size_t) i]->getButtonText().toLowerCase() + " page", "Shows the " + tabs[(size_t) i]->getButtonText().toLowerCase() + " page.", [this, i] { showTab (i); });
    }

    // ---- HABITAT
    worldS.add<Knob> (p, "hour", "Time of day");
    worldS.add<Toggle> (p, "dayFollow", "Day runs", "Day follows the project");
    dayLenK = &worldS.add<Knob> (p, "dayLength", "Day length", "Length of a day");
    worldS.add<Knob> (p, "temp", "Temperature");
    worldS.add<Choice> (p, "solo", "Solo");
    main.addAndMakeVisible (worldS);
    atmS.add<Toggle> (p, "atmOn", "On", "Atmosphere on");
    atmS.add<Knob> (p, "atmLevel", "Level", "Atmosphere level");
    atmS.add<Knob> (p, "noise", "Noise");
    focusK = &atmS.add<Knob> (p, "focus", "Focus");
    breathK = &atmS.add<Knob> (p, "breath", "Breath");
    decorK = &atmS.add<Knob> (p, "decor", "Decorrelate");
    main.addAndMakeVisible (atmS);
    for (int f = 0; f < bulbul::kFamilies; ++f)
    {
        const juce::String pre (bulbul::familyPrefix (f)), fn = bulbul::familyName (f);
        famS[(size_t) f] = std::make_unique<Section> (juce::String (13 + f), fn.toUpperCase(), 2, 92, 96);
        auto& sec = *famS[(size_t) f];
        sec.add<Toggle> (p, pre + "On", "On", fn + " on");
        sec.add<Knob> (p, pre + "Level", "Level", fn + " level");
        sec.add<Knob> (p, pre + "Tuned", "Tuned", fn + " tuned to the scale");
        sec.add<Knob> (p, pre + "Strange", "Strange", fn + " strange");
        main.addAndMakeVisible (sec);
    }

    // ---- SPECIES
    for (int f = 0; f < bulbul::kFamilies; ++f)
    {
        auto& b = famBtns[(size_t) f];
        b.setButtonText (bulbul::familyName (f).toUpperCase());
        b.setClickingTogglesState (false);
        button (b, bulbul::familyName (f), "Shows the " + bulbul::familyName (f).toLowerCase() + " of this habitat.", [this, f] { selectSpecies (f, 0); });
    }
    for (int k = 0; k < bulbul::kSlots; ++k)
        button (slotBtns[(size_t) k], "Species " + juce::String (k + 1), "Opens this species: its seed, branches and genes.", [this, k] { selectSpecies (specFamily, k); });
    main.addAndMakeVisible (garden);
    garden.onAnnounce = [this] (const juce::String& t) { announce (t); syncSpeciesUi(); };
    main.addAndMakeVisible (genesS);
    lockLabel.setText ("LOCK", juce::dontSendNotification);
    sylLabel.setText ("SYLLABLES", juce::dontSendNotification);
    for (auto* l : { &lockLabel, &sylLabel }) { l->setFont (bodyFont (*this, 12.0f, true)); main.addAndMakeVisible (*l); }

    // ---- PITCH
    pitchS.add<Choice> (p, "root", "Root");
    pitchS.add<Choice> (p, "scale", "Scale");
    edoK = &pitchS.add<Knob> (p, "edo", "EDO", "Divisions of the octave");
    invertT = &pitchS.add<Toggle> (p, "invert", "Invert", "Invert scale");
    pitchS.add<Toggle> (p, "weightRoot", "Root + 5th", "Weight root and fifth");
    pitchS.add<Toggle> (p, "keysRoot", "Keys = root", "Keys set the root");
    pitchS.add<Knob> (p, "low", "Low");
    pitchS.add<Knob> (p, "high", "High");
    pitchS.add<Knob> (p, "leap", "Leap");
    pitchS.add<Knob> (p, "octaves", "Octaves");
    pitchS.add<Knob> (p, "detune", "Detune");
    pitchS.add<Knob> (p, "glideMs", "Glide", "Pitch glide");
    main.addAndMakeVisible (pitchS);

    // ---- SPECTRUM & LENSES
    specS.add<Knob> (p, "partials", "Partials");
    specS.add<Knob> (p, "tilt", "Tilt");
    specS.add<Knob> (p, "stretch", "Stretch");
    specS.add<Knob> (p, "oddEven", "Odd / even");
    specS.add<Knob> (p, "air", "Air");
    specS.add<Knob> (p, "tune", "Tune", "Tune partials to the scale");
    specS.add<Knob> (p, "shimmer", "Shimmer");
    specS.add<Knob> (p, "vary", "Vary");
    lensS.add<Knob> (p, "mirror", "Mirror");
    pivotK = &lensS.add<Knob> (p, "pivot", "Pivot", "Mirror pivot");
    lensS.add<Knob> (p, "fold", "Fold");
    lensS.add<Knob> (p, "shuffle", "Shuffle");
    lensS.add<Knob> (p, "crush", "Crush");
    lensS.add<Knob> (p, "life", "Life");
    lensS.add<Choice> (p, "lifeRule", "Rule", "Life rule");
    lifeRateK = &lensS.add<Knob> (p, "lifeRate", "Life rate");
    main.addAndMakeVisible (specS);
    main.addAndMakeVisible (lensS);

    // ---- ENVELOPE & DENSITY
    envS.add<Knob> (p, "attack", "Attack");
    envS.add<Knob> (p, "decay", "Decay");
    envS.add<Knob> (p, "sustain", "Sustain");
    envS.add<Knob> (p, "hold", "Hold");
    envS.add<Knob> (p, "release", "Release");
    envS.add<Knob> (p, "envVary", "Vary", "Envelope vary");
    main.addAndMakeVisible (envS);
    main.addAndMakeVisible (envView);
    densS.add<Choice> (p, "shape", "Shape", "Density shape");
    cycleK = &densS.add<Knob> (p, "cycle", "Cycle");
    amountK = &densS.add<Knob> (p, "amount", "Amount", "Curve amount");
    staggerK = &densS.add<Knob> (p, "stagger", "Stagger");
    densS.add<Knob> (p, "burst", "Bursts");
    densS.add<Knob> (p, "turns", "Take turns");
    densS.add<Toggle> (p, "densNotes", "Notes", "Curve shapes the notes");
    densS.add<Toggle> (p, "densPartials", "Partials", "Curve shapes the partials");
    main.addAndMakeVisible (densS);

    // ---- SPACE & OUT
    spaceS.add<Choice> (p, "placeBy", "Place by");
    spaceS.add<Knob> (p, "spread", "Spread");
    spaceS.add<Choice> (p, "height", "Height");
    spaceS.add<Knob> (p, "swarm", "Swarm");
    spaceS.add<Knob> (p, "orbit", "Orbit");
    spaceS.add<Toggle> (p, "orbitByPitch", "By pitch", "Orbit by pitch");
    spaceS.add<Knob> (p, "roomSize", "Room", "Room size");
    spaceS.add<Knob> (p, "doppler", "Doppler");
    spaceS.add<Toggle> (p, "dopplerWild", "Wild", "Doppler wild");
    spaceS.add<Knob> (p, "scatter", "Scatter");
    multiS.add<Choice> (p, "output", "Output");
    multiS.add<Toggle> (p, "frontCentre", "Spk 1 front", "Speaker 1 in front");
    multiS.add<Toggle> (p, "useCentre", "Centre spk", "Use centre speaker");
    multiS.add<Toggle> (p, "lfe", "LFE", "Feed the LFE");
    multiS.add<Knob> (p, "out", "Out", "Output level");
    multiS.add<Knob> (p, "midiChannel", "MIDI ch", "MIDI out channel");
    main.addAndMakeVisible (spaceS);
    main.addAndMakeVisible (multiS);

    // ---- LFOS & MORPH
    for (int i = 0; i < bulbul::kLfos; ++i)
    {
        auto& row = lfoRows[(size_t) i];
        const juce::String id = "l" + juce::String (i + 1) + "_";
        const juce::String n = "LFO " + juce::String (i + 1);
        row.on = std::make_unique<Toggle> (p, id + "on", n, n + " on");
        row.shape = std::make_unique<Choice> (p, id + "shape", "Wave", n + " wave");
        row.dest = std::make_unique<Choice> (p, id + "dest", "Moves", n + " destination");
        row.rate = std::make_unique<Knob> (p, id + "rate", "Rate", n + " rate", true);
        row.depth = std::make_unique<Knob> (p, id + "depth", "Depth", n + " depth", true);
        row.trace = std::make_unique<LfoTrace> (p, i);
        for (auto* c : std::initializer_list<juce::Component*> { row.on.get(), row.shape.get(), row.dest.get(), row.rate.get(), row.depth.get(), row.trace.get() })
            lfoS.addAndMakeVisible (c);
    }
    main.addAndMakeVisible (lfoS);
    for (auto* c : std::initializer_list<juce::Component*> { &pad, &lockSpaceT, &lockPitchT, &xK, &yK, &glideK })
        morphS.addAndMakeVisible (c);
    morphS.addAndMakeVisible (backBtn);
    backBtn.setTitle ("Back"); backBtn.setDescription ("Clears offsets: back to what the pad blend gives.");
    backBtn.onClick = [this] { proc.padBack(); announce ("Back to the pad blend"); };
    for (int c = 0; c < 4; ++c)
    {
        const auto letter = juce::String::charToString ((juce::juce_wchar) ('A' + c));
        auto& b = storeBtns[(size_t) c];
        b.setButtonText (letter);
        b.setTitle ("Store " + letter);
        b.setDescription ("Stores the sound playing now in pad corner " + letter + ". The pad then morphs between the corners you stored.");
        b.onClick = [this, c, letter] { proc.storeCorner (c); announce ("Stored in " + letter + ": " + proc.cornerLabel (c)); pad.repaint(); };
        morphS.addAndMakeVisible (b);
    }
    main.addAndMakeVisible (morphS);

    // ---- panels
    addChildComponent (displayPanel);
    addChildComponent (helpPanel);
    displayPanel.onClose = [this] { closePanels(); };
    helpPanel.onClose = [this] { closePanels(); };
    displayPanel.onDisplayRate = [this] (int r) { field.displayRate = r; field.repaint(); };

    juce::Component::SafePointer<Content> safe (this);
    proc.onSoundChanged = [safe]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->soundChanged(); });
    };

    settings.addListener (this);
    selectSpecies (bulbul::FBirds, 0);
    showTab (0);
    soundChanged();
    startTimerHz (10);
    if (settings.showHelpOnStart) juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->openHelp(); });
}

Content::~Content()
{
    proc.onSoundChanged = nullptr;
    settings.removeListener (this);
}

void Content::displaySettingsChanged() { repaint(); }

void Content::showHint (const juce::String& title, const juce::String& text)
{
    if (title == hintTitle && text == hintText) return;
    hintTitle = title;
    hintText = text;
    repaint (0, getHeight() - 40, getWidth(), 40);
}

void Content::announce (const juce::String& text)
{
    juce::AccessibilityHandler::postAnnouncement (text, juce::AccessibilityHandler::AnnouncementPriority::medium);
    showHint ("", text);
}

void Content::openDisplay()
{
    helpPanel.setVisible (false);
    main.setEnabled (false);
    displayPanel.setVisible (true);
    displayPanel.toFront (false);
    displayPanel.focusFirst();
}

void Content::openHelp()
{
    displayPanel.setVisible (false);
    main.setEnabled (false);
    helpPanel.setVisible (true);
    helpPanel.toFront (false);
    helpPanel.focusFirst();
}

void Content::closePanels()
{
    const bool wasOpen = displayPanel.isVisible() || helpPanel.isVisible();
    displayPanel.setVisible (false);
    helpPanel.setVisible (false);
    main.setEnabled (true);
    if (wasOpen) soundBtn.grabKeyboardFocus();
}

void Content::showTab (int t)
{
    tab = juce::jlimit (0, kTabs - 1, t);
    auto tabs = tabButtons();
    for (int i = 0; i < kTabs; ++i) tabs[(size_t) i]->setToggleState (i == tab, juce::dontSendNotification);
    worldS.setVisible (tab == 0); atmS.setVisible (tab == 0);
    for (auto& f : famS) f->setVisible (tab == 0);
    for (auto& b : famBtns) b.setVisible (tab == 1);
    for (auto& b : slotBtns) b.setVisible (tab == 1);
    garden.setVisible (tab == 1); genesS.setVisible (tab == 1); lockLabel.setVisible (tab == 1);
    for (auto& b : lockBtns) b->setVisible (tab == 1);
    sylLabel.setVisible (tab == 1 && specFamily == bulbul::FBirds);
    for (auto& b : sylBtns) b->setVisible (tab == 1 && specFamily == bulbul::FBirds);
    pitchS.setVisible (tab == 2);
    specS.setVisible (tab == 3); lensS.setVisible (tab == 3);
    envS.setVisible (tab == 4); envView.setVisible (tab == 4); densS.setVisible (tab == 4);
    spaceS.setVisible (tab == 5); multiS.setVisible (tab == 5);
    lfoS.setVisible (tab == 6); morphS.setVisible (tab == 6);
    if (tab == 1) syncSpeciesUi();
    resized();
}

//==============================================================================
// The species page
//==============================================================================
void Content::selectSpecies (int family, int slot)
{
    specFamily = juce::jlimit (0, bulbul::kFamilies - 1, family);
    specSlot = juce::jlimit (0, bulbul::kSlots - 1, slot);
    const int si = BulbulProcessor::speciesIndex (specFamily, specSlot);
    garden.setSpecies (si);
    if (builtSpecies != si) buildGenes();
    showTab (tab);
}

void Content::buildGenes()
{
    const int f = specFamily, sl = specSlot;
    builtSpecies = BulbulProcessor::speciesIndex (f, sl);
    auto id = [f, sl] (const char* g) { return bulbul::speciesID (f, sl, g); };
    const juce::String who = bulbul::familySingular (f) + " " + juce::String (sl + 1) + " ";
    genesS.clear();
    genesS.setTitleText ("GENES  " + bulbul::familyName (f).toUpperCase() + " " + juce::String (sl + 1));
    genesS.add<Choice> (proc, id ("kind"), "Call", who + "call");
    for (auto g : { "size", "tempo", "regular", "purity", "complex", "temper" })
        genesS.add<Knob> (proc, id (g), bulbul::geneLabel (f, g), who + bulbul::geneLabel (f, g).toLowerCase());
    genesS.add<Knob> (proc, id ("g1"), bulbul::familyGeneName (f, 0), who + bulbul::familyGeneName (f, 0).toLowerCase());
    genesS.add<Knob> (proc, id ("g2"), bulbul::familyGeneName (f, 1), who + bulbul::familyGeneName (f, 1).toLowerCase());
    genesS.add<Knob> (proc, id ("count"), "Individuals", who + "individuals");
    genesS.add<Knob> (proc, id ("dist"), "Distance", who + "distance");
    genesS.add<Choice> (proc, id ("social"), "Social", who + "sociability");
    genesS.add<Knob> (proc, id ("level"), "Level", who + "level");
    genesS.add<Toggle> (proc, id ("on"), "Present", who + "present");
    genesS.resized();

    for (auto& b : lockBtns) main.removeChildComponent (b.get());
    for (auto& b : sylBtns) main.removeChildComponent (b.get());
    lockBtns.clear(); sylBtns.clear();
    const int si = builtSpecies;
    for (auto& gene : bulbul::mutableGenes())
    {
        static const std::map<juce::String, juce::String> shortName { { "kind", "Call" }, { "size", "Size" }, { "tempo", "Tempo" }, { "regular", "Reg." },
            { "purity", "Pure" }, { "complex", "Cplx" }, { "temper", "Tmpr" }, { "shapes", "Syll." } };
        const juce::String shortText = shortName.count (gene) ? shortName.at (gene) : bulbul::geneLabel (f, gene).upToFirstOccurrenceOf (" ", false, false).substring (0, 5);
        auto b = std::make_unique<juce::TextButton> (shortText);
        b->setClickingTogglesState (true);
        b->setTitle ("Lock " + bulbul::geneLabel (f, gene));
        b->setDescription ("While locked, branches and New species never change this gene.");
        b->onClick = [this, si, gene, f, raw = b.get()] { proc.setGeneLocked (si, gene, raw->getToggleState()); announce ((raw->getToggleState() ? "Locked: " : "Unlocked: ") + bulbul::geneLabel (f, gene)); };
        b->addMouseListener (this, false);
        main.addAndMakeVisible (*b);
        lockBtns.push_back (std::move (b));
    }
    const auto names = bulbul::syllableNames();
    for (int k = 0; k < names.size(); ++k)
    {
        auto b = std::make_unique<juce::TextButton> (names[k]);
        b->setClickingTogglesState (true);
        b->setTitle ("Syllable " + names[k]);
        b->setDescription ("Which syllable shapes this bird may sing.");
        b->onClick = [this, k, sid = id ("shapes"), raw = b.get()]
        {
            int m = (int) proc.getParam (sid);
            m = raw->getToggleState() ? (m | (1 << k)) : (m & ~(1 << k));
            if (m == 0) { m = 1 << k; raw->setToggleState (true, juce::dontSendNotification); }
            proc.setParam (sid, (float) m);
        };
        b->addMouseListener (this, false);
        main.addAndMakeVisible (*b);
        sylBtns.push_back (std::move (b));
    }
    syncSpeciesUi();
}

void Content::syncSpeciesUi()
{
    for (int f = 0; f < bulbul::kFamilies; ++f) famBtns[(size_t) f].setToggleState (f == specFamily, juce::dontSendNotification);
    for (int k = 0; k < bulbul::kSlots; ++k)
    {
        const int si = BulbulProcessor::speciesIndex (specFamily, k);
        const bool on = proc.getParam (bulbul::speciesID (specFamily, k, "on")) > 0.5f;
        auto& b = slotBtns[(size_t) k];
        const auto text = on ? proc.speciesName (si) : juce::String ("(empty: New species)");
        if (b.getButtonText() != text) b.setButtonText (text);
        b.setToggleState (k == specSlot, juce::dontSendNotification);
        b.setDescription (proc.speciesSummary (si));
    }
    const int si = BulbulProcessor::speciesIndex (specFamily, specSlot);
    for (int k = 0; k < (int) lockBtns.size(); ++k)
        lockBtns[(size_t) k]->setToggleState (proc.geneLocked (si, bulbul::mutableGenes()[k]), juce::dontSendNotification);
    const int m = (int) proc.getParam (bulbul::speciesID (specFamily, specSlot, "shapes"));
    for (int k = 0; k < (int) sylBtns.size(); ++k) sylBtns[(size_t) k]->setToggleState (((m >> k) & 1) != 0, juce::dontSendNotification);
}

void Content::soundChanged()
{
    int idx = -1;
    if (proc.currentFactory >= 0 && proc.currentFactory < proc.numFactorySounds() && proc.factoryCell (proc.currentFactory).name == proc.currentName)
        idx = proc.currentFactory;
    const auto text = (idx >= 0 ? "#" + juce::String (idx + 1) + juce::String::fromUTF8 (" \xc2\xb7 ") : juce::String())
                    + (proc.currentName.isEmpty() ? juce::String ("(no name)") : proc.currentName);
    soundBtn.setButtonText (text + juce::String::fromUTF8 ("  \xe2\x96\xbe"));
    soundBtn.setDescription ("Sound playing now: " + text + ". " + juce::String (proc.numFactorySounds()) + " factory sounds.");
    undoSoundBtn.setEnabled (proc.canBrowserUndo());
    repaint();
}

bool Content::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { closePanels(); return true; }
    if (k.getModifiers().isCommandDown())
    {
        const auto c = k.getKeyCode();
        if (c >= '1' && c <= '7') { showTab (c - '1'); return true; }
        return false;
    }
    switch (k.getTextCharacter())
    {
        case 'h': case 'H': openHelp(); return true;
        case 'd': case 'D': openDisplay(); return true;
        case 'n': case 'N': proc.mutate(); announce ("New seed: " + juce::String ((int) proc.getParam ("seed"))); return true;
        case 's': case 'S': announce (proc.describeNow()); return true;
        case '[': proc.stepSound (-1); announce (proc.currentName); return true;
        case ']': proc.stepSound (1); announce (proc.currentName); return true;
        case 'b': case 'B': case 'p': case 'P': showPresetMenu(); return true;
        default: break;
    }
    return false;
}

juce::String Content::statusText() const
{
    juce::String s;
    if (! proc.engine.viewRunning.load()) s << "Synced: press play in the host   ";
    if (proc.engine.viewLimiting.load()) s << "Safety limiter working   ";
    s << proc.engine.viewVoices.load() << " voices, " << proc.engine.viewActive.load() << " partials";
    return s;
}

void Content::timerCallback()
{
    backBtn.setColour (juce::TextButton::buttonColourId, proc.padHasOffsets() ? themeOf (*this).warn.withAlpha (0.6f) : themeOf (*this).panel2);
    backBtn.setEnabled (proc.padHasOffsets());
    undoSoundBtn.setEnabled (proc.canBrowserUndo());
    for (int c = 0; c < 4; ++c)
        storeBtns[(size_t) c].setColour (juce::TextButton::buttonColourId,
                                         proc.cornerStored[(size_t) c] ? themeOf (*this).value.withAlpha (0.35f) : themeOf (*this).panel2);

    // grey what does nothing now
    const bool sync = (int) proc.getParam ("clock") == bulbul::ClockSync;
    gridC->setDimmed (! sync);
    const auto& sc = bulbul::scales()[(size_t) juce::jlimit (0, (int) bulbul::scales().size() - 1, (int) proc.getParam ("scale"))];
    edoK->setDimmed (sc.kind != 3);
    invertT->setDimmed (! bulbul::invertible (sc));
    pivotK->setDimmed (proc.getParam ("mirror") <= 0.0f);
    lifeRateK->setDimmed (proc.getParam ("life") <= 0.0f);
    const bool steady = (int) proc.getParam ("shape") == bulbul::ShapeSteady;
    cycleK->setDimmed (steady); amountK->setDimmed (steady);
    stealK->setDimmed (false);

    // habitat page
    dayLenK->setDimmed (proc.getParam ("dayFollow") < 0.5f);
    const bool noisy = proc.getParam ("noise") > 0.0f;
    focusK->setDimmed (! noisy); breathK->setDimmed (! noisy); decorK->setDimmed (! noisy);
    for (int f = 0; f < bulbul::kFamilies; ++f)
    {
        int n = 0;
        for (int k = 0; k < bulbul::kSlots; ++k) if (proc.getParam (bulbul::speciesID (f, k, "on")) > 0.5f) ++n;
        const int calling = proc.engine.viewCalling[(size_t) f].load();
        famS[(size_t) f]->setNote (n == 0 ? juce::String ("NONE") : calling > 0 ? juce::String (calling) + " CALLING" : juce::String (n) + " SPECIES");
    }
    worldS.setNote (bulbul::hourText (proc.engine.viewHour.load()).toUpperCase());
    if (tab == 1) syncSpeciesUi();

    const int need = proc.engine.viewOutChannels.load(), have = proc.engine.viewTrackChannels.load();
    multiS.setNote (have < need ? "TRACK: " + juce::String (need) + " CH" : juce::String());
    trigS.setNote (proc.engine.viewRunning.load() ? juce::String() : "PRESS PLAY");

    const auto st = statusText();
    if (st != lastStatus) { lastStatus = st; repaint (0, getHeight() - 40, getWidth(), 40); }

    static int slow = 0;
    if (++slow >= 10)
    {
        slow = 0;
        const auto spoken = proc.describeNow();
        if (spoken != lastSpoken) { lastSpoken = spoken; field.setDescription (describe ("field") + " Now: " + spoken); }
    }
}

void Content::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    g.fillAll (t.bg);

    auto header = juce::Rectangle<float> (12.0f, 10.0f, (float) getWidth() - 24.0f, 46.0f);
    g.setColour (t.panel);
    g.fillRoundedRectangle (header, 16.0f);
    g.setColour (t.line);
    g.drawRoundedRectangle (header.reduced (0.5f), 16.0f, 1.0f);
    // the bird: a dark body, iridescent sheen, coral bill
    {
        const float cx = 38.0f, cy = 33.0f;
        g.setColour (t.panel2);
        g.fillEllipse (cx - 13.0f, cy - 13.0f, 26.0f, 26.0f);
        g.setColour (juce::Colour (0xff7f9cf0)); g.fillEllipse (cx - 6.5f, cy - 0.5f, 4.4f, 4.4f);
        g.setColour (juce::Colour (0xff5fb8aa)); g.fillEllipse (cx - 0.8f, cy - 5.0f, 3.6f, 3.6f);
        g.setColour (juce::Colour (0xffa88ae8)); g.fillEllipse (cx + 3.6f, cy - 0.5f, 2.8f, 2.8f);
        juce::Path bill; bill.addTriangle (cx + 6.0f, cy - 6.0f, cx + 11.0f, cy - 8.0f, cx + 8.0f, cy - 3.0f);
        g.setColour (juce::Colour (0xfff0644d)); g.fillPath (bill);
    }
    g.setColour (t.text);
    g.setFont (bodyFont (*this, 22.0f, true));
    g.drawText ("Bulbul", juce::Rectangle<float> (58.0f, 12.0f, 120.0f, 26.0f), juce::Justification::centredLeft);
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 11.0f));
    g.drawText ("Life Pass Filter", juce::Rectangle<float> (58.0f, 36.0f, 120.0f, 14.0f), juce::Justification::centredLeft);

    auto bar = juce::Rectangle<float> (12.0f, (float) getHeight() - 34.0f, (float) getWidth() - 24.0f, 26.0f);
    g.setColour (t.panel);
    g.fillRoundedRectangle (bar, 10.0f);
    auto br = bar.reduced (12.0f, 0.0f);
    if (settings.hints && (hintTitle.isNotEmpty() || hintText.isNotEmpty()))
    {
        g.setColour (t.value);
        g.setFont (bodyFont (*this, 13.0f, true));
        const float tw = hintTitle.isEmpty() ? 0.0f : juce::jmin (200.0f, (float) juce::GlyphArrangement::getStringWidthInt (bodyFont (*this, 13.0f, true), hintTitle) + 14.0f);
        g.drawText (hintTitle, br.removeFromLeft (tw), juce::Justification::centredLeft);
        g.setColour (t.text);
        g.setFont (bodyFont (*this, 13.0f));
        g.drawFittedText (hintText, br.toNearestInt().withTrimmedRight (330), juce::Justification::centredLeft, 1, 0.8f);
    }
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 12.0f));
    g.drawText (lastStatus, bar.reduced (12.0f, 0.0f), juce::Justification::centredRight);
}

void Content::resized()
{
    for (auto* p : { (juce::Component*) &displayPanel, (juce::Component*) &helpPanel }) p->setBounds (getLocalBounds());
    main.setBounds (getLocalBounds());

    int x = 186;
    auto place = [&x] (juce::Component& c, int w) { c.setBounds (x, 17, w, 32); x += w + 6; };
    place (prevBtn, 34); place (soundBtn, 300); place (nextBtn, 34); place (keepBtn, 72); place (undoSoundBtn, 72);
    x += 14;
    place (mutateBtn, 110);
    x = getWidth() - 24 - 186;
    place (displayBtn, 96); place (helpBtn, 84);

    trigS.setBounds (12, 64, 290, 376);
    field.setBounds (310, 64, 690, 376);
    room.setBounds (1008, 64, 260, 376);

    int tx = 12;
    for (auto* b : tabButtons()) { b->setBounds (tx, 448, 176, 30); tx += 180; }

    const juce::Rectangle<int> page (12, 486, getWidth() - 24, 310);
    {
        // HABITAT
        int x = page.getX();
        worldS.setBounds (x, page.getY(), worldS.preferredWidth(), 240); x += worldS.preferredWidth() + 8;
        atmS.setBounds (x, page.getY(), atmS.preferredWidth(), 240); x += atmS.preferredWidth() + 8;
        for (auto& f : famS) { f->setBounds (x, page.getY(), f->preferredWidth(), 240); x += f->preferredWidth() + 8; }
        // SPECIES
        int y = page.getY();
        for (auto& b : famBtns) { b.setBounds (page.getX(), y, 200, 30); y += 34; }
        y += 6;
        for (auto& b : slotBtns) { b.setBounds (page.getX(), y, 200, 40); y += 44; }
        garden.setBounds (page.getX() + 208, page.getY(), 424, page.getHeight());
        const int gx = garden.getRight() + 8;
        genesS.setBounds (gx, page.getY(), genesS.preferredWidth(), 230);
        int lx = gx + 64;
        lockLabel.setBounds (gx + 4, page.getY() + 236, 60, 24);
        for (auto& b : lockBtns) { b->setBounds (lx, page.getY() + 236, 52, 26); lx += 54; }
        lx = gx + 80;
        sylLabel.setBounds (gx + 4, page.getY() + 270, 76, 26);
        for (auto& b : sylBtns) { b->setBounds (lx, page.getY() + 270, 84, 26); lx += 88; }
    }
    pitchS.setBounds (page.getX(), page.getY(), pitchS.preferredWidth(), 240);
    specS.setBounds (page.getX(), page.getY(), specS.preferredWidth(), 240);
    lensS.setBounds (page.getX() + specS.preferredWidth() + 8, page.getY(), lensS.preferredWidth(), 240);
    envS.setBounds (page.getX(), page.getY(), envS.preferredWidth(), 240);
    densS.setBounds (page.getX() + envS.preferredWidth() + 8, page.getY(), densS.preferredWidth(), 240);
    {
        const int ex = densS.getRight() + 8;
        envView.setBounds (ex, page.getY(), page.getRight() - ex, 240);
    }
    spaceS.setBounds (page.getX(), page.getY(), spaceS.preferredWidth(), 240);
    multiS.setBounds (page.getX() + spaceS.preferredWidth() + 8, page.getY(), multiS.preferredWidth(), 240);
    lfoS.setBounds (page.getX(), page.getY(), 900, page.getHeight());
    {
        int y = 40;
        for (int i = 0; i < bulbul::kLfos; ++i)
        {
            auto& row = lfoRows[(size_t) i];
            row.on->setBounds (10, y, 110, 64);
            row.shape->setBounds (124, y, 110, 64);
            row.dest->setBounds (238, y, 130, 64);
            row.rate->setBounds (372, y, 140, 64);
            row.depth->setBounds (516, y, 140, 64);
            row.trace->setBounds (664, y + 14, 220, 40);
            y += 66;
        }
    }
    morphS.setBounds (page.getX() + 908, page.getY(), page.getWidth() - 908, page.getHeight());
    {
        pad.setBounds (12, 40, 196, 170);
        lockSpaceT.setBounds (214, 40, 108, 56);
        lockPitchT.setBounds (214, 98, 108, 56);
        backBtn.setBounds (218, 168, 96, 26);
        for (int c = 0; c < 4; ++c) storeBtns[(size_t) c].setBounds (14 + c * 49, 216, 45, 24);
        xK.setBounds (8, 244, 100, 62); yK.setBounds (110, 244, 100, 62); glideK.setBounds (212, 244, 110, 62);
    }
}

//==============================================================================
// The preset menu (click on the sound's name)
//==============================================================================
void Content::askText (const juce::String& title, const juce::String& message, const juce::String& initial,
                       std::function<void (const juce::String&)> done, const juce::StringArray& choices,
                       int initialChoice, std::function<void (const juce::String&, int)> doneWithChoice)
{
    auto* w = new juce::AlertWindow (title, message, juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("text", initial);
    if (! choices.isEmpty()) w->addComboBox ("choice", choices, "Bank");
    if (auto* cb = w->getComboBoxComponent ("choice")) cb->setSelectedItemIndex (initialChoice, juce::dontSendNotification);
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Content> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, done, doneWithChoice] (int r)
    {
        if (safe == nullptr || r != 1) return;
        const auto text = w->getTextEditorContents ("text").trim();
        if (text.isEmpty()) return;
        if (doneWithChoice) { auto* cb = w->getComboBoxComponent ("choice"); doneWithChoice (text, cb ? cb->getSelectedItemIndex() : 0); }
        else if (done) done (text);
    }), true);
}

void Content::confirmThen (const juce::String& title, const juce::String& message, std::function<void()> done)
{
    juce::Component::SafePointer<Content> safe (this);
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle (title).withMessage (message)
                                      .withButton ("OK").withButton ("Cancel").withAssociatedComponent (this),
                                  [safe, done] (int r) { if (safe != nullptr && r == 1 && done) done(); });
}

void Content::showPresetMenu()
{
    auto& lib = proc.library;
    lib.reloadIfChanged();
    juce::PopupMenu menu;

    // sounds: factory families, then User banks, then Kept
    enum { factoryBase = 1000, userBase = 100000, keptBase = 90000, padBase = 80000 };
    juce::PopupMenu factory;
    int flat = 0;
    for (auto& bank : proc.factory)
    {
        juce::PopupMenu sub;
        for (auto& cell : bank.cells)
        {
            sub.addItem (factoryBase + flat, cell.name, true, cell.name == proc.currentName && proc.currentUserBank < 0);
            ++flat;
        }
        factory.addSubMenu (bank.name, sub);
    }
    menu.addSubMenu ("Factory", factory);

    juce::PopupMenu user;
    for (int b = 0; b < (int) lib.banks.size(); ++b)
    {
        juce::PopupMenu sub;
        const auto& cells = lib.banks[(size_t) b].cells;
        for (int c = 0; c < (int) cells.size(); ++c)
            sub.addItem (userBase + b * 100 + c, cells[(size_t) c].name, true, proc.currentUserBank == b && proc.currentUserCell == c);
        if (cells.empty()) sub.addItem (-1, "(empty)", false);
        user.addSubMenu (lib.banks[(size_t) b].name + "  (" + juce::String ((int) cells.size()) + ")", sub);
    }
    menu.addSubMenu ("User", user);
    juce::PopupMenu kept;
    for (int c = 0; c < (int) lib.kept.size(); ++c) kept.addItem (keptBase + c, lib.kept[(size_t) c].name);
    menu.addSubMenu ("Kept", kept, ! lib.kept.empty());

    menu.addSeparator();
    const bool fromUser = proc.currentUserBank >= 0 && proc.currentUserBank < (int) lib.banks.size()
                       && proc.currentUserCell < (int) lib.banks[(size_t) proc.currentUserBank].cells.size();
    menu.addItem (1, fromUser ? "Save  (into " + lib.banks[(size_t) proc.currentUserBank].cells[(size_t) proc.currentUserCell].name + ")" : juce::String ("Save"),
                  fromUser && ! lib.readOnly);
    menu.addItem (2, "Save as new...", ! lib.readOnly);
    menu.addItem (3, "Rename...", fromUser && ! lib.readOnly);
    menu.addItem (4, "Delete", fromUser && ! lib.readOnly);

    menu.addSeparator();
    juce::PopupMenu pads;
    for (int i = 0; i < (int) lib.padSets.size(); ++i) pads.addItem (padBase + i, lib.padSets[(size_t) i].name);
    menu.addSubMenu ("Pad sets", pads, ! lib.padSets.empty());
    menu.addItem (5, "Save pad set...", proc.anyCornerStored() && ! lib.readOnly);
    menu.addItem (6, "Clear the pad corners", proc.anyCornerStored());

    menu.addSeparator();
    menu.addItem (7, lib.hasUndo ? "Undo " + lib.undoWhat : juce::String ("Undo"), lib.hasUndo);
    menu.addItem (8, "Export...");
    menu.addItem (9, "Import...", ! lib.readOnly);
    menu.addItem (10, "Show the library file");
    if (lib.message.isNotEmpty()) { menu.addSeparator(); menu.addItem (-1, lib.message, false); }

    juce::Component::SafePointer<Content> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&soundBtn).withMinimumWidth (soundBtn.getWidth()),
                        [safe] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        auto& self = *safe;
        auto& p = self.proc;
        auto& l = p.library;
        auto bankNames = [&l] { juce::StringArray a; for (auto& b : l.banks) a.add (b.name); return a; };

        if (r >= userBase)
        {
            const int b = (r - userBase) / 100, c = (r - userBase) % 100;
            if (b < (int) l.banks.size() && c < (int) l.banks[(size_t) b].cells.size())
            {
                const auto cell = l.banks[(size_t) b].cells[(size_t) c];
                p.chooseSound (cell.sound, cell.name);
                p.currentUserBank = b; p.currentUserCell = c;
                self.announce ("Playing " + cell.name);
            }
            return;
        }
        if (r >= factoryBase && r < padBase) { p.chooseFactory (r - factoryBase); self.announce ("Playing " + p.currentName); return; }
        if (r >= keptBase)
        {
            const int c = r - keptBase;
            if (c < (int) l.kept.size()) { p.chooseSound (l.kept[(size_t) c].sound, l.kept[(size_t) c].name); self.announce ("Playing " + p.currentName); }
            return;
        }
        if (r >= padBase) { p.loadPadSet (r - padBase); self.announce ("Pad set loaded"); self.pad.repaint(); return; }

        switch (r)
        {
            case 1:
                l.remember ("Save");
                l.banks[(size_t) p.currentUserBank].cells[(size_t) p.currentUserCell].sound = p.captureSound();
                l.save();
                self.announce ("Saved " + p.currentName);
                break;
            case 2:
                self.askText ("Save as new", "Name of the new sound, and the bank to put it in:", p.currentName, nullptr, bankNames(),
                              juce::jmax (0, p.currentUserBank),
                              [safe] (const juce::String& name, int bank)
                              {
                                  if (safe == nullptr) return;
                                  auto& pp = safe->proc;
                                  const auto [b, c] = pp.library.saveNew (bank, pp.captureSound(), name);
                                  if (b < 0) { safe->announce (pp.library.message); return; }
                                  auto& cell = pp.library.banks[(size_t) b].cells[(size_t) c];
                                  cell.name = name;                 // keep the exact name typed
                                  pp.library.save();
                                  pp.currentName = name; pp.currentUserBank = b; pp.currentUserCell = c;
                                  safe->soundChanged();
                                  safe->announce ("Saved " + name + " in " + pp.library.banks[(size_t) b].name);
                              });
                break;
            case 3:
                self.askText ("Rename", "New name for this sound:", p.currentName, [safe] (const juce::String& name)
                {
                    if (safe == nullptr) return;
                    auto& pp = safe->proc;
                    pp.library.remember ("Rename");
                    pp.library.banks[(size_t) pp.currentUserBank].cells[(size_t) pp.currentUserCell].name = name;
                    pp.library.save();
                    pp.currentName = name;
                    safe->soundChanged();
                });
                break;
            case 4:
                self.confirmThen ("Delete", "Delete " + p.currentName + " from " + l.banks[(size_t) p.currentUserBank].name + "?", [safe]
                {
                    if (safe == nullptr) return;
                    auto& pp = safe->proc;
                    pp.library.remember ("Delete");
                    auto& cells = pp.library.banks[(size_t) pp.currentUserBank].cells;
                    cells.erase (cells.begin() + pp.currentUserCell);
                    pp.library.save();
                    pp.currentUserBank = pp.currentUserCell = -1;
                    safe->announce ("Deleted. Undo is in the preset menu.");
                });
                break;
            case 5:
                self.askText ("Save pad set", "Name for these four pad corners:", "Pad set", [safe] (const juce::String& name)
                {
                    if (safe == nullptr) return;
                    safe->proc.savePadSet (name);
                    safe->announce ("Pad set saved");
                });
                break;
            case 6:
                p.clearCorners();
                self.pad.repaint();
                self.announce ("Pad corners cleared");
                break;
            case 7:
                if (l.undo()) self.announce ("Undone: " + l.undoWhat);
                break;
            case 8:
            {
                self.chooser = std::make_unique<juce::FileChooser> ("Export User banks and pad sets",
                    juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Bulbul banks.json"), "*.json");
                self.chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                             | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult() != juce::File()) safe->announce (safe->proc.library.exportTo (fc.getResult()));
                });
                break;
            }
            case 9:
            {
                self.chooser = std::make_unique<juce::FileChooser> ("Import banks", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.json");
                self.chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult() != juce::File()) safe->announce (safe->proc.library.importFrom (fc.getResult()));
                });
                break;
            }
            case 10:
                if (l.file().existsAsFile()) l.file().revealToUser();
                else self.announce ("No library file yet: it is made the first time you save.");
                break;
            default: break;
        }
    });
}

//==============================================================================
// Editor: scales the whole UI with the Size setting
//==============================================================================
BulbulEditor::BulbulEditor (BulbulProcessor& p)
    : AudioProcessorEditor (p), proc (p), lnf (*settings), content (p, *settings)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    sendLookAndFeelChange();
    settings->addListener (this);
    applyScale();
}

BulbulEditor::~BulbulEditor()
{
    settings->removeListener (this);
    setLookAndFeel (nullptr);
}

void BulbulEditor::applyScale()
{
    const float s = settings->scale();
    content.setBounds (0, 0, bulbului::Content::baseW, bulbului::Content::baseH);
    content.setTransform (juce::AffineTransform::scale (s));
    setSize ((int) std::ceil (bulbului::Content::baseW * s), (int) std::ceil (bulbului::Content::baseH * s));
}

void BulbulEditor::resized() {}

void BulbulEditor::displaySettingsChanged()
{
    lnf.refresh();
    sendLookAndFeelChange();
    applyScale();
    repaint();
}

void BulbulEditor::paintOverChildren (juce::Graphics& g)
{
    if (! dragging) return;
    const auto& t = lnf.theme();
    g.setColour (t.bg.withAlpha (0.7f));
    g.fillAll();
    g.setColour (t.value);
    g.drawRect (getLocalBounds().reduced (6), 3);
    g.setFont (settings->display (40.0f * settings->scale()));
    g.drawText ("", getLocalBounds(), juce::Justification::centred);
}

bool BulbulEditor::isInterestedInFileDrag (const juce::StringArray&) { return false; }
void BulbulEditor::filesDropped (const juce::StringArray&, int, int) { dragging = false; repaint(); }
