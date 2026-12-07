#include "PluginEditor.h"

using namespace juce;

Font uiFont (float h, bool bold)
{
    auto o = FontOptions (h);
    return Font (bold ? o.withStyle ("Bold") : o);
}

static constexpr float kStart = MathConstants<float>::pi * 1.2f, kEnd = MathConstants<float>::pi * 2.8f;

//==============================================================================
//  Look
//==============================================================================
RackLook::RackLook()
{
    setColour (PopupMenu::backgroundColourId, Pal::panel);
    setColour (PopupMenu::textColourId, Pal::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Pal::blue.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (ComboBox::textColourId, Pal::text);
    setColour (ComboBox::backgroundColourId, Pal::panel);
    setColour (ComboBox::outlineColourId, Pal::panelEdge);
    setColour (ComboBox::arrowColourId, Pal::dim);
    setColour (TextButton::textColourOffId, Pal::text);
    setColour (Label::textColourId, Pal::text);
    setColour (Label::textWhenEditingColourId, Pal::text);
    setColour (TextEditor::backgroundColourId, Pal::panel);
    setColour (TextEditor::textColourId, Pal::text);
    setColour (TextEditor::highlightColourId, Pal::blue.withAlpha (0.4f));
    setColour (TextEditor::outlineColourId, Pal::blue);
    setColour (TextEditor::focusedOutlineColourId, Pal::blue);
    setColour (CaretComponent::caretColourId, Pal::text);
    setColour (AlertWindow::backgroundColourId, Pal::panel);
    setColour (AlertWindow::textColourId, Pal::text);
    setColour (AlertWindow::outlineColourId, Pal::panelEdge);
}

void RackLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const int macroIndex = (int) s.getProperties().getWithDefault ("macro", -1);
    const bool big = macroIndex >= 0;
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f * (big ? 0.74f : 0.72f);
    const auto c = b.getCentre();
    const float angle = start + pos * (end - start);
    auto angleOf = [&] (float v) { return start + jlimit (0.0f, 1.0f, v) * (end - start); };

    // track
    {
        Path tr;
        tr.addCentredArc (c.x, c.y, r * 1.14f, r * 1.14f, 0.0f, start, end, true);
        g.setColour (Pal::faint.withAlpha (0.7f));
        g.strokePath (tr, PathStrokeType ((big ? 4.0f : 2.0f) * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
    }
    // value arc
    if (pos > 0.001f)
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, r * 1.14f, r * 1.14f, 0.0f, start, angle, true);
        g.setColour (Pal::blue.withAlpha (s.isMouseOverOrDragging() ? 1.0f : 0.85f));
        g.strokePath (arc, PathStrokeType ((big ? 4.0f : 2.0f) * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // Bitwig-style modulation range + live position on macro knobs
    if (big && proc != nullptr && proc->getType (macroIndex) != mods::off)
    {
        const float knobV = proc->getKnob (macroIndex);
        const float depth = proc->getDepth (macroIndex);
        const float to = jlimit (0.0f, 1.0f, knobV + depth);
        if (std::abs (to - knobV) > 0.002f)
        {
            Path mod;
            mod.addCentredArc (c.x, c.y, r * 1.30f, r * 1.30f, 0.0f, angleOf (jmin (knobV, to)), angleOf (jmax (knobV, to)), true);
            g.setColour (Pal::gold.withAlpha (0.9f));
            g.strokePath (mod, PathStrokeType (3.0f * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
        }
        const auto p = c.getPointOnCircumference (r * 1.30f, angleOf (proc->macroOut[(size_t) macroIndex].load()));
        const float d = 7.0f * uiScale;
        g.setColour (Pal::live);
        g.fillEllipse (p.x - d * 0.5f, p.y - d * 0.5f, d, d);
    }

    // body
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillEllipse (c.x - r, c.y - r + 2.0f * uiScale, r * 2, r * 2);
    g.setGradientFill (ColourGradient (Pal::knobTop, c.x, c.y - r, Pal::knobBottom, c.x, c.y + r, false));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawEllipse (c.x - r + 0.5f, c.y - r + 0.5f, r * 2 - 1, r * 2 - 1, 1.0f);

    if (big)
    {
        const float ri = r * 0.80f;
        g.setColour (Colour (0xff131c26));
        g.fillEllipse (c.x - ri, c.y - ri, ri * 2, ri * 2);
        g.setColour (Pal::text);
        g.setFont (uiFont (r * 0.36f, true));
        g.drawText (String (roundToInt (pos * 100.0f)) + "%", Rectangle<float> (c.x - ri, c.y - r * 0.22f, ri * 2, r * 0.44f), Justification::centred);
    }

    const auto p1 = c.getPointOnCircumference (big ? r * 0.84f : r * 0.3f, angle);
    const auto p2 = c.getPointOnCircumference (r * 0.97f, angle);
    g.setColour (Colours::white);
    g.drawLine ({ p1, p2 }, (big ? 3.0f : 2.2f) * uiScale);
}

void RackLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const bool learn = (bool) b.getProperties().getWithDefault ("learn", false);
    const float rad = r.getHeight() * 0.5f;
    if (on)
    {
        g.setColour (learn ? Pal::gold : Pal::blue);
        g.fillRoundedRectangle (r, rad);
        return;
    }
    g.setColour (down ? Pal::blue.withAlpha (0.25f) : (over ? Colour (0xff1a2633) : Pal::panel));
    g.fillRoundedRectangle (r, rad);
    g.setColour (over ? Pal::blue.withAlpha (0.7f) : Pal::panelEdge);
    g.drawRoundedRectangle (r, rad, 1.0f);
}

void RackLook::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? Pal::badge : Pal::text);
    g.setFont (uiFont (12.5f * uiScale, true));
    g.drawText (b.getButtonText(), b.getLocalBounds().reduced ((int) (6 * uiScale), 0), Justification::centred);
}

void RackLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const float h = 14.0f * uiScale, w = 26.0f * uiScale;
    auto sw = Rectangle<float> (r.getX(), r.getCentreY() - h * 0.5f, w, h);
    const bool on = b.getToggleState();
    g.setColour (on ? Pal::blue.withAlpha (0.85f) : Pal::faint);
    g.fillRoundedRectangle (sw, h * 0.5f);
    const float d = h - 4.0f;
    g.setColour (Colours::white);
    g.fillEllipse (on ? sw.getRight() - d - 2.0f : sw.getX() + 2.0f, sw.getY() + 2.0f, d, d);
    g.setColour (over ? Pal::text : Pal::dim);
    g.setFont (uiFont (12.0f * uiScale, true));
    g.drawText (b.getButtonText().toUpperCase(), r.withTrimmedLeft (w + 8.0f * uiScale), Justification::centredLeft);
}

void RackLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.isMouseOver (true) ? Colour (0xff1a2633) : Pal::panel);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (box.isMouseOver (true) ? Pal::blue.withAlpha (0.7f) : Pal::panelEdge);
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    Path arrow;
    const float ax = (float) w - 14.0f * uiScale, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4 * uiScale, ay - 2 * uiScale, ax + 4 * uiScale, ay - 2 * uiScale, ax, ay + 3 * uiScale);
    g.setColour (Pal::dim);
    g.fillPath (arrow);
}

Font RackLook::getComboBoxFont (ComboBox&) { return uiFont (12.5f * uiScale, true); }
Font RackLook::getPopupMenuFont() { return uiFont (14.0f * uiScale); }
Font RackLook::getLabelFont (Label& l) { return uiFont (l.getHeight() * 0.62f, true); }
void RackLook::positionComboBoxText (ComboBox& box, Label& l)
{
    l.setBounds ((int) (10 * uiScale), 0, box.getWidth() - (int) (26 * uiScale), box.getHeight());
    l.setFont (getComboBoxFont (box));
}

//==============================================================================
//  SmallKnob
//==============================================================================
SmallKnob::SmallKnob (const String& t) : title (t)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (kStart, kEnd, true);
    slider.setMouseDragSensitivity (200);
    addAndMakeVisible (slider);
    slider.addListener (this);
    slider.addMouseListener (this, false);
}

SmallKnob::~SmallKnob() { slider.removeListener (this); }

void SmallKnob::attach (AudioProcessorValueTreeState& s, const String& id)
{
    attachment.reset();
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    if (auto* p = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    repaint();
}

void SmallKnob::resized()
{
    auto b = getLocalBounds();
    b.removeFromBottom ((int) (16 * uiScale));
    slider.setBounds (b);
}

void SmallKnob::paint (Graphics& g)
{
    auto lab = getLocalBounds().removeFromBottom ((int) (16 * uiScale)).toFloat();
    const bool active = slider.isMouseOverOrDragging();
    g.setFont (uiFont (11.0f * uiScale, true));
    g.setColour (active ? Pal::blue : Pal::dim);
    g.drawText (active ? slider.getTextFromValue (slider.getValue()) : title, lab, Justification::centred);
}

//==============================================================================
//  MacroCell
//==============================================================================
MacroCell::MacroCell (MacroRackProcessor& p, int i) : proc (p), index (i)
{
    knob.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    knob.setRotaryParameters (kStart, kEnd, true);
    knob.setMouseDragSensitivity (240);
    knob.getProperties().set ("macro", index);
    knob.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (knob);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, mr::macroId (index), knob);
    knob.addMouseListener (this, false);

    name.setText (proc.macroNames[(size_t) index], dontSendNotification);
    name.setJustificationType (Justification::centred);
    name.setEditable (false, true, false);
    name.setTooltip ("Double-click to rename");
    name.onTextChange = [this]
    {
        auto t = name.getText().trim();
        if (t.isEmpty()) t = "Macro " + String (index + 1);
        proc.macroNames[(size_t) index] = t;
        name.setText (t, dontSendNotification);
    };
    name.addMouseListener (this, false);
    addAndMakeVisible (name);

    assign.getProperties().set ("learn", true);
    assign.setTooltip ("Click, then move knobs on plug-ins in this track's FX chain. Right-click: assign the last-touched knob.");
    assign.onClick = [this]
    {
        if (ModifierKeys::currentModifiers.isPopupMenu()) { assign.setToggleState (learning, dontSendNotification); return; }
        if (onAssign) onAssign (index);
    };
    assign.addMouseListener (this, false);
    addAndMakeVisible (assign);
}

void MacroCell::setLearning (bool l)
{
    learning = l;
    assign.setToggleState (l, dontSendNotification);
    assign.setButtonText (l ? "DONE" : "ASSIGN");
    repaint();
}

void MacroCell::mouseDown (const MouseEvent& e)
{
    if (e.eventComponent == &assign && e.mods.isPopupMenu())
    {
        if (onAssignMenu) onAssignMenu (index);
        return;
    }
    if (onSelect) onSelect (index);
}

void MacroCell::refresh()
{
    if (name.getText() != proc.macroNames[(size_t) index] && ! name.isBeingEdited())
        name.setText (proc.macroNames[(size_t) index], dontSendNotification);
    knob.repaint();
    repaint();
}

void MacroCell::resized()
{
    auto b = getLocalBounds().reduced ((int) (8 * uiScale));
    name.setBounds (b.removeFromTop ((int) (24 * uiScale)));
    auto bottom = b.removeFromBottom ((int) (28 * uiScale));
    b.removeFromBottom ((int) (18 * uiScale));   // info line
    knob.setBounds (b.withSizeKeepingCentre (jmin (b.getWidth(), b.getHeight()), b.getHeight()));
    assign.setBounds (bottom.withSizeKeepingCentre ((int) (118 * uiScale), bottom.getHeight()));
}

void MacroCell::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f * uiScale);
    g.setColour (selected ? Pal::cardHover : Pal::card.withAlpha (0.6f));
    g.fillRoundedRectangle (r, 8.0f * uiScale);
    g.setColour (selected ? Pal::blue.withAlpha (0.8f) : Pal::panelEdge);
    g.drawRoundedRectangle (r, 8.0f * uiScale, selected ? 1.6f * uiScale : 1.0f);

    // info line: modulator + link count
    const int type = proc.getType (index);
    const int links = proc.countLinks (index);
    auto info = getLocalBounds().reduced ((int) (8 * uiScale));
    info.removeFromBottom ((int) (28 * uiScale));
    info = info.removeFromBottom ((int) (18 * uiScale));

    String left = type == mods::lfo ? "LFO" : type == mods::adsr ? "ADSR" : type == mods::follower ? "FOLLOWER" : "";
    String right = links == 0 ? "no links" : (String (links) + (links == 1 ? " link" : " links"));
    g.setFont (uiFont (11.0f * uiScale, true));
    if (left.isNotEmpty())
    {
        g.setColour (Pal::gold);
        g.drawText (left + "  " + String (roundToInt (proc.macroOut[(size_t) index].load() * 100.0f)) + "%",
                    info.toFloat().withTrimmedLeft (6 * uiScale), Justification::centredLeft);
    }
    g.setColour (links == 0 ? Pal::faint : Pal::dim);
    g.drawText (right, info.toFloat().withTrimmedRight (6 * uiScale), left.isEmpty() ? Justification::centred : Justification::centredRight);
}

//==============================================================================
//  Scope
//==============================================================================
void ScopeView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Pal::panel);
    g.fillRoundedRectangle (r, 6.0f * uiScale);
    g.setColour (Pal::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f * uiScale, 1.0f);

    auto in = r.reduced (6.0f * uiScale);
    g.setColour (Pal::faint.withAlpha (0.4f));
    g.drawHorizontalLine ((int) in.getCentreY(), in.getX(), in.getRight());

    Path p;
    const int n = (int) hist.size();
    for (int i = 0; i < n; ++i)
    {
        const float v = hist[(size_t) ((pos + i) % n)];
        const float x = in.getX() + in.getWidth() * (float) i / (float) (n - 1);
        const float y = in.getBottom() - v * in.getHeight();
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (Pal::live);
    g.strokePath (p, PathStrokeType (1.8f * uiScale, PathStrokeType::curved, PathStrokeType::rounded));

    g.setColour (Pal::dim);
    g.setFont (uiFont (10.0f * uiScale, true));
    g.drawText ("MACRO OUTPUT", r.reduced (8 * uiScale, 4 * uiScale), Justification::topLeft);
}

//==============================================================================
//  Modulator strip
//==============================================================================
ModStrip::ModStrip (MacroRackProcessor& p) : proc (p)
{
    const char* names[] = { "OFF", "LFO", "ADSR", "FOLLOWER" };
    for (int i = 0; i < 4; ++i)
    {
        auto* b = typeButtons.add (new TextButton (names[i]));
        b->onClick = [this, i] { setType (i); };
        addAndMakeVisible (b);
    }

    StringArray shapes { "Sine", "Triangle", "Saw up", "Saw down", "Square", "Random", "Smooth random" };
    shape.addItemList (shapes, 1);
    for (auto* d : mods::divisionNames) division.addItem (d, division.getNumItems() + 1);
    retrig.addItemList ({ "Free running", "Restart on play", "Restart on MIDI note" }, 1);
    for (auto* t : mods::envTriggerNames) envTrig.addItem (t, envTrig.getNumItems() + 1);
    folSrc.addItemList ({ "This track", "Sidechain 3/4" }, 1);
    for (auto* c : { &shape, &division, &retrig, &envTrig, &folSrc })
        addChildComponent (c);

    sync.setClickingTogglesState (true);
    sync.setTooltip ("Sync the LFO to the project tempo");
    addChildComponent (sync);

    for (auto* k : { &rate, &phase, &smooth, &depth, &attack, &decay, &sustain, &release, &fAttack, &fRelease, &fGain })
        addChildComponent (k);
    depth.slider.setTooltip ("How far the modulator moves the macro. Negative = downwards.");

    addAndMakeVisible (scope);
    setMacro (0);
}

void ModStrip::setMacro (int m)
{
    macro = m;
    auto& s = proc.apvts;
    aShape = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, mr::pid (m, "lfoShape"), shape);
    aDiv = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, mr::pid (m, "lfoDiv"), division);
    aRetrig = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, mr::pid (m, "lfoRetrig"), retrig);
    aEnvTrig = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, mr::pid (m, "envTrig"), envTrig);
    aFolSrc = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, mr::pid (m, "folSrc"), folSrc);
    aSync = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (s, mr::pid (m, "lfoSync"), sync);
    rate.attach (s, mr::pid (m, "lfoRate"));
    phase.attach (s, mr::pid (m, "lfoPhase"));
    smooth.attach (s, mr::pid (m, "lfoSmooth"));
    depth.attach (s, mr::pid (m, "depth"));
    attack.attach (s, mr::pid (m, "envA"));
    decay.attach (s, mr::pid (m, "envD"));
    sustain.attach (s, mr::pid (m, "envS"));
    release.attach (s, mr::pid (m, "envR"));
    fAttack.attach (s, mr::pid (m, "folAtk"));
    fRelease.attach (s, mr::pid (m, "folRel"));
    fGain.attach (s, mr::pid (m, "folGain"));
    shownType = -1;
    scope.clear();
    refresh();
}

void ModStrip::setType (int t)
{
    if (auto* p = proc.apvts.getParameter (mr::pid (macro, "type")))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) t));
        p->endChangeGesture();
    }
    refresh();
}

void ModStrip::refresh()
{
    const int t = proc.getType (macro);
    const bool syncOn = sync.getToggleState();
    if (t != shownType || syncOn != shownSync)
    {
        shownType = t;
        shownSync = syncOn;
        for (int i = 0; i < typeButtons.size(); ++i)
            typeButtons[i]->setToggleState (i == t, dontSendNotification);
        layoutControls();
        repaint();
    }
}

void ModStrip::resized()
{
    auto b = getLocalBounds().reduced ((int) (12 * uiScale), (int) (10 * uiScale));
    typeArea = b.removeFromLeft ((int) (210 * uiScale));
    b.removeFromLeft ((int) (14 * uiScale));
    scopeArea = b.removeFromRight ((int) (220 * uiScale));
    b.removeFromRight ((int) (14 * uiScale));
    controlsArea = b;

    // 2 x 2 type buttons
    auto ta = typeArea.withSizeKeepingCentre (typeArea.getWidth(), (int) (70 * uiScale));
    const int bw = (ta.getWidth() - (int) (6 * uiScale)) / 2, bh = (ta.getHeight() - (int) (6 * uiScale)) / 2;
    for (int i = 0; i < 4; ++i)
        typeButtons[i]->setBounds (ta.getX() + (i % 2) * (bw + (int) (6 * uiScale)), ta.getY() + (i / 2) * (bh + (int) (6 * uiScale)), bw, bh);

    scope.uiScale = uiScale;
    scope.setBounds (scopeArea);
    for (auto* k : { &rate, &phase, &smooth, &depth, &attack, &decay, &sustain, &release, &fAttack, &fRelease, &fGain })
        k->uiScale = uiScale;
    layoutControls();
}

void ModStrip::layoutControls()
{
    for (auto* c : { (Component*) &shape, (Component*) &division, (Component*) &retrig, (Component*) &envTrig, (Component*) &folSrc, (Component*) &sync,
                     (Component*) &rate, (Component*) &phase, (Component*) &smooth, (Component*) &depth, (Component*) &attack, (Component*) &decay,
                     (Component*) &sustain, (Component*) &release, (Component*) &fAttack, (Component*) &fRelease, (Component*) &fGain })
        c->setVisible (false);
    captions.clear();

    auto b = controlsArea;
    const int comboW = (int) (150 * uiScale), comboH = (int) (26 * uiScale), knobW = (int) (68 * uiScale), gap = (int) (10 * uiScale);
    const int capH = (int) (14 * uiScale);
    auto comboColumn = [&] (Component& top, const String& topCap, Component* bottom, const String& bottomCap)
    {
        auto col = b.removeFromLeft (comboW);
        b.removeFromLeft (gap);
        auto half1 = col.removeFromTop (col.getHeight() / 2);
        captions.add ({ half1.removeFromTop (capH), topCap });
        top.setBounds (half1.removeFromTop (comboH));
        top.setVisible (true);
        if (bottom != nullptr)
        {
            captions.add ({ col.removeFromTop (capH), bottomCap });
            bottom->setBounds (col.removeFromTop (comboH));
            bottom->setVisible (true);
        }
    };
    auto knob = [&] (SmallKnob& k)
    {
        k.setBounds (b.removeFromLeft (knobW).withSizeKeepingCentre (knobW, jmin (b.getHeight(), (int) (84 * uiScale))));
        k.setVisible (true);
    };

    const int t = shownType < 0 ? proc.getType (macro) : shownType;
    if (t == mods::lfo)
    {
        comboColumn (shape, "SHAPE", &retrig, "RETRIGGER");
        if (sync.getToggleState())
            comboColumn (sync, "TIMING", &division, "RATE");
        else
        {
            comboColumn (sync, "TIMING", nullptr, {});
            knob (rate);
        }
        knob (phase);
        knob (smooth);
        knob (depth);
    }
    else if (t == mods::adsr)
    {
        comboColumn (envTrig, "TRIGGER", nullptr, {});
        knob (attack);
        knob (decay);
        knob (sustain);
        knob (release);
        knob (depth);
    }
    else if (t == mods::follower)
    {
        comboColumn (folSrc, "SOURCE", nullptr, {});
        knob (fAttack);
        knob (fRelease);
        knob (fGain);
        knob (depth);
    }
}

void ModStrip::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f * uiScale);
    g.setColour (Pal::panel.withAlpha (0.7f));
    g.fillRoundedRectangle (r, 8.0f * uiScale);
    g.setColour (Pal::panelEdge);
    g.drawRoundedRectangle (r, 8.0f * uiScale, 1.0f);

    g.setColour (Pal::dim);
    g.setFont (uiFont (10.5f * uiScale, true));
    for (auto& c : captions)
        g.drawText (c.text, c.r.translated ((int) (4 * uiScale), 0), Justification::centredLeft);

    g.setFont (uiFont (10.5f * uiScale, true));
    g.drawText ("MODULATOR  -  " + proc.macroNames[(size_t) macro].toUpperCase(),
                typeArea.withHeight ((int) (16 * uiScale)), Justification::centredLeft);

    if (shownType == mods::off)
    {
        g.setColour (Pal::dim);
        g.setFont (uiFont (13.0f * uiScale));
        g.drawFittedText ("No modulator: the knob works as a plain macro.\nPick LFO, ADSR or Follower to make it move on its own.",
                          controlsArea, Justification::centredLeft, 2);
    }
    else if (shownType == mods::follower)
    {
        g.setColour (Pal::faint.brighter (0.3f));
        g.setFont (uiFont (11.0f * uiScale));
        auto hint = controlsArea.removeFromBottom ((int) (14 * uiScale));
        g.drawText ("Sidechain: send audio to channels 3/4 of this track.", hint.withTrimmedLeft ((int) (160 * uiScale)), Justification::centredLeft);
    }
}

//==============================================================================
//  Range cards
//==============================================================================
CardsView::CardsView (MacroRackProcessor& p) : proc (p) {}

Array<CardsView::Card> CardsView::layoutCards() const
{
    Array<Card> out;
    const float cw = 206.0f * uiScale, ch = 188.0f * uiScale, gap = 10.0f * uiScale;
    const int cols = jmax (1, (int) ((getWidth() + gap) / (cw + gap)));
    int i = 0;
    for (int s = 0; s < mr::numSlots; ++s)
    {
        if (proc.slots[(size_t) s].macro != macro || ! proc.links[(size_t) s].valid) continue;
        Card c;
        c.slot = s;
        const float x = (float) (i % cols) * (cw + gap);
        const float y = (float) (i / cols) * (ch + gap) - scroll;
        c.r = { x, y, cw, ch };
        c.radius = 32.0f * uiScale;
        c.c = { x + cw * 0.5f, y + 46.0f * uiScale + c.radius };
        c.soloBox = { x + cw - 28.0f * uiScale, y + 8.0f * uiScale, 20.0f * uiScale, 18.0f * uiScale };
        c.curveBox = { x + 12.0f * uiScale, y + ch - 28.0f * uiScale, 34.0f * uiScale, 20.0f * uiScale };
        out.add (c);
        ++i;
    }
    return out;
}

Point<float> CardsView::dotPos (const Card& c, double v) const
{
    const float a = kStart + (float) jlimit (0.0, 1.0, v) * (kEnd - kStart);
    return c.c.getPointOnCircumference (c.radius - 2.0f * uiScale, a);
}

CardsView::Part CardsView::hitTest (const Card& c, Point<float> p) const
{
    if (! c.r.contains (p)) return Part::none;
    if (c.soloBox.expanded (3.0f).contains (p)) return Part::solo;
    if (c.curveBox.expanded (4.0f).contains (p)) return Part::curve;
    const auto& li = proc.links[(size_t) c.slot];
    const float dS = p.getDistanceFrom (dotPos (c, li.start));
    const float dE = p.getDistanceFrom (dotPos (c, li.end));
    const float grab = 11.0f * uiScale;
    if (jmin (dS, dE) <= grab)
    {
        if (std::abs (dS - dE) < 1.0f)
        {
            auto it = activeEnd.find (c.slot);
            return (it != activeEnd.end() && it->second) ? Part::endDot : Part::startDot;
        }
        return dS < dE ? Part::startDot : Part::endDot;
    }
    if (p.getDistanceFrom (c.c) <= c.radius + 12.0f * uiScale) return Part::knob;
    return Part::card;
}

const CardsView::Card* CardsView::cardAt (Point<float> p, Part& part) const
{
    static thread_local Array<Card> cache;
    cache = layoutCards();
    for (auto& c : cache)
    {
        part = hitTest (c, p);
        if (part != Part::none) return &c;
    }
    part = Part::none;
    return nullptr;
}

void CardsView::paint (Graphics& g)
{
    const auto cards = layoutCards();

    if (cards.isEmpty())
    {
        auto r = getLocalBounds().toFloat().reduced (4.0f * uiScale);
        g.setColour (Pal::panelEdge);
        g.drawRoundedRectangle (r, 10.0f * uiScale, 1.0f);
        g.setColour (Pal::dim);
        g.setFont (uiFont (15.0f * uiScale, true));
        String msg;
        switch (proc.status)
        {
            case MacroRackProcessor::Status::notReaper: msg = "Assigning parameters needs REAPER. The macros and modulators still work as automation."; break;
            case MacroRackProcessor::Status::noTrack:   msg = "MacroRack needs to be on a track's FX chain."; break;
            case MacroRackProcessor::Status::notFound:  msg = "Looking for MacroRack in this track's FX chain..."; break;
            default: msg = "No parameters on " + proc.macroNames[(size_t) macro] + " yet.\nClick ASSIGN, then move any knob on a plug-in in this track's FX chain."; break;
        }
        g.drawFittedText (msg, r.reduced (30 * uiScale).toNearestInt(), Justification::centred, 3);
        return;
    }

    g.saveState();
    g.reduceClipRegion (getLocalBounds());
    for (auto& c : cards)
    {
        if (c.r.getBottom() < 0 || c.r.getY() > (float) getHeight()) continue;
        const auto& li = proc.links[(size_t) c.slot];
        const auto& sl = proc.slots[(size_t) c.slot];
        const bool hot = hoverSlot == c.slot || dragSlot == c.slot;
        auto ae = activeEnd.find (c.slot);
        const bool endActive = ae != activeEnd.end() && ae->second;

        // mute state (another target soloed)
        bool muted = false;
        for (auto& o : proc.slots) if (o.macro == sl.macro && o.solo && ! sl.solo) muted = true;

        g.setColour (hot ? Pal::cardHover : Pal::card);
        g.fillRoundedRectangle (c.r, 8.0f * uiScale);
        g.setColour (sl.solo ? Pal::gold.withAlpha (0.8f) : (hot ? Pal::blue.withAlpha (0.5f) : Pal::panelEdge));
        g.drawRoundedRectangle (c.r.reduced (0.5f), 8.0f * uiScale, 1.0f);

        // titles
        auto tr = c.r.reduced (10.0f * uiScale, 8.0f * uiScale);
        g.setColour (muted ? Pal::dim : Pal::text);
        g.setFont (uiFont (13.0f * uiScale, true));
        g.drawText (li.paramName, tr.removeFromTop (17.0f * uiScale).withTrimmedRight (22.0f * uiScale), Justification::centred, true);
        g.setColour (Pal::dim);
        g.setFont (uiFont (11.0f * uiScale));
        g.drawText (li.fxName, tr.removeFromTop (14.0f * uiScale), Justification::centred, true);

        // solo button
        g.setColour (sl.solo ? Pal::gold : (hoverSlot == c.slot && hoverPart == Part::solo ? Pal::faint.brighter (0.4f) : Pal::faint));
        g.fillRoundedRectangle (c.soloBox, 4.0f * uiScale);
        g.setColour (sl.solo ? Pal::badge : Pal::text);
        g.setFont (uiFont (11.0f * uiScale, true));
        g.drawText ("S", c.soloBox, Justification::centred);

        // ring
        const float live = (float) proc.liveValue (c.slot);
        auto angle = [&] (double v) { return kStart + (float) jlimit (0.0, 1.0, v) * (kEnd - kStart); };
        {
            Path tr2;
            tr2.addCentredArc (c.c.x, c.c.y, c.radius, c.radius, 0.0f, kStart, kEnd, true);
            g.setColour (Pal::faint.withAlpha (0.7f));
            g.strokePath (tr2, PathStrokeType (5.0f * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
            Path rng;
            const float a1 = angle (jmin (li.start, li.end)), a2 = angle (jmax (li.start, li.end));
            if (a2 - a1 > 0.001f)
            {
                rng.addCentredArc (c.c.x, c.c.y, c.radius, c.radius, 0.0f, a1, a2, true);
                g.setColour ((muted ? Pal::dim : Pal::blue).withAlpha (0.9f));
                g.strokePath (rng, PathStrokeType (5.0f * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
            }
        }
        // body + live pointer
        const float rb = c.radius * 0.62f;
        g.setGradientFill (ColourGradient (Pal::knobTop, c.c.x, c.c.y - rb, Pal::knobBottom, c.c.x, c.c.y + rb, false));
        g.fillEllipse (c.c.x - rb, c.c.y - rb, rb * 2, rb * 2);
        {
            const float a = angle (live);
            g.setColour (Pal::live);
            g.drawLine ({ c.c.getPointOnCircumference (rb * 0.2f, a), c.c.getPointOnCircumference (rb * 0.9f, a) }, 2.2f * uiScale);
            const auto o = c.c.getPointOnCircumference (c.radius + 8.0f * uiScale, a);
            const float d = 5.0f * uiScale;
            g.fillEllipse (o.x - d * 0.5f, o.y - d * 0.5f, d, d);
        }

        // dots: draw the inactive one first
        auto drawDot = [&] (bool isEnd)
        {
            const auto p = dotPos (c, isEnd ? li.end : li.start);
            const bool active = isEnd == endActive;
            const bool hov = hoverSlot == c.slot && hoverPart == (isEnd ? Part::endDot : Part::startDot);
            float rad = (active ? 6.0f : 4.5f) * uiScale + (hov ? 1.0f * uiScale : 0.0f);
            g.setColour (isEnd ? Pal::gold : Colours::white);
            g.fillEllipse (p.x - rad, p.y - rad, rad * 2, rad * 2);
            if (isEnd)
            {
                g.setColour (Pal::badge);
                const float ir = (active ? 2.2f : 1.6f) * uiScale;
                g.fillEllipse (p.x - ir, p.y - ir, ir * 2, ir * 2);
            }
            if (active)
            {
                g.setColour (Colours::white.withAlpha (0.85f));
                const float rr = rad + 3.0f * uiScale;
                g.drawEllipse (p.x - rr, p.y - rr, rr * 2, rr * 2, 1.2f * uiScale);
            }
        };
        drawDot (! endActive);
        drawDot (endActive);

        // values
        auto vr = Rectangle<float> (c.r.getX() + 8.0f * uiScale, c.c.y + c.radius + 10.0f * uiScale, c.r.getWidth() - 16.0f * uiScale, 16.0f * uiScale);
        g.setFont (uiFont (12.0f * uiScale, ! endActive));
        g.setColour (endActive ? Pal::dim : Colours::white);
        g.drawText ("Start   " + proc.formatTarget (c.slot, li.start), vr, Justification::centred, true);
        vr.translate (0, 16.0f * uiScale);
        g.setFont (uiFont (12.0f * uiScale, endActive));
        g.setColour (endActive ? Pal::gold : Pal::dim);
        g.drawText ("End   " + proc.formatTarget (c.slot, li.end), vr, Justification::centred, true);

        // curve graph
        {
            auto cb = c.curveBox;
            const bool hov = hoverSlot == c.slot && hoverPart == Part::curve;
            g.setColour (hov ? Pal::cardHover.brighter (0.2f) : Pal::panel);
            g.fillRoundedRectangle (cb, 3.0f * uiScale);
            Path cp;
            for (int i = 0; i <= 16; ++i)
            {
                const float x = (float) i / 16.0f;
                const float y = (float) mods::applyCurve (x, sl.curve);
                const auto pt = Point<float> (cb.getX() + 3 + x * (cb.getWidth() - 6), cb.getBottom() - 3 - y * (cb.getHeight() - 6));
                if (i == 0) cp.startNewSubPath (pt); else cp.lineTo (pt);
            }
            g.setColour (std::abs (sl.curve) > 0.005f ? Pal::blue : Pal::dim);
            g.strokePath (cp, PathStrokeType (1.5f * uiScale));
            g.setColour (Pal::dim);
            g.setFont (uiFont (10.5f * uiScale, true));
            const String ct = std::abs (sl.curve) < 0.005f ? "LINEAR" : ("CURVE " + String (sl.curve > 0 ? "+" : "") + String (roundToInt (sl.curve * 100)) + "%");
            g.drawText (ct, cb.withX (cb.getRight() + 6.0f * uiScale).withWidth (c.r.getRight() - cb.getRight() - 16.0f * uiScale),
                        Justification::centredLeft);
        }
    }
    g.restoreState();
}

void CardsView::mouseMove (const MouseEvent& e)
{
    Part part;
    auto* c = cardAt (e.position, part);
    const int s = c != nullptr ? c->slot : -1;
    if (s != hoverSlot || part != hoverPart)
    {
        hoverSlot = s;
        hoverPart = part;
        setMouseCursor (part == Part::startDot || part == Part::endDot ? MouseCursor::DraggingHandCursor
                        : part == Part::curve ? MouseCursor::UpDownResizeCursor
                        : part == Part::knob ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
        repaint();
    }
}

void CardsView::mouseDown (const MouseEvent& e)
{
    Part part;
    auto* c = cardAt (e.position, part);
    dragSlot = -1;
    dragMode = DragMode::none;
    if (c == nullptr) return;
    const int s = c->slot;

    if (e.mods.isPopupMenu()) { showMenu (s); return; }

    if (part == Part::solo)
    {
        proc.setSolo (s, ! proc.slots[(size_t) s].solo);
        repaint();
        return;
    }

    dragSlot = s;
    dragChanged = false;
    lastY = e.position.y;
    const auto rel = e.position - c->c;
    lastAngle = std::atan2 (rel.x, -rel.y);

    if (part == Part::curve || (part == Part::knob && e.mods.isCommandDown()))
        dragMode = DragMode::curve;
    else if (part == Part::startDot || part == Part::endDot)
    {
        dragEnd = part == Part::endDot;
        activeEnd[s] = dragEnd;
        dragMode = e.mods.isAltDown() ? DragMode::both : DragMode::dot;
    }
    else if (part == Part::knob)
    {
        auto it = activeEnd.find (s);
        dragEnd = it != activeEnd.end() && it->second;
        dragMode = e.mods.isAltDown() ? DragMode::both : DragMode::body;
    }
    repaint();
}

void CardsView::mouseDrag (const MouseEvent& e)
{
    if (dragSlot < 0 || dragMode == DragMode::none) return;
    auto& li = proc.links[(size_t) dragSlot];
    if (! li.valid) return;
    const bool fine = e.mods.isShiftDown();
    const float dy = lastY - e.position.y;
    lastY = e.position.y;

    double s = li.start, en = li.end;

    if (dragMode == DragMode::curve)
    {
        proc.setCurve (dragSlot, proc.slots[(size_t) dragSlot].curve + dy * (fine ? 0.002f : 0.01f));
        repaint();
        return;
    }

    if (dragMode == DragMode::dot)
    {
        const Card* card = nullptr;
        Part part;
        juce::ignoreUnused (part);
        static thread_local Array<Card> cs;
        cs = layoutCards();
        for (auto& c : cs) if (c.slot == dragSlot) card = &c;
        if (card == nullptr) return;
        const auto rel = e.position - card->c;
        const float a = std::atan2 (rel.x, -rel.y);   // 0 = top, clockwise
        double& v = dragEnd ? en : s;
        if (fine)
        {
            float da = a - lastAngle;
            if (da > MathConstants<float>::pi) da -= MathConstants<float>::twoPi;
            if (da < -MathConstants<float>::pi) da += MathConstants<float>::twoPi;
            v = jlimit (0.0, 1.0, v + da / (kEnd - kStart) * 0.15);
        }
        else
        {
            // knob space: -0.8pi .. +0.8pi
            v = jlimit (0.0, 1.0, (double) ((a + 0.8f * MathConstants<float>::pi) / (1.6f * MathConstants<float>::pi)));
        }
        lastAngle = a;
    }
    else if (dragMode == DragMode::body)
    {
        double& v = dragEnd ? en : s;
        v = jlimit (0.0, 1.0, v + dy * (fine ? 0.0008 : 0.005));
    }
    else if (dragMode == DragMode::both)
    {
        double d = dy * (fine ? 0.0008 : 0.005);
        const double lo = jmin (s, en), hi = jmax (s, en);
        d = jlimit (-lo, 1.0 - hi, d);
        s += d;
        en += d;
    }

    if (std::abs (s - li.start) > 1.0e-7 || std::abs (en - li.end) > 1.0e-7)
    {
        proc.setRange (dragSlot, s, en, false);
        dragChanged = true;
        repaint();
    }
}

void CardsView::mouseUp (const MouseEvent&)
{
    if (dragSlot >= 0 && dragChanged)
    {
        const auto& li = proc.links[(size_t) dragSlot];
        proc.setRange (dragSlot, li.start, li.end, true);   // one undo point per drag
    }
    dragSlot = -1;
    dragMode = DragMode::none;
    repaint();
}

void CardsView::mouseDoubleClick (const MouseEvent& e)
{
    Part part;
    auto* c = cardAt (e.position, part);
    if (c == nullptr) return;
    if (part == Part::curve) { proc.setCurve (c->slot, 0.0f); repaint(); return; }
    if (part == Part::startDot || part == Part::endDot || part == Part::knob) typeValues (c->slot);
}

void CardsView::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    Part part;
    auto* c = cardAt (e.position, part);
    if (c != nullptr && (part == Part::knob || part == Part::startDot || part == Part::endDot))
    {
        auto& li = proc.links[(size_t) c->slot];
        bool isEnd;
        if (part == Part::startDot) isEnd = false;
        else if (part == Part::endDot) isEnd = true;
        else { auto it = activeEnd.find (c->slot); isEnd = it != activeEnd.end() && it->second; }
        const double step = (e.mods.isShiftDown() ? 0.002 : 0.01) * (w.deltaY > 0 ? 1.0 : -1.0);
        proc.setRange (c->slot, isEnd ? li.start : li.start + step, isEnd ? li.end + step : li.end, true);
        repaint();
        return;
    }
    if (c != nullptr && part == Part::curve)
    {
        proc.setCurve (c->slot, proc.slots[(size_t) c->slot].curve + (w.deltaY > 0 ? 0.05f : -0.05f));
        repaint();
        return;
    }
    // scroll the cards
    const auto cards = layoutCards();
    float contentH = 0.0f;
    for (auto& cc : cards) contentH = jmax (contentH, cc.r.getBottom() + scroll);
    scroll = jlimit (0.0f, jmax (0.0f, contentH - (float) getHeight()), scroll - w.deltaY * 120.0f * uiScale);
    repaint();
}

void CardsView::showMenu (int s)
{
    PopupMenu m;
    const auto& sl = proc.slots[(size_t) s];
    m.addItem (1, "Invert (swap start and end)");
    m.addItem (2, "Type exact values...");
    m.addItem (3, "Reset curve to linear", std::abs (sl.curve) > 0.001f);
    m.addItem (4, sl.solo ? "Unsolo" : "Solo (hear only this target)");
    PopupMenu move;
    for (int i = 0; i < mr::numMacros; ++i)
        move.addItem (10 + i, proc.macroNames[(size_t) i], i != sl.macro);
    m.addSubMenu ("Move to macro", move);
    m.addSeparator();
    m.addItem (5, "Remove this link");

    SafePointer<CardsView> safe (this);
    m.showMenuAsync (PopupMenu::Options().withMousePosition(), [safe, s] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->proc;
        auto& li = p.links[(size_t) s];
        if (r == 1) p.setRange (s, li.end, li.start, true);
        else if (r == 2) safe->typeValues (s);
        else if (r == 3) p.setCurve (s, 0.0f);
        else if (r == 4) p.setSolo (s, ! p.slots[(size_t) s].solo);
        else if (r == 5) p.removeLink (s);
        else if (r >= 10) { p.slots[(size_t) s].macro = r - 10; p.slots[(size_t) s].solo = false; p.updateAudioSlots(); }
        safe->repaint();
        if (auto* parent = safe->getParentComponent()) parent->repaint();
    });
}

void CardsView::typeValues (int s)
{
    auto& li = proc.links[(size_t) s];
    auto* w = new AlertWindow ("Range: " + li.paramName,
                               "Values from 0 to 100 (% of the parameter's range).\nNow: " + proc.formatTarget (s, li.start)
                                   + "  to  " + proc.formatTarget (s, li.end),
                               MessageBoxIconType::NoIcon);
    w->addTextEditor ("start", String (li.start * 100.0, 1), "Start (macro at 0%)");
    w->addTextEditor ("end", String (li.end * 100.0, 1), "End (macro at 100%)");
    w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    SafePointer<CardsView> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w, s] (int r)
    {
        if (safe != nullptr && r == 1)
        {
            const double a = w->getTextEditorContents ("start").getDoubleValue() / 100.0;
            const double b = w->getTextEditorContents ("end").getDoubleValue() / 100.0;
            safe->proc.setRange (s, a, b, true);
            safe->repaint();
        }
    }), true);
}

//==============================================================================
//  Editor
//==============================================================================
MacroRackEditor::MacroRackEditor (MacroRackProcessor& p)
    : AudioProcessorEditor (p), proc (p), strip (p), cards (p)
{
    look.proc = &proc;
    setLookAndFeel (&look);

    for (int m = 0; m < mr::numMacros; ++m)
    {
        auto* c = cells.add (new MacroCell (proc, m));
        c->onSelect = [this] (int i) { select (i); };
        c->onAssign = [this] (int i) { toggleLearn (i); };
        c->onAssignMenu = [this] (int i) { assignMenu (i); };
        addAndMakeVisible (c);
    }
    addAndMakeVisible (strip);
    addAndMakeVisible (cards);

    loadButton.onClick = [this] { loadPreset(); };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.setTooltip ("Load a MacroRack preset (modulators, names and knob positions)");
    saveButton.setTooltip ("Save modulators, names and knob positions as a preset file");
    addAndMakeVisible (loadButton);
    addAndMakeVisible (saveButton);

    setWantsKeyboardFocus (true);

    // read the remembered size first: setResizeLimits() triggers resized(), which stores the size
    const int savedW = jlimit (860, 2600, proc.editorWidth), savedH = jlimit (600, 1700, proc.editorHeight);
    setResizable (true, true);
    setResizeLimits (860, 600, 2600, 1700);
    setSize (savedW, savedH);

    select (proc.selectedMacro);
    proc.refreshLinks (true);
    startTimerHz (30);
}

MacroRackEditor::~MacroRackEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MacroRackEditor::select (int m)
{
    m = jlimit (0, mr::numMacros - 1, m);
    proc.selectedMacro = m;
    for (int i = 0; i < cells.size(); ++i)
        cells[i]->setSelected (i == m);
    strip.setMacro (m);
    cards.setMacro (m);
    repaint();
}

void MacroRackEditor::toggleLearn (int m)
{
    if (learnMacro == m)
    {
        learnMacro = -1;
        cells[m]->setLearning (false);
        return;
    }
    if (! proc.reaper.isAvailable())
    {
        toast ("Assigning needs REAPER.", true);
        cells[m]->setLearning (false);
        return;
    }
    if (learnMacro >= 0) cells[learnMacro]->setLearning (false);
    learnMacro = m;
    cells[m]->setLearning (true);
    select (m);
    learnBaseValid = proc.reaper.getLastTouched (learnBase);
    toast ("Move a knob on any plug-in in this track's FX chain. Click DONE when finished.");
}

void MacroRackEditor::assignMenu (int m)
{
    ReaperBridge::Touched t;
    if (! proc.reaper.isAvailable() || ! proc.reaper.getLastTouched (t) || t.track != proc.currentTrack() || t.fx == proc.ourFx)
    {
        toast ("Touch a knob on a plug-in in this track first.", true);
        return;
    }
    const String label = proc.reaper.getFXName (t.track, t.fx) + "  >  " + proc.reaper.getParamName (t.track, t.fx, t.param);
    PopupMenu menu;
    menu.addItem (1, "Assign last-touched:  " + label);
    SafePointer<MacroRackEditor> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withMousePosition(), [safe, m, t] (int r)
    {
        if (safe == nullptr || r != 1) return;
        String msg;
        if (safe->proc.learnFrom (m, t, msg)) safe->toast ("Assigned to " + safe->proc.macroNames[(size_t) m] + ":  " + msg);
        else if (msg.isNotEmpty()) safe->toast (msg, true);
        safe->select (m);
    });
}

void MacroRackEditor::toast (const String& msg, bool warn)
{
    toastText = msg;
    toastWarn = warn;
    toastUntil = Time::getMillisecondCounterHiRes() * 0.001 + 4.0;
    repaint (headerArea);
}

bool MacroRackEditor::keyPressed (const KeyPress& k)
{
    if (k == KeyPress::escapeKey && learnMacro >= 0)
    {
        toggleLearn (learnMacro);
        return true;
    }
    return false;
}

void MacroRackEditor::timerCallback()
{
    ++tick;

    // keep the link list in sync with REAPER
    const int fxCount = proc.reaper.isAvailable() ? proc.reaper.getFXCount (proc.currentTrack()) : 0;
    if (fxCount != lastFxCount) { lastFxCount = fxCount; proc.refreshLinks (true); }
    else if (tick % 120 == 0) proc.refreshLinks (true);
    else if (tick % 15 == 0) proc.refreshLinks (false);

    // learn: assign whatever knob gets touched
    if (learnMacro >= 0)
    {
        ReaperBridge::Touched t;
        if (proc.reaper.getLastTouched (t))
        {
            const bool changed = ! learnBaseValid || t.track != learnBase.track || t.fx != learnBase.fx || t.param != learnBase.param;
            if (changed)
            {
                learnBase = t;
                learnBaseValid = true;
                if (t.track != proc.currentTrack())
                    toast ("That knob is on another track. MacroRack only controls plug-ins on its own track.", true);
                else if (t.fx != proc.ourFx)
                {
                    String msg;
                    if (proc.learnFrom (learnMacro, t, msg))
                        toast ("Assigned to " + proc.macroNames[(size_t) learnMacro] + ":  " + msg);
                    else if (msg.isNotEmpty())
                        toast (msg, true);
                }
            }
        }
    }

    strip.scope.push (proc.macroOut[(size_t) proc.selectedMacro].load());
    strip.scope.repaint();
    strip.refresh();
    for (auto* c : cells) c->refresh();
    cards.repaint();

    if (toastUntil > 0 && Time::getMillisecondCounterHiRes() * 0.001 > toastUntil)
    {
        toastUntil = 0;
        repaint (headerArea);
    }
}

void MacroRackEditor::savePreset()
{
    chooser = std::make_unique<FileChooser> ("Save MacroRack preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.macrorack");
    SafePointer<MacroRackEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto f = fc.getResult();
        if (f == File()) return;
        if (! f.hasFileExtension ("macrorack")) f = f.withFileExtension ("macrorack");
        if (auto xml = safe->proc.makePresetTree().createXml())
            if (xml->writeTo (f))
                safe->toast ("Saved " + f.getFileName());
    });
}

void MacroRackEditor::loadPreset()
{
    chooser = std::make_unique<FileChooser> ("Load MacroRack preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.macrorack");
    SafePointer<MacroRackEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        if (auto xml = XmlDocument::parse (f))
        {
            safe->proc.loadPresetTree (ValueTree::fromXml (*xml));
            safe->select (safe->proc.selectedMacro);
            for (auto* c : safe->cells) c->refresh();
            safe->toast ("Loaded " + f.getFileName());
        }
    });
}

void MacroRackEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Pal::bgTop, 0, 0, Pal::bgBottom, 0, (float) getHeight(), false));
    g.fillAll();

    // header
    auto h = headerArea.toFloat().reduced (16 * sc, 0);
    const auto titleFont = uiFont (22.0f * sc, true);
    const String a = "Macro", b = "Rack";
    const float aw = GlyphArrangement::getStringWidth (titleFont, a);
    const float bw = GlyphArrangement::getStringWidth (titleFont, b);
    g.setFont (titleFont);
    g.setColour (Pal::text);
    g.drawText (a, h, Justification::centredLeft);
    g.setColour (Pal::blue);
    g.drawText (b, h.withTrimmedLeft (aw), Justification::centredLeft);

    const float tx = aw + bw + 14 * sc;
    const bool showToast = toastUntil > 0;
    if (showToast)
    {
        g.setColour (toastWarn ? Pal::gold : Pal::live);
        g.setFont (uiFont (12.5f * sc, true));
        g.drawText (toastText, h.withTrimmedLeft (tx).withTrimmedRight (190 * sc), Justification::centredLeft, true);
    }
    else
    {
        g.setColour (Pal::dim);
        g.setFont (uiFont (11.0f * sc, true));
        String st = "BITWIG-STYLE MACROS";
        if (proc.status == MacroRackProcessor::Status::notReaper) st += "   |   ASSIGNING NEEDS REAPER";
        else if (proc.status == MacroRackProcessor::Status::multiple) st += "   |   ONE MACRORACK PER TRACK, PLEASE";
        g.drawText (st, h.withTrimmedLeft (tx), Justification::centredLeft);
    }
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawHorizontalLine (headerArea.getBottom(), 0.0f, (float) getWidth());

    // cards header
    auto ch = cardsHeader.toFloat();
    g.setColour (Pal::text);
    g.setFont (uiFont (13.0f * sc, true));
    const int n = proc.countLinks (proc.selectedMacro);
    const String head = proc.macroNames[(size_t) proc.selectedMacro].toUpperCase() + "  -  " + String (n) + (n == 1 ? " TARGET" : " TARGETS");
    g.drawText (head, ch, Justification::centredLeft);
    g.setColour (Pal::dim);
    g.setFont (uiFont (11.0f * sc));
    g.drawText ("drag a dot around the ring   |   drag knob = grabbed dot   |   Alt = whole range   |   Ctrl / curve box = curve   |   Shift = fine   |   right-click = more",
                ch, Justification::centredRight, true);
}

void MacroRackEditor::resized()
{
    proc.editorWidth = getWidth();
    proc.editorHeight = getHeight();
    sc = jmin (getWidth() / 1040.0f, getHeight() / 720.0f);
    look.uiScale = sc;

    auto b = getLocalBounds();
    headerArea = b.removeFromTop ((int) (52 * sc));
    auto hb = headerArea.reduced ((int) (16 * sc), (int) (12 * sc));
    saveButton.setBounds (hb.removeFromRight ((int) (86 * sc)));
    hb.removeFromRight ((int) (8 * sc));
    loadButton.setBounds (hb.removeFromRight ((int) (70 * sc)));

    b.reduce ((int) (14 * sc), (int) (10 * sc));
    macroArea = b.removeFromTop ((int) (214 * sc));
    const int cw = macroArea.getWidth() / mr::numMacros;
    for (int i = 0; i < cells.size(); ++i)
    {
        cells[i]->uiScale = sc;
        cells[i]->setBounds (macroArea.getX() + i * cw, macroArea.getY(), cw, macroArea.getHeight());
        cells[i]->name.setFont (uiFont (15.0f * sc, true));
    }
    b.removeFromTop ((int) (10 * sc));
    stripArea = b.removeFromTop ((int) (124 * sc));
    strip.uiScale = sc;
    strip.setBounds (stripArea);
    b.removeFromTop ((int) (8 * sc));
    cardsHeader = b.removeFromTop ((int) (26 * sc));
    b.removeFromTop ((int) (6 * sc));
    cardsArea = b;
    cards.uiScale = sc;
    cards.setBounds (cardsArea);
}
