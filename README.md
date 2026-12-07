# MacroRack

Bitwig-style macros for REAPER, as a VST3. Put it first on a track, assign any knob of any plug-in on that track to one of 4 macros, and give each macro its own modulator.

## How it works

- **Assign:** click **ASSIGN** under a macro, then move knobs on plug-ins in the same track's FX chain. Each one you touch is linked. Click **DONE** when finished. Right-click ASSIGN to assign the knob you touched last.
- **Ranges:** click a macro to see its targets at the bottom. Drag the **white dot** (start, macro at 0%) or the **gold dot** (end, macro at 100%) around the ring. Dragging the knob body moves the grabbed dot, **Alt+drag** moves the whole range, **Shift** = fine, **double-click** = type values.
- **Curve:** drag the small curve box on a card (or Ctrl+drag the knob) to make a target move more at the start or at the end of the macro. Double-click the box to reset.
- **Solo:** the **S** button on a card makes only that target follow the macro (the others stay at their start).
- **Modulators:** each macro can be Off, **LFO** (7 shapes, tempo sync incl. dotted/triplets, phase, retrigger, smooth), **ADSR** (triggered by MIDI notes or every 1/16 ... 2 bars) or **Follower** (this track's audio or a sidechain on channels 3/4). Depth can be negative.
- **Presets:** LOAD / SAVE AS store modulators, names and knob positions (links belong to the plug-ins on the track, so they're saved with the project).

## Under the hood

MacroRack uses REAPER's API (given to VST3 plug-ins through `IReaperHostApplication`) to create ordinary REAPER parameter links. Each assigned target gets its own internal output ("Link 1..32") so it can have its own curve and solo. Everything saves with the project and can be undone with Ctrl+Z.

In other DAWs the plug-in loads and the macros/modulators run, but assigning needs REAPER.

One MacroRack per track. Plug-ins inside FX containers aren't supported.
