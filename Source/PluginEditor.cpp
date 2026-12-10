// Bulbul (Life Pass Filter) — editor. Widgets shared with Facet / Sediments, views of its own.
#include "PluginEditor.h"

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
    else if (t.decor) drawChevrons (g, { r.getRight() - 52.0f, 12.0f, 40.0f, 12.0f }, 3, t.dim);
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
// Spectrum view
//==============================================================================
SpectrumView::SpectrumView (BulbulProcessor& p) : proc (p)
{
    setTitle ("Spectrum");
    setDescription (describe ("spectrum"));
    setAccessible (true);
    startTimerHz (30);
}

void SpectrumView::timerCallback()
{
    static int tick = 0;
    ++tick;
    if (displayRate == 2) { if (tick % 30 == 0) repaint(); return; }
    if (displayRate == 1 && tick % 3 != 0) return;
    if (auto* s = settingsOf (*this); s != nullptr && s->reducedMotion && tick % 6 != 0) return;
    repaint();
}

juce::Rectangle<float> SpectrumView::stripArea() const
{
    return getLocalBounds().toFloat().reduced (10.0f, 0.0f).withTrimmedTop (34.0f).withHeight (26.0f);
}

float SpectrumView::xFor (float hz, juce::Rectangle<float> r) const
{
    const float u = std::log (juce::jlimit (25.0f, 18000.0f, hz) / 25.0f) / std::log (18000.0f / 25.0f);
    return r.getX() + u * r.getWidth();
}

void SpectrumView::mouseEnter (const juce::MouseEvent&)
{
    if (auto* c = findParentComponentOfClass<Content>()) c->showHint ("Spectrum", describe ("spectrum"));
}

void SpectrumView::mouseDown (const juce::MouseEvent& e) { mouseDrag (e); }
void SpectrumView::mouseDrag (const juce::MouseEvent& e)
{
    // drag on the sample strip: move the reading point
    const auto s = stripArea();
    if ((int) proc.getParam ("source") != bulbul::SrcSample || ! proc.engine.hasSample.load()) return;
    if (e.mouseDownPosition.y < s.getY() - 4 || e.mouseDownPosition.y > s.getBottom() + 4) return;
    proc.setParam ("position", juce::jlimit (0.0f, 1.0f, (e.position.x - s.getX()) / s.getWidth()));
}

void SpectrumView::paint (juce::Graphics& g)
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
    g.drawText ("SPECTRUM", juce::Rectangle<float> (14.0f, 6.0f, 140.0f, 22.0f), juce::Justification::centredLeft);

    // readout: leash, syrinx, song, partials
    {
        juce::String s;
        const float L = proc.engine.viewLeash.load();
        s << "LEASH " << juce::roundToInt (L * 100.0f) << " %";
        if (proc.getParam ("syrinx") > 0.0f || proc.engine.viewSyrinx.load() > 0.0f) s << "   SYRINX " << bulbul::regimeNames()[proc.engine.viewRegime.load()].toUpperCase();
        if (proc.getParam ("song") > 0.0f) s << "   SONG " << (proc.engine.viewSinging.load() ? "SINGING" : "RESTING");
        s << "   " << proc.engine.viewActive.load() << " PARTIALS";
        g.setColour (t.dim);
        g.setFont (bodyFont (*this, 12.0f, true));
        g.drawText (s, juce::Rectangle<float> (150.0f, 6.0f, r.getWidth() - 164.0f, 22.0f), juce::Justification::centredRight);
    }

    const bool sampleMode = (int) proc.getParam ("source") == bulbul::SrcSample;
    auto plot = r.reduced (10.0f).withTrimmedTop (26.0f);

    // sample strip
    if (sampleMode)
    {
        const auto s = stripArea();
        plot = plot.withTrimmedTop (s.getHeight() + 10.0f);
        g.setColour (t.panel2);
        g.fillRect (s);
        const auto& e = proc.overviewEnergy;
        const auto& c = proc.overviewCentroid;
        if (proc.engine.hasSample.load() && ! e.empty())
        {
            const int n = (int) e.size();
            for (int i = 0; i < n; ++i)
            {
                const float x = s.getX() + s.getWidth() * (float) i / (float) n;
                const float h = juce::jlimit (0.0f, 1.0f, std::sqrt (e[(size_t) i])) * s.getHeight();
                const float bright = juce::jlimit (0.0f, 1.0f, std::log (juce::jmax (100.0f, c[(size_t) i]) / 100.0f) / std::log (60.0f));
                g.setColour (t.mod.interpolatedWith (t.value, bright).withAlpha (0.85f));
                g.fillRect (x, s.getCentreY() - h * 0.5f, juce::jmax (1.0f, s.getWidth() / (float) n), h);
            }
            const float px = s.getX() + s.getWidth() * proc.engine.viewPlayhead.load();
            g.setColour (t.text);
            g.fillRect (px - 1.0f, s.getY() - 3.0f, 2.0f, s.getHeight() + 6.0f);
            g.setFont (bodyFont (*this, 11.0f));
            g.setColour (t.dim);
            g.drawText (proc.sampleName, s.reduced (4.0f, 0.0f), juce::Justification::centredLeft);
        }
        else
        {
            g.setColour (t.dim);
            g.setFont (bodyFont (*this, 12.0f));
            g.drawText ("No sample: drop a sound on the window, or LOAD SAMPLE", s, juce::Justification::centred);
        }
    }

    g.setColour (t.panel2);
    g.fillRect (plot);

    // habitat (Niches)
    if ((int) proc.getParam ("nicheMode") != bulbul::NicheOff)
        for (int b = 0; b < bulbul::kBands; ++b)
        {
            const float o = proc.engine.viewHabitat[(size_t) b].load();
            if (o <= 0.01f) continue;
            const float x0 = xFor (bulbul::bandLowHz (b), plot), x1 = xFor (bulbul::bandLowHz (b + 1), plot);
            g.setColour (t.mod.withAlpha (0.12f + 0.35f * o));
            g.fillRect (x0, plot.getBottom() - o * plot.getHeight(), x1 - x0, o * plot.getHeight());
        }

    // grid
    g.setFont (bodyFont (*this, 10.5f));
    for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = xFor (hz, plot);
        g.setColour (t.line.withAlpha (0.6f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (t.dim);
        g.drawText (hz >= 1000.0f ? juce::String ((int) (hz / 1000.0f)) + "k" : juce::String ((int) hz), juce::Rectangle<float> (x + 2.0f, plot.getBottom() - 14.0f, 30.0f, 12.0f), juce::Justification::left);
    }

    // partials
    const float floorDb = -72.0f;
    for (int j = 0; j < bulbul::kPartials; ++j)
    {
        const int v = proc.engine.viewVoice[(size_t) j].load();
        if (v < 0) continue;
        const float f = proc.engine.viewFreq[(size_t) j].load(), a = proc.engine.viewAmp[(size_t) j].load();
        const float db = juce::jlimit (floorDb, 0.0f, 20.0f * std::log10 (a * 2.5f + 1.0e-9f));
        const float u = (db - floorDb) / -floorDb;
        if (u <= 0.0f) continue;
        const float x = xFor (f, plot), y = plot.getBottom() - u * plot.getHeight() * 0.92f;
        const auto c = streamColour (t, v);
        g.setColour (c.withAlpha (0.35f));
        g.drawLine (x, plot.getBottom(), x, y, 1.0f);
        g.setColour (c);
        g.fillEllipse (x - 2.5f, y - 2.5f, 5.0f, 5.0f);
    }

    if (proc.engine.viewLimiting.load())
    {
        g.setColour (t.warn);
        g.setFont (displayFont (*this, 13.0f));
        g.drawText ("LIMITER", plot.reduced (6.0f), juce::Justification::topRight);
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
}

//==============================================================================
// Regime view
//==============================================================================
void RegimeView::mouseEnter (const juce::MouseEvent&)
{
    if (auto* c = findParentComponentOfClass<Content>()) c->showHint ("Regimes", describe ("regime"));
}

void RegimeView::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const float edges[] = { 0.0f, 0.02f, 0.25f, 0.5f, 0.75f, 1.0f };
    const int now = proc.engine.viewRegime.load();
    auto bar = r.removeFromTop (r.getHeight() * 0.6f);
    for (int k = 0; k < 5; ++k)
    {
        const float x0 = bar.getX() + bar.getWidth() * (k == 0 ? 0.0f : edges[k]);
        const float x1 = bar.getX() + bar.getWidth() * edges[k + 1];
        auto seg = juce::Rectangle<float> (x0, bar.getY(), juce::jmax (8.0f, x1 - x0), bar.getHeight()).reduced (1.0f, 0.0f);
        g.setColour (k == now ? t.value.withAlpha (0.35f) : t.panel2);
        g.fillRect (seg);
        g.setColour (t.line);
        g.drawRect (seg, 1.0f);
        if (k > 0)
        {
            g.setColour (k == now ? t.text : t.dim);
            g.setFont (bodyFont (*this, 12.0f, k == now));
            g.drawFittedText (bulbul::regimeNames()[k], seg.toNearestInt().reduced (2, 0), juce::Justification::centred, 2, 0.8f);
        }
    }
    const float x = bar.getX() + bar.getWidth() * proc.engine.viewSyrinx.load();
    g.setColour (t.mod);
    g.fillRect (x - 1.5f, bar.getY() - 4.0f, 3.0f, bar.getHeight() + 8.0f);
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 12.0f));
    g.drawFittedText ("Now: " + bulbul::regimeNames()[now].toLowerCase() + ". The odd partials are the second voice.",
                      r.toNearestInt(), juce::Justification::centredLeft, 2, 0.9f);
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
        "1   Put Bulbul on a track. It sounds at once (Drone is on): a population of partials. Play notes to retune it, or turn Drone off to play it like a keyboard.",
        "2   Turn LEASH (page 2) from 0 to 100 %: from a perfectly still spectrum to partials that drift, leap and escape. MUTATE gives the same settings a new wild behaviour.",
        "3   Step through sounds with < and >, or click the sound's name for the preset menu. STORE sounds in A to D, then drag the pad dot to morph between them.",
        "4   Drop a sound on the window to play its partials (Source: Sample). Live input plays the track's audio; Niches let Bulbul sing where the input leaves room.",
        "5   More channels: SPACE & OUT > Output, then set the track's channel count (Reaper: the Route button)."
    };
    const char* helpKeys[][2] =
    {
        { "Tab / Shift+Tab", "move between controls" },
        { "Arrows", "adjust (Shift for fine steps)" },
        { "Delete", "back to default" },
        { "M  or right-click", "MIDI learn" },
        { "[  /  ]", "previous / next sound" },
        { "U  /  S", "mutate / say what is happening" },
        { "1 to 5  (with Ctrl)", "open a page" },
        { "L  /  P", "load a sample / preset menu" },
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
    : proc (p), settings (s), pad (p), spectrum (p), room (p),
      droneT (p, "drone", "Drone"), lockSpaceT (p, "lockSpace", "Lock space"), lockPitchT (p, "lockPitch", "Lock pitch"),
      xK (p, "padX", "X", "Pad X"), yK (p, "padY", "Y", "Pad Y"), glideK (p, "glide", "Glide"),
      attackK (p, "attack", "Attack"), releaseK (p, "release", "Release"),
      regime (p), displayPanel (s), helpPanel (s)
{
    setTitle ("Bulbul");
    setWantsKeyboardFocus (true);
    addAndMakeVisible (main);
    main.setFocusContainerType (FocusContainerType::focusContainer);
    main.setTitle ("Bulbul");

    // ---- top bar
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
    button (loadBtn, "Load sample", "Choose a wav, aif, flac, ogg or mp3 file: its partials become the Sample source. You can also drop one on the window.", [this] { loadDialog(); });
    button (mutateBtn, "Mutate", describe ("mutate"), [this] { proc.mutate(); announce ("Mutated: seed " + juce::String ((int) proc.getParam ("seed"))); });
    button (displayBtn, "Display", "Theme, colours, font, size and display rate.", [this] { openDisplay(); });
    button (helpBtn, "Help", "Quick start and keyboard shortcuts.", [this] { openHelp(); });
    button (soundBtn, "Sound", "The sound playing now. Click for the preset menu: factory and User sounds, save, rename, delete, pad sets, export and import.",
            [this] { showPresetMenu(); });

    // ---- play column
    for (auto* c : std::initializer_list<juce::Component*> { &pad, &droneT, &lockSpaceT, &lockPitchT, &xK, &yK, &glideK, &attackK, &releaseK })
        main.addAndMakeVisible (c);
    button (backBtn, "Back", "Clears offsets: back to what the pad blend gives.", [this] { proc.padBack(); announce ("Back to the pad blend"); });
    for (int c = 0; c < 4; ++c)
    {
        const auto letter = juce::String::charToString ((juce::juce_wchar) ('A' + c));
        storeBtns[(size_t) c].setButtonText (letter);
        button (storeBtns[(size_t) c], "Store " + letter,
                "Stores the sound playing now in pad corner " + letter + ". The pad then morphs between the corners you stored.",
                [this, c, letter]
                {
                    proc.storeCorner (c);
                    announce ("Stored in " + letter + ": " + proc.cornerLabel (c));
                    pad.repaint();
                });
    }

    main.addAndMakeVisible (spectrum);
    main.addAndMakeVisible (room);

    // ---- page tabs
    juce::TextButton* tabs[] = { &tabSource, &tabLeash, &tabSong, &tabNiche, &tabSpace };
    for (int i = 0; i < kTabs; ++i)
    {
        tabs[i]->setClickingTogglesState (false);
        tabs[i]->setRadioGroupId (101);
        button (*tabs[i], tabs[i]->getButtonText().toLowerCase() + " page", "Shows the " + tabs[i]->getButtonText().toLowerCase() + " page.", [this, i] { showTab (i); });
    }

    // ---- SOURCE
    sourceS.add<Choice> (p, "source", "Source");
    sourceS.add<Knob> (p, "partials", "Partials");
    sourceS.add<Knob> (p, "tilt", "Tilt");
    sourceS.add<Knob> (p, "oddEven", "Odd / even");
    sourceS.add<Knob> (p, "stretch", "Stretch");
    sourceS.add<Knob> (p, "shift", "Shift");
    sourceS.add<Knob> (p, "air", "Air");
    sourceS.add<Knob> (p, "bloom", "Bloom");
    sourceS.add<Knob> (p, "voices", "Voices");
    sourceS.add<Choice> (p, "keyMode", "Keys");
    sourceS.add<Knob> (p, "transpose", "Transpose");
    rootK = &sourceS.add<Knob> (p, "root", "Root", "Sample root");
    positionK = &sourceS.add<Knob> (p, "position", "Position", "Sample position");
    scanK = &sourceS.add<Knob> (p, "scan", "Scan", "Sample scan");
    regionK = &sourceS.add<Knob> (p, "regionWidth", "Region", "Region width");
    sourceS.add<Knob> (p, "porta", "Porta", "Portamento");
    sourceS.add<Knob> (p, "droneNote", "Drone note");
    sourceS.add<Knob> (p, "bendRange", "Bend", "Bend range");
    main.addAndMakeVisible (sourceS);

    // ---- LEASH & LENSES
    leashS.add<Knob> (p, "leash", "Leash");
    leashS.add<Knob> (p, "drift", "Drift");
    leashS.add<Knob> (p, "leaps", "Leaps");
    leashS.add<Knob> (p, "flicker", "Flicker");
    leashS.add<Knob> (p, "wander", "Wander");
    leashS.add<Knob> (p, "seed", "Seed");
    auto& mut = leashS.add<Action> ("mutate", "New behaviour", "MUTATE", "Mutate", describe ("mutate"));
    mut.button.onClick = [this] { proc.mutate(); announce ("Mutated: seed " + juce::String ((int) proc.getParam ("seed"))); };
    leashS.add<Choice> (p, "tuning", "Tuning");
    snapK = &leashS.add<Knob> (p, "snap", "Snap");
    lensS.add<Knob> (p, "mirror", "Mirror");
    pivotK = &lensS.add<Knob> (p, "pivot", "Pivot", "Mirror pivot");
    lensS.add<Knob> (p, "fold", "Fold");
    lensS.add<Knob> (p, "shuffle", "Shuffle");
    lensS.add<Knob> (p, "crush", "Crush");
    lensS.add<Knob> (p, "life", "Life");
    lensS.add<Choice> (p, "lifeRule", "Rule", "Life rule");
    lifeRateK = &lensS.add<Knob> (p, "lifeRate", "Life rate");
    main.addAndMakeVisible (leashS);
    main.addAndMakeVisible (lensS);

    // ---- SONG & SYRINX
    songS.add<Knob> (p, "song", "Song");
    songS.add<Choice> (p, "songStyle", "Style", "Song style");
    songS.add<Knob> (p, "songRate", "Rate", "Song rate");
    songS.add<Knob> (p, "songRange", "Range", "Song range");
    songS.add<Knob> (p, "chorus", "Chorus");
    songS.add<Toggle> (p, "songSync", "Sync", "Song sync");
    syrinxS.add<Knob> (p, "syrinx", "Syrinx");
    intervalK = &syrinxS.add<Knob> (p, "interval", "Interval", "Syrinx interval");
    main.addAndMakeVisible (songS);
    main.addAndMakeVisible (syrinxS);
    syrinxS.addAndMakeVisible (regime);

    // ---- NICHES & LFOS
    nicheS.add<Choice> (p, "nicheMode", "Mode", "Niche mode");
    nicheK = &nicheS.add<Knob> (p, "niche", "Amount", "Niche amount");
    nicheSensK = &nicheS.add<Knob> (p, "nicheSens", "Sensitivity", "Niche sensitivity");
    main.addAndMakeVisible (nicheS);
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
    main.addAndMakeVisible (spaceS);
    main.addAndMakeVisible (multiS);

    // ---- panels
    addChildComponent (displayPanel);
    addChildComponent (helpPanel);
    displayPanel.onClose = [this] { closePanels(); };
    helpPanel.onClose = [this] { closePanels(); };
    displayPanel.onDisplayRate = [this] (int r) { spectrum.displayRate = r; spectrum.repaint(); };

    juce::Component::SafePointer<Content> safe (this);
    proc.onSoundChanged = [safe]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->soundChanged(); });
    };

    settings.addListener (this);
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
    if (wasOpen) pad.grabKeyboardFocus();
}

void Content::showTab (int t)
{
    tab = juce::jlimit (0, kTabs - 1, t);
    juce::TextButton* tabs[] = { &tabSource, &tabLeash, &tabSong, &tabNiche, &tabSpace };
    for (int i = 0; i < kTabs; ++i) tabs[i]->setToggleState (i == tab, juce::dontSendNotification);
    sourceS.setVisible (tab == 0);
    leashS.setVisible (tab == 1); lensS.setVisible (tab == 1);
    songS.setVisible (tab == 2); syrinxS.setVisible (tab == 2);
    nicheS.setVisible (tab == 3); lfoS.setVisible (tab == 3);
    spaceS.setVisible (tab == 4); multiS.setVisible (tab == 4);
    resized();
}

void Content::loadDialog()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a sample", juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    juce::Component::SafePointer<Content> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr || fc.getResult() == juce::File()) return;
        if (safe->proc.loadSample (fc.getResult()))
        {
            if ((int) safe->proc.getParam ("source") != bulbul::SrcSample) safe->proc.setParam ("source", (float) bulbul::SrcSample);
            safe->announce ("Loaded " + fc.getResult().getFileName() + ": source set to Sample, root "
                            + juce::MidiMessage::getMidiNoteName ((int) safe->proc.getParam ("root"), true, true, 4));
        }
        else safe->announce ("Could not read " + fc.getResult().getFileName());
    });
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
        if (c >= '1' && c <= '5') { showTab (c - '1'); return true; }
        return false;
    }
    const auto ch = k.getTextCharacter();
    switch (ch)
    {
        case 'h': case 'H': openHelp(); return true;
        case 'd': case 'D': openDisplay(); return true;
        case 'u': case 'U': proc.mutate(); announce ("Mutated: seed " + juce::String ((int) proc.getParam ("seed"))); return true;
        case 's': case 'S': announce (proc.describeNow()); return true;
        case '[': proc.stepSound (-1); announce (proc.currentName); return true;
        case ']': proc.stepSound (1); announce (proc.currentName); return true;
        case 'l': case 'L': loadDialog(); return true;
        case 'b': case 'B': case 'p': case 'P': showPresetMenu(); return true;
        default: break;
    }
    return false;
}

juce::String Content::statusText() const
{
    const int src = (int) proc.getParam ("source");
    if (src == bulbul::SrcSample && ! proc.engine.hasSample.load()) return "Sample source: drop a sound on the window, or LOAD SAMPLE.";
    if (src == bulbul::SrcLive && proc.engine.viewInput.load() < 1.0e-4f) return "Live input: no audio on the track's input yet.";
    juce::String s;
    const int note = proc.engine.viewNote.load();
    if (note >= 0) s << "Note " << juce::MidiMessage::getMidiNoteName (note, true, true, 4) << "   ";
    if (proc.engine.viewLimiting.load()) s << "Safety limiter working   ";
    s << proc.engine.viewActive.load() << " partials";
    return s;
}

void Content::timerCallback()
{
    // the back button lights while offsets exist
    backBtn.setColour (juce::TextButton::buttonColourId, proc.padHasOffsets() ? themeOf (*this).warn.withAlpha (0.6f) : themeOf (*this).panel2);
    backBtn.setEnabled (proc.padHasOffsets());
    undoSoundBtn.setEnabled (proc.canBrowserUndo());
    for (int c = 0; c < 4; ++c)
        storeBtns[(size_t) c].setColour (juce::TextButton::buttonColourId,
                                         proc.cornerStored[(size_t) c] ? themeOf (*this).value.withAlpha (0.35f) : themeOf (*this).panel2);
    backBtn.setVisible (proc.anyCornerStored());

    // grey what does nothing now
    const int src = (int) proc.getParam ("source");
    const bool sample = src == bulbul::SrcSample;
    rootK->setDimmed (src == bulbul::SrcSeries);
    positionK->setDimmed (! sample); scanK->setDimmed (! sample);
    regionK->setDimmed (! sample || (int) proc.getParam ("keyMode") != bulbul::KeyRegion);
    snapK->setDimmed ((int) proc.getParam ("tuning") == bulbul::TuneFree);
    pivotK->setDimmed (proc.getParam ("mirror") <= 0.0f);
    lifeRateK->setDimmed (proc.getParam ("life") <= 0.0f);
    const bool niche = (int) proc.getParam ("nicheMode") != bulbul::NicheOff;
    nicheK->setDimmed (! niche); nicheSensK->setDimmed (! niche);
    intervalK->setDimmed (proc.getParam ("syrinx") <= 0.0f);

    // multichannel and input notes
    const int need = proc.engine.viewOutChannels.load(), have = proc.engine.viewTrackChannels.load();
    multiS.setNote (have < need ? "TRACK: " + juce::String (need) + " CH" : juce::String());
    nicheS.setNote (niche && proc.engine.viewInput.load() < 1.0e-4f ? "NO INPUT" : juce::String());

    const auto st = statusText();
    if (st != lastStatus) { lastStatus = st; repaint (0, getHeight() - 40, getWidth(), 40); }

    // screen readers: the views describe what they show
    static int slow = 0;
    if (++slow >= 10)
    {
        slow = 0;
        const auto spoken = proc.describeNow();
        if (spoken != lastSpoken) { lastSpoken = spoken; spectrum.setDescription (describe ("spectrum") + " Now: " + spoken); }
    }
}

void Content::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    g.fillAll (t.bg);
    if (t.decor)
    {
        g.setColour (t.line.withAlpha (0.18f));
        for (int x = -getHeight(); x < getWidth(); x += 26)
            g.drawLine ((float) x, (float) getHeight(), (float) (x + getHeight()), 0.0f, 0.5f);
    }

    // header band
    auto header = juce::Rectangle<float> (12.0f, 10.0f, (float) getWidth() - 24.0f, 46.0f);
    const auto band = chamfer (header, 16.0f, false, true, false, true);
    g.setColour (t.panel2);
    g.fillPath (band);
    g.setColour (t.line);
    g.strokePath (band, juce::PathStrokeType (1.0f));
    g.setColour (t.text);
    g.setFont (displayFont (*this, 26.0f));
    g.drawText ("BULBUL", juce::Rectangle<float> (28.0f, 12.0f, 160.0f, 28.0f), juce::Justification::centredLeft);
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 10.5f));
    g.drawText ("LIFE PASS FILTER", juce::Rectangle<float> (28.0f, 38.0f, 160.0f, 14.0f), juce::Justification::centredLeft);
    g.setColour (t.value);
    g.fillRect (190.0f, 18.0f, 3.0f, 30.0f);

    // play column frame
    auto playR = juce::Rectangle<float> (12.0f, 64.0f, 288.0f, 376.0f);
    g.setColour (t.panel);
    g.fillPath (chamfer (playR, 14.0f));
    g.setColour (t.line);
    g.strokePath (chamfer (playR.reduced (0.5f), 14.0f), juce::PathStrokeType (1.0f));
    g.setColour (t.text);
    g.setFont (displayFont (*this, 16.0f));
    g.drawText ("PLAY", juce::Rectangle<float> (24.0f, 70.0f, 120.0f, 20.0f), juce::Justification::centredLeft);
    g.setColour (t.dim);
    g.setFont (bodyFont (*this, 11.5f));
    g.drawText (proc.padReadout(), juce::Rectangle<float> (70.0f, 70.0f, 220.0f, 20.0f), juce::Justification::centredRight);

    // hints bar / status
    auto bar = juce::Rectangle<float> (12.0f, (float) getHeight() - 34.0f, (float) getWidth() - 24.0f, 26.0f);
    g.setColour (t.panel2);
    g.fillRect (bar);
    g.setColour (t.line);
    g.drawRect (bar, 1.0f);
    auto br = bar.reduced (10.0f, 0.0f);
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
    g.drawText (lastStatus, bar.reduced (10.0f, 0.0f), juce::Justification::centredRight);
}

void Content::resized()
{
    for (auto* p : { (juce::Component*) &displayPanel, (juce::Component*) &helpPanel }) p->setBounds (getLocalBounds());
    main.setBounds (getLocalBounds());

    // top bar
    int x = 210;
    auto place = [&x] (juce::Component& c, int w) { c.setBounds (x, 17, w, 32); x += w + 6; };
    place (prevBtn, 34); place (soundBtn, 300); place (nextBtn, 34); place (keepBtn, 72); place (undoSoundBtn, 72);
    x += 14;
    place (loadBtn, 130); place (mutateBtn, 96);
    x = getWidth() - 24 - 186;
    place (displayBtn, 96); place (helpBtn, 84);

    // play column
    pad.setBounds (22, 94, 196, 180);
    droneT.setBounds (224, 92, 72, 56);
    lockSpaceT.setBounds (224, 150, 72, 56);
    lockPitchT.setBounds (224, 208, 72, 56);
    backBtn.setBounds (228, 280, 64, 24);
    for (int c = 0; c < 4; ++c) storeBtns[(size_t) c].setBounds (70 + c * 37, 280, 33, 24);
    xK.setBounds (18, 308, 92, 64);  yK.setBounds (110, 308, 92, 64);  glideK.setBounds (202, 308, 92, 64);
    attackK.setBounds (18, 372, 92, 64); releaseK.setBounds (110, 372, 92, 64);

    spectrum.setBounds (308, 64, 692, 376);
    room.setBounds (1008, 64, 260, 376);

    // page tabs
    juce::TextButton* tabs[] = { &tabSource, &tabLeash, &tabSong, &tabNiche, &tabSpace };
    int tx = 12;
    for (auto* b : tabs) { b->setBounds (tx, 448, 180, 30); tx += 184; }

    const juce::Rectangle<int> page (12, 486, getWidth() - 24, 310);
    sourceS.setBounds (page.getX(), page.getY(), sourceS.preferredWidth(), 240);
    leashS.setBounds (page.getX(), page.getY(), leashS.preferredWidth(), 240);
    lensS.setBounds (page.getX() + leashS.preferredWidth() + 8, page.getY(), lensS.preferredWidth(), 240);
    songS.setBounds (page.getX(), page.getY(), songS.preferredWidth(), 240);
    syrinxS.setBounds (page.getX() + songS.preferredWidth() + 8, page.getY(), page.getWidth() - songS.preferredWidth() - 8, 240);
    regime.setBounds (syrinxS.preferredWidth() + 4, 44, syrinxS.getWidth() - syrinxS.preferredWidth() - 20, 120);
    nicheS.setBounds (page.getX(), page.getY(), nicheS.preferredWidth(), 144);
    lfoS.setBounds (page.getX() + nicheS.preferredWidth() + 8, page.getY(), page.getWidth() - nicheS.preferredWidth() - 8, page.getHeight());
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
            row.trace->setBounds (664, y + 14, juce::jmax (60, lfoS.getWidth() - 680), 40);
            y += 66;
        }
    }
    spaceS.setBounds (page.getX(), page.getY(), spaceS.preferredWidth(), 240);
    multiS.setBounds (page.getX() + spaceS.preferredWidth() + 8, page.getY(), multiS.preferredWidth(), 240);
}

//==============================================================================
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
    g.drawText ("DROP TO LOAD THE SAMPLE", getLocalBounds(), juce::Justification::centred);
}

bool BulbulEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        for (auto* ext : { ".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg" })
            if (f.endsWithIgnoreCase (ext)) return true;
    return false;
}

void BulbulEditor::filesDropped (const juce::StringArray& files, int, int)
{
    dragging = false;
    for (auto& f : files)
        if (proc.loadSample (juce::File (f)))
        {
            content.announce ("Loaded " + juce::File (f).getFileName());
            break;
        }
    repaint();
}
