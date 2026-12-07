#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace Pal
{
    const juce::Colour bgTop { 0xff22303f }, bgBottom { 0xff111a23 }, panel { 0xff0e161f }, panelEdge { 0xff2a3a4b },
        card { 0xff16212c }, cardHover { 0xff1b2835 },
        text { 0xffe9eef3 }, dim { 0xff8394a6 }, faint { 0xff3b4d60 }, blue { 0xff5ab4e8 }, gold { 0xfff2c14e },
        live { 0xff7fe0a8 }, red { 0xffe8645a },
        knobTop { 0xff3c4c5e }, knobBottom { 0xff17212b }, badge { 0xff0d151d };
}

juce::Font uiFont (float h, bool bold = false);

//==============================================================================
class RackLook : public juce::LookAndFeel_V4
{
public:
    RackLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    float uiScale = 1.0f;

    // macro knobs ask the processor for their modulation
    MacroRackProcessor* proc = nullptr;
};

//==============================================================================
class SmallKnob : public juce::Component, private juce::Slider::Listener
{
public:
    explicit SmallKnob (const juce::String& title);
    ~SmallKnob() override;
    void attach (juce::AudioProcessorValueTreeState&, const juce::String& paramId);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    juce::Slider slider;
    float uiScale = 1.0f;
private:
    void sliderValueChanged (juce::Slider*) override { repaint(); }
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::String title;
};

//==============================================================================
class MacroCell : public juce::Component
{
public:
    MacroCell (MacroRackProcessor&, int index);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    std::function<void (int)> onSelect;
    std::function<void (int)> onAssign;        // toggles learn for this macro
    std::function<void (int)> onAssignMenu;    // right-click on ASSIGN
    void setSelected (bool s) { if (s != selected) { selected = s; repaint(); } }
    void setLearning (bool l);
    void refresh();                             // live values, link count
    float uiScale = 1.0f;

    juce::Slider knob;
    juce::Label name;
    juce::TextButton assign { "ASSIGN" };

private:
    MacroRackProcessor& proc;
    const int index;
    bool selected = false, learning = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class ScopeView : public juce::Component
{
public:
    void push (float v) { hist[(size_t) pos] = v; pos = (pos + 1) % (int) hist.size(); }
    void clear() { hist.fill (0.0f); }
    void paint (juce::Graphics&) override;
    float uiScale = 1.0f;
private:
    std::array<float, 150> hist {};
    int pos = 0;
};

//==============================================================================
class ModStrip : public juce::Component
{
public:
    explicit ModStrip (MacroRackProcessor&);
    void setMacro (int m);
    void refresh();                 // follows the type parameter (automation etc.)
    void paint (juce::Graphics&) override;
    void resized() override;
    float uiScale = 1.0f;
    ScopeView scope;

private:
    void setType (int t);
    void layoutControls();

    MacroRackProcessor& proc;
    int macro = 0, shownType = -1;
    bool shownSync = true;

    juce::OwnedArray<juce::TextButton> typeButtons;
    juce::ComboBox shape, division, retrig, envTrig, folSrc;
    juce::TextButton sync { "SYNC" };
    SmallKnob rate { "RATE" }, phase { "PHASE" }, smooth { "SMOOTH" }, depth { "DEPTH" },
              attack { "ATTACK" }, decay { "DECAY" }, sustain { "SUSTAIN" }, release { "RELEASE" },
              fAttack { "ATTACK" }, fRelease { "RELEASE" }, fGain { "GAIN" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aShape, aDiv, aRetrig, aEnvTrig, aFolSrc;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aSync;

    struct Caption { juce::Rectangle<int> r; juce::String text; };
    juce::Array<Caption> captions;
    juce::Rectangle<int> typeArea, controlsArea, scopeArea;
};

//==============================================================================
class CardsView : public juce::Component
{
public:
    explicit CardsView (MacroRackProcessor&);
    void setMacro (int m) { macro = m; scroll = 0; repaint(); }
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hoverSlot = -1; hoverPart = Part::none; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    float uiScale = 1.0f;

private:
    enum class Part { none, startDot, endDot, knob, curve, solo, card };
    struct Card { int slot; juce::Rectangle<float> r; juce::Point<float> c; float radius; juce::Rectangle<float> curveBox, soloBox; };

    juce::Array<Card> layoutCards() const;
    Part hitTest (const Card&, juce::Point<float>) const;
    const Card* cardAt (juce::Point<float>, Part&) const;
    void showMenu (int slot);
    void typeValues (int slot);
    juce::Point<float> dotPos (const Card&, double v) const;

    MacroRackProcessor& proc;
    int macro = 0;
    float scroll = 0.0f;

    std::map<int, bool> activeEnd;     // per slot: true = the end dot is the grabbed one
    int hoverSlot = -1;
    Part hoverPart = Part::none;

    // drag
    int dragSlot = -1;
    enum class DragMode { none, dot, body, both, curve } dragMode = DragMode::none;
    bool dragEnd = false, dragChanged = false;
    float lastY = 0.0f, lastAngle = 0.0f;
};

//==============================================================================
class MacroRackEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MacroRackEditor (MacroRackProcessor&);
    ~MacroRackEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void select (int m);
    void toggleLearn (int m);
    void assignMenu (int m);
    void toast (const juce::String& msg, bool warn = false);
    void savePreset();
    void loadPreset();

    MacroRackProcessor& proc;
    RackLook look;

    juce::OwnedArray<MacroCell> cells;
    ModStrip strip;
    CardsView cards;
    juce::TextButton loadButton { "LOAD" }, saveButton { "SAVE AS" };
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> headerArea, macroArea, stripArea, cardsHeader, cardsArea;
    float sc = 1.0f;

    int learnMacro = -1;
    ReaperBridge::Touched learnBase;
    bool learnBaseValid = false;
    juce::String toastText;
    bool toastWarn = false;
    double toastUntil = 0.0;
    int tick = 0, lastFxCount = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MacroRackEditor)
};
