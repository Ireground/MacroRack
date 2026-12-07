#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Modulators.h"
#include "ReaperBridge.h"

namespace mr
{
    constexpr int numMacros = 4;
    constexpr int numSlots = 32;      // link outputs: one per assigned target parameter

    inline juce::String linkId (int s)            { return "link" + juce::String (s + 1); }
    inline juce::String macroId (int m)           { return "macro" + juce::String (m + 1); }
    inline juce::String pid (int m, const char* n) { return "m" + juce::String (m + 1) + "_" + n; }
}

//==============================================================================
class MacroRackProcessor : public juce::AudioProcessor
{
public:
    MacroRackProcessor();
    ~MacroRackProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MacroRack"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &vst3Ext; }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- live values for the GUI ------------------------------------------
    std::array<std::atomic<float>, mr::numMacros> macroOut {}, modValue {};
    float getKnob (int m) const { return apvts.getRawParameterValue (mr::macroId (m))->load(); }
    int   getType (int m) const { return (int) apvts.getRawParameterValue (mr::pid (m, "type"))->load(); }
    float getDepth (int m) const { return apvts.getRawParameterValue (mr::pid (m, "depth"))->load() * 0.01f; }

    // ---- link slots (message thread) ---------------------------------------
    struct Slot { int macro = -1; float curve = 0.0f; bool solo = false; };
    std::array<Slot, mr::numSlots> slots;
    void updateAudioSlots();

    struct LinkInfo
    {
        bool valid = false;
        juce::String fxGuid, fxName, paramName;
        int fx = -1, param = -1;
        double start = 0.0, end = 1.0;
    };
    std::array<LinkInfo, mr::numSlots> links;

    enum class Status { notReaper, noTrack, notFound, ok, multiple };
    Status status = Status::notReaper;
    int ourFx = -1;

    ReaperBridge reaper;
    void* currentTrack() const { return reaper.getTrack(); }

    void refreshLinks (bool full);
    bool learnFrom (int macro, const ReaperBridge::Touched&, juce::String& message);   // assign a touched knob
    void setRange (int slot, double start, double end, bool undo);
    void removeLink (int slot);
    void setCurve (int slot, float c);
    void setSolo (int slot, bool solo);
    int  countLinks (int macro) const;
    double liveValue (int slot) const;
    juce::String formatTarget (int slot, double v) const;

    // ---- other UI state ----------------------------------------------------
    std::array<juce::String, mr::numMacros> macroNames;
    int editorWidth = 1040, editorHeight = 720;
    int selectedMacro = 0;

    // presets (modulator settings, names and knob values; links live in REAPER)
    juce::ValueTree makePresetTree() const;
    void loadPresetTree (const juce::ValueTree&);

private:
    struct Ext : public juce::VST3ClientExtensions
    {
        explicit Ext (MacroRackProcessor& o) : owner (o) {}
        void setIHostApplication (Steinberg::FUnknown* p) override { owner.reaper.connect (p); }
        MacroRackProcessor& owner;
    } vst3Ext { *this };

    int findOurFx (void* track);
    int findFreeSlot() const;
    int slotForTarget (int fx, int param) const;

    // audio side
    std::array<juce::RangedAudioParameter*, mr::numSlots> linkParams {};
    std::array<std::atomic<int>, mr::numSlots> aMacro {};
    std::array<std::atomic<float>, mr::numSlots> aCurve {}, aGain {};
    std::array<float, mr::numSlots> lastSent {};
    std::array<std::atomic<bool>, mr::numSlots> resend {};

    struct MacroParams
    {
        std::atomic<float>* knob = nullptr, *type = nullptr, *depth = nullptr,
            *lfoShape = nullptr, *lfoSync = nullptr, *lfoRate = nullptr, *lfoDiv = nullptr, *lfoPhase = nullptr,
            *lfoRetrig = nullptr, *lfoSmooth = nullptr,
            *envTrig = nullptr, *envA = nullptr, *envD = nullptr, *envS = nullptr, *envR = nullptr,
            *folSrc = nullptr, *folAtk = nullptr, *folRel = nullptr, *folGain = nullptr;
    };
    std::array<MacroParams, mr::numMacros> mp;

    std::array<mods::LFO, mr::numMacros> lfo;
    std::array<mods::ADSR, mr::numMacros> adsr;
    std::array<mods::Follower, mr::numMacros> fol;
    std::array<int, mr::numMacros> lastType {};

    double sr = 48000.0, freeBeats = 0.0;
    bool wasPlaying = false;
    int heldNotes = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MacroRackProcessor)
};
