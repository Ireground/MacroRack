#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout MacroRackProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    // The link outputs MUST stay first and in this order forever: REAPER stores
    // links by parameter index, so moving them would break saved projects.
    for (int s = 0; s < mr::numSlots; ++s)
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { mr::linkId (s), 1 },
                                                           "Link " + String (s + 1) + " (internal)",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f));

    for (int m = 0; m < mr::numMacros; ++m)
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { mr::macroId (m), 1 }, "Macro " + String (m + 1),
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f,
                                                           AudioParameterFloatAttributes().withStringFromValueFunction (
                                                               [] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; })));

    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + "%"; });
    auto ms  = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
               { return v < 10.0f ? String (v, 1) + " ms" : (v < 1000.0f ? String (roundToInt (v)) + " ms" : String (v / 1000.0f, 2) + " s"); });

    StringArray shapes { "Sine", "Triangle", "Saw up", "Saw down", "Square", "Random", "Smooth random" };
    StringArray divs, trigs;
    for (auto* d : mods::divisionNames) divs.add (d);
    for (auto* t : mods::envTriggerNames) trigs.add (t);

    for (int m = 0; m < mr::numMacros; ++m)
    {
        const String pre = "M" + String (m + 1) + " ";
        auto add = [&] (std::unique_ptr<RangedAudioParameter> p) { layout.add (std::move (p)); };
        auto skewed = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };

        add (std::make_unique<AudioParameterChoice> (ParameterID { mr::pid (m, "type"), 1 }, pre + "Modulator",
                                                     StringArray { "Off", "LFO", "ADSR", "Follower" }, 0));
        add (std::make_unique<AudioParameterFloat> (ParameterID { mr::pid (m, "depth"), 1 }, pre + "Depth",
                                                    NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 50.0f, pct));

        add (std::make_unique<AudioParameterChoice> (ParameterID { mr::pid (m, "lfoShape"), 1 }, pre + "LFO Shape", shapes, 0));
        add (std::make_unique<AudioParameterBool>   (ParameterID { mr::pid (m, "lfoSync"), 1 }, pre + "LFO Sync", true));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "lfoRate"), 1 }, pre + "LFO Rate", skewed (0.02f, 20.0f, 1.0f), 1.0f,
                                                     AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " Hz"; })));
        add (std::make_unique<AudioParameterChoice> (ParameterID { mr::pid (m, "lfoDiv"), 1 }, pre + "LFO Division", divs, mods::defaultDivision));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "lfoPhase"), 1 }, pre + "LFO Phase", NormalisableRange<float> (0.0f, 360.0f, 1.0f), 0.0f,
                                                     AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + String::fromUTF8 ("\xc2\xb0"); })));
        add (std::make_unique<AudioParameterChoice> (ParameterID { mr::pid (m, "lfoRetrig"), 1 }, pre + "LFO Retrigger",
                                                     StringArray { "Free running", "On play", "On MIDI note" }, 1));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "lfoSmooth"), 1 }, pre + "LFO Smooth", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct));

        add (std::make_unique<AudioParameterChoice> (ParameterID { mr::pid (m, "envTrig"), 1 }, pre + "ADSR Trigger", trigs, 0));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "envA"), 1 }, pre + "ADSR Attack",  skewed (0.1f, 5000.0f, 100.0f), 5.0f, ms));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "envD"), 1 }, pre + "ADSR Decay",   skewed (1.0f, 5000.0f, 300.0f), 250.0f, ms));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "envS"), 1 }, pre + "ADSR Sustain", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 60.0f, pct));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "envR"), 1 }, pre + "ADSR Release", skewed (1.0f, 10000.0f, 400.0f), 300.0f, ms));

        add (std::make_unique<AudioParameterChoice> (ParameterID { mr::pid (m, "folSrc"), 1 }, pre + "Follower Source",
                                                     StringArray { "This track", "Sidechain 3/4" }, 0));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "folAtk"), 1 }, pre + "Follower Attack",  skewed (0.1f, 500.0f, 20.0f), 10.0f, ms));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "folRel"), 1 }, pre + "Follower Release", skewed (5.0f, 3000.0f, 250.0f), 200.0f, ms));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { mr::pid (m, "folGain"), 1 }, pre + "Follower Gain", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                                                     AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; })));
    }
    return layout;
}

//==============================================================================
MacroRackProcessor::MacroRackProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "MacroRack", createLayout())
{
    for (int s = 0; s < mr::numSlots; ++s)
    {
        linkParams[(size_t) s] = apvts.getParameter (mr::linkId (s));
        aMacro[(size_t) s] = -1;
        aCurve[(size_t) s] = 0.0f;
        aGain[(size_t) s] = 1.0f;
        lastSent[(size_t) s] = -1.0f;
        resend[(size_t) s] = true;
    }
    for (int m = 0; m < mr::numMacros; ++m)
    {
        auto& q = mp[(size_t) m];
        auto get = [&] (const char* n) { return apvts.getRawParameterValue (mr::pid (m, n)); };
        q.knob = apvts.getRawParameterValue (mr::macroId (m));
        q.type = get ("type");          q.depth = get ("depth");
        q.lfoShape = get ("lfoShape");  q.lfoSync = get ("lfoSync");    q.lfoRate = get ("lfoRate");
        q.lfoDiv = get ("lfoDiv");      q.lfoPhase = get ("lfoPhase");  q.lfoRetrig = get ("lfoRetrig");
        q.lfoSmooth = get ("lfoSmooth");
        q.envTrig = get ("envTrig");    q.envA = get ("envA");  q.envD = get ("envD");
        q.envS = get ("envS");          q.envR = get ("envR");
        q.folSrc = get ("folSrc");      q.folAtk = get ("folAtk");  q.folRel = get ("folRel");  q.folGain = get ("folGain");

        macroNames[(size_t) m] = "Macro " + String (m + 1);
        macroOut[(size_t) m] = 0.0f;
        modValue[(size_t) m] = 0.0f;
        lastType[(size_t) m] = -1;
        lfo[(size_t) m].rng.seed ((unsigned) (1234 + m * 7919));
    }
}

bool MacroRackProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != AudioChannelSet::stereo() && out != AudioChannelSet::mono()) return false;
    if (in != out) return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.inputBuses[1];
        if (! sc.isDisabled() && sc != AudioChannelSet::stereo() && sc != AudioChannelSet::mono()) return false;
    }
    return true;
}

void MacroRackProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 48000.0;
    for (int m = 0; m < mr::numMacros; ++m)
    {
        lfo[(size_t) m].reset();
        adsr[(size_t) m].reset();
        fol[(size_t) m].reset();
    }
    heldNotes = 0;
    for (auto& r : resend) r = true;
}

//==============================================================================
void MacroRackProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0) return;

    // ---- transport --------------------------------------------------------
    mods::Transport t;
    t.sampleRate = sr;
    t.numSamples = n;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) t.bpm = jlimit (20.0, 999.0, *bpm);
            t.playing = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition()) { t.ppq = *ppq; t.hasPpq = true; }
        }
    t.playStarted = t.playing && ! wasPlaying;
    wasPlaying = t.playing;

    // ---- MIDI (passed through untouched) ----------------------------------
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn()) { ++heldNotes; t.noteOn = true; }
        else if (msg.isNoteOff()) heldNotes = jmax (0, heldNotes - 1);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) heldNotes = 0;
    }
    t.notesHeld = heldNotes > 0;

    // ---- follower inputs --------------------------------------------------
    auto mainIn = getBusBuffer (buffer, true, 0);
    const bool hasSc = getBusCount (true) > 1 && getBus (true, 1)->isEnabled()
                       && getBus (true, 1)->getNumberOfChannels() > 0;
    auto scIn = getBusBuffer (buffer, true, hasSc ? 1 : 0);   // non-owning view, no copy

    // ---- macros -----------------------------------------------------------
    std::array<float, mr::numMacros> out {};
    for (int m = 0; m < mr::numMacros; ++m)
    {
        const auto& q = mp[(size_t) m];
        const int type = (int) q.type->load();
        auto& L = lfo[(size_t) m];
        auto& E = adsr[(size_t) m];
        auto& F = fol[(size_t) m];

        if (type != lastType[(size_t) m])
        {
            L.reset(); E.reset(); F.reset();
            lastType[(size_t) m] = type;
        }

        double mod = 0.0;
        if (type == mods::lfo)
        {
            L.shape = (int) q.lfoShape->load();
            L.sync = q.lfoSync->load() > 0.5f;
            L.rateHz = q.lfoRate->load();
            L.division = (int) q.lfoDiv->load();
            L.phaseOffset = q.lfoPhase->load() / 360.0;
            L.retrig = (int) q.lfoRetrig->load();
            L.smooth = q.lfoSmooth->load() * 0.01;
            mod = L.process (t);
        }
        else if (type == mods::adsr)
        {
            E.trigger = (int) q.envTrig->load();
            E.attackMs = q.envA->load();
            E.decayMs = q.envD->load();
            E.sustain = q.envS->load() * 0.01;
            E.releaseMs = q.envR->load();
            mod = E.process (t);
        }
        else if (type == mods::follower)
        {
            F.sidechain = q.folSrc->load() > 0.5f;
            F.attackMs = q.folAtk->load();
            F.releaseMs = q.folRel->load();
            F.gainDb = q.folGain->load();
            F.prepare (sr);

            const auto& src = (F.sidechain && hasSc) ? scIn : mainIn;
            const int chans = src.getNumChannels();
            if (chans > 0)
            {
                const float* l = src.getReadPointer (0);
                const float* r = src.getReadPointer (jmin (1, chans - 1));
                for (int i = 0; i < n; ++i)
                    F.tick (jmax (std::abs (l[i]), std::abs (r[i])));
            }
            mod = F.value();
        }

        const float knob = q.knob->load();
        const float depth = q.depth->load() * 0.01f;
        out[(size_t) m] = type == mods::off ? knob : jlimit (0.0f, 1.0f, knob + depth * (float) mod);
        macroOut[(size_t) m] = out[(size_t) m];
        modValue[(size_t) m] = (float) mod;
    }

    // ---- link outputs -----------------------------------------------------
    for (int s = 0; s < mr::numSlots; ++s)
    {
        const int m = aMacro[(size_t) s].load();
        if (m < 0 || m >= mr::numMacros) continue;
        const float v = (float) mods::applyCurve (out[(size_t) m], aCurve[(size_t) s].load()) * aGain[(size_t) s].load();
        if (resend[(size_t) s].exchange (false) || std::abs (v - lastSent[(size_t) s]) > 1.0e-5f)
        {
            lastSent[(size_t) s] = v;
            linkParams[(size_t) s]->setValueNotifyingHost (v);
        }
    }
    // audio passes straight through (in place)
}

//==============================================================================
void MacroRackProcessor::updateAudioSlots()
{
    std::array<bool, mr::numMacros> anySolo {};
    for (auto& s : slots)
        if (s.macro >= 0 && s.macro < mr::numMacros && s.solo) anySolo[(size_t) s.macro] = true;

    for (int i = 0; i < mr::numSlots; ++i)
    {
        const auto& s = slots[(size_t) i];
        aMacro[(size_t) i] = s.macro;
        aCurve[(size_t) i] = s.curve;
        const bool muted = s.macro >= 0 && anySolo[(size_t) s.macro] && ! s.solo;
        aGain[(size_t) i] = muted ? 0.0f : 1.0f;
        resend[(size_t) i] = true;
    }
}

int MacroRackProcessor::countLinks (int macro) const
{
    int c = 0;
    for (int i = 0; i < mr::numSlots; ++i)
        if (slots[(size_t) i].macro == macro && links[(size_t) i].valid) ++c;
    return c;
}

int MacroRackProcessor::findFreeSlot() const
{
    for (int i = 0; i < mr::numSlots; ++i)
        if (slots[(size_t) i].macro < 0 && ! links[(size_t) i].valid) return i;
    return -1;
}

int MacroRackProcessor::slotForTarget (int fx, int param) const
{
    for (int i = 0; i < mr::numSlots; ++i)
        if (links[(size_t) i].valid && links[(size_t) i].fx == fx && links[(size_t) i].param == param) return i;
    return -1;
}

//==============================================================================
//  REAPER side
//==============================================================================
int MacroRackProcessor::findOurFx (void* track)
{
    const int n = reaper.getFXCount (track);
    int found = -1, count = 0;
    for (int i = 0; i < n; ++i)
    {
        const auto ident = reaper.getConfig (track, i, "fx_ident");
        const auto name = reaper.getFXRawName (track, i);
        if (ident.containsIgnoreCase ("MacroRack") || name.containsIgnoreCase ("MacroRack"))
        {
            // our link outputs are the first parameters
            if (reaper.getParamName (track, i, 0).startsWith ("Link 1"))
            {
                if (found < 0) found = i;
                ++count;
            }
        }
    }
    status = found < 0 ? Status::notFound : (count > 1 ? Status::multiple : Status::ok);
    return found;
}

void MacroRackProcessor::refreshLinks (bool full)
{
    if (! reaper.isAvailable()) { status = Status::notReaper; return; }
    auto* track = reaper.getTrack();
    if (track == nullptr) { status = Status::noTrack; return; }

    const int prevOur = ourFx;
    ourFx = findOurFx (track);
    if (ourFx < 0) return;
    if (ourFx != prevOur) full = true;

    auto readLink = [&] (int fx, int p, LinkInfo& li) -> bool
    {
        const String k = "param." + String (p) + ".";
        if (reaper.getConfig (track, fx, k + "plink.active") != "1") return false;
        if (reaper.getConfig (track, fx, k + "plink.effect").getIntValue() != ourFx) return false;
        const int lp = reaper.getConfig (track, fx, k + "plink.param").getIntValue();
        if (lp < 0 || lp >= mr::numSlots) return false;
        const double base = reaper.getConfig (track, fx, k + "mod.baseline").getDoubleValue();
        const double offset = reaper.getConfig (track, fx, k + "plink.offset").getDoubleValue();
        const double scale = reaper.getConfig (track, fx, k + "plink.scale").getDoubleValue();
        li.valid = true;
        li.fx = fx;
        li.param = p;
        li.start = base + offset;
        li.end = base + offset + scale;
        li.fxGuid = reaper.getFXGuid (track, fx);
        li.fxName = reaper.getFXName (track, fx);
        li.paramName = reaper.getParamName (track, fx, p);
        li.param = p;
        return true;
    };

    if (! full)
    {
        // quick check of the links we already know
        for (int s = 0; s < mr::numSlots && ! full; ++s)
        {
            auto& li = links[(size_t) s];
            if (! li.valid) continue;
            int fx = li.fx;
            if (fx >= reaper.getFXCount (track) || reaper.getFXGuid (track, fx) != li.fxGuid)
                fx = reaper.findFXByGuid (track, li.fxGuid);
            LinkInfo fresh;
            if (fx < 0 || ! readLink (fx, li.param, fresh)
                || reaper.getConfig (track, fx, "param." + String (li.param) + ".plink.param").getIntValue() != s)
            {
                full = true;
                break;
            }
            li = fresh;
        }
        if (! full) return;
    }

    // full scan: every parameter of every FX on the track
    std::array<LinkInfo, mr::numSlots> found;
    const int nfx = reaper.getFXCount (track);
    for (int fx = 0; fx < nfx; ++fx)
    {
        if (fx == ourFx) continue;
        const int np = reaper.getNumParams (track, fx);
        for (int p = 0; p < np; ++p)
        {
            if (reaper.getConfig (track, fx, "param." + String (p) + ".plink.active") != "1") continue;
            LinkInfo li;
            if (readLink (fx, p, li))
            {
                const int s = reaper.getConfig (track, fx, "param." + String (p) + ".plink.param").getIntValue();
                found[(size_t) s] = li;
            }
        }
    }

    bool changed = false;
    for (int s = 0; s < mr::numSlots; ++s)
    {
        links[(size_t) s] = found[(size_t) s];
        auto& sl = slots[(size_t) s];
        if (found[(size_t) s].valid && sl.macro < 0) { sl.macro = 0; changed = true; }          // link we didn't know about
        if (! found[(size_t) s].valid && sl.macro >= 0) { sl = Slot(); changed = true; }        // link removed in REAPER
    }
    if (changed) updateAudioSlots();
}

bool MacroRackProcessor::learnFrom (int macro, const ReaperBridge::Touched& t, String& message)
{
    auto* track = reaper.getTrack();
    if (track == nullptr || t.track != track || t.fx == ourFx || ourFx < 0)
        return false;

    int s = slotForTarget (t.fx, t.param);
    const bool existing = s >= 0;
    if (! existing) s = findFreeSlot();
    if (s < 0) { message = "All " + String (mr::numSlots) + " links are in use. Remove one first."; return false; }

    const String k = "param." + String (t.param) + ".";
    double start, end;
    if (existing)
    {
        start = links[(size_t) s].start;
        end = links[(size_t) s].end;
    }
    else
    {
        // if the knob already had a link from something else, take its baseline
        start = reaper.getConfig (track, t.fx, k + "mod.active") == "1"
                    ? reaper.getConfig (track, t.fx, k + "mod.baseline").getDoubleValue()
                    : reaper.getParamNormalized (track, t.fx, t.param);
        start = jlimit (0.0, 1.0, start);
        end = start < 0.9 ? 1.0 : 0.0;
    }

    reaper.setConfig (track, t.fx, k + "mod.active", "1");
    reaper.setConfig (track, t.fx, k + "plink.effect", String (ourFx));
    reaper.setConfig (track, t.fx, k + "plink.param", String (s));
    reaper.setConfig (track, t.fx, k + "plink.active", "1");
    reaper.setConfig (track, t.fx, k + "plink.offset", "0");
    reaper.setConfig (track, t.fx, k + "plink.scale", String (end - start, 6));
    reaper.setConfig (track, t.fx, k + "mod.baseline", String (start, 6));

    auto& sl = slots[(size_t) s];
    if (! existing) sl = Slot();
    sl.macro = macro;
    updateAudioSlots();

    auto& li = links[(size_t) s];
    li.valid = true;
    li.fx = t.fx;
    li.param = t.param;
    li.start = start;
    li.end = end;
    li.fxGuid = reaper.getFXGuid (track, t.fx);
    li.fxName = reaper.getFXName (track, t.fx);
    li.paramName = reaper.getParamName (track, t.fx, t.param);

    reaper.undoPoint ("MacroRack: assign " + li.paramName + " to " + macroNames[(size_t) macro]);
    message = li.fxName + "  >  " + li.paramName;
    return true;
}

void MacroRackProcessor::setRange (int s, double start, double end, bool undo)
{
    auto& li = links[(size_t) s];
    if (! li.valid) return;
    auto* track = reaper.getTrack();
    start = jlimit (0.0, 1.0, start);
    end = jlimit (0.0, 1.0, end);
    li.start = start;
    li.end = end;
    const String k = "param." + String (li.param) + ".";
    reaper.setConfig (track, li.fx, k + "mod.baseline", String (start, 6));
    reaper.setConfig (track, li.fx, k + "plink.offset", "0");
    reaper.setConfig (track, li.fx, k + "plink.scale", String (end - start, 6));
    if (undo) reaper.undoPoint ("MacroRack: adjust range of " + li.paramName);
}

void MacroRackProcessor::removeLink (int s)
{
    auto& li = links[(size_t) s];
    if (li.valid)
    {
        auto* track = reaper.getTrack();
        const String k = "param." + String (li.param) + ".";
        reaper.setConfig (track, li.fx, k + "plink.active", "0");
        if (reaper.getConfig (track, li.fx, k + "lfo.active") != "1" && reaper.getConfig (track, li.fx, k + "acs.active") != "1")
            reaper.setConfig (track, li.fx, k + "mod.active", "0");
        reaper.setParamNormalized (track, li.fx, li.param, li.start);
        reaper.undoPoint ("MacroRack: remove link " + li.paramName);
    }
    li = LinkInfo();
    slots[(size_t) s] = Slot();
    updateAudioSlots();
}

void MacroRackProcessor::setCurve (int s, float c)
{
    slots[(size_t) s].curve = jlimit (-1.0f, 1.0f, c);
    aCurve[(size_t) s] = slots[(size_t) s].curve;
    resend[(size_t) s] = true;
}

void MacroRackProcessor::setSolo (int s, bool solo)
{
    slots[(size_t) s].solo = solo;
    updateAudioSlots();
}

double MacroRackProcessor::liveValue (int s) const
{
    const auto& li = links[(size_t) s];
    if (! li.valid) return 0.0;
    return reaper.getParamNormalized (reaper.getTrack(), li.fx, li.param);
}

String MacroRackProcessor::formatTarget (int s, double v) const
{
    const auto& li = links[(size_t) s];
    if (! li.valid) return {};
    return reaper.formatParamValue (reaper.getTrack(), li.fx, li.param, v);
}

//==============================================================================
//  State
//==============================================================================
static const Identifier idSlots ("Slots"), idSlot ("Slot"), idNames ("Names");

void MacroRackProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName (idSlots), nullptr);
    state.removeChild (state.getChildWithName (idNames), nullptr);

    ValueTree sl (idSlots);
    for (int i = 0; i < mr::numSlots; ++i)
    {
        const auto& s = slots[(size_t) i];
        if (s.macro < 0) continue;
        ValueTree c (idSlot);
        c.setProperty ("i", i, nullptr);
        c.setProperty ("macro", s.macro, nullptr);
        c.setProperty ("curve", s.curve, nullptr);
        c.setProperty ("solo", s.solo, nullptr);
        sl.appendChild (c, nullptr);
    }
    state.appendChild (sl, nullptr);

    ValueTree nm (idNames);
    for (int m = 0; m < mr::numMacros; ++m)
        nm.setProperty ("n" + String (m), macroNames[(size_t) m], nullptr);
    state.appendChild (nm, nullptr);

    state.setProperty ("editorW", editorWidth, nullptr);
    state.setProperty ("editorH", editorHeight, nullptr);
    state.setProperty ("selected", selectedMacro, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MacroRackProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = ValueTree::fromXml (*xml);

    for (auto& s : slots) s = Slot();
    auto sl = state.getChildWithName (idSlots);
    for (int c = 0; c < sl.getNumChildren(); ++c)
    {
        auto ch = sl.getChild (c);
        const int i = (int) ch.getProperty ("i", -1);
        if (i < 0 || i >= mr::numSlots) continue;
        slots[(size_t) i].macro = jlimit (-1, mr::numMacros - 1, (int) ch.getProperty ("macro", -1));
        slots[(size_t) i].curve = (float) ch.getProperty ("curve", 0.0f);
        slots[(size_t) i].solo = (bool) ch.getProperty ("solo", false);
    }
    auto nm = state.getChildWithName (idNames);
    for (int m = 0; m < mr::numMacros; ++m)
        macroNames[(size_t) m] = nm.getProperty ("n" + String (m), "Macro " + String (m + 1)).toString();

    editorWidth = (int) state.getProperty ("editorW", editorWidth);
    editorHeight = (int) state.getProperty ("editorH", editorHeight);
    selectedMacro = jlimit (0, mr::numMacros - 1, (int) state.getProperty ("selected", 0));

    state.removeChild (state.getChildWithName (idSlots), nullptr);
    state.removeChild (state.getChildWithName (idNames), nullptr);
    apvts.replaceState (state);
    updateAudioSlots();
}

//==============================================================================
//  Presets (Save As / Load): modulators, knobs and names. Links are not
//  included because they belong to the plug-ins on the track.
//==============================================================================
ValueTree MacroRackProcessor::makePresetTree() const
{
    ValueTree p ("MacroRackPreset");
    p.setProperty ("version", 1, nullptr);
    for (auto* param : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (param))
            if (! r->getParameterID().startsWith ("link"))
                p.setProperty (r->getParameterID(), r->getValue(), nullptr);
    for (int m = 0; m < mr::numMacros; ++m)
        p.setProperty ("name" + String (m), macroNames[(size_t) m], nullptr);
    return p;
}

void MacroRackProcessor::loadPresetTree (const ValueTree& p)
{
    if (! p.hasType ("MacroRackPreset")) return;
    for (auto* param : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (param))
            if (! r->getParameterID().startsWith ("link") && p.hasProperty (r->getParameterID()))
            {
                r->beginChangeGesture();
                r->setValueNotifyingHost ((float) p.getProperty (r->getParameterID()));
                r->endChangeGesture();
            }
    for (int m = 0; m < mr::numMacros; ++m)
        macroNames[(size_t) m] = p.getProperty ("name" + String (m), macroNames[(size_t) m]).toString();
}

AudioProcessorEditor* MacroRackProcessor::createEditor() { return new MacroRackEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MacroRackProcessor(); }
