# PolySub — Product Spec

**"The One!"** One software synthesizer that holds the features of nine classic polyphonic analog synthesizers, with freely combinable oscillator, filter and envelope styles.

Status: reviewed, complete and built. It is kept in step with the plugin: a change is written here first and then built. It describes version 1.2.1. `DECISIONS.md` lists what was decided while building where this document left room. Changed from 1.0.0 to 1.1.0: the filter section (decision 16), the limiter at the output (decision 17) and the aliasing of the four-pole filters (decision 18). Changed from 1.1.0 to 1.2.0: the levels, filters, envelopes, LFOs and effects of the nine styles were brought closer to the service manuals; the aliasing is below −90 dB in every case of AC-N1.5 (R-E4, R-E7, R-E9); the voice kernel uses AVX2 where the processor has it (§9.1); new are the voice mode Shared, the Juno high-pass, the constant oscillator sum, the common motion of the Juno chorus and the mono output of the Polysix effects; the factory bank has 48 more sounds, among them four for each of the nine synths, and all of them are equally loud (Appendix A). Changed from 1.2.0 to 1.2.1: an LFO moves the pulse width of J8, J6 and P6 to one side only, as in the originals (R-E4, R-P1a); while the key mode plays two layers, a preset goes into the selected one (F-2); high notes need less CPU, and chords through a filter with cross-modulation alias less (§9.1); the factory bank has `Grand tour` (Appendix A.14). Every item is either a decision of the owner or marked D.

**How to read the source tags.** Every value that describes a reference synth names its source with one of these tags, so that nobody takes a design choice for a fact from a manual. A number without a tag is D:

| Tag | Meaning |
| --- | --- |
| OM | Owner's manual of the reference synth, in `/mnt/project-files/manuals/` or `/mnt/project-files/memorymoog/` (page numbers in Appendix D) |
| SM, SN | Service manual, service notes, adjustment procedures or schematics of the reference synth, same folders |
| data sheet | Data sheet of a chip or of its clone (Appendix D.1) |
| derived, calculated | Worked out from parts or values that a manual gives. The text shows how |
| estimate | Best value for something the sources leave open. The text says how far it may be off where that is known |
| VJN6, VSX-8 | Law or value taken over from the owner's earlier plugins (Appendix D.1) |
| D | Decision made in this spec, open to the owner's correction. The goal is to catch the gist of the reference, not to copy it |

**The main decisions at a glance.** All of them are built as written.

1. The user interface is built natively with JUCE, not as a web view (confirmed by the owner). Reason: the template (`add_template_plugin` in AudioPluginsCore 2.0.0) compiles with `JUCE_WEB_BROWSER=0`, and a native UI is the lightest on the host. The sound engine is a separate C++ library without JUCE, so a later web version can reuse the engine; its user interface would then be written again.
2. Every stage has its own selector for the character of one of the nine reference synths: each of the three oscillators, the filter, each of the five envelopes and each of the five LFOs. Oscillator 1 can be J8, Oscillator 2 J6 and Oscillator 3 OB. The two layers are independent.
3. The nine styles are labelled `J8, J6, P5, OB, M12, CS, MM, P6, PS` in the interface, with the reference named in the chooser and in the tooltip. The interface calls a style a "character" (approved with the mockup).
4. The PS-3300's three units and full 48-key polyphony are covered by two layers of 16 voices each and the divider oscillator style, not by a third layer or 48 voices.
5. The Matrix-12's six zones are covered by the two layers, each with its own MIDI channel setting.
6. There is no step sequencer in the first version (the owner's decision). The arpeggiator has the modes up, down, up/down and random; up/down comes in an exclusive and an inclusive version (the owner's decision).
7. Default depth curves: cubic for LFO to pitch and for the vibrato, quadratic for LFO to filter and to level, linear for pulse-width modulation (D).
8. Every modulation matrix slot has the same curve choice as the LFO depth controls (D: the owner asked for the choice on LFO depth; extending it to all slots costs one selector per row and gives every depth the same behaviour).
9. Effects are chosen by effect, not by synth (the owner's decision): a layer has a ring modulator (CS-80), resonators (PS-3300), two effect slots that each hold one of the Juno, Polysix or CS-80 modulation effects, and a delay, in this fixed order. Two slots and the fixed order are D: no reference synth runs more than one of these modulation effects at a time, so two slots already go beyond all of them.
10. The plugin identity follows the owner's earlier plugins: company "Marco Funk", manufacturer code `Mfnk`, plugin code `Psub`, bundle prefix `com.marcofunk`.
11. One row of nine buttons, "Set all to", sets every stage of the selected layer to one synth and loads that synth's effects, or none if it has none (approved with the mockup).
12. The nine pure combinations are the reference presets and the listening tests (D): each recipe of Appendix A uses the components of one synth only.
13. Delay: feedback sets how many repeats are heard, decay sets how quickly the repeats get darker (confirmed by the owner). Dotted note values in the synced mode are an addition (D). There is no reverb (the owner's decision).
14. The interface follows the clickable mockup that the owner approved on 25 December 2026 (https://claude.ai/artifact/RTR7SrvjqabyWCgJBwAEM8). §5 describes it in words. The mockup was brought up to date with the plugin on 26 December 2026 and shows the reworked filter section.
15. Dragging in the drawings is part of the first version (R-U10): the points of the envelope drawings, the cutoff, resonance and high-pass points of the filter display, and the points of the tracking generators. The owner asked for it "not necessarily in the first shot" and then approved the mockup that has it; it adds no parameter and no engine work.
16. The filter section (the owner's decisions of 26 December 2026): one drop-down list is the only control for the mode of the main filter. Its entries have spelled-out names such as "Low-pass 24 dB/oct". The modes of the original synth stand on top, the additional ones below a divider. A change of the character keeps the chosen mode. CS and PS list only what they can play and otherwise play the closest mode. The high-pass is a block of its own with 6 and 12 dB for every character.
17. The output never clips digitally (the owner's decision of 27 December 2026); distortion that comes from the settings of a sound is wanted. A limiter at the output, which adds 1 ms of latency, takes care of it (R-E19, D).
18. The four-pole filters alias less (the owner's decision of 27 December 2026, after comparing audio examples): a low-pass at 20 kHz stands in front of them (R-E9, D). Decision 21 goes further.
19. CLAP is not built in version 1; the formats are VST3, AU, LV2 (Linux) and Standalone (D: the owner asked for VST3, AU and Standalone; the template adds LV2 by itself and has CLAP switched off).
20. The nine styles follow the service manuals of the originals wherever these give a value (the owner's decisions of 27 and 28 December 2026). Where that changes an existing sound, the sound changes; stored times and rates are converted (R-P1a).
21. Little or no aliasing without a higher load is a condition for every change (the owner's rule of 28 December 2026): at 2× oversampling every sound of AC-N1.5 stays below −90 dB, cross-modulation included (§9.1). Extreme settings outside that list can be louder. The full load may take 33 % of a core of the reference machine.
22. The levels of the oscillators add up. A switch that is off by default keeps their sum constant, like the Source Mix of the Jupiter-8 (the owner's decision of 28 December 2026; R-E6).
23. The factory bank also shows what goes beyond the nine originals: twelve further sounds fill every category, each original has four sounds of its own beside its recipe, and all sounds are equally loud (the owner's decisions of 28 December 2026; Appendix A.11 to A.13).

## 1. Overview

PolySub is a polyphonic virtual-analog synthesizer plugin (VST3, AU, Standalone, and LV2 on Linux) for musicians who want the sounds of the big polysynths of the 1970s and 1980s from one instrument. It combines every sound-shaping feature of nine reference synths: Roland Jupiter-8, Roland Juno-6/60, Sequential Prophet-5, Oberheim OB-Xa, Oberheim Matrix-12, Yamaha CS-80, Moog Memorymoog, Korg Polysix and Korg PS-3300.

It is one synth, not nine emulations. A patch has two layers. Each layer is a complete voice architecture with 16 voices: three oscillators, sub-oscillator, noise, cross-modulation, high-pass filter, main filter, amplifier, five envelopes, five LFOs, a vibrato LFO, four ramps, three tracking generators, a lag processor, a 20-slot modulation matrix and an effect chain of ring modulator, resonators, two effect slots and a delay. At every stage the player picks the character of one of the nine reference synths: for each oscillator, the filter, each envelope and each LFO, in any combination. Effects are picked by name (for example "J6 Chorus I" or "P6 Ensemble") and can be combined. A J6 oscillator into an OB filter shaped by a CS envelope is a normal patch. Setting every stage to the same synth gives that synth's sound as closely as a shared engine allows; shortcuts that keep the processor load low are accepted as long as the result stays recognisably close. A style changes how a stage behaves; it never adds or removes controls.

The core loop: pick a preset or a starting recipe, play it, turn a few macro knobs on the Play view, go to the Sound view to change the signal path, assign modulation by pressing a source and dragging on a target, save the patch.

## 2. Glossary

- **Patch** — one complete sound: two layers plus the patch settings (key mode, macros, arpeggiator, tuning table). The unit that presets store.
- **Layer** — one of the two complete synth parts of a patch, called A and B.
- **Voice** — one note's worth of signal path inside a layer. Each layer has 16.
- **Key mode** — how keys reach the layers: Single (A only), Layer (A and B on every key) or Split.
- **Stage** — one block of the signal or modulation path that has a style selector: an oscillator, the filter, an envelope, an LFO.
- **Style** — the named set of laws and constants that gives a stage the character of one reference synth. Every stage offers the same nine styles. The interface calls it a character.
- **Pure combination** — a layer whose stages all use the same style.
- **All styles** — the action that sets every stage of one layer to the same style and the effect chain to that synth's effects (F-5). In the interface: the row "Set all to".
- **Filter mode** — the response of the main filter (for example low-pass with 24 dB per octave), chosen separately from the Filter style. This document and the preset files use short labels such as LP4, whose digit counts the poles (6 dB per octave each); the interface and the host show the names of R-E9.
- **Recipe** — the settings that give the typical sound of one reference synth. Each of the nine recipes ships as a factory preset and can be loaded into one layer.
- **Control** — one knob, slider, selector, switch, button or draggable point in the interface. Each control belongs to exactly one parameter.
- **Handle** — a point in a drawing that is dragged to set one or two parameters (R-U10).
- **Parameter** — one stored, automatable value with a fixed ID. All parameters are listed in §4.
- **Position** — the normalised value x of a parameter, 0 to 1. Host automation and MIDI controllers address the position.
- **Law** — the function from position to the value used by the engine.
- **Depth curve** — the selectable law of a depth control: Linear, Soft (power 1.5), Quadratic or Cubic.
- **Source / Destination** — the two ends of a modulation matrix slot (R-M1).
- **Slot** — one of the 20 modulation matrix rows of a layer.
- **Macro** — one of eight knobs on the Play view that offset several parameters of both layers at once (R-E21).
- **Control step** — the interval at which modulation is computed (R-E1).
- **Voice variation** — deterministic small deviations between voices (R-E20).
- **Preset** — a patch stored as a file or in the factory bank.
- **CC map** — the assignment of MIDI controller numbers to parameters. It belongs to the controller setup, not to the patch.
- **Settings** — values that belong to the installation or the plugin instance, not to the patch (§4.6).

## 3. Actors and access

One actor, the **player**, with full access. No accounts, no network, no sharing features. The plugin reads and writes only its own preset and settings files (§4.5, §4.6). Hosts act on the plugin through parameters, state, MIDI and transport information.

## 4. Data model

### 4.1 Notation

A parameter ID is `<scope>.<group>.<name>`. The scope is `a` or `b` for the two layers and `p` for patch parameters. The tables in §4.2 list layer parameters without the scope; each exists once as `a.…` and once as `b.…`. `{n}` stands for an index; the range is given in the row.

x is the position (0…1). Laws:

| Law | Value |
| --- | --- |
| `LIN(a, b)` | `a + (b − a)·x` |
| `EXP(a, b)` | `a · (b/a)^x` |
| `POW(p; a, b)` | `a + (b − a)·x^p` |
| `BIP(p; m)` | with `u = 2x − 1`: `m · sign(u) · abs(u)^p`. The centre x = 0.5 is exactly 0 |
| `GAIN` | `x²` as a linear gain factor (0 = silent, 1 = unity) |
| `INT(a, b)` | integers a…b in equal steps |
| `CHOICE(v0, v1, …)` | a list; the stored value is the index |
| `SW` | switch, off = 0, on = 1 |
| `CURVE` | `CHOICE(Linear, Soft, Quadratic, Cubic)` with exponent p = 1, 1.5, 2, 3 (R-M3) |
| `STYLE` | `CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS)` |

**Stored value.** For most parameters the value is what the law gives. For parameters whose law depends on another parameter, the value is the position x itself, 0 to 1: the depth controls with a curve (`osc.lfoDepth`, `flt.lfoDepth`, `amp.lfoDepth`, `vib.depth`, `vib.wheel`, `vib.press`), the envelope times `attack`, `decay` and `release`, and the LFO `rate` and `delay`. A change of style or curve therefore never changes a stored value.

**Host side.** Continuous parameters are exposed to the host with the plain range 0 to 1 (the position); their value text and text entry use the law and the unit. `CHOICE`, `INT` and `SW` parameters are exposed as discrete steps. The host's automation thus always addresses the position.

Defaults are given as values, not positions, unless written "x = …". "Smoothed" parameters (all `LIN`, `EXP`, `POW`, `BIP`, `GAIN` parameters except envelope, ramp and lag times) are smoothed as in R-E1; all others take effect at the next control step. Every parameter is a host parameter and can be automated and assigned to a MIDI controller. `CHOICE`, `INT` and `SW` parameters are reported to the host as discrete.

The heading of each table, and the column **Panel** in §4.3, name the place in the interface where the controls sit (§5).

### 4.2 Layer parameters

**Oscillators (panel Oscillators)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `osc.sync` | Sync (Oscillator 2 is hard-synced to Oscillator 1) | `SW` | off |
| `osc.constantSum` | Constant sum: the oscillators share the level of one (R-E6) | `SW` | off |
| `osc.lfoDepth` | LFO 1 to pitch | depth law with `osc.lfoCurve`, full scale ±1200 cents | 0 |
| `osc.lfoCurve` | Depth curve of `osc.lfoDepth` | `CURVE` | Cubic |
| `osc.envDepth` | Envelope 1 to pitch | `BIP(2; 36 semitones)` | 0 |
| `osc{n}.style`, n = 1…3 | Oscillator style | `STYLE` | J8 |
| `osc{n}.feet` | Range | `CHOICE(32′, 16′, 8′, 4′, 2′)` | 8′ |
| `osc{n}.semi` | Semitones | `INT(−12, +12)` | 0 |
| `osc{n}.fine` | Fine tune | `BIP(2; 100 cents)` | 0 |
| `osc{n}.saw` | Sawtooth on | `SW` | on |
| `osc{n}.pulse` | Pulse on | `SW` | off |
| `osc{n}.tri` | Triangle on | `SW` | off |
| `osc{n}.sine` | Sine on | `SW` | off |
| `osc{n}.pw` | Pulse width | `LIN(0, 1)` (R-E4) | 0 |
| `osc{n}.pwmSrc` | Pulse-width modulation source | `CHOICE(Off, LFO 1, LFO 2, Env 1)` | Off |
| `osc{n}.pwmDepth` | Pulse-width modulation depth | `LIN(0, 1)` | 0 |
| `osc{n}.level` | Mixer level | `GAIN` | n = 1: 1.0; n = 2, 3: 0 |
| `osc{n}.lfoSw` | Receives `osc.lfoDepth` and the vibrato | `SW` | on |
| `osc{n}.envSw` | Receives `osc.envDepth` | `SW` | on |
| `osc{n}.bendSw` | Receives pitch bend | `SW` | on |
| `osc{n}.kbd`, n = 2, 3 only | Follows the keyboard | `SW` | on |
| `osc{n}.low`, n = 2, 3 only | Low-frequency range | `SW` | off |
| `sub.level` | Sub-oscillator level | `GAIN` | 0 |
| `sub.oct` | Sub-oscillator octave | `CHOICE(−1, −2)` | −1 |
| `noise.level` | Noise level | `GAIN` | 0 |
| `noise.color` | Noise colour | `CHOICE(White, Pink)` | White |

**Cross-modulation (tab Cross-mod)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `xmod.src` | Audio-rate source | `CHOICE(Osc 2, Osc 3)` | Osc 2 |
| `xmod.oscAmt` | Amount of the source oscillator | `POW(2; 0, 1)` | 0 |
| `xmod.envAmt` | Amount of Envelope 1 | `BIP(2; 1)` | 0 |
| `xmod.contour` | Source amount is multiplied by Envelope 1 | `SW` | off |
| `xmod.invert` | Inverts both amounts | `SW` | off |
| `xmod.lin` | Linear instead of exponential frequency modulation | `SW` | off |
| `xmod.toOsc1`, `xmod.toOsc2`, `xmod.toPw1`, `xmod.toPw2`, `xmod.toFlt` | Destination switches | `SW` | off |

**High-pass filter and filter (panel Filter)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `hpf.mode` | High-pass slope | `CHOICE(6 dB, 12 dB)` | 6 dB |
| `hpf.cutoff` | High-pass cutoff | `EXP(10 Hz, 10 kHz)` | 10 Hz |
| `hpf.reso` | High-pass resonance (12 dB only) | `LIN(0, 1)` (R-E8) | 0 |
| `hpf.link` | High-pass follows all cutoff modulation of the filter | `SW` | off |
| `hpf.j6Step` | Juno high-pass on the sum of the voices (R-E18); 0 is flat | `CHOICE(0, 1, 2, 3)` | 0 |
| `flt.style` | Filter style | `STYLE` | J8 |
| `flt.mode` | Filter mode | `CHOICE(LP1, LP2, LP3, LP4, HP1, HP2, HP3, BP2, BP4, Notch, Phase, HP2+LP1, HP3+LP1, Notch+LP1, Phase+LP1)` | LP4 |
| `flt.cutoff` | Cutoff | `EXP(20 Hz, 20 kHz)` | 20 kHz |
| `flt.reso` | Resonance | `LIN(0, 1)` (law per style, R-E9) | 0 |
| `flt.envAmt` | Envelope to cutoff | `BIP(2; 10 octaves)` | 0 |
| `flt.envSrc` | Envelope used by `flt.envAmt` | `CHOICE(Env 1, Env 2)` | Env 1 |
| `flt.lfoDepth` | LFO 1 to cutoff | depth law with `flt.lfoCurve`, full scale ±5 octaves | 0 |
| `flt.lfoCurve` | Depth curve of `flt.lfoDepth` | `CURVE` | Quadratic |
| `flt.keyTrack` | Key tracking | `LIN(0 %, 150 %)` | 50 % |
| `flt.velAmt` | Velocity to cutoff | `BIP(1; 5 octaves)` | 0 |

**Amplifier (panel Amp)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `amp.level` | Voice level | `GAIN` | 0.64 (x = 0.8) |
| `amp.envMode` | Amplifier contour | `CHOICE(Env 2, Gate)` | Env 2 |
| `amp.lfoDepth` | LFO 1 to level (tremolo) | depth law with `amp.lfoCurve`, full scale 100 % | 0 |
| `amp.lfoCurve` | Depth curve of `amp.lfoDepth` | `CURVE` | Quadratic |
| `amp.velAmt` | Velocity to level | `LIN(0, 1)` | 0.5 |
| `amp.pan` | Pan | `BIP(1; 1)` (−1 left, +1 right) | 0 |
| `amp.spread` | Stereo spread of the voices | `LIN(0, 1)` | 0 |
| `amp.sine` | Sine of Oscillator 1 added after the filter, 1.9 dB above a square at the same setting (R-E10) | `GAIN` | 0 |

**Envelopes (tab Envelopes), n = 1…5.** Envelope 1 is wired to the filter and Envelope 2 to the amplifier by default; all five are matrix sources.

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `env{n}.style` | Envelope style | `STYLE` | J8 |
| `env{n}.delay` | Delay | `POW(3; 0, 10 s)` | 0 |
| `env{n}.attack` | Attack | position; time law per style (R-E11) | x = 0 |
| `env{n}.decay` | Decay | position; time law per style | x = 0.4 |
| `env{n}.sustain` | Sustain | `LIN(0, 1)` | n = 2: 1.0; others 0.5 |
| `env{n}.release` | Release | position; time law per style | x = 0.3 |
| `env{n}.amp` | Output level | `LIN(0, 1)` | 1 |
| `env{n}.init` | Initial level (start and end below the base line) | `LIN(0, 1)` | 0 |
| `env{n}.mode` | Mode | `CHOICE(Normal, Freerun, DADR)` | Normal |
| `env{n}.reset` | Attack restarts from zero | `SW` | off |
| `env{n}.trig` | Trigger | `CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5)` | Multi |
| `env{n}.gated` | LFO trigger only while the key is held | `SW` | on |
| `env{n}.keyFollow` | Times get shorter up the keyboard | `LIN(0, 1)` | 0 |

**LFOs (tab LFOs), n = 1…5**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `lfo{n}.style` | LFO style | `STYLE` | J8 |
| `lfo{n}.rate` | Rate | position; rate law per style (R-E12) | x = 0.75 |
| `lfo{n}.sync` | Rate follows the tempo | `SW` | off |
| `lfo{n}.div` | Note value when synced | `CHOICE` of the division list (R-A2) | 1/4 |
| `lfo{n}.wave` | Waveform | `CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample)` | Triangle |
| `lfo{n}.sampleSrc` | Source sampled by the Sample waveform | `CHOICE` of the source list (R-M1) | None |
| `lfo{n}.delay` | Delay | position; time law per style (R-E12) | x = 0 |
| `lfo{n}.retrig` | Retrigger | `CHOICE(Off, Single, Multi)` | Off |
| `lfo{n}.scope` | One LFO per voice or one for the layer | `CHOICE(Voice, Layer)` | Layer |
| `lfo{n}.phase` | Start phase on retrigger | `LIN(0, 1)` | 0 |
| `lfo{n}.amp` | Output level | `LIN(0, 1)` | 1 |
| `lfo{n}.lag` | Smooths the waveform | `SW` | off |

**Vibrato and touch (tab Perform)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `vib.rate` | Vibrato rate | `EXP(0.1 Hz, 20 Hz)` | 5.5 Hz |
| `vib.wave` | Vibrato waveform | `CHOICE(Sine, Triangle, Square, Random)` | Sine |
| `vib.depth` | Vibrato depth, always on | depth law with `vib.curve`, full scale ±1200 cents | 0 |
| `vib.wheel` | Vibrato depth added by the mod wheel | depth law with `vib.curve`, full scale ±1200 cents | x = 0.35 |
| `vib.press` | Vibrato depth added by pressure | depth law with `vib.curve`, full scale ±1200 cents | 0 |
| `vib.rise` | Rise time of the wheel and pressure vibrato | `POW(2; 0, 3 s)` | 0 |
| `vib.curve` | Depth curve of the three vibrato depths | `CURVE` | Cubic |
| `bend.up` | Pitch bend range upward | `INT(0, 24)` semitones | 2 |
| `bend.down` | Pitch bend range downward | `INT(0, 24)` semitones | 2 |
| `bend.flt` | Pitch bend to cutoff | `BIP(1; 4 octaves)` | 0 |
| `press.cutoff` | Pressure to cutoff | `BIP(1; 5 octaves)` | 0 |
| `press.level` | Pressure to level | `LIN(0, 1)` | 0 |
| `kbd.brillLow`, `kbd.brillHigh` | Keyboard scaling of the cutoff toward the low and the high end | `BIP(1; 1)` | 0 |
| `kbd.levelLow`, `kbd.levelHigh` | Keyboard scaling of the level toward the low and the high end | `BIP(1; 1)` | 0 |

**Voices and glide (tab Voice)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `voice.count` | Number of voices | `INT(1, 16)` | 8 |
| `voice.assign` | Assignment | `CHOICE(Rotate, Reassign, Reset)` | Rotate |
| `voice.damp` | A new detached note shortens the releases of older notes | `SW` | off |
| `voice.mono` | Mode | `CHOICE(Poly, Solo, Unison, Shared)` | Poly |
| `voice.priority` | Note priority in Solo and Unison | `CHOICE(Last, Low, High)` | Last |
| `voice.legato` | Single trigger in Solo and Unison | `SW` | off |
| `voice.uniVoices` | Voices per note in Unison | `INT(2, 16)` | 4 |
| `voice.uniDetune` | Detune in Unison and Shared | `POW(2; 0, 50 cents)` | 10 cents (x = 0.447) |
| `voice.variation` | Voice variation | `LIN(0 %, 100 %)` | 50 % |
| `voice.chord` | Chord memory on | `SW` | off |
| `glide.mode` | Glide | `CHOICE(Off, On, Legato)` | Off |
| `glide.time` | Glide time T | `POW(2; 0, 5 s)` | 0.2 s (x = 0.2) |
| `glide.curve` | Glide curve | `CHOICE(Linear, Exponential, Equal time)` | Exponential |
| `glide.gliss` | Glide in semitone steps | `SW` | off |

**Modifiers (tab Modifiers)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `ramp{n}.time`, n = 1…4 | Ramp time | `POW(3; 0.001 s, 30 s)` | 1 s |
| `ramp{n}.trig` | Trigger | `CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5)` | Multi |
| `ramp{n}.gated` | LFO trigger only while the key is held | `SW` | on |
| `trk{n}.src`, n = 1…3 | Tracking generator input | `CHOICE` of the source list | Key |
| `trk{n}.p1` … `trk{n}.p5` | The five points | `LIN(0, 1)` | 0, 0.25, 0.5, 0.75, 1 |
| `lag.src` | Lag input | `CHOICE` of the source list | Key |
| `lag.rate` | Lag rate | `LIN(0, 1)` (R-E13) | 0.3 |
| `lag.mode` | Lag mode | `CHOICE(Linear, Exponential, Equal time)` | Linear |
| `lag.legato` | Lag only on tied notes | `SW` | off |

**Modulation matrix (Matrix view), nn = 01…20**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `mx{nn}.src` | Source | `CHOICE` of the source list (R-M1) | None |
| `mx{nn}.dst` | Destination | `CHOICE` of the destination list (R-M2) | None |
| `mx{nn}.amt` | Amount | `BIP(1; 1)` | 0 |
| `mx{nn}.curve` | Depth curve | `CURVE` | Linear |

**Layer effects (tab Effects)**, in signal order

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `ring.on` | Ring modulator on | `SW` | off |
| `ring.depth` | Ring modulator depth | `LIN(0, 1)` | 0.5 |
| `ring.speed` | Ring modulator frequency | `EXP(0.2 Hz, 3 kHz)` | 100 Hz |
| `ring.envDepth` | Envelope to ring frequency | `LIN(0, 4 octaves)` | 0 |
| `ring.attack` | Ring envelope attack | `POW(2; 0.001 s, 2 s)` | 0.001 s |
| `ring.decay` | Ring envelope decay | `POW(2; 0.01 s, 5 s)` | 0.5 s |
| `res.on` | Resonators on | `SW` | off |
| `res.mix` | Resonator intensity | `LIN(0, 1)` | 0.5 |
| `res.f1`, `res.f2`, `res.f3` | Resonator peak frequencies | `EXP(60 Hz, 12 kHz)` | 300 Hz, 1 kHz, 3 kHz |
| `res.rate` | Resonator modulation rate | `EXP(0.1 Hz, 10 Hz)` | 1 Hz |
| `res.depth` | Resonator modulation depth | `LIN(0, 1 octave)` | 0 |
| `fx{k}.type`, k = 1, 2 | Effect in slot k | `CHOICE(Off, J6 Chorus I, J6 Chorus II, J6 Chorus I+II, P6 Chorus, P6 Phase, P6 Ensemble, CS Chorus, CS Tremolo)` | Off |
| `fx{k}.speed` | Speed | `LIN(0, 1)` (law per effect, R-E18) | 0.5 |
| `fx{k}.depth` | Depth | `LIN(0, 1)` (law per effect) | 0.5 |
| `fx{k}.mix` | Mix | `LIN(0, 1)` | 1 |
| `fx{k}.j6Motion` | J6 Chorus I+II: motion of the left and the right side (R-E18) | `CHOICE(Opposite, Together)` | Opposite |
| `fx{k}.p6Output` | P6 Chorus, Phase and Ensemble: output of the slot (R-E18) | `CHOICE(Stereo, Mono)` | Stereo |
| `dly.on` | Delay on | `SW` | off |
| `dly.sync` | Delay time follows the tempo | `SW` | off |
| `dly.time` | Delay time in free mode | `EXP(1 ms, 2000 ms)` | 350 ms |
| `dly.note` | Note value in synced mode | `CHOICE(1/4, 1/8, 1/16)` | 1/8 |
| `dly.feel` | Note feel in synced mode | `CHOICE(Straight, Triplet, Dotted)` | Straight |
| `dly.feedback` | Feedback | `LIN(0 %, 95 %)` | 35 % |
| `dly.decay` | Decay: treble loss per repeat | `LIN(0, 1)` (R-E18) | 0.3 |
| `dly.mix` | Delay mix | `LIN(0, 1)` | 0.3 |

**Layer output (tab Voice, group Layer)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `layer.level` | Layer level | `GAIN` | 1.0 |
| `layer.pan` | Layer pan | `BIP(1; 1)` | 0 |
| `layer.transpose` | Transpose | `INT(−24, +24)` semitones | 0 |
| `layer.detune` | Detune | `BIP(2; 100 cents)` | 0 |
| `layer.channel` | MIDI channel | `CHOICE(All, 1, …, 16)` | All |

A layer has 398 parameters: oscillators 57, cross-modulation 11, filters 15, amplifier 8, envelopes 65, LFOs 60, vibrato and touch 16, voices and glide 14, modifiers 34, matrix 80, effects 33, layer output 5. Two layers make 796.

### 4.3 Patch parameters

| ID | Control | Law | Default | Panel |
| --- | --- | --- | --- | --- |
| `p.keyMode` | Key mode | `CHOICE(Single, Layer, Split)` | Single | Header |
| `p.split` | Split point: lowest note of layer A | `INT(0, 127)` | 60 | Header |
| `p.balance` | Balance between A and B | `BIP(1; 1)` | 0 | Header |
| `p.volume` | Patch volume | `LIN(−24 dB, +6 dB)` | 0 dB | Header |
| `p.tempo` | Tempo when the host gives none | `LIN(30, 300)` BPM | 120 | Play |
| `p.scale{k}`, k = 0…11 | Tuning offset of pitch class k (0 = C) | `BIP(1; 100 cents)` | 0 | Tuning |
| `p.macro{m}`, m = 1…8 | Macros | `BIP(1; 1)` | 0 | Play |
| `p.arp.on` | Arpeggiator on | `SW` | off | Play |
| `p.arp.mode` | Mode | `CHOICE(Up, Down, Up/Down exclusive, Up/Down inclusive, Random)` | Up | Play |
| `p.arp.range` | Octave range | `INT(1, 4)` | 1 | Play |
| `p.arp.sync` | Rate follows the tempo | `SW` | on | Play |
| `p.arp.div` | Note value when synced | `CHOICE` of the division list | 1/16 | Play |
| `p.arp.rate` | Rate when not synced | `EXP(0.4, 50)` steps per second (SM Polysix p. 1: 0.4 to 40 Hz; the upper end is D) | 8 | Play |
| `p.arp.gate` | Gate length | `LIN(5 %, 100 %)` | 50 % | Play |
| `p.arp.latch` | Latch | `SW` | off | Play |
| `p.arp.target` | Layers played by the arpeggiator | `CHOICE(A, B, Both)` | Both | Play |

The patch has 34 parameters of its own. The plugin has 832 parameters in total. First come the 820 of the first release: all `a.` parameters in the order of §4.2, all `b.` parameters, then the `p.` parameters in the order of this table. Behind them stand the parameters added since (§4.7), first those of layer A, then those of layer B, each in this order: `fx1.j6Motion`, `fx2.j6Motion`, `hpf.j6Step`, `fx1.p6Output`, `fx2.p6Output`, `osc.constantSum`.

### 4.4 Patch data that are not parameters

Stored in the patch, not automatable:

- **Name** — 1 to 32 characters, any Unicode; leading and trailing spaces are removed. Default "Init".
- **Category** — one of: Bass, Lead, Pad, Strings, Brass, Keys, Pluck, Organ, Bell, Effect, Sequence, Other. Default Other.
- **Author** — 0 to 32 characters. **Comment** — 0 to 200 characters.
- **Chord** — per layer, 1 to 8 different semitone offsets (0…+24) from the lowest note, ascending, always containing 0. Default: just 0.

### 4.5 Presets

- A preset file has the extension `.polysub` and holds one patch as UTF-8 JSON: `{"format": "polysub-patch", "version": 2, "meta": {name, category, author, comment}, "params": {"<id>": <value>, …}, "chord": {"a": […], "b": […]}}`. Parameter values are stored as the values of §4.1: numbers in the unit of §4.2 with nine significant digits (a position where §4.1 says so), choices as their label text (for `flt.mode` the short label, such as "LP4"), switches as `true`/`false`. A preset written and read again gives every position within 10⁻⁶.
- Loading: an unknown parameter ID is ignored; a missing ID takes its default; a number outside its range is clamped; an unknown choice label takes the default. A file that is not valid JSON, has another `format`, or a `version` above 2 is rejected with the message of §5.9 and the current patch stays.
- **Factory bank**: 65 read-only presets compiled into the plugin: `Init`, the nine pure recipes of Appendix A, the six hybrids of Appendix A.10, the twelve further sounds of Appendix A.11, the 36 sounds per original of Appendix A.12 and `Grand tour` of Appendix A.14. Every category has at least one sound (the owner's decision of 28 December 2026). All sounds are equally loud (Appendix A.13).
- **User presets** are files in the user preset folder: `~/Library/Audio/Presets/Marco Funk/PolySub/` (macOS), `%APPDATA%\Marco Funk\PolySub\Presets\` (Windows), `~/.config/Marco Funk/PolySub/Presets/` (Linux). Sub-folders are not scanned. At most 2,000 files are listed; further files are ignored and the browser shows "Showing the first 2,000 presets".
- A user preset's identity is its file name, which is the patch name with the characters `\ / : * ? " < > |` replaced by `_`, trailing dots and spaces removed, a `_` put in front of a name that Windows reserves (CON, PRN, AUX, NUL, COM1–9, LPT1–9), plus `.polysub`. These rules hold on all systems. Saving under an existing file name asks before overwriting (F-3).

### 4.6 Settings

Not part of a patch. Stored in the plugin state (so a DAW project restores them) and, as the default for new instances, in `settings.json` in the parent folder of the user preset folder.

| Setting | Values | Default |
| --- | --- | --- |
| Master tune | −100…+100 cents | 0 |
| Oversampling | 2×, 4× | 2× |
| Interface scale, relative to the zoom of the desktop (§5) | 75 %, 100 %, 125 %, 150 %, 200 % | 100 % |
| Animations | on, off | on |
| Velocity curve | Soft, Linear, Hard | Linear |
| Soft takeover for MIDI controllers | on, off | off |
| Program change selects presets | on, off | on |
| CC map | list of (controller number, parameter ID) | R-C2 |
| Theme | Standard (the only theme in version 1; stored, but without a control) | Standard |

### 4.7 Plugin state

The host state is the template's versioned parameter tree (`tmpl::saveVersionedState`, root `PolySub`, `stateVersion` 2). It holds every continuous parameter as its position and every discrete one as its index, each with enough digits to be restored exactly, and as further properties of the same tree the patch data of §4.4, the settings of §4.6, the selected layer and view, the names of the presets the patch and its layer B came from, whether both layers belong to one preset (F-2), and the modified mark. Loading follows R-P1. Parameter IDs, laws and their order never change after the first release (the template's `docs/FIXED_DECISIONS.md`), and a range only together with a conversion of older sounds (R-P1a); parameters added later stand behind all older ones, first those of layer A, then those of layer B. The 820 parameters of the first release have version hint 1, those of the second round (after 1.1.0) hint 2.

## 5. Screens

The editor has a fixed logical size of 1280 × 800 px, drawn at the interface scale of §4.6 times the zoom of the desktop (macOS and Windows: the display scaling; Linux: the scale of GNOME, or `Xft.dpi` ÷ 96, which KDE Plasma and others set). A scale other than 1 that the host reports replaces the zoom of the desktop. A change shows while the editor is open. The editor is not freely resizable. All text is English.

**Basis.** The owner approved the clickable mockup of 25 December 2026 (https://claude.ai/artifact/RTR7SrvjqabyWCgJBwAEM8). It is the reference for the layout, the proportions, the grouping of controls, the wording and the look of the drawings. The mockup was updated on 26 December 2026 to the state of the plugin. This section states in words everything the build needs. Where the mockup and this spec differ, this spec holds. The known differences are: the mockup makes no sound, so its meters stand still; its laws and value texts are simplified; MIDI learn, saving, import and export are only pretended; its Settings and About dialogs are shortened; it opens with an unsaved sample sound ("Three makers" in a mix of characters); and its lists have the look of the browser's own lists.

**Wording.** The interface says "character" where this spec says "style": the selectors read "Osc 1 character", "Filter character", "Env 2 character", "LFO 3 character". Rules, parameter IDs and preset files keep the word style.

**Measurements of the mockup**, at 100 % scale, to be kept within ± 8 px:

| Area | Size |
| --- | --- |
| Header | 56 px high |
| Status line | 28 px high |
| Sound view, top area | 348 px high: Oscillators 664 px wide (each oscillator column 172 px), Filter 408 px, Amp 160 px |
| Sound view, tab area | boxes 230 px high. Envelopes and LFOs: two boxes of 620 px. Effects: 192, 192, 196, 196 and 440 px. Perform: 446, 240, 190 and 348 px. Voice: 548, 300 and 384 px. Modifiers: 360, 680 (three drawings of 200 px) and 192 px |
| Play view | Browser 384 px wide, Arpeggiator 352 px wide, keyboard 120 px high |
| Matrix view | "Set on the panel" 352 px wide, the slots take the rest |
| Character chooser | 872 px wide, cards with drawings of 230 × 64 px |
| Controls | knob 52 px wide (72 px in the tab area), character selector 28 px high, switches and waveform buttons 26 px high, curve buttons 24 px high, source chips 36 px high; panels with 8 px corner radius and 10 px padding |

### 5.1 Frame (always visible)

**Header**, top, 56 px high, left to right:

1. The word mark "PolySub". Clicking it opens About (§5.10).
2. View tabs: Play, Sound, Matrix.
3. Preset field: the buttons Previous and Next (step through the current result list of the browser, wrapping at the ends) on either side of the patch name, which is followed by " •" while the patch differs from the loaded preset. If the next preset goes into one layer (F-2), the field shows that layer and the preset it came from instead, for example "B: PS Pure •". Clicking the name switches to the Play view and puts the focus in the search field. Right of Next sits Save (F-3).
4. Undo and Redo buttons (R-U7), drawn at 40 % opacity while there is nothing to undo or redo.
5. Layer selector with the caption "Layer": two buttons A and B. The selected layer is the one the Sound and Matrix views show. A layer that the key mode does not play (B in Single) is still selectable and editable; its button reads "B off".
6. Key mode selector (`p.keyMode`, three-way switch), then the knobs Split (`p.split`, shown as a note name, C4 = 60; present only in Split), A/B (`p.balance`; present only in Layer and Split) and Volume (`p.volume`). These two knobs are the only controls of the interface that come and go with a setting.
7. Meter group: number of sounding voices as "Voices n/32", the CPU load of the audio callback in percent (averaged over 1 s), a MIDI activity dot that lights for 100 ms on any incoming MIDI message, and a stereo peak meter with a mark that lights while the limiter works (R-E19) and holds for 2 s.
8. Menu button with the entries: Settings…, MIDI controllers…, Tuning…, Init patch, Copy layer A to B, Copy layer B to A, Swap layers, Import preset…, Export preset…, About.

**Status line**, bottom, 28 px high.

- Left: the name of the control under the pointer or with keyboard focus and its value with unit; for a depth control with a curve, then ", <curve name in lower case> curve"; then ", CC n" if a controller is assigned. For a character selector the value is the label and the reference name ("J6, Roland Juno-6/60"). When no control is addressed it shows the patch name and category.
- Right: a one-line hint for the current context:

| Context | Text |
| --- | --- |
| Sound view, nothing else going on | "Drag to turn, Shift for fine, double-click to reset, right-click for MIDI CC" |
| Assign mode (F-6) | "Drag up or down on a ringed control to set the amount. Escape ends." |
| During an assign drag | "<source> → <destination>, <amount with sign> %" |
| Pointer on a character selector | "Click to choose one of nine characters" |
| Pointer on a Set all button (§5.3) | "Sets every stage and the effects to the <reference name>. Knob positions stay." |
| Pointer on a handle of a drawing (R-U10) | the handle's text of R-U10 |
| MIDI learn (F-8) | "Move a controller…" |
| Any other context | empty |

A status message, such as "All 20 slots are in use.", takes the place of the hint for 4 s.

### 5.2 Play view

Three columns above an on-screen keyboard.

- **Browser** (left): search field (accessible name "Search sounds"); a row of category chips (All plus the twelve categories of §4.4); two source chips, Factory and User, and right of them, while the key mode plays two layers, where a preset goes (F-2): "Loads into layer A", "Loads into layer B" or "Replaces both layers"; the result list. Each row shows the name, the category, the character summary and "F" or "U". The character summary is computed from the stages of the layers that the preset's key mode plays (layer A in Single, both otherwise), in the order Oscillator 1 to 3, filter, Envelope 1 to 5, LFO 1 to 5, layer A before layer B: "all <label>" when they all have the same style, otherwise the distinct labels in the order of their first appearance, separated by spaces. The list is sorted by name, case-insensitive, factory and user mixed. Search matches a substring of name, author, comment or character summary, case-insensitive, with diacritics folded, so "J6" finds every preset that uses a J6 stage. Selecting a row (click, or Up/Down then Enter) loads the preset (F-2). A user row has a context menu with Rename, Delete and Show file.
  - Empty: with no user presets and the User chip alone active, the list shows "No user presets yet. Save a patch to create one."
  - No match: "No sound matches. Try another word or category."
  - Overflow: the list scrolls; names longer than the row are cut with an ellipsis and shown in full as a tooltip.
  - Error: files that cannot be read are skipped; if any were skipped the list ends with the row "n files could not be read", whose tooltip names them.
- **Sound** (centre), top to bottom:
  - The patch name as a heading, and the patch information: category, author and comment, each editable in place (the name too).
  - The summary of the selected layer: eight rows "Osc 1", "Osc 2", "Osc 3", "Filter", "Env 1", "Env 2", "LFO 1", "Effect", each with the label of its style; an oscillator whose level is 0 reads "off"; the Effect row shows the name of `fx1.type`. Clicking the summary opens the Sound view (accessible name "Open the Sound view").
  - The eight macro knobs in two rows of four, labelled Brightness, Bite, Rise, Tail, Filter push, Beating, Drift, Effect (R-E21).
  - The row "Start from one synth": nine buttons labelled J8, J6, P5, OB, M12, CS, MM, P6, PS, each with the tooltip and accessible name "Start from <reference name>" (F-4).
- **Arpeggiator** (right): the switches Arpeggiator (`p.arp.on`) and Latch; the five modes as five buttons in a row (`p.arp.mode`), with the short texts "Up", "Down", "Up/Dn ex", "Up/Dn in" and "Random" and the full names as tooltip and accessible name; the note-order drawing; "Octaves" as a four-way switch 1 to 4 (`p.arp.range`); "Rate" as a two-way switch Free, Synced (`p.arp.sync`) with the note-value list (`p.arp.div`, dimmed in Free); "Plays layer" as a three-way switch A, B, Both (`p.arp.target`); the knobs Speed (`p.arp.rate`, dimmed in Synced), Gate (`p.arp.gate`) and Tempo (`p.tempo`, shown dimmed with the host tempo while a host tempo is available). With the arpeggiator off the whole column is drawn at 75 % opacity and stays operable.
  - **Note-order drawing.** It shows the pattern of R-A1 as one bar per step, time from left to right, pitch from bottom to top, each bar as wide as the gate length. It uses the notes in the arpeggiator's list or, while the list has fewer than two notes, the example C4, E4, G4. It shows two cycles of the pattern, at least 8 and at most 48 steps; the first cycle in the accent highlight colour, the repetition darker. Below it the caption reads "Your keys, n steps, then repeats" or "Example C E G, n steps, then repeats", n being the length of one cycle. In Random mode the bars show the ascending pattern in a fixed shuffled order (step i shows note number (7·i + 3 + (i mod 3)) mod n) and the caption ends ", random order" in place of ", n steps, then repeats". While the arpeggiator plays in a mode other than Random, the bar of the sounding step is drawn in the text colour.
- **Keyboard** (bottom, 120 px): 61 keys C2 to C7 (notes 36 to 96, C4 = 60), a pitch-bend strip that springs back, a mod-wheel strip that stays, and a Hold button (equal to the sustain pedal). Clicking a key plays it with a velocity from 20 at the top edge of the key to 127 at its bottom edge. Keys played by MIDI or the arpeggiator are shown pressed. The computer keyboard plays notes while the keyboard has focus: the row A W S E D F T G Y H U J K is C to C, Z and X shift the octave down and up within C0 to C7, velocity 100. Notes, bend and mod wheel from the on-screen keyboard reach the layers whatever their MIDI channel setting is; their release velocity is 64.

### 5.3 Sound view

Shows the selected layer. From top to bottom: the Set all row, the top area, the tab area, the modulation strip.

**Set all row.** At the left the text "Characters:" followed by "All <reference name without the maker>" (for example "All Jupiter-8") when every stage of the layer has the same style, and "Mixed" otherwise. Then the caption "Set all to" and nine buttons J8, J6, P5, OB, M12, CS, MM, P6, PS, each with the tooltip "Set every stage to <reference name>". The button of the common style is lit; none is lit when the layer is Mixed. Pressing a button performs All styles (§2, F-5).

**Top area**, three panels left to right, all controls visible without scrolling:

- **Oscillators.** Three columns titled "Osc 1", "Osc 2", "Osc 3" and a fourth column.
  - Each oscillator column, top to bottom: the title with the character selector (§5.5); a drawing of two cycles of the summed waveform at the current pulse width, each waveform at its level in R-E5, divided by the number of waveforms and by the loudest level of the style so that it always fits (in the secondary text colour when the oscillator's level is 0); four waveform buttons with icons for sawtooth, pulse, triangle and sine; "Range" (`osc{n}.feet`); the knobs Semi, Fine, Width (`pw`), PWM (`pwmDepth`) and Level; "PWM from" (`pwmSrc`). Width, PWM and PWM from are dimmed while the pulse is off, PWM also while PWM from is Off.
  - The fourth column: the button **Routing** (tooltip "Which modulation each oscillator follows"); the switches Constant sum (`osc.constantSum`) and Sync 2 to 1; the knobs Sub and Noise with the selectors for the sub octave and the noise colour; the knobs "LFO pitch" (`osc.lfoDepth`) and "Env pitch" (`osc.envDepth`); below LFO pitch the curve button "Curve: <name>" (§5.12).
  - While Routing is lit, the waveform drawing of each oscillator column is replaced by that oscillator's routing switches: LFO (`lfoSw`), Env (`envSw`), Bend (`bendSw`), and for Oscillators 2 and 3 also Keys (`kbd`) and Low (`low`). Pressing Routing again brings the drawings back. Routing is a display state of the instance, not a parameter.
- **Filter.** The title with the character selector; the mode selector (`flt.mode`, 240 px wide); the response display; one row with the knobs Cutoff, Resonance, Envelope (`flt.envAmt`), LFO 1 (`flt.lfoDepth`), Keys (`flt.keyTrack`) and Velocity (`flt.velAmt`); below it at the left the high-pass block, at the right the caption "Envelope from" with the two-way switch Env 1, Env 2 (`flt.envSrc`) and the curve button "LFO curve: <name>".
  - **Mode selector.** A drop-down list and the only control for the mode. It shows the names of R-E9. The list depends on the style ("Modes per style" in R-E9): first the original modes, then a divider, then the additional modes, each group in the order of the table of modes. There is no divider when one of the groups is empty (M12, PS). Modes that the style cannot play are not listed. While the style plays a fallback, the selector shows the mode that is heard, and the status line reads "Filter mode <mode heard>, closest to <chosen mode>". The arrow keys and the mouse wheel step through the list in the order shown.
  - **High-pass block.** An outlined block with the heading "High-pass": the knobs Cutoff (`hpf.cutoff`) and Resonance (`hpf.reso`, dimmed at 6 dB), the two-way switch for the slope with 6 dB and 12 dB (`hpf.mode`), the switch "Moves with filter" (`hpf.link`), and the caption "Juno" with the four-way switch 0, 1, 2, 3 (`hpf.j6Step`, the second high-pass on the sum of the voices). It works in the same way with every style.
  - **Response display.** The magnitude response from 20 Hz to 20 kHz (logarithmic, with grid lines labelled 100, 1k and 10k) and from −48 to +24 dB (with a line at 0 dB) of the high-pass, the filter and the Juno high-pass in series, computed from the small-signal formulas of R-E8, R-E9 and R-E18 for the current positions without modulation, redrawn at most 30 times per second. It carries the two handles of R-U10. While the style plays a fallback mode, the display shows the text "Closest to <chosen mode>".
- **Amp.** The two-way switch "Amplifier follows" (Env 2, Gate); the knobs Level, Velocity, Pan, Spread, LFO 1 (`amp.lfoDepth`) and Sine; the curve button "LFO curve: <name>".

**Tab area** with seven tabs named Envelopes, LFOs, Effects, Cross-mod, Perform, Voice, Modifiers. The selected tab, the pages of Envelopes and LFOs and the Routing state are kept while the plugin instance lives, also when the editor is closed and opened again; they are not part of the saved state. A new instance starts with Envelopes, page "1 + 2" on both, and Routing off.

- **Envelopes.** A page switch with the positions "1 + 2", "3 + 4" and "5" shows two envelopes side by side (one on the last page). Each envelope box holds:
  - The title "Envelope n" and its use: for Envelope 1 "Filter" while `flt.envSrc` is Env 1; for Envelope 2 "Amp" while `amp.envMode` is Env 2, "Filter" while only `flt.envSrc` is Env 2, "Filter and amp" while both hold; in every other case "Free source".
  - The character selector and the line "Attack up to <t>, decay and release up to <t>", the times of the current style at position 1 (R-E11).
  - The envelope drawing with its four handles (R-U10) and the segment letters Dl, A, D, S, R under the segments that are wide enough.
  - The knobs Delay, Attack, Decay, Sustain, Release, Peak (`amp`), Start (`init`, shown as "−n %") and Key follow; the selectors for mode and trigger; the switches "From zero" (`reset`) and "Held only" (`gated`, dimmed while the trigger is Single or Multi).
- **LFOs.** The same page switch. Each LFO box holds: the title "LFO n" and its use ("Wired to pitch, cutoff and level" for LFO 1, "Free source" for the others); the character selector and the line "<lowest rate> to <highest rate>" of the current style (R-E12); a drawing of two cycles of the waveform with its zero line, scaled by Level and shifted by Start phase (a waveform that only pushes upwards, R-E12, stands on that line; if it reaches +2, the drawing shows −1 to +2 and the line lies lower); eight waveform buttons with icons; the knobs Rate (dimmed while synced), Delay, Level and Start phase (dimmed while Retrigger is Off); the switch "Sync to tempo" with the note-value list (dimmed while not synced); the selectors Retrigger and scope; the switch Smooth (`lag`); the selector "Sample" (`sampleSrc`, dimmed unless the waveform is Sample).
- **Effects.** Five boxes in signal order from left to right, each with its on switch or type selector at the top; the controls of a box are dimmed while it is off.
  - Ring modulator: the knobs Speed, Depth, Envelope, Attack, Decay.
  - Resonators: the knobs Peak 1, Peak 2, Peak 3, Intensity, Rate, Depth.
  - Effect 1 and Effect 2: the type selector as one list (Off, J6 Chorus I, J6 Chorus II, J6 Chorus I+II, P6 Chorus, P6 Phase, P6 Ensemble, CS Chorus, CS Tremolo); one line that describes the chosen type, in the same order: "Nothing in this slot", "Juno chorus, slow", "Juno chorus, faster", "Both buttons: a quick shimmer", "Polysix chorus", "Polysix phaser", "Polysix ensemble, three voices", "CS-80 chorus", "CS-80 tremolo, left and right"; the caption "I+II sides" with the two-way switch Opposite, Together (`fx{k}.j6Motion`, dimmed unless the type is J6 Chorus I+II); below it the caption "P6 output" with the two-way switch Stereo, Mono (`fx{k}.p6Output`, dimmed unless the type is P6 Chorus, P6 Phase or P6 Ensemble); the knobs Speed, Depth, Mix.
  - Delay: the two-way switch Free, Synced (`dly.sync`); the resulting delay time as "<n> ms", in Synced followed by " at <tempo> BPM"; a drawing of the repeats (one bar for the direct sound and one per repeat at its time within 2.5 s, as high as its level and darker with each repeat according to Decay; repeats below 1.5 % of the direct level are not drawn); the caption "Note, when synced" with the three-way switches 1/4, 1/8, 1/16 and Straight, Triplet, Dotted (both dimmed in Free); the knobs Time (dimmed in Synced), Feedback, Decay, Mix.
- **Cross-mod.** "From": the two-way switch Osc 2, Osc 3 and the knobs Oscillator (`xmod.oscAmt`) and Env 1 (`xmod.envAmt`). "Behaviour": the switches "Shaped by Env 1", "Invert", "Linear FM". "To": the switches "Osc 1 pitch", "Osc 2 pitch", "Osc 1 pulse width", "Osc 2 pulse width", "Filter cutoff". Below them one sentence: "<Osc 2 or Osc 3> and Env 1 move: <the switched-on targets, separated by commas>." or, with no target on, "Nothing connected yet. Switch on at least one target." At the right a drawing captioned "Osc 1 with this setting": five cycles of Oscillator 1's first switched-on waveform (in the order pulse, triangle, sine, sawtooth) with its pitch or pulse width moved by a sine of the oscillator amount, as far as "Osc 1 pitch" or "Osc 1 pulse width" are on. The drawing is an illustration; it is not computed from the engine.
- **Perform.** Four groups. "Vibrato": the knobs Rate, "Always on" (`vib.depth`), "From wheel", "From pressure", "Rise time", the selector Waveform, and the note "The three depths share one fader curve. Right-click a depth to change it." "Pitch bend": the knobs Up, Down, "To cutoff". "Pressure": the knobs "To cutoff", "To level". "Across the keyboard": the knobs "Cutoff low", "Cutoff high", "Level low", "Level high" and the note "Tilts cutoff and level toward the low and the high keys."
- **Voice.** Three groups. "Voices": the four-way switch Poly, Solo, Unison, Shared; the selectors Assignment (dimmed outside Poly) and Note priority (dimmed in Poly and Shared); the knobs Voices, Variation, "Unison voices" (dimmed outside Unison) and "Unison detune" (dimmed in Poly and Solo); the switches Legato (dimmed in Poly and Shared), "Damp old notes" and "Chord memory" (both dimmed in Shared); the chord display with the button Learn chord (F-10). "Glide": the three-way switch Off, On, Legato; the knob Time, the curve selector and the switch "Semitone steps" (all three dimmed while glide is Off). "Layer A" or "Layer B": the knobs Level, Pan, Transpose, Detune and the selector "MIDI channel" (`layer.*`).
- **Modifiers.** "Ramps": four columns, each with the knob "Ramp n" (`time`), its trigger selector and its switch "Held only" (`gated`, dimmed while the trigger is Single or Multi), and the note "Each rises from 0 to full once per note." Three boxes "Track 1" to "Track 3", each with its input selector and a drawing of the five points joined by straight lines; the five points are the controls of `trk{n}.p1` … `p5` (R-U10). "Lag": the knob Time, the selectors for input and mode, the switch "Tied notes only".

**Modulation strip**, under the tab area: the caption "Modulate with" and a row of source chips. Always shown, in this order: Env 1, Env 2, LFO 1, LFO 2, Velocity, Pressure, Mod wheel, Key. After them, in the order of R-M1: every other source that at least one slot of this layer uses, and the source of the running assign mode; the row holds at most 12 chips. Then the button "n more", which opens a popup with the remaining sources as chips, n being their number. Each chip shows a dot in the source's colour (§11), the source name and the number of slots that use it in this layer (nothing at 0). Clicking a chip starts assign mode for that source (F-6) and closes the popup. A chip's context menu has one entry per slot, "Remove → destination, amount", which clears the slot.

A control that is a matrix destination in at least one slot shows one coloured dot per source (at most four dots, then "+n"). In assign mode it shows a ring whose arc is the amount of the active source, and every control that is not a matrix destination is dimmed.

A control that has no effect with the current settings (the cases named above) is drawn dimmed, at 42 % opacity. It stays operable and keeps its value (R-U3).

### 5.4 Matrix view

Shows the selected layer. Its heading is "Modulation matrix" with the count "n of 20 in use".

- **Slots**: a table of 20 rows with the columns number, Source, Destination, Amount (bipolar slider with value in the destination's unit, R-M2), Curve, and Clear. Unused rows show "—" in Source and Destination and are drawn at 60 % opacity. Rows keep their slot number; there is no sorting. A used row shows a dot in its source's colour.
- **Set on the panel**: a read-only list under the line "Connections made with the knobs of the Sound view. Click one to go there." It holds the panel depth controls whose value is not zero, written as "LFO 1 → Pitch, ±3.00 st (Cubic)" with the value in the format of R-U4. If the waveform of LFO 1 only pushes upwards (R-E12), its entries for pitch and cutoff read "LFO 1 → Pitch, 0 to +6.00 st (Cubic)", with the highest value the waveform reaches. The entries for the pulse width show the range in the same way: "±50.0 %", or "0 to +50.0 %" where the LFO only widens the pulse (R-E4). Its entries are: `osc.lfoDepth`, `osc.envDepth`, `osc{n}.pwmDepth` with their source (only while the pulse is on and the source is not Off), `xmod.oscAmt` and `xmod.envAmt` with their destinations, `flt.envAmt`, `flt.lfoDepth`, `flt.keyTrack`, `flt.velAmt`, `amp.lfoDepth`, `amp.velAmt`, `vib.depth`, `vib.wheel`, `vib.press`, `bend.flt`, `press.cutoff`, `press.level`, the four `kbd.*`. Clicking an entry opens the Sound view, with the tab that holds the control, and puts the focus on that control.
  - Empty: "No panel modulation is active."

### 5.5 Character chooser

Every stage has a character selector: a filled accent button that shows the label of the current style (for example "J6") and a small arrow. Its accessible name is "<stage> character: <label>, in the style of the <reference name>". Clicking it opens the chooser: a popup titled "<stage> character" (for example "Env 2 character") with a Close button and nine cards in a 3 × 3 grid, in the order J8, J6, P5, OB, M12, CS, MM, P6, PS. The current style's card is marked. Clicking a card selects the style and closes the popup; Close, Escape and a click outside close it without change. The footer line reads "A character changes how this block behaves. All control positions stay as they are."

Each card shows, top to bottom:

1. The label and the reference name.
2. For filter, envelope and LFO a drawing of what that style does with the layer's current positions: for the filter, the response display of §5.3 computed with that style; for an envelope, its shape (R-U10, without handles) computed with that style's time laws; for an LFO, its current waveform at the frequency that style gives the current rate position, showing `clamp(1.6·√f, 0.4, 14)` cycles for f in Hz, with its zero line as in §5.3. Oscillator cards have no drawing.
3. One sentence from the table below.
4. One line of facts, computed from the tables of §7.1:
   - Oscillator: "Drift ±<drift> cents" with the drift of R-E5, or "Drift none" for J6.
   - Filter: "Never self-oscillates" for J8, CS and PS; "Self-oscillates near the top" for J6; "Self-oscillates from 70 %" for P5; "4-pole oscillates from 93 %" for OB; "8 modes oscillate at the very top" for M12 (those with four sections); "Self-oscillates from 80 %" for MM; "Self-oscillates from 78 %" for P6 (the thresholds of R-E9).
   - Envelope: "Attack to <longest attack of that style>, here <attack of that style at the current position>".
   - LFO: "<lowest rate> to <highest rate>, here <rate of that style at the current position>".

| Label | Reference name | Oscillator | Filter | Envelope | LFO |
| --- | --- | --- | --- | --- | --- |
| J8 | Roland Jupiter-8 | Stable VCOs with a little drift | Rings but never howls, 4-pole with a 2-pole tap | Fast and snappy | Slow to fast, long delay |
| J6 | Roland Juno-6/60 | Perfectly stable DCO, sub locked to the oscillator | 4-pole, self-oscillates cleanly | Soft slider law | Musical range, short delay |
| P5 | Sequential Prophet-5 | Lively VCOs | 4-pole, thins the bass as resonance rises | Very wide time range | Slow to fast |
| OB | Oberheim OB-Xa | Loosely tuned VCOs, wide and fat | 2-pole that gets louder with resonance, or 4-pole | Punchy | Slow to fast |
| M12 | Oberheim Matrix-12 | Auto-tuned VCOs, nearly perfect pitch | 4-pole core with all 15 modes, clean | Computed, with a straight attack | Computed, very even |
| CS | Yamaha CS-80 | Individually tuned voices, clearly uneven | Gentle 2-pole, resonance never takes over | Short attacks, long decays | Fast, reaches a growl |
| MM | Moog Memorymoog | Drifting VCOs, strong low end | Ladder, saturates when driven | Slow and heavy when you want it | Reaches the audio range |
| P6 | Korg Polysix | Steady VCO, pulse can close completely | Bright 4-pole, self-oscillates | Even time range | Very slow to fast, longest delay |
| PS | Korg PS-3300 | Divider oscillators, octaves locked in phase | 2-pole with a rough peak, no self-oscillation | Slow and organ-like | Reaches the audio range |

### 5.6 Save dialog

Fields Name (pre-filled with the patch name), Category, Author, Comment; buttons Save and Cancel. Save is disabled while Name is empty after trimming. Messages: §5.9.

### 5.7 Settings dialog

One control per row of §4.6 except the CC map and the theme, plus the read-only paths of the user preset folder and the settings file with a button Open folder. Changes apply at once; there is no OK button, only Close.

### 5.8 MIDI controllers dialog

Title "MIDI controllers", a Close button. A table with one row per CC map entry: "CC n", the parameter name, "Layer A", "Layer B" or "Patch", the last received value, and Remove. Above it: Learn… (F-8 without a preselected control: the next control touched is the target), Reset to defaults, Clear all. Sorted by controller number; the table scrolls beyond 420 px. Below it the line "Right-click any knob, switch or list to assign a controller. Controllers 1, 4, 11 and 64 have fixed jobs."

- Empty: "No controllers assigned."

### 5.9 Messages

Shown as a modal box with one OK button unless stated.

| Situation | Text |
| --- | --- |
| Preset file is not a PolySub preset or is damaged | "<file name> is not a PolySub preset." |
| Preset file is from a newer version | "<file name> was saved by a newer version of PolySub and cannot be loaded." |
| Preset folder cannot be created or written | "PolySub cannot write to <path>. The preset was not saved." |
| Save over an existing user preset | "A preset named '<name>' already exists." Buttons Replace, Cancel |
| Delete a user preset | "Delete the preset '<name>'? This cannot be undone." Buttons Delete, Cancel |
| Save with a factory preset's name | allowed; it creates a user preset of the same name |
| Init patch, Copy layer, Swap layers, Start from one synth, Set all to | no question; the action can be undone (R-U7) |
| Learn: controller is reserved (R-C1) | status line: "CC <n> is reserved and cannot be assigned." |

### 5.10 Tuning and About

- **Tuning dialog**: the twelve `p.scale{k}` controls labelled C to B, the buttons Reset (all 0) and the read-only master tune with a link to Settings.
- **About**: name, the line "The One!", version, the build's git commit, the licences of §9.6, and the sentence "PolySub is not affiliated with or endorsed by the makers of the instruments that inspired it. All product names are trademarks of their owners."

### 5.11 Context menu of a control

Right-click or Shift+F10 on any control opens: the parameter name (disabled header); Enter value…; Reset to default; Learn MIDI CC; Remove CC n (only if a controller is assigned); for a depth control with a curve, Depth curve…, which opens the Fader curve dialog (§5.12); Copy to other layer (layer parameters only); and, if the parameter is a matrix destination, Add modulation…, which opens the Matrix view with the first free slot preset to this destination.

### 5.12 Fader curve dialog

Opened by a curve button of the Sound view (§5.3) or by Depth curve… (§5.11). Title "Fader curve: <control name>", a Close button. Four cards in a row: Linear, Soft, Quadratic, Cubic. Each card shows its curve from position 0 to 1, a dot at the control's current position, and below it the depth that this curve gives at that position, in the format of R-U4. The card of the current curve is marked. Clicking a card sets the curve parameter (F-9); the dialog stays open, so that the curves can be compared by ear. Close, Escape or a click outside closes it. Below the cards the line "The fader stays at <ten times the position, one decimal> of 10. The depth changes."

The three curve buttons read "Curve: <name>" (`osc.lfoCurve`) and "LFO curve: <name>" (`flt.lfoCurve`, `amp.lfoCurve`). `vib.curve` has no button; its dialog opens from the context menu of any of the three vibrato depth knobs. The matrix rows have a plain selector for their curve.

## 6. Flows

**F-1 First launch.** 1. The plugin opens with the factory preset Init, layer A selected, the Play view, the search field empty and the full preset list. 2. If `settings.json` does not exist, defaults apply; the file and the preset folder are created on the first change of a setting or the first save, not at launch. 3. A note played now sounds a single sawtooth voice.

**F-2 Load a preset.** 1. The player selects a row in the browser or presses Previous/Next. 2. The whole output, effect tails included, fades to zero within 10 ms; then all voices are free, the effect lines are cleared, the patch is replaced, the arpeggiator stops and its latched notes and the hold are cleared. Loading a recipe, Init, Copy, Swap, an Undo or Redo of one of these or of a preset load, and a state load by the host use the same procedure. 3. The header shows the new name without the mark. Held keys do not sound until pressed again. No question is asked even if the old patch was modified; Undo restores it.

While `p.keyMode` is Layer or Split, a preset goes into the selected layer only (the owner's request, issue #87): all parameters and the chord of the preset's layer A are put into that layer; the other layer, the key mode, the split, the macros, the arpeggiator and all other patch parameters stay. The one exception: with layer A selected and both layers from one preset that plays two layers itself, or from the CS recipe, the preset replaces the whole patch, because the layer B would not fit to anything else. As soon as one of the two layers has got another preset, recipe or a copy of the other layer, each layer is replaced alone.

- **Loudness.** The presets are matched with `p.volume` (Appendix A.13), which belongs to the patch. So the level of the loaded layer is multiplied by the ratio of both patch volumes. If that gives more than 1, the layer gets 1, `p.volume` rises by the rest and the level of the other layer falls by as much, so that both sound as loud as before.
- **Name.** Each layer remembers the preset it came from; the header, the marked row and Previous/Next follow the selected layer. The patch keeps its name, except when a preset goes into layer A and the patch still has the name of the preset before it. The modified mark appears.
- **Where it does not apply.** In Single, whichever layer is selected, and with a program change (R-C6), a preset always replaces the whole patch. Import and drag-and-drop (F-13) follow this rule.

**F-3 Save a preset.** 1. Save opens the Save dialog. 2. Save writes the file. If a user preset with the same file name exists, the Replace question appears; Cancel returns to the dialog with the fields kept. 3. On success the dialog closes, the browser list is refreshed and the modified mark disappears. On a write error the message appears and the dialog stays open. Cancel or Escape closes the dialog without saving.

**F-4 Start from one synth.** 1. The player presses one of the nine buttons of "Start from one synth" on the Play view (§5.2). 2. The recipe of that synth (Appendix A) is loaded into the selected layer only: all layer parameters of that layer are set to the recipe's values. For the CS recipe, which uses both layers, both layers and `p.keyMode` are set. If another synth is then chosen with layer A selected while the key mode is Layer and all 28 style selectors of both layers are still CS, `p.keyMode` returns to Single, so that the CS layer B does not keep sounding under the new recipe (D). In every other case the key mode stays as it is. 3. The patch name does not change; the modified mark appears. No question is asked; the action is one undo step.

**F-5 Change a style.** 1. The player opens the character chooser of a stage (§5.5) and picks a card, or presses a Set all button (§5.3). A Set all button performs All styles: it sets `osc{1…3}.style`, `flt.style`, `env{1…5}.style` and `lfo{1…5}.style` of the selected layer to that style and the effect chain to that synth's effects (R-E18, last table), as one undo step, and changes nothing else. 2. The style parameters change at the next control step. No other parameter changes. Sounding voices keep sounding under the new laws without a restart (R-E5, R-E9, R-E11). 3. Controls that the new style makes ineffective are dimmed; values shown in units (times, frequencies), the drawings and the info lines are recomputed.

**F-6 Assign modulation by dragging.** 1. The player clicks a source chip; it lights, and every control that is a matrix destination shows a ring. 2. The player drags vertically on a destination control. If a slot with this source and destination exists, its amount is edited; otherwise the first slot with Source None is taken, set to this source and destination with curve Linear, and its amount follows the drag: 200 px change the amount by 1.0, with Shift 2,000 px. The control's own value does not move. 3. Releasing ends the gesture as one undo step. An amount of exactly 0 at release clears a slot that this gesture created. 4. Clicking the chip again, clicking empty space or pressing Escape leaves assign mode. If all 20 slots are in use, the status line shows "All 20 slots are in use." and nothing changes.

**F-7 Edit the matrix.** In the Matrix view the player sets Source, Destination, Amount and Curve of a row directly. Clear sets the row to None, None, 0, Linear. Two rows can have the same source and destination; their effects add.

**F-8 Learn a MIDI controller.** 1. The player chooses Learn MIDI CC on a control. The control pulses and the status line shows "Move a controller…". 2. The first controller message with a number that is not reserved creates the entry (controller, parameter) and ends learning. An existing entry for that controller number is replaced; several controllers can drive the same parameter. 3. Escape, a click elsewhere, or 30 s without a message ends learning without change.

**F-9 Change a depth curve.** 1. The player opens the Fader curve dialog (§5.12) and clicks a card, or picks a curve in a matrix row. 2. The curve parameter changes; the control's position stays where it is and the sounding depth changes to the new law (R-M3). The curve button, the cards of the dialog and the value in the status line are recomputed.

**F-10 Learn a chord.** 1. The player presses Learn chord; the button lights. 2. The player presses 1 to 8 keys. When all keys are up again, the pressed notes, as semitone offsets from the lowest, become the layer's chord; `voice.chord` switches on and the button goes dark. More than 8 keys: the 8 lowest count. Keys more than 24 semitones above the lowest are left out. 3. Pressing the button again before any key cancels.

**F-11 Copy, swap and init.** Copy layer A to B sets every `b.` parameter and B's chord to A's values. Swap exchanges them. Init patch loads the factory preset Init. Each is one undo step.

**F-12 Rename and delete a user preset.** Rename opens the Save dialog fields for the name only and renames the file; an existing name gives the Replace question. Delete asks (§5.9) and removes the file. If the deleted preset is the loaded one, the patch stays in memory and shows the modified mark.

**F-13 Import and export.** Import preset… opens a file chooser for `.polysub` files and loads the chosen file as in F-2 without copying it to the preset folder. Dropping one `.polysub` file on the editor does the same; dropping several loads the first. Export preset… opens a save chooser and writes the current patch to the chosen path.

**F-14 Keyboard operation.** Tab and Shift+Tab move the focus through all controls of the current view in reading order, then the header. The keys of R-U2 change the focused control. Ctrl/Cmd+1, 2, 3 select the views, Ctrl/Cmd+L toggles the layer, Ctrl/Cmd+S saves, Ctrl/Cmd+Z and Ctrl/Cmd+Shift+Z undo and redo. Every action of this spec can be reached without a pointing device; drag assignment has the keyboard equivalent "Add modulation…" of §5.11. The handles of the envelope drawings and of the filter display are not in the Tab order, because the knobs beside them set the same parameters; the tracking points are, and are operated like knobs (R-U2).

**F-15 Shape a sound in a drawing.** 1. The player presses a handle of an envelope drawing, of the filter display or of a tracking drawing (R-U10) and drags. 2. The parameters of that handle follow the pointer; their knobs turn with it; a tooltip next to the handle and the status line show the values; in an envelope drawing the dashed limit line appears. 3. Releasing ends the gesture as one undo step. A press and release without movement changes nothing and creates no undo step.

## 7. Rules

### 7.1 Sound engine

Symbols used throughout: `fs` host sample rate; `OS` oversampling factor (2 or 4); `fo = OS·fs`; `nk` a voice's key as a fractional note number after glide (R-E16); `vel` the note-on velocity after the velocity curve (R-C5), 0…1; `e1`…`e5` the envelope outputs (R-E11); `lfo1`…`lfo5` the LFO outputs (R-E12); `v` the voice variation, `voice.variation`/100 plus macro 7, clamped to 0…1.

**R-E1 Rates and timing.**

- The engine runs at host rates from 44.1 to 192 kHz. The voice path (R-E4 to R-E10) runs at `fo`. A half-band decimator with at least 90 dB stop-band attenuation and a pass band flat within ±0.1 dB up to 18 kHz brings it to `fs` (D). The stop band begins at `fs` − 18 kHz. The Juno high-pass and the ring modulator (R-E18) run in front of the decimator at `fo`, the other layer effects and the output (R-E19) at `fs`.
- **The main filter runs at 2·fo where `fo` is below 130 kHz** (D), that is with OS = 2 at 44.1 and 48 kHz, so that its saturation stays below −90 dB of aliasing. The mixer clipping of MM does the same. Half-band filters of 15 taps lead there and back: images 60 dB down on the way up, at least 86 dB of attenuation for everything that would fold below 20 kHz on the way down.
- **Delay inside the voice:** 4 oversampled samples for the band-limited edges and 7 more where the filter runs at 2·fo, about 0.11 ms at 48 kHz. It moves the waveform, not the start of a note, because the amplifier follows its envelope without it. It is not part of the reported latency. The sine of `amp.sine` is delayed by as much.
- **Control step:** 16 host samples for `fs` ≤ 50 kHz, 32 for `fs` ≤ 100 kHz, 64 above. Glide, lag, ramps, LFOs, envelopes, tracking generators, the matrix, drift, macros and parameter smoothing are computed once per control step. The grid of control steps is counted from `prepare`, not from the start of a host block. Their results for pitch, pulse width, cutoff, resonance, levels and pan are linearly interpolated for every oversampled sample. Sync and cross-modulation are computed per oversampled sample.
- **Smoothing:** each smoothed parameter (§4.1) passes a one-pole low-pass with τ = 5 ms on its value, computed per control step. All other parameters take their new value at the next control step.
- **Events:** MIDI events and parameter changes take effect at the first control step at or after their sample position, so a render does not depend on the host block size. Events reach the engine library with their sample position. Parameter changes that come through the host interface have no position inside a block and count as sent at the start of the block.
- **Latency** is the decimator's group delay in host samples, padded to a whole number, plus the delay of the limiter (R-E19). It is reported to the host. Changing the oversampling setting stops all voices and reports the new latency.
- **Determinism:** the same build renders the same MIDI, parameter and settings input to the same samples on every run.

**R-E2 Levels.** Every oscillator waveform spans ±1.0, times its level in R-E5. The voice output factor is 0.25 (R-E10). With the Init patch, one note at velocity 127 has a nominal peak of −18.9 dBFS on each side (0.64 × 0.25 × 0.707 = 0.113; the last factor is the centre position of the pan law) and an RMS of −23.8 dBFS ± 0.2 dB. The band limit of R-E9 makes the corner of a bright sawtooth overshoot: note 60 peaks at −18.2 dBFS ± 0.5 dB, other notes up to 2 dB above the nominal peak. The loudness does not change. Peaks above −0.3 dBFS are turned down by the limiter (R-E19); a lower patch volume keeps the limiter out of the sound.

*Headroom with several waveforms.* Because waveforms add up at full level (R-E4), a sound with several of them is louder. Highest peaks in front of the limiter, in dBFS, measured over the nine filter styles (cutoff 1 and 20 kHz, `flt.reso` 0 and 0.8, `pw` 0.4, one layer, velocity 127, volume 0 dB); another chord can differ by about 2 dB:

| Waveforms of each oscillator | 1 oscillator: 1 / 4 / 8 notes | 3 oscillators: 1 / 4 / 8 notes |
| --- | --- | --- |
| Sawtooth | −12 / −2 / 0 | −7 / +2 / +8 |
| Sawtooth, pulse | −12 / −3 / +2 | −7 / +3 / +6 |
| Sawtooth, pulse, triangle | −11 / −1 / +3 | −4 / +5 / +10 |
| All four | −7 / +2 / +6 | +1 / +10 / +15 |

The output factor stays at 0.25: one oscillator with sawtooth, pulse and triangle leaves the limiter alone up to about four notes, and eight notes make it take about 4 dB. With three such oscillators it takes up to about 6 dB for four notes and 10 dB for eight, with all four waveforms up to about 16 dB (D). The limiter does that without cutting peaks off (AC-E19.2). The levels of the M12 oscillator (R-E5) move these peaks by about −5 to +2 dB, the pulse of the OB oscillator by up to about −2 dB; the triangle of M12 alone reaches −13 / −2 / +2 with one and −5 / +2 / +6 with three oscillators.

**R-E3 Pitch.** For oscillator n of a voice, in semitones:

```
st_n = base_n + feet_n + semi_n + layer.transpose + bend_n + mod_n
       + ( fine_n + layer.detune + masterTune + scale[pc] + uni + dev_n + beat_n ) / 100
fi   = 440 · 2^((st_n − 69)/12)
f_n  = fi / (1 + v·τh·fi)        clamped to 0.01 Hz … 0.45·fo
```

- `base_n = nk` when the oscillator follows the keyboard (Oscillator 1 always; Oscillators 2 and 3 when `kbd` is on), else 60. With `low` on, an amount that depends on the style of the oscillator is subtracted. The frequency is that of an 8′ oscillator that ignores the keyboard:

  | Style | Subtracted | Frequency | Source |
  | --- | --- | --- | --- |
  | P5 | 90 (7.5 octaves) | 1.45 Hz | SM p. 2-8: the switch adds −7.5 V at 1 V per octave |
  | MM | 60 (5 octaves) | 8.18 Hz | SM p. 21: C23 (0.033 µF) in parallel with C22 (0.001 µF), "approximately 32 times or about five octaves" |
  | all others | 84 (7 octaves) | 2.04 Hz | OM Jupiter-8: low-frequency range; value from SM. The other references have no such switch (D) |

- `feet`: 32′ = −24, 16′ = −12, 8′ = 0, 4′ = +12, 2′ = +24.
- `scale[pc]` is `p.scale{k}` for the pitch class k of the voice's target note, and 0 for an oscillator that does not follow the keyboard (OM Prophet-5: scale mode; OM PS-3300: temperament adjust). `masterTune` is the setting of §4.6.
- `bend_n` = 0 when `bendSw` is off; otherwise `bend·bend.up` for bend ≥ 0 and `bend·bend.down` for bend < 0, bend = −1…+1 (R-C4).
- `uni` is the unison offset (R-E15); `dev_n` the spread and drift of R-E5; `τh` the style's constant of R-E5; `beat_n` = +25·m6 for Oscillator 2, −25·m6 for Oscillator 3, 0 for Oscillator 1, with m6 the value of macro 6.
- The full scales of `osc.envDepth` (3 octaves) and `osc.lfoDepth` (±1 octave) are those of the Jupiter-8 (SN p.26, item 8; p.29, item 22: the swing equals two octaves).
- `mod_n` = `lfoSw_n`·(D_osc·lfo1 + vibCents·vib)/100 + `envSw_n`·`osc.envDepth`·e1 + cross-modulation (R-E7) + matrix Pitch and Osc n pitch (R-M2). `D_osc` is the depth of `osc.lfoDepth` in cents (R-M3); `vibCents` and `vib` are defined in R-E12.

**R-E4 Oscillator waveforms.** Each oscillator has a phase p ∈ [0, 1) that advances by `f_n/fo` per oversampled sample, kept in double precision or in fixed point with at least 32 fractional bits.

| Waveform | Definition |
| --- | --- |
| Sawtooth | `2p − 1` |
| Pulse | +1 for p < duty, else −1 |
| Triangle | `1 − 4·abs(p − 0.5)` |
| Sine | `−cos(2πp)` |

- The oscillator's signal `w_n` is the plain sum of its enabled waveforms, each times its level in R-E5 (1 in every style but M12 and OB). Each one keeps its level however many are on, so a further waveform drives the filter harder, and deepens the cross-modulation if the oscillator is its source (R-E7; Memorymoog SM printed p.18: "all the waveforms are summable"; Prophet-5 SM drawing SD431; Juno-60 SN p.9). This holds for every style. With none enabled the oscillator is silent. At equal levels a sawtooth and a pulse of 50 % together are a sawtooth of the same level, half a cycle later; at other pulse widths and with the other waveforms the sum is louder.
- **Pulse width:** `duty = clamp(0.5 + (pwMax − 0.5)·(pw + pwmDepth·s + xpw + mpw), 1 − pwMax, pwMax)`. `s` is the PWM source: 0 for Off, the LFO output (R-E12) for LFO 1 or LFO 2, e1 for Env 1. For an oscillator of J8, J6 or P6 an LFO only widens the pulse: `s = clamp(lfo.amp + matrix, 0, 1)·(w + 1)/2`, with w the shape of the waveform brought to −1…+1 and without the delay of the LFO, which reaches only its other targets. So the width moves from `pw` to `pw + pwmDepth` and with `pw` 0 from the square towards `pwMax`, as in the originals (issue #90). In the other styles the width moves around `pw`. With an LFO waveform that only pushes upwards the width therefore moves from `pw` towards `pwMax` instead of around `pw`, and stays at `pwMax` where the sum is above 1. `xpw` is the cross-modulation term (R-E7), `mpw` the matrix term. `pwMax` comes from the style (R-E5). Pulse-width modulation depth is linear in its position in every style (D; the owner's two earlier plugins use a linear law here).
- **Band-limiting:** every step and slope discontinuity (sawtooth reset, pulse edges, triangle corners, sync resets of all waveforms) is band-limited, with the level of its waveform. The correction covers eight oversampled samples (D): its kernel is flat within 0.04 dB up to 20 kHz and 87 dB down wherever something would fold below 20 kHz at `fo` = 88.2 kHz. All alias components below 20 kHz are at least 90 dB below the loudest partial at `fs` = 48 kHz and OS = 2, with sync and cross-modulation as well (AC-N1.5). At `fs` = 44.1 kHz this holds up to 18 kHz, where the stop band of the decimator ends.
- **Start phase:** oscillators behave as free-running. When a note starts on a voice that was free, each oscillator phase is drawn from the voice's start-phase generator (R-E20), in the order Oscillator 1 to 3. When a note starts on a voice that is still sounding, the phases continue. The PS style differs (R-E5).

**R-E5 Oscillator styles.** Each oscillator has its own style (`osc{n}.style`), which sets these constants for that oscillator. Values are for v = 1; spread and drift scale linearly with v.

| Style | Spread σ (cents) | Drift (± cents) | τh (µs) | pwMax | Source of the choice |
| --- | --- | --- | --- | --- | --- |
| J8 | 1.5 | 1.0 | 0.4 | 0.992 | SN p.26, item 11: the narrowest pulse is 30 µs at C2 (262 Hz), 0.79 % of the cycle; computer-tuned VCOs (OM). Rest D |
| J6 | 0 | 0 | 0 | 0.95 | DCO: no drift, no spread (OM Juno-60). pwMax: SM p.24, items 9-1 and 9-2: 50 % and 95 % |
| P5 | 3.0 | 2.5 | 1.0 | 0.99 | OM: pulse width about 1–99 %. Rest D |
| OB | 5.0 | 3.0 | 1.0 | 0.99 | D |
| M12 | 0.7 | 0.5 | 0.2 | 0.98 | SM Xpander p.20: VCOs are tuned by the processor with interpolated correction. Values D |
| CS | 6.0 | 3.0 | 0.8 | 0.90 | OM p.19, 36: pulse width 50–90 %; one trimmed oscillator per voice and channel. Rest D |
| MM | 4.0 | 5.0 | 1.5 | 1.00 | OM: pulse width 0–100 %. Rest D |
| P6 | 2.5 | 2.0 | 0.6 | 1.00 | OM: at the top of the knob the pulse disappears. SM p.22 allows a voice about ±4 cents from C1 to C5. Rest D |
| PS | 3.0 | 2.0 | 0 | 0.95 | Divider oscillators (OM p.44). Values D |

- **Levels of the waveforms:** the sawtooth is the reference in every style. In M12 the pulse has the level 0.52 (−5.7 dB) and the triangle 1.58 (+4.0 dB), in OB the pulse 0.77 (−2.3 dB); all other levels are 1. The M12 levels follow from the voice schematic (SM Matrix-12 PDF p.4, sheet 3 of 4) and are about 36 mV for the sawtooth, 19 mV for the pulse and 56 mV for the triangle, peak to peak, across the 680 Ω at the input of the CEM3372:
  - Sawtooth: 8 V through 100 kΩ and 10 kΩ to ground, then 47 kΩ to ground and 3.3 kΩ in series.
  - Triangle: 4 V through 47 kΩ.
  - Pulse: the comparator (TL082 at ±12 V) through a diode and 360 kΩ. The schematic gives no voltage for it; 10 V behind the diode is an estimate and good for about ±0.5 dB. The resistance of the 4016 switches is left out (up to about 0.5 dB more for pulse and triangle).
  - The original has no sine; it keeps the level of the sawtooth (D).

  The OB level follows from the voice schematic (SM OB-Xa PDF p.44, sheet 1520C). The switch behind each CEM3340 (a 4053) passes either the sawtooth straight from the chip, 0 to 10 V, or the pulse through 7.5 kΩ and 10 kΩ to ground. At +15 V the pulse of the chip reaches about 13.7 V (one diode drop below the supply; the schematic gives no voltage), which makes 7.8 V behind the divider and 7.6 V with the mixer resistors (220 and 470 kΩ) as its load. The estimate is good for about ±0.2 dB. The original has no triangle and no sine at this point; both keep the level of the sawtooth (D).
- **Spread:** a fixed offset `σ·v·g` cents per voice and oscillator, g drawn once at `prepare` (R-E20).
- **Drift:** per voice and oscillator, a value that moves in straight segments of 2 s from its current value to a new target drawn uniformly in ± drift·v cents.
- With pwMax = 1.00 the pulse becomes a constant at `pw` = 1 and vanishes behind the DC blocker of R-E6. That is intended.
- **PS style (divider):** spread and drift are drawn per pitch class (12 values per layer), not per voice and oscillator, so all PS-style oscillators of one pitch class share one deviation. The layer keeps 12 master phases `M_k`, k = 0…11, in double precision, each advancing at the frequency of pitch class k in the octave of notes 120–131, computed from R-E3 without `bend`, `mod`, `uni`, `fine` and `beat`. `M_k` counts whole cycles and is not wrapped. When a note starts on a free voice, each oscillator's phase is set to `frac(M_k / 2^j)`, with k and j the pitch class and the number of octaves below notes 120–131 of the oscillator's unmodulated pitch rounded to a semitone. Octaves of the same pitch class therefore start phase-locked and stay locked as long as nothing modulates them differently (OM PS-3300: one set of twelve oscillators with dividers). In the voice mode Shared (R-E15) the start phase is drawn as in the other styles, because voices in phase on one key would be up to 12 dB louder than the same voices on several keys (D).
- **Mixed styles.** The three oscillators can have three different styles. The sub-oscillator is clocked by Oscillator 1's phase (R-E6) and therefore follows Oscillator 1's style in pitch stability. Sync resets Oscillator 2's phase at Oscillator 1's wraps whatever the two styles are; a PS-style Oscillator 2 gets its divider start phase and is then reset by the first wrap. Cross-modulation uses the source's waveforms without the levels of its style (R-E7), so the source's style plays no part; the style of the modulated oscillator sets the depth of the exponential modulation. The noise follows Oscillator 1's style (R-E6).
- **Style change while notes sound:** the constants change at the next control step. Phases are not touched. The PS start-phase rule applies to notes that start after the change.

**R-E6 Sub-oscillator, noise, mixer.**

- **Sub-oscillator:** a square wave (±1) that toggles at every wrap of Oscillator 1's phase for `sub.oct` = −1 and at every second wrap for −2, band-limited like the pulse. It is therefore phase-locked to Oscillator 1 in every style (OM Juno-60, Polysix).
- **Noise:** one generator per voice. White: uniform samples scaled to an RMS of 0.4 (D), one new value per host-rate sample, held for the oversampled samples in between. Pink: the same through a filter with a slope of −3 dB ± 0.5 dB per octave between 100 Hz and 10 kHz, scaled to an RMS of 0.4 (OM Memorymoog, SM OB-Xa printed p.1 and OM OB-Xa printed p.27: pink noise; others white). `noise.color` is a setting of its own that no style changes; it starts as White. Where Oscillator 1 has the style J6, the noise of both colours is multiplied by 1.74 (+4.8 dB, an RMS of 0.7): SM Juno-60 p.23, item 6 and Fig. 27, sets the noise at 10 to 4 V peak to peak, as much as the pulse (item 5-1). The mark in the drawing spans the dense part of the noise, and single peaks go beyond it. PolySub reads the dense part as the height that the noise keeps to for 99 % of the time (an estimate; the reading is good to 2 to 3 dB).
- **Mixer:** `x = Σ g_n·w_n + g_sub·sub + g_noise·noise`, each g the `GAIN` value of its level plus the matrix term of R-M2, clamped to 0…1. Then a one-pole DC blocker at 5 Hz. The mixer does not limit: three oscillators at full level reach ±3 with one waveform each, more with several, and drive the filter into saturation. The filter style MM is the exception.
- **Constant sum** (`osc.constantSum`, the owner's decision of 28 December 2026; off by default, so the levels add up): `Σ` is the sum of g_1, g_2 and g_3 of the oscillators that have a waveform on, each with its matrix term. If it is above 1, every g_n is divided by `Σ`. Several oscillators then drive the filter no harder than one at full level, and their balance stays. Sub-oscillator and noise keep their levels. The idea is the Source Mix of the Jupiter-8, which fades VCO-1 against VCO-2: from the circuit of the two levels (SN p.11, IC2; with 0.55 V for the diodes and 0.6 V for the transistors, an estimate) follow 64 % and 48 % at the centre and a sum between 0.9 and 1.2 over the whole slider. The other references add their oscillators up (OM Prophet-5 p.2-6; OM OB-Xa, two switches; OM Matrix-12, one volume each; OM Memorymoog, "Mixer") or mix behind the filters (CS-80, PS-3300).
- **Mixer of the filter style MM:** the sum of the oscillators and the sub-oscillator clips at ±1.35 behind the DC blocker, whatever styles the oscillators have; the noise is added behind the clipping. SM Memorymoog printed p.18: at high volume settings the TL072 U12A clips "for a desirable sounding distortion effect" (OM: mixer levels above about 5 overdrive the filter). The size follows from the schematic, sheet 1: a sawtooth of ±5 V through R29 100 kΩ and R127 200 kΩ gives ±10 V, and U12A ends at about ±13.5 V. It assumes a gain of 1 for the CEM3360 at full level (an estimate). The noise comes from the common analog board through R132 to a point behind U12A. The curve is straight up to 80 % of the limit and flat from 120 %, with a knee between them that is smooth up to its second derivative (D).
- **Clipping without aliasing** (D; mixer of MM and amplifier of MM in R-E10): both stages have no memory and run at `fo`, the mixer at 2·fo where the filter does (R-E1). An output sample is the mean of the curve over the straight line from the last input sample to the current one (three-point Gauss quadrature), which removes most of the overtones that would fold back. The mean takes 2 dB from 20 kHz at `fo` = 96 kHz; a one-pole filter `y = 1.5·m − 0.5·y(last)` gives them back within 0.4 dB. In front of the clipping of the mixer stands the same low-pass as in front of Core A (R-E9).

**R-E7 Sync and cross-modulation.**

- **Sync** (`osc.sync`): at every wrap of Oscillator 1, Oscillator 2's phase is set to the value it would have reached from 0 since the sub-sample instant of the wrap. The reset is band-limited (R-E4).
- **Cross-modulation.** Let `s` be the sum of the enabled waveforms of the source oscillator (`xmod.src`), taken before their levels of R-E5 and before its mixer level. Pitch, pulse width and filter take the course of `s` during the previous oversampled sample (below). One waveform therefore reaches the full scales below in every style. In the Matrix-12 the FM path branches off at the triangle output of VCO 2, in front of the resistors that set the levels (SM Xpander p.24; SM Matrix-12 PDF p.4). Let `q` = −1 if `xmod.invert` is on, else +1. `a_o = q · (xmod.oscAmt + matrix) · (e1 if xmod.contour is on, else 1)`; `a_e = q · xmod.envAmt`; `m = a_o·s + a_e·e1`.
  - `toOsc1`, `toOsc2`: `mod_n` gets `48·m` semitones. If the modulated oscillator has the style J8, the oscillator part is `72·q·√(xmod.oscAmt + matrix)·(e1 if contour)·s` instead of `48·a_o·s`; the sum under the root is clamped to 0…1. The root undoes the quadratic law of the knob, so the depth grows evenly with its position: 3 octaves at the centre and 6 at the top. SN Jupiter-8 p.26, item 10: with CROSS MOD at 5 a square wave of VCO-2 shifts VCO-1 by 3 octaves. The slider is linear (p.21, panel board C, VR6: 10 kB) and sets the control current of the X-MOD amplifier (a BA662, p.12), whose gain is proportional to it; the 6 octaves are derived from that. The envelope part keeps `48·a_e·e1`. With `xmod.lin` on, the oscillator part is linear instead: `f_n` is multiplied by `max(0, 1 + 4·a_o·s)` and only `48·a_e·e1` is added to `mod_n`.
  - *Modulation in continuous time* (D). `s` jumps between two samples. A pitch, a pulse width or a cutoff taken once per sample would move each jump to the next sample, by a different amount in each cycle, which is loud aliasing at large depths. So all three follow `s` in continuous time and without a band limit: straight lines between jumps whose instants are known.
    - Pitch: the phase advances by the mean of `f_n` over the whole sample, exactly for sawtooth, pulse and triangle and up to the third order for the sine. `f_n` is limited to 0.45·fo at every instant. A jump of `f_n` is a corner in the sawtooth and the triangle, and a corner and a jump of the curvature in the sine; these are band-limited like every other edge (R-E4).
    - Pulse width: the comparator's edges stand where phase and duty cycle meet inside the sample, or where a jump of the duty cycle makes it switch.
    - Cutoff: g = tan(π·fc/fo) is treated like a waveform. Its jumps, and its corners at the limits of fc, are band-limited with a kernel that does not overshoot (the B-spline of the sixth order), so that g stays positive.
  - An oscillator never modulates itself: if the destination is the source oscillator, only the envelope part applies.
  - `toPw1`, `toPw2`: `xpw = m`.
  - `toFlt`: the cutoff exponent of R-E9 gets `5·m` octaves.
  - Sources: OM Prophet-5 Poly-Mod (filter envelope and oscillator B to frequency A, pulse width A, filter); OM Memorymoog Voice Modulation (adds oscillator 2 destinations, contoured amount and invert); OM Jupiter-8 cross-modulation; OM Matrix-12 FM (linear, to VCO 1 or the filter); OM OB-Xa F-ENV (envelope to oscillator 2 pitch). Full scales are D, except the depth of J8.

**R-E8 High-pass filter.** Runs in each voice before the main filter at `fo`. The high-pass of the Juno-6/60 behind the amplifiers is a separate one (`hpf.j6Step`, R-E18).

- `fh = hpf.cutoff · 2^(Z + M_h)`, clamped to 5 Hz … 0.45·fo. Z is the complete modulation exponent of the main filter (everything in the bracket of R-E9) when `hpf.link` is on, else 0 (OM CS-80: the filter envelope and the keyboard move both filters). `M_h` is the matrix term HPF cutoff.
- 6 dB: a one-pole high-pass, `H = s/(1 + s)`, s = jf/fh (OM Jupiter-8, Juno-60: non-resonant high-pass).
- 12 dB: the high-pass output of a state-variable filter, `H = s²/(s² + s/Q + 1)`, `Q = 0.5·10^r`, r = `hpf.reso` (OM CS-80: resonant 12 dB high-pass; SM p.42: Q 0.5 to 5).
- With `hpf.mode` = 6 dB, `hpf.cutoff` at position 0 and `hpf.link` off, the block is bypassed.

**R-E9 Main filter.**

*Cutoff.*

```
fc = flt.cutoff · 2^( E + L + K + V + B + P + S + X + M )      clamped to 16 Hz … min(0.45·fo, 30 kHz)

E = flt.envAmt · e_sel + 5·m5·e_sel     e_sel = e1 or e2 (flt.envSrc); m5 = macro 5
L = D_flt · lfo1                        D_flt = depth of flt.lfoDepth in octaves (R-M3)
K = flt.keyTrack/100 · (nk − 60)/12
V = flt.velAmt · vel
B = bend.flt · bend
P = press.cutoff · pressure
S = 3·( kbd.brillLow·max(0, −d) + kbd.brillHigh·max(0, d) ),   d = clamp((nk − 60)/36, −1, 1)
X = 5·m of R-E7 when xmod.toFlt is on, else 0
M = matrix Cutoff (R-M2) + 3·m1 + v·cdev/1200        m1 = macro 1; cdev: R-E20
```

Resonance position: `r = clamp(flt.reso + matrix Resonance + 0.5·m2, 0, 1)`, m2 = macro 2.

*Cores.* There are three filter cores. x is the output of the high-pass filter. `ω = 2π·fc` for Cores B and C. For Core A `ω = 2π·fc·tune(k)`, with `tune(k) = 1` for k ≤ 4 and `tune(k) = 1 + A·δ/(1 + B·δ)`, δ = k − 4, above; A and B are in the table below. The saturation in the sections lowers the pitch of a self-oscillating cascade, by up to six semitones without this correction; with it the tone stays within 50 cents of fc (D, fitted to a simulation of the equations below; it stands for the calibration of the references, where the cutoff is tuned with the filter oscillating).

- **Core A, four-section cascade** with section outputs y1…y4 and the input node y0:
  - OTA form: `yi' = ω·Vs·tanh((y(i−1) − yi)/Vs)`. Ladder form: `yi' = ω·Vs·(tanh(y(i−1)/Vs) − tanh(yi/Vs))`.
  - `y0 = g_in·x − k·Vf·tanh(y4/Vf)`, `g_in = 1 + c·k`.
  - P5 and OB have slightly asymmetric cells: each tanh(z) in these equations is `tanh(z + b) − tanh(b)`, with b = 0.03 in the sections and −0.03 in the feedback (D, below).
  - Output `y = Σ a_i·y_i` with the mode's coefficients below.
  - Band limit (D): in front of every core x first passes an elliptic low-pass of the sixth order at `fo`: flat within 0.1 dB up to 20 kHz, 60 dB down from 28 kHz at `fo` = 96 kHz. The saturation turns everything it is fed into new overtones, and what lies above the hearing range would fold back into it. The low-pass stands in front of the feedback loop, so cutoff, resonance and self-oscillation are not affected.
  - Small-signal response, with `X = 1/(1 + s)`, s = jf/fc: `H = g_in · Σ a_i·X^i / (1 + k·X^4)`. It self-oscillates at fc when k ≥ 4.
  - Three sections (M12 only, in the modes LP1, LP3, HP1, HP2, HP3, Notch and Phase): the first section is out of the circuit, so `y1 = y0`, and the loop runs through sections 2 to 4: `y1 = g_in·x − k·Vf·tanh(y4/Vf)`, `yi' = ω·Vs·tanh((y(i−1) − yi)/Vs)` for i = 2, 3, 4, output `y = Σ a_i·y(i+1)` for i = 0…3, ω without `tune(k)`. Small-signal response: `H = g_in · Σ a_i·X^i / (1 + k·X^3)`. Source: SM Xpander p.26–27. Switch S1 (one cell of UX14) moves pin 4 of the CEM3372 from the 33 nF capacitor of the first section to 100 pF, which puts the corner of that section at 330 × fc: it passes its input on. The feedback inside the chip still comes from the fourth section, with the same sign and the same k. The loop now turns by 180° at 1.73·fc, where the three sections pass 1/8, so self-oscillation would need k = 8; k stays below 4.5 even with the largest voice variation, and these modes never self-oscillate. The resonance peak is low and lies above the cutoff. Its height over g_in and its place:

    | Mode | r = 0.5 | r = 1 |
    | --- | --- | --- |
    | LP1 | 0.7 dB at 1.15·fc | 5.0 dB at 1.40·fc |
    | HP1 | 2.4 dB at 1.30·fc | 8.0 dB at 1.43·fc |
    | HP2 | 0.5 dB at 1.39·fc | 6.3 dB at 1.44·fc |

    The 100 pF themselves are left out (D): their corner matters only for cutoffs below about 60 Hz.
- **Core B, two-pole state-variable:** `hp = x − bp/Q − (bp − Vs·tanh(bp/Vs)) − lp`, `bp' = ω·hp`, `lp' = ω·bp`. The bracket is 0 for small signals and adds damping above Vs, so the resonance peak is limited for loud inputs. (A saturated damping term in its place would take the damping away when it is needed: the filter would grow without limit.) Outputs: LP2 = lp, HP2 = hp, BP2 = bp/min(Q, 12), Notch = lp + hp. (The band-pass peaks at 0 dB up to Q = 12; above that, which only OB reaches, a further division would make it fade away, because the damping holds bp while Q grows.) It does not self-oscillate.
- **Core C, Sallen-Key low-pass:** `y1' = ω·(x + K·Vs·tanh((y1 − y2)/Vs) − y1)`, `y2' = ω·(y1 − y2)`, output y2. Small-signal: `H = 1/(s² + (2 − K)·s + 1)`.
- **Output stage** (P5 and OB, every mode, Cores A and B): the output of the core passes a curve that is nearly straight at first and then bends into the clipping level C = 3. With `z = y + 0.0028·y²/C`: z stays as it is for |z| ≤ 0.72·C; above that `|z| → 0.72·C + 0.56·C·(t − t³ + t⁴/2)` with `t = min(1, (|z| − 0.72·C)/(0.56·C))`, which reaches C at |z| = 1.28·C with a continuous slope and curvature. A one-pole high-pass at 5 Hz behind it removes the DC that the asymmetry makes out of a signal, so that neither a note start nor a moving cutoff shifts the output. The stage runs at `fo`, behind the feedback loop.
- White noise with an RMS of 10⁻⁵ from the voice's own generator (R-E20) is added to x in every core, so that a self-oscillating filter starts without an input signal.
- **Aliasing of Core A** (LP4, 48 kHz; for OB also LP2 through Core B): for one sawtooth at notes 60, 84 and 96 with the cutoff at 2 and 20 kHz and r = 0.3, every alias component below 20 kHz is at least 60 dB below the fundamental at OS = 2 and at least 85 dB at OS = 4. For three oscillators at full level with fc = 12 kHz and r = 0.65 the limits are 45 and 75 dB, both with the sawtooth alone and with sawtooth, pulse and triangle. These are the limits of the first releases. Since the filter runs at 2·fo, all these cases stay 95 dB below the loudest partial, and AC-N1.5 holds the filters to 90 dB.
- All cores are solved as zero-delay-feedback systems at `fo` (§14 gives the latitude for the solver). The stated small-signal responses hold for inputs of 0.01 peak within ±0.5 dB from 20 Hz to `fo`/24 and within ±1.5 dB up to `fo`/12 (4 and 8 kHz at `fo` = 96 kHz); above that the frequency warping of the discrete filter is accepted. Where the formula gives less than −50 dB, the result only has to be below −45 dB.

*Modes of Core A* (derived from the pole-mixing network of the Matrix-12, SM Xpander p.26–27: the output is a weighted sum of the input node and the four section outputs, which gives fifteen responses from one four-pole filter; the weights are D, computed from the transfer functions). The powers of X are those of the small-signal response: with three sections a0 weighs the input node and a1…a3 the outputs of sections 2 to 4:

| Mode | a0 | a1 | a2 | a3 | a4 | Scale | Response |
| --- | --- | --- | --- | --- | --- | --- | --- |
| LP1 | 0 | 1 | 0 | 0 | 0 | 1 | 6 dB low-pass |
| LP2 | 0 | 0 | 1 | 0 | 0 | 1 | 12 dB low-pass |
| LP3 | 0 | 0 | 0 | 1 | 0 | 1 | 18 dB low-pass |
| LP4 | 0 | 0 | 0 | 0 | 1 | 1 | 24 dB low-pass |
| HP1 | 1 | −1 | 0 | 0 | 0 | 1 | 6 dB high-pass |
| HP2 | 1 | −2 | 1 | 0 | 0 | 1 | 12 dB high-pass |
| HP3 | 1 | −3 | 3 | −1 | 0 | 1 | 18 dB high-pass |
| BP2 | 0 | 1 | −1 | 0 | 0 | 2 | 6/6 dB band-pass |
| BP4 | 0 | 0 | 1 | −2 | 1 | 4 | 12/12 dB band-pass |
| Notch | 1 | −2 | 2 | 0 | 0 | 1 | two-pole notch |
| Phase | 1 | −6 | 12 | −8 | 0 | 1 | three-pole all-pass |
| Phase, M12 | 1 | −3 | 6 | −4 | 0 | 1 | all-pass and dry signal in equal parts |
| HP2+LP1 | 0 | 1 | −2 | 1 | 0 | 2.6 | 12 dB high-pass with 6 dB low-pass |
| HP3+LP1 | 0 | 1 | −3 | 3 | −1 | 3.08 | 18 dB high-pass with 6 dB low-pass |
| Notch+LP1 | 0 | 1 | −2 | 2 | 0 | 1 | notch with 6 dB low-pass |
| Phase+LP1 | 0 | 1 | −6 | 12 | −8 | 1 | all-pass with 6 dB low-pass |
| Phase+LP1, M12 | 0 | 1 | −3 | 6 | −4 | 1 | all-pass and dry signal, with 6 dB low-pass |

The a_i are multiplied by Scale. The scales set the peak of the band-pass responses to 0 dB at k = 0.

*Phase modes of the M12.* The summing resistors RX81–RX84 are 100, 33.2, 16.5 and 24.9 kΩ (SM Xpander p.27), which gives the weights 1, −3, 6, −4 with signs from the buffers: half the all-pass plus half the dry signal, `s·(s² + 3)/(1 + s)³`. At k = 0 the response has a notch at √3·fc = 1.73·fc and falls by 6 dB per octave towards 0 Hz (−8.8 dB at fc/8, −3.5 dB at fc/4 with Phase), while the pure all-pass of the other styles leaves every level as it is. Resonance moves neither the notch nor the zero at 0 Hz. According to the function table on the same page switch S1 is open for Phase (FD = 1), so its loop has three sections, and closed for Phase+LP1 (FD = 0), which keeps four and oscillates at the top of the resonance.

*Filter styles.*

| Style | Core | Form | Vs | Vf | k(r) or Q(r), K(r) | c | Self-oscillation | Source of the choice |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J8 | A | OTA | 2.8 | 1.55 | k = 3.6·r | 0.13 | never | SM Jupiter-8: four OTA sections, taps at sections 2 and 4, no oscillation in normal use. Vs, Vf and c calculated from the circuit (below); k from the calibration of the resonance (below) |
| J6 | A | OTA | 3.0 | 1.6 | k = 4.35·r^1.5 | 0.31 | from r = 0.95 | OM Juno-60: resonance up to self-oscillation. Vs, Vf and c calculated from the circuit (below); k from the owner's VJN6 |
| P5 | A | OTA | 6.0 | 0.55 | k = 5.7·r | 0 | from r = 0.70 | OM Prophet-5: 4-pole low-pass that oscillates above about 7 on the knob. SM p.2-9: CEM3320. Distortion from its data sheet (below). Rest D |
| OB | A, or B for LP2, HP2, BP2, Notch | OTA | 6.0 (A), 2.0 (B) | 0.76 | A: k = 4.3·r. B: Q = 0.5·24^r·4^(r⁶), at most 48 | 0 | A: from r = 0.93. B: never | OM OB-Xa: 2-pole and 4-pole switch; resonance raises the level in 2-pole and lowers it in 4-pole. Distortion from the data sheet of the CEM3320 (below). SM printed p.18: resonance of the 2-pole filter trimmed to just below oscillation (below). Rest D |
| M12 | A | OTA | 1.5 | 1.5 | k = 4.06·r | 0.15 | from r = 0.985; never with three sections | OM Matrix-12 p.113: oscillates at resonance 63; 15 modes. SM Xpander p.21, 23: CEM3372; p.26–27: three sections in seven modes. Rest D |
| CS | B | — | 3.0 | — | Q = 0.5·10^r | — | never | OM CS-80: 12 dB low-pass with its own resonance. SM p.42: Q 0.5–5. Vs D |
| MM | A | Ladder | 2.0 | 3.7 | k = 5.0·r | 0 | from r = 0.80 | OM Memorymoog: 24 dB ladder, emphasis up to oscillation. Vs and Vf calculated from the circuit (below). Rest D |
| P6 | A | OTA | 1.1 | 0.9 | k = 5.4·r^1.2 | 0.10 | from r = 0.78 | OM Polysix: 24 dB low-pass, self-oscillating. SM: SSM2044. k: SM Polysix p. 21, KLM-366 items 2 and 3 (below). Rest D |
| PS | C | — | 0.6 | — | K = 1.85·r | — | never | OM PS-3300: 12 dB low-pass with PEAK. Schematics: one two-transistor Sallen-Key filter per key. K at the top: SN PS-3200 p.5, item 5-1 (below). Rest D |

*Saturation and bass compensation of J8 and J6.* Calculated from the schematics (SN Jupiter-8 p.12; SM Juno-6 p.9, where the values are easier to read than in the same circuit in SM Juno-60 p.9). 52 mV (twice the thermal voltage) stand for the point where the tanh of an amplifier with an undivided input bends.

- Sections: 68 kΩ from the output before and 68 kΩ from the own output to an input with 560 Ω to ground. That is a division by 123, so a section bends at 6.4 V.
- Feedback: 100 kΩ and 1.5 kΩ from the fourth output to the resonance amplifier, a division by 68, so it bends at 3.5 V.
- Vs and Vf are these voltages over the voltage of an oscillator at level 1 behind the filter: about 2.3 V in the Jupiter-8 and 2.15 V in the Juno (derived, an estimate). The Juno's is confirmed by its calibration: the pulse wave and the self-oscillation at full resonance are both set to 4 V peak to peak (SM Juno-60 p.23–24, items 5-1 and 8-1). With the constants above the self-oscillation peaks 0.6 dB below the pulse.
- c: a part of the input signal goes to the other input of the resonance amplifier. Its share against that of the fourth output, over the gain of the filter, is c. Juno: 47 kΩ/1.5 kΩ from in front of the 10 kΩ input resistor, `c = (1.5/48.5)/(1.5/101.5)·10/68 = 0.31`. Jupiter-8: 150 kΩ and 10 kΩ, then 100 kΩ/1.5 kΩ, beside the 150 kΩ input resistor, `c = 9.1/159.1·150/68 = 0.13`.

*Saturation of MM.* Calculated from the schematic (SM Memorymoog, sheet 1) with the same 52 mV. An oscillator at level 1 leaves the mixer with ±10 V (R-E6), which the values below refer to; the noted "40 mV p-p typical" at the input of the ladder is then a level of about 0.8.

- Ladder: R130 390 kΩ into R133 1 kΩ, a division by 391, so ±10 V become ±25.6 mV at Q11 and Vs = 52/25.6 = 2.0. The ladder itself is driven gently.
- Feedback: U20 takes the output of the ladder with a gain of 1 + 2·10/5.1 = 4.9, which makes ±126 mV. R147 and R148 (200 Ω) with R149 (51 Ω) divide it by 8.8 for the resonance amplifier U21, so Vf = 52·8.8/126 = 3.7. SM printed p.18: the signal is attenuated there because distortion is wanted in the final amplifier but not in the emphasis.
- Amplifier: U22 gets the ±126 mV undivided, so it bends at 52/126 = 0.41 (R-E10).

*Largest resonance of J8.* The service sets the resonance with a trimmer so that a pulse wave makes the filter ring as in a drawing: from 8 divisions at the edge down to 2 at the next edge (SN Jupiter-8 p.27, item 17). The drawing shows 8 to 9 cycles in between; read off a sketch, so an estimate within ±1. In the small-signal response the ringing falls by `exp(−2π·(1 − w)/w)` per cycle with `w = (k/4)^¼`, that is to a quarter in 7 cycles at k = 3.53, in 8.3 at 3.6 and in 9 at 3.63. At r = 1 the resonance peak is 11 dB above the input gain.

*Largest peak of PS.* The service notes of the PS-3200, which also hold for the PS-3300 (p.1), check the filter with a square wave, Cut off 5 and Peak 10. The drawings show four to five cycles of 5 kHz behind each edge until the line is flat (p.5, items 5-1 and 5-2). With `ζ = (2 − K)/2` the ringing of small signals falls by `exp(−2πζ/√(1 − ζ²))` per cycle: at K = 1.85 to a tenth in 4.9 cycles. A pulse of one oscillator at level 1 takes 4.0, because the saturation damps it. K = 1.82 would be 4 cycles and 1.88 would be 6 for small signals. That "flat" means a tenth of the first swing is a reading of the sketch, so K is an estimate. The course of K over r is D.

*Distortion of P5 and OB.* Both references use the CEM3320. The data sheet of the V3320, a clone of this chip, (p. 4) gives a clipping level of 12 V peak to peak (10 to 14 V) and, as typical (maximum) values:

| Condition | Data sheet | P5 | OB |
| --- | --- | --- | --- |
| Pass band, output 3 dB below clipping | 0.1 % (0.3 %), mostly second harmonic | 0.11 % | 0.11 %, two-pole 0.10 % |
| Band-reject, output 6 dB below clipping | 0.3 % (1 %), mostly second harmonic | 0.56 % | 0.56 %, two-pole 0.33 % |
| Self-oscillation | 0.5 % (1.5 %) | 0.36 % at r = 0.8, 0.74 % at r = 1 | 0.29 % at r = 1; two-pole at r = 1, driven to 6 dB below clipping by a sine at fc: 0.44 % |

(Pass band: sine of 220 Hz, fc = 4 kHz, r = 0. Band-reject: sine at fc, 12 or 6 dB down, r = 0. Self-oscillation: fc = 1 kHz.) The second harmonic is the strongest in all of them but one: the damping of Core B, which is symmetrical, leads near the cutoff of the two-pole filter.

- C = 3 is an estimate; the level at the filter cannot be read from the schematics. It is what three oscillators at full level reach with one waveform each (R-E6). Two oscillators at full level stay in the straight part up to 2.16, apart from the overshoot of the band limit at their edges. Three oscillators, several waveforms per oscillator and the resonance of the two-pole filter reach the bend.
- The bend begins as low as the 0.1 % at 3 dB below clipping permits. A sharper one would only add overtones that alias.
- Vs = 2·C and the asymmetry of 3 % are chosen to give the values of the table (D). Vf sets the level of the self-oscillation (D): with these values it peaks at 0.78 in P5 and 0.42 in OB.

*Largest resonance of the two-pole filter of OB.* The service turns the resonance trimmer T10 up, with the knob at full, until an oscillation of about 500 Hz is heard, and then "back just to the point at which the oscillation stops" (SM OB-Xa printed p.18, PDF p.20). So the filter rings for long at full resonance and never oscillates by itself. The manual gives no Q and no time of ringing, and the originals differ: since ECO 145 the factory selects a resistor of the resonance control for each unit, "to allow use of filter chips with a wider range of resonance characteristics in the two pole filter".

- Q = 48 at r = 1 is an estimate. It leaves a damping of 1/48, one hundredth of that at r = 0 (Q = 0.5), for the last touch of a trimmer that is set by ear. A small signal then rings for 21 cycles until it has fallen to a quarter, 42 ms at 500 Hz, and its peak at fc is 33.6 dB.
- The factor 4^(r⁶) acts on the top of the range only (D): compared with 0.5·24^r, which ends at Q = 12, the peak is 0.2 dB higher at r = 0.5, 1.4 dB at 0.7, 3.2 dB at 0.8, 6.4 dB at 0.9 and 12 dB at 1.
- The voice variation multiplies Q (R-E20). It stays positive, so no voice, cutoff or rate makes the filter oscillate.
- Vs = 2 stays. It is an estimate, but the table above supports it: with the filter near oscillation, the damping it adds gives the distortion that the data sheet has for the oscillating chip. For loud signals it holds the peak: one sawtooth at level 1 leaves the filter 1 dB louder at r = 1 than it would with Q = 12, only its ringing is longer.
- A resonance this narrow lifts everything at fc by up to 12 dB more than before, also what aliases there. One sawtooth at r = 1 stays below −94 dB all the same, up to fc = 16 kHz. With the cutoff modulated at audio rate to the full depth, note 60 stays below −96 dB, note 84 reaches −75 dB at OS = 2 and −85 dB at OS = 4.

*Resonance of P6.* The service manual sets the sawtooth to 1 V peak to peak and then, with 8.000 V on the resonance control, the self-oscillation of each voice to 300 ± 20 mV (SM Polysix p. 21, KLM-366 items 2 and 3). The control runs from 0 to 10 V and carries the note "8 V → OSC" (schematic of KLM-366, SM p. 6), so 8 V is r = 0.8. With Vs and Vf of the table the tone reaches 0.3 times the sawtooth's peak at k = 4.13, which with the exponent 1.2 gives k = 5.4·r^1.2. The exponent is an estimate. It fits the control: a fixed resistance into the chip's current input, which takes up the first half volt or so. Above r = 0.8 the tone rises to 0.50 (r = 0.85), 0.62 (0.9), 0.71 (0.95) and 0.79 (1) times the sawtooth. The manual asks for at least 300 mV at full resonance (item 4). With this much feedback two things keep the discrete filter clean and bounded (D, P6 only):

- The current of the first section is averaged over the straight line that its voltage takes from one sample to the next (three-point Gauss), instead of over the two ends. The overtones of its saturation then fold back far less onto the tone. Small signals pass as before.
- `fc·tune(k)` ends at 0.34·fo. With 2× oversampling at 48 kHz that is 32.6 kHz, so the filter opens as far as before.

*Tuning of the self-oscillation* (Core A, `tune(k)`):

| Styles | A | B |
| --- | --- | --- |
| J8, J6 | 0.281 | 0.26 |
| P5 | 0.011 | 0 |
| OB | 0.0188 | 0 |
| M12 | 0.851 | 2.49 |
| MM | 0.062 | 0.512 |
| P6 | 0.489 | 0.585 |

*Limits.* After the voice variation (R-E20) k is clamped to 3.95 for J8 and K to 1.95 for PS, so that "never" in the table above holds for every voice.

*Names of the modes* in the interface, in the host and in "Enter value…" (which also accepts the short labels):

| Label | Name |
| --- | --- |
| LP1, LP2, LP3, LP4 | Low-pass 6 dB/oct, Low-pass 12 dB/oct, Low-pass 18 dB/oct, Low-pass 24 dB/oct |
| HP1, HP2, HP3 | High-pass 6 dB/oct, High-pass 12 dB/oct, High-pass 18 dB/oct |
| BP2, BP4 | Band-pass 6 dB/oct per side, Band-pass 12 dB/oct per side |
| Notch | Notch |
| Phase | Phaser (all-pass) |
| HP2+LP1, HP3+LP1 | High-pass 12 + low-pass 6 dB/oct, High-pass 18 + low-pass 6 dB/oct |
| Notch+LP1 | Notch + low-pass 6 dB/oct |
| Phase+LP1 | Phaser + low-pass 6 dB/oct |

*Modes per style.* J8, J6, P5, M12, MM and P6 offer all fifteen modes through Core A, M12 seven of them with three sections; the other styles, whose references do not have these modes, always use four. OB offers all fifteen: LP2, HP2, BP2 and Notch through Core B, the other eleven through Core A. CS offers LP2, HP2, BP2 and Notch. PS offers LP2 only. The original modes, those of the references themselves, are: J8 LP2 and LP4; J6, P5, MM, P6 LP4; OB LP2 and LP4; M12 all; CS LP2; PS LP2.

When `flt.mode` holds a mode that the style does not offer, the parameter keeps its value and the engine uses the closest mode, the fallback: for CS, LP1/LP3/LP4/Phase+LP1 → LP2, HP1/HP3 → HP2, BP4/HP2+LP1/HP3+LP1 → BP2, Phase/Notch+LP1 → Notch; for PS, every mode → LP2. A change of the style never changes `flt.mode`, so the chosen mode is heard again as soon as a style offers it. How the modes are listed is in §5.3.

*Change of style or mode while notes sound.* If the core stays the same, constants and coefficients change at the next control step and the filter state is kept. While the first section is out of the circuit its state follows the input node, so that it is at rest when it comes back. If the core changes, each sounding voice fades its output to zero over 5 ms, switches to the new core with zeroed state, and fades back over 5 ms.

**R-E10 Amplifier and pan.**

```
voice = ( D(y) + 1.25·G(amp.sine)·sin1 ) · A · 0.25
D(y) = y      in the filter style MM: D(y) = 0.63·tanh(y/0.41)
A = contour · G(amp.level) · gv · trem · gk · gp · gm · gu · (1 + 0.035·v·ldev)
```

- **Overdrive of MM:** SM Memorymoog printed p.18: the filter drives the final amplifier of each voice, U22 (a 3080), into distortion for a "fat" sound, "severe enough to alter a triangle waveform into a sinewave at the output" with the levels up and the filter open. The 0.41 are derived in R-E9. The envelope sets the current of this amplifier (Q13 at pin 5) and not its input, so the overdrive depends on the filter output alone: a note keeps its distortion while it dies away. The tap for the resonance lies in front of it, so the resonance stays clean. The stage belongs to the filter style and works with oscillators and envelopes of every style; the sine that is added after the filter does not pass through it. The factor 0.63 keeps `MM Pure`, `Three makers` and `Moog ensemble` as loud as before, within 1 dB RMS (D). Quiet signals come out 3.7 dB louder than they enter, loud ones peak at 0.63 (one oscillator) with little growth beyond. How the stage avoids aliasing: R-E6.
- `sin1` is the sine of Oscillator 1 (`−cos(2πp)` of its phase), added after the filter whether or not `osc1.sine` is on (OM CS-80: sine added after the filter). G is the `GAIN` law. The factor 1.25 (+1.9 dB) holds in every style: with its sliders at 10 the CS-80 gives 1.00 V for the sine and 0.80 V for the square through the open filter, peak to peak (Adjustment Procedures p.15, VCA steps 1 and 2; PDF p.17).
- `contour` is max(0, e2) for `amp.envMode` = Env 2; an initial level below the base line is silence, not an inverted signal. For Gate it is 1 while the key is held and 0 otherwise, with linear ramps of 2 ms (OM Juno-60, Polysix).
- `gv = 1 − amp.velAmt·(1 − vel)`.
- `trem = 1 − D_amp·(1 − t1)/2`, D_amp the depth of `amp.lfoDepth` (R-M3), 0…1. t1 is lfo1; for a waveform that only pushes upwards (R-E12) it is the same shape brought back to −1…+1, before delay and level: `t1 = (2·wave/P − 1)·g·clamp(lfo.amp + matrix, 0, 1)`. So the tremolo lowers the level between 1 and `1 − D_amp` in every style and never raises it (D: none of the three synths concerned has an LFO on its amplifier).
- `gk = 10^(12·(kbd.levelLow·max(0, −d) + kbd.levelHigh·max(0, d))/20)`, d as in R-E9 (OM CS-80: keyboard control; OM PS-3300: keyboard volume balance).
- `gp = 1 − 0.75·press.level·(1 − pressure)` (OM CS-80: after-touch level).
- `gm = clamp(1 + matrix Amp level, 0, 2)`. `gu` is the unison factor (R-E15). `ldev`: R-E20.
- **Pan:** position `pp = clamp(amp.pan + amp.spread·sv + matrix Pan, −1, 1)`; for voice number j = 0…15, `sv = (+1 if j is odd, else −1) · (⌊j/2⌋ + 1)/8`. Left gain `cos((pp + 1)·π/4)`, right gain `sin((pp + 1)·π/4)`.
- A voice is **free** when its key is up, Envelope 2 is in its Release segment or was never started (for `amp.envMode` = Env 2) and its contour has been below 0.0005 for one control step. A short key press with a Delay or Freerun on Envelope 2 is therefore still heard.
- A free voice is not computed. When it becomes free, its envelope levels and its filter states are set to 0; oscillator phases, voice-scope LFO phases, drift and `nk` keep their last values and continue from there with the next note.

**R-E11 Envelopes.** Five per voice. Each has its own style (`env{n}.style`), a level e in 0…1 and the segments Delay, Attack, Decay, Sustain, Release.

*Times.* The envelope's style gives the time for a position x:

| Style | Attack T_A(x) | Decay T_D(x) and Release T_R(x) | Attack target t | Attack shape | Source of the choice |
| --- | --- | --- | --- | --- | --- |
| J8 | `EXP(0.001, 6)` s | `EXP(0.001, 12)` s | 1.5 | exponential | SN p.28, item 20: attack calibrated to 6 s at the top; exponential time control. Decay range and target from the owner's VSX-8. (The owner's manual p.30 rounds to 5 s and 10 s; the calibration value is used) |
| J6 | `POW(2; 0.001, 3)` s | `POW(2; 0.002, 12)` s | 1.5 | exponential | OM Juno-60: 1 ms–3 s, 2 ms–12 s. Law from the owner's VJN6. Target D |
| P5 | `0.001·30000^(x^0.73)` s | same | 1.3 | exponential | OM: about 1 ms to 30 s, about 0.5 s at knob centre. Target D |
| OB | `EXP(0.0017, 25)` s | `EXP(0.006, 85)` s | 1.3 | exponential | Calculated, the manual prints no times: 24 kΩ and 0.047 µF at the CEM3310 (SM PDF p.44) are a time constant of 1.13 ms, and the control voltage from 0 to about −250 mV (SM printed p.20) at 60 mV per factor of 10 (data sheet of the AS3310, a copy of the chip) makes it up to about 17 s. An attack with target 1.3 takes 1.47 time constants, a decay or release five. Part tolerances move the long end by 20 % or more. Target D |
| M12 | `EXP(0.001, 16)` s | `EXP(0.001, 90)` s | — | linear | OM Xpander p.30: attack 63 takes about 16 s, release 63 about 90 s to reach zero level. Decay like the release, shortest times and spacing D (the manual gives none). SM Xpander p.28: envelopes are computed by the voice processor |
| CS | `EXP(0.001, 1)` s | `EXP(0.01, 10)` s | 1.2 | exponential | OM p.53: attack 1 ms–1 s, decay and release 10 ms–10 s. Adjustment Procedures p.7 and 13, both envelopes: attack 4 ms at a control voltage of 8 V and 125 ms at 3 V, each ± 5 %; the law gives both if the control runs from 10 V (x = 0) to 0 V (x = 1). Target D |
| MM | `EXP(0.001, 10)` s | `EXP(0.002, 20)` s | 1.3 | exponential | OM: 1 ms–10 s, 2 ms–20 s. Target D |
| P6 | `EXP(0.001, 15)` s | `EXP(0.001, 15)` s | 1.3 | exponential | OM: 1 ms to more than 15 s. SM p.23, item 8: 15 to 25 s with the attack at 10. Target D |
| PS | `EXP(0.001, 5)` s | `EXP(0.005, 10)` s | 1.1 | exponential | D (uncertain; neither the manual nor the service notes of the PS-3200 give times for the envelopes of the keys). The reference has no release knob, only a switch Damped / Half damped / Release (OM p.10); the continuous release is an extension. The three switch positions correspond to release positions 0, 0.5 and the decay position |

Each time is then multiplied by `2^(−env.keyFollow·(nk − 60)/36)` (OM Jupiter-8, Memorymoog: keyboard follow), by `2^(0.05·v·tdev)` (R-E20), by its matrix factor (R-M2) and, for Envelopes 1 and 2, by the macro factors of R-E21. The result is clamped to 0.0005 s … T_max, with T_max = max(60 s, 2·T(1)) for the attack and for decay and release of the style (D). So no position is cut off, the longest time of a style can still be doubled, and 60 s stays the limit where a style ends at 30 s or less. Above it are only the decay and release of M12 with 180 s and of OB with 170 s. The delay time `env.delay` takes its matrix factor only.

*Shape.*

- **Attack, exponential:** `e' = (t − e)/τA`, `τA = T_A / ln(t/(t − 1))`; the segment ends when e reaches 1. From e = 0 it therefore takes exactly T_A. **Attack, linear:** `e' = 1/T_A`.
- **Decay:** `e' = (S − e)/τD`, `τD = T_D/5`, S = `env.sustain`. **Release:** `e' = −e/τR`, `τR = T_R/5` (D: a time is five time constants). "Until silent" in a manual is taken as this time: the level has then fallen to 0.7 % of its start (−43 dB). The voice becomes free later, when its contour falls below 0.0005: 1.52·T_R after a release from full level.
- **Delay:** the level holds its value for `env.delay`, then the attack starts. Its range of 10 s is that of the general envelope generator of the PS-3300 (SN PS-3200 p.8: 9 to 11 s).

*Start and end.*

- A **start** sets the segment to Delay. With `env.reset` on, the level is set to 0 at the start (OM Memorymoog: return to zero; OM Matrix-12: RESET); otherwise the attack continues from the current level.
- `env.trig` = Multi: every note start on the voice is a start. Single: a note start is a start only if the voice was free, or if no other key of the layer was held when the note started (OM Matrix-12, Memorymoog: single and multiple triggering). LFO n: starts happen at every phase wrap of that LFO instead of at note starts; with `env.gated` on only while the voice's key is held (OM Matrix-12: LFOTRIG, GATED). Envelope 2 is always treated as gated while it is the amplifier contour, so that every note ends (D).
- `env.mode` = Normal: key-up moves to Release from any segment. Freerun: a key-up during Delay, Attack or Decay is remembered; the envelope continues to the end of Decay, which is T_D after its start, and only then moves to Release (OM Matrix-12: FREERUN; OM Memorymoog: unconditional contour). DADR: there is no Sustain segment; T_D after the start of Decay the envelope moves to Release even if the key is held; a key-up before that moves to Release at once (OM Matrix-12: DADR).

*Output.* `e_n = A_n·(e·(1 + I) − I)`, with `A_n = clamp(env.amp + matrix, 0, 1)` and I = `env.init`. With I = 0 this is the plain envelope. With I > 0 the envelope starts and ends below the base line and crosses zero on the way (OM CS-80: initial level and attack level of the filter envelope).

*Style change while notes sound.* Times are recomputed from the unchanged positions at the next control step; levels and segments continue.

**R-E12 LFOs and vibrato.**

- **Rate and delay time** come from the LFO's style (`lfo{n}.style`) for the positions x of `lfo.rate` and `lfo.delay`:

  | Style | Rate f0(x) | Delay Td(x) | Source of the choice |
  | --- | --- | --- | --- |
  | J8 | `30·2^(−9.8·(1 − x))` Hz (0.034–30 Hz) | `POW(2; 0, 4)` s | SN p.29, item 21: 30 Hz at the top (three cycles in 100 ms), delay 4 s at the top until the LFO begins to be heard. 9.8 octaves: SN, as analysed for the owner's VSX-8. Delay law D. (The owner's manual p.30 gives 0.05–40 Hz; the calibration value is used) |
  | J6 | `EXP(0.3, 20)` Hz | `POW(2; 0, 2)` s | OM Juno-60: 0.3–20 Hz, delay 0–2 s; SM Juno-60 p.24, item 7-4: 2 s until the LFO begins to reappear. (SM p.23, item 7-1 sets the top to 45 ms, 22 Hz; the value of the owner's manual is used.) Laws from the owner's VJN6 |
  | P5 | `EXP(0.04, 20)` Hz | `POW(2; 0, 5)` s | OM: 0.04–20 Hz. The reference has no delay; range D |
  | OB | `EXP(0.1, 20)` Hz | `POW(2; 0, 5)` s | OM: 0.1–20 Hz. Delay D |
  | M12 | `EXP(1/30, 25)` Hz | `POW(2; 0, 5)` s | OM Xpander p.32: one cycle in 30 s at speed 0, about 25 Hz at 63. The spacing between them and the delay are D |
  | CS | `EXP(0.2, 200)` Hz | `POW(2; 0, 5)` s | Adjustment Procedures p.17 (PDF p.19), pulse width modulator: one cycle in 150 ms at the centre and 5 ms at the top, so 6.7 and 200 Hz; the lower end is derived from them (0.22 Hz, rounded). Includes the sub-oscillator, 0.7–60 Hz (OM p.53). Delay D |
  | MM | `EXP(0.1, 100)` Hz | `POW(2; 0, 5)` s | OM: 0.1–100 Hz; SM printed p.46, step XI: one cycle in 10.0 s and in 10 ms. Delay D |
  | P6 | `EXP(0.033, 50)` Hz | `POW(2; 0, 8)` s | OM Polysix: modulation generator range and delay up to about 8 s; SM p.21, MG adjustment: 20 ms ± 10 % per cycle at the top, 10 to 40 s at 0; with the delay at 10 the waveform appears 8 to 12 s after the key |
  | PS | `EXP(0.1, 200)` Hz | `POW(2; 0, 5)` s | OM PS-3300, section 1-7: MG-1 runs from 0.1 Hz to 1 kHz (MG-2 0.3–10 Hz); PolySub stops at 200 Hz, the limit of every LFO (the owner's decision). SN PS-3200 p.6, item 8-1: 0.1 Hz or less, 100 Hz or more. Delay D |

  `f = f0 · 2^(4·matrix)`, clamped to 0.01…200 Hz. In Layer scope, matrix contributions to the rate and the sampled source of the Sample waveform take voice sources from the voice of the layer that started last (0 before the first note). With `lfo.sync` on, the LFO runs one cycle per note value of `lfo.div` at the current tempo (R-A2), and style and matrix do not affect the rate. A style change while notes sound changes rate and delay time at the next control step; the phase continues.
- **Waveforms** over the phase φ ∈ [0, 1), output −1…+1 except in the styles of the next table: Triangle `4φ` for φ < 0.25, `2 − 4φ` for φ < 0.75, else `4φ − 4`; Sine `sin(2πφ)`; Saw up `2φ − 1`; Saw down `1 − 2φ`; Square +1 for φ < 0.5, else −1; Random: a new uniform value in −1…+1 at every phase wrap, held; Noise: a new uniform value at every control step; Sample: at every phase wrap the value of `lfo.sampleSrc`, divided by P if that source is an LFO with P > 1 (next table), clamped to −1…+1, held (OM Matrix-12 p.132–138; OM Jupiter-8, OB-Xa, Memorymoog, CS-80 for the single shapes).
- **Jumps and corners between control steps (D):** the jumps of Saw up, Saw down and Square and the corners of Triangle are spread over the control step on each side of them: there the value is the average of the waveform over these two steps, weighted with a triangle. So they keep their exact time, and fast LFOs alias less (AC-E12.8): at 200 Hz a cycle has only 13.8 to 15.6 control steps. The start of a phase set by Retrigger is not smoothed. Random, Noise and Sample change with the control step.
- **Waveforms that only push upwards:** in the styles P5, OB and MM Saw up, Saw down and Square start at 0 and rise to P, `wave = P·(1 + s)/2` with s the value above: Saw up `P·φ`, Saw down `P·(1 − φ)`, Square P for φ < 0.5, else 0. Triangle and Sine swing between −1 and +1 as in every style, so a square on the pitch trills between the played note and a higher one. Random, Noise and Sample keep −1…+1 (MM: the sample-and-hold signal is drawn with −2.5 to +2.5 V; OB samples a noise without offset).

  | Style | P | Source |
  | --- | --- | --- |
  | P5 | 2 | SM p.3-14, drawing SD334: the CEM 3340 gives a sawtooth of 0 to +10 V through 160 kΩ; its triangle (0 to +5 V) is shifted and doubled to ±5 V and goes through 160 kΩ as well. The square goes through 200 kΩ and is within about 10 % of the same size (derived from the usual output voltages of the CEM 3340). The falling sawtooth is not on the reference and has the size of the rising one |
  | OB | 1 | Square: SM sheets 1517C (2 of 3) and 1516C (4 of 4): diodes D8 and D1 cut off the negative half. It is about 3.9 V against ±3 V of the triangle, but both drive the transconductance amplifier behind them into its limit, where they end at nearly the same height (derived: 3 %). Sawtooth: sheet 1521C, the LFO of the modulation lever: from 0 to about the peak of its triangle (derived). The falling sawtooth is not on the reference |
  | MM | 2 | Common analog schematic, sheet 2, U23 and U24: triangle −2.5 to +2.5 V, both sawtooths and the square 0 to +5 V, all through 100 kΩ |

  Values above 1 are kept on the way to pitch, cutoff and pulse width, in the matrix and in the lag processor; the destinations have their own limits (R-M2). Where a listener needs a fixed range the whole shape is scaled into it: the tremolo (R-E10), the tracking generators (R-E13) and the Sample waveform.
- **Lag** (`lfo.lag`): the waveform passes a one-pole low-pass with τ = 0.1/f.
- **Scope:** Voice: every voice has its own phase and delay; at `prepare` the phase of voice j is j/16. Layer: one phase and one delay for all voices of the layer; phase 0 at `prepare`; it runs whether or not voices sound.
- **Retrigger:** Off: the phase runs freely. Single: the phase is set to `lfo.phase` when a note starts while no other key of the layer is held (Layer scope) or when a note starts on a free voice (Voice scope). Multi: at every note start of the layer or the voice.
- **Delay:** `g = clamp((t − Ts)/Tf, 0, 1)`, t the time since the last delay start, Ts the silent part and Tf the fade-in, both from Td of the table above; g = 1 for Td = 0 and, in either scope, before the first delay start.

  | Style | Silent Ts | Fade-in Tf | Td means | Source of the choice |
  | --- | --- | --- | --- | --- |
  | J8 | Td | Td | the silent part | Ts: SM p.29, item 21. Tf estimate from the circuit (SM p.11): a ramp at nearly constant speed starts at about −14 V, opens the LFO from +0.6 V on and ends at about +13 V |
  | J6 | Td | 0.5·Td | the silent part | Ts: SM Juno-60 p.24, item 7-4, fig. 31. Tf estimate from the waveform noted in the schematic (SM p.5, TP20): −12 V to +1 V in 2 s, +7 V after 3 s. The same ramp gives both parts, so their ratio stays at shorter times (derived) |
  | P6 | Td | min(0.15 s, Td) | the silent part | Ts: SM Polysix, MG adjustment. Tf estimate from the circuit (SM, KLM-367): a comparator ends the silence, then 2.2 µF charge through 22 kΩ (τ = 48 ms, taken three times), whatever the delay time is |
  | others | 0.25·Td | 0.75·Td | the time until full depth | D |

  The value text says which of the two is shown (R-U4). A delay start is a note start under the Single condition above, whatever `lfo.retrig` says (OM Juno-60, Jupiter-8, Polysix: delay restarts with the first key).
- **Output:** `lfo_n = wave · g · clamp(lfo.amp + matrix, 0, 1)`.
- **Vibrato LFO:** one per layer, free-running, rate `vib.rate`, waveforms Sine, Triangle, Square and Random as above; its value is `vib`. Depth in cents: `vibCents = c(vib.depth) + rise·( c(vib.wheel)·wheel + c(vib.press)·pressure )`, c the depth law with `vib.curve` and full scale 1200 cents (R-M3). `rise` runs linearly from 0 to 1 in `vib.rise` from the moment wheel or pressure leaves 0, and returns to 0 when both are 0 (OM Jupiter-8: LFO modulation with rise time; OM OB-Xa: performance LFO on the lever; OM Matrix-12: vibrato LFO; OM CS-80: after-touch to the sub-oscillator depth).

**R-E13 Ramps, tracking generators, lag.**

- **Ramp** (four per voice): the value rises linearly from 0 to 1 in `ramp.time` after its trigger and stays at 1. Triggers follow the Single, Multi and LFO rules of R-E11, including `gated` (OM Matrix-12 p.139–141).
- **Tracking generator** (three per voice): the input source value s is mapped to u: u = s for sources with the range 0…1, u = (s + 1)/2 for sources with the range −1…+1, u = s/P for an LFO whose waveform only pushes upwards (R-E12), except the envelopes, which use u = clamp(s, 0, 1) so that a plain envelope sweeps all five points. A Lag source uses the rule of its own input. The output is the straight-line interpolation through (0, p1), (0.25, p2), (0.5, p3), (0.75, p4), (1, p5), range 0…1 (OM Matrix-12 p.122–127).
- **Lag** (one per voice): follows the value of `lag.src`. With `T_L = 0.001·30000^(clamp(lag.rate + matrix, 0, 1))` s: Linear: the output moves toward the input at 1/T_L per second; Exponential: one-pole low-pass with τ = T_L/3; Equal time: each input change of more than 0.001 starts a straight segment that reaches the new value after T_L. With `lag.legato` on, the output jumps to the input at every note start under the Single condition of R-E11 (OM Matrix-12 p.117–122).

**R-E14 Order of evaluation.** At each control step, per voice: glide, then lag, ramps, LFOs, envelopes, tracking generators. Every matrix sum and every panel modulation uses the source values of the previous control step, so the result does not depend on the order of the slots. Matrix sums are formed in double precision.

**R-E15 Voices.** Per layer; `voice.count` voices are available, numbered 0 upward.

- **Poly, note start:** Rotate: take the free voice that has been free for the longest time. Reassign: if a voice, free or releasing, last played this note, take it; otherwise as Rotate. Reset: take the free voice with the lowest number (OM Matrix-12: ROTATE, REASSIGN, RESET; OM Memorymoog: cyclic, cyclic with memory, reset).
- **No free voice:** take the releasing voice with the lowest contour; if none is releasing, the voice whose note started first. The voice is not faded: its envelopes continue from their levels under the start rules of R-E11, its filter state stays, its pitch moves to the new note under R-E16.
- **Same note again:** a note start for a note that a voice of this layer still holds restarts that voice.
- **Damp** (`voice.damp`): when a note starts while no other key of the layer is held, every releasing voice of the layer gets T_R = 20 ms for its Envelope 2 (OM Jupiter-8: POLY 2; OM CS-80: sustain mode II).
- **Solo:** one voice, number 0. The layer keeps the list of held keys; the sounding key is the last pressed, the lowest or the highest (`voice.priority`). When the sounding key is released and others are held, the pitch moves to the next one by priority. With `voice.legato` off every change of the sounding key is a note start; with it on, a change while another key is held moves the pitch without a note start (OM Jupiter-8: SOLO; OM Memorymoog: MONO with priorities and single or multiple triggering).
- **Unison:** like Solo, but U = min(`voice.uniVoices`, `voice.count`) voices play the key. Voice i = 0…U−1 gets `uni = voice.uniDetune·(2i/(U − 1) − 1)` cents (0 for U = 1) and `gu = 1/√U`. In Poly and Solo, uni = 0 and gu = 1 (OM Jupiter-8, Prophet-5, OB-Xa, Polysix: UNISON; OM Memorymoog: 1 to 6 voices).
- **Shared:** the polyphonic unison of the Jupiter-8. All N = `voice.count` voices play whatever number of keys is held (OM Jupiter-8 p.12, UNISON: "dividing to four each for two keys, and so on until eight notes are played with one synthesizer each").
  - With K keys held, in the order in which they were pressed, the first min(K, N) keys sound. Each gets ⌊N/K⌋ voices, and the first N mod K keys get one more: 8 voices and three keys are 3, 3 and 2 (D: the manual does not say who gets the spare ones). A key beyond N is silent until one of the others is released (first note priority, same page).
  - Voices are shared out at every key press. A key keeps voices it already has, and these go on sounding without a note start; voices that change to another key, or that were free or releasing, are started for it as under "No free voice". All voices of the pressed key are started.
  - Releasing a key releases its voices; the other keys keep theirs, and nothing is shared out before the next key press (D). Only when a held key has no voice yet, the voices are shared out at the release, so that this key sounds.
  - A key pressed again while the pedal holds it keeps its place in the order. Of the notes of the arpeggiator only the latest counts as held, so each step has all N voices also at a gate of 100 %.
  - The m voices of one key are spread like those of Unison: voice i = 0…m−1 of the key gets `uni = voice.uniDetune·(2i/(m − 1) − 1)` cents (0 for m = 1). Every voice has `gu = 1/√N`, however many keys are held. As all voices sound, releasing ones included, the total level is that of one note in Poly and stays the same for any number of keys ("the total output level will remain the same", same page); after a release it falls with the voices that fade, until the next key press.
  - `voice.assign`, `voice.priority`, `voice.legato`, `voice.uniVoices`, `voice.damp` and `voice.chord` have no effect in Shared. Note starts with other keys held count as such for `env.trig` = Single and for the glide mode Legato.
- **Chord** (`voice.chord` on): in Poly every key starts one voice per offset of the layer's chord (§4.4), at key + offset; an offset that leads outside 0…127 is skipped, and releasing the key releases all voices it started. In Unison the U voices are dealt to the chord offsets in turn (voice i plays offset i mod the number of offsets). In Solo and Shared the chord is ignored (OM Polysix, OB-Xa, Memorymoog: chord memory).
- **Hold:** while the sustain pedal (R-C4) or the Hold button is on, key-ups are deferred until it goes off.
- Notes outside 0…127 after `layer.transpose` are ignored together with their key-up.

**R-E16 Glide.** `nk` follows the voice's target note.

- Off: nk jumps. On: every note start glides from the voice's previous nk. Legato: only note starts that happen while another key of the layer is held glide. The first note of a voice after `prepare` never glides. In Poly each voice glides from its own last note (OM Jupiter-8, OB-Xa: polyphonic portamento).
- With T = `glide.time`: Linear: nk moves at 12/T semitones per second (OM Memorymoog, OB-Xa). Exponential: one-pole low-pass with τ = T/3 (SM Jupiter-8: lag circuit). Equal time: a straight line that reaches the target after T whatever the interval (OM Matrix-12: EQUAL TIME).
- `glide.gliss` on: the value used for pitch and key tracking is nk rounded to the nearest semitone (OM OB-Xa: quantised portamento; OM CS-80: glissando; OM Matrix-12: LAG with KEYBD).

**R-E17 Key modes and layers.**

- Single: notes go to layer A; layer B is silent and not computed. Layer: every note goes to both. Split: notes ≥ `p.split` go to A, lower notes to B (OM Jupiter-8: WHOLE, DUAL, SPLIT; OM OB-Xa: SPLIT, DOUBLE).
- A layer also takes a note only if `layer.channel` is All or equals the note's MIDI channel (OM Matrix-12: zones with their own channel).
- Balance b = `p.balance`: `gA = min(1, 1 + b)`, `gB = min(1, 1 − b)`. In Single both are 1.

**R-E18 Layer effects.** At `fs`, the first two at `fo` (R-E1), on the stereo sum of the layer's voices, in the fixed order Juno high-pass, ring modulator, resonators, effect slot 1, effect slot 2, delay. A block that is off is bypassed and costs no processing. Switching the ring modulator or the resonators on or off crossfades between input and output over 5 ms.

- **Juno high-pass** (`hpf.j6Step`; SM Juno-60 p. 11, chorus board: one high-pass for all voices, behind their amplifiers and in front of the chorus): per channel a one-pole high-pass, `H = s/(1 + s)`, s = jf/fh. The switch IC5 puts one of three capacitors, or none, in front of R66 = 470 kΩ to ground and R69 = 33 kΩ into the next amplifier, so R = 30.8 kΩ and `fh = 1/(2πRC)`:

  | Step | 0 | 1 | 2 | 3 |
  | --- | --- | --- | --- | --- |
  | Capacitor | none | C29, 22 nF | C28, 10 nF | C27, 4.7 nF |
  | fh | flat | 235 Hz | 516 Hz | 1.10 kHz |

  Step 0 is a plain wire in the original as well (its coupling capacitors of 10 µF reach down to 1 Hz), so it is the off position: the block is bypassed. A change while something sounds takes up to 20 ms: from and to step 0 the filter fades in and out, between the other steps its cutoff glides. All styles does not change it.
- **Ring modulator** (`ring.on`; OM CS-80 p.17, 53: ring modulator on the summed signal with SPEED, MODULATION and an attack/decay envelope on the speed): `out = x·((1 − d) + d·sin(2π·θ))`, d = `ring.depth`, θ' = `ring.speed · 2^(ring.envDepth·ar)`. `ar` rises linearly from its current value to 1 in `ring.attack`, then falls with `ar' = −ar/(ring.decay/5)`; it starts when a note starts while no other key of the layer is held. The speed of the CS-80 is 6.7 Hz at the centre and 200 Hz at the top, its attack is 31 ms at the centre (Adjustment Procedures p.19; PDF p.21). From these values follow about 0.2 to 200 Hz and 1 ms to 1 s (derived). PolySub includes both ranges; what lies above them, the depth of the envelope and the range of its decay are D.
- **Resonators** (`res.on`; OM PS-3300: three band-pass resonators per unit, modulated by a triangle generator; circuit: PS-3100/3300 Schematics, PDF p.2 "Resonators 1/2"): per channel, a two-pole high-pass in front (`hp`: f₀ = 47.75 Hz, Q = 0.337, so real poles at 18.5 and 123 Hz: −3 dB at 126 Hz, −9.4 dB at 48 Hz; Sallen-Key with C101 = C102 = 33 nF, R102 = 150 kΩ, R103 = 68 kΩ), then three band-pass filters (state-variable, Q = 5, peak gain 1) in parallel at `f_i = res.f{i} · 2^(±res.depth·tri)`, tri a triangle LFO (−1…+1) at `res.rate`, with the sign + for resonators 1 and 3 and − for resonator 2. `out = (1 − mix)·hp(x) + 1.31·mix·(bp1 + bp2 + bp3)`, the filters fed with `hp(x)`: both ends of the original's INTENSITY pot (RES OUT 1 and 2) lie behind the high-pass, so it works at every `res.mix` while the resonators are on. Q = ½·√(C105/C108) = 5, and each band has the gain 50 (C105/(2·C108)) behind a divider of 27 Ω to 1,027 Ω: 1.31. The sign pattern is D.
- **Effect slots 1 and 2** (`fx{k}.type`). The two slots are identical and run in series; the same effect can be chosen in both. s = `fx{k}.speed`, d = `fx{k}.depth`. Every wet path is a delay line with at least linear interpolation, between the low-passes of its effect (table of the filters below). `m` is the mono sum (L + R)/2 of the slot's input. `out = (1 − fx.mix)·x + fx.mix·y`, y as below.

| Effect | Modulation | Delay | Output y | Source of the choice |
| --- | --- | --- | --- | --- |
| J6 Chorus I | triangle, `0.513·4^(s − 0.5)` Hz | L: `3.3 + 3.8·d·tri` ms, R: `3.3 − 3.8·d·tri` ms, floor 0.5 ms | `yL = x_L + 1.12·wet_L`, `yR = x_R + 1.12·wet_R`, both wet paths fed with m | OM Juno-60: chorus I. Values from the owner's VJN6 |
| J6 Chorus II | triangle, `0.863·4^(s − 0.5)` Hz | as Chorus I | as Chorus I | as above |
| J6 Chorus I+II | sine, `9.5·4^(s − 0.5)` Hz | L: `3.3 + 0.4·d·sin` ms, R: `3.3 − 0.4·d·sin` ms with `fx{k}.j6Motion` Opposite, the same as L with Together | as Chorus I | as above; direction see below |
| P6 Chorus | triangle, `EXP(0.2, 8)` Hz over s | `3.8 + 1.8·d·tri` ms, one line fed with m | `yL = x_L + 0.5·wet`, `yR = x_R − 0.5·wet` | SM Polysix p. 24, check 10: clock periods, see below; fig. 8 there: dry and delayed signal 2 : 1 (effects board KLM-368, PDF p. 9; R100, R91). Speed range, triangle in ms and stereo D |
| P6 Phase | triangle, `EXP(0.1, 10)` Hz | `1 + 1.6·d·tri` ms, floor 0.2 ms, one line fed with m, no feedback | `yL = x_L + wet`, `yR = x_R + wet` | same pages: checks 7 and 8; fig. 8: 1 : 1 (R99, R102); KLM-368 has no path from the output of the line back to its input. Speed range, triangle in ms and exact delays D |
| P6 Ensemble | three phases i at 0°, 120°, 240°; slow sine `f = EXP(0.028, 1.2)` Hz and fast sine `20.7·f` Hz | line i: `5 + 2·d·(1.5·sin_slow,i + 0.125·sin_fast,i)` ms, each fed with m | no dry signal: `yL = 1.14·(w1 + 0.5·w2)`, `yR = 1.14·(w3 + 0.5·w2)` | SM Polysix, effects board KLM-368 (PDF p. 9; R85–R87, 100 kΩ each) and fig. 8 (p. 24): three delayed signals 1 : 1 : 1 without the dry one. Rates below. Centre and overall depth of the delay, stereo and level D |
| CS Chorus | two sines A and B in the ratio 8.93 : 1, `fA = EXP(0.1, 2)` Hz, c = 0.7·d | tap 1: `t = 2.5·(1 + (B − A)·c/7)` ms, tap 2: `2t`, one line fed with m | `yL = 0.8·(x_L + 1.4·w1·(1 + c·A) + 1.25·w2·(1 + c·B))`, `yR = 0.8·(x_R + 1.4·w1·(1 − c·B) + 1.25·w2·(1 − c·A))` | SM CS-80 pp. 55–58, boards OE1 and OE2, and Adjustment Procedures p. 21. OM CS-80 p.17, 43: the same circuit as the tremolo, "very slow". What is confirmed, derived and estimated: see below |
| CS Tremolo | as CS Chorus, `fA = EXP(0.75, 17.86)` Hz, c = 0.54·d | as CS Chorus | as CS Chorus, with 0.37 instead of 0.8 | as above; OM CS-80 p.17: "moderate to fast" |

  P6 Chorus and P6 Phase: the delay chip (MN3004) has 512 stages and moves two of them per clock period, so its delay is 256 periods. The service manual checks the clock at the lowest speed. Chorus: shortest period 8–12 µs, longest 16–22 µs, so 2.0–3.1 ms and 4.1–5.6 ms; depth 1 sweeps the outer limits, 2 to 5.6 ms. Phase: 1.5–3 µs and 8–12 µs, so 0.4–0.8 ms and 2.0–3.1 ms; depth 1 sweeps 0.2 to 2.6 ms. The original has no depth control for these two, only the speed. On the board the delayed signal reaches the mixer of the phaser through 75 kΩ (R102) and that of the chorus through 150 kΩ (R91), the dry one through 100 kΩ in both (R99, R100), each mixer amplifier with 100 kΩ (R101, R98). So the dry signal is equally loud in both effects, and as fig. 8 shows 1 : 1 for the phaser, the delay path has a gain of 0.75 and the chorus gets half of the dry level. Both parts have the same sign there. The original is mono; PolySub's chorus in stereo subtracts the delayed signal on the right, so (yL + yR)/2 holds only the dry one.

  P6 Ensemble: the original has two fixed LFOs, each a ring of three inverters whose stages carry R and C in their feedback (KLM-368: R206–R208 10 MΩ with C88–C90 0.15 µF; R200, R202, R204 3.3 MΩ with C85–C87 0.022 µF). Such a ring swings at `√3/(2π·R·C)`, which gives 0.184 and 3.80 Hz, a ratio of 20.7. These rates are calculated from the parts, not measured. They are the centre of the Speed knob (0.183 and 3.79 Hz); its upper end is that of 1.1.0. The fast LFO moves the delay by 1/12 of the slow one, because it reaches the clock of each line through 1.2 MΩ (R221–R223) and the slow one through 100 kΩ (R218–R220; same page). The original is mono; PolySub in stereo puts line 1 on the left, line 3 on the right and line 2 in the middle, so that (yL + yR)/2 holds the three in equal parts. The factor 1.14 keeps the loudness of 1.1.0, which had the dry signal in it. Because nothing covers the images of the interpolation any more, these three lines are read with six points (Lagrange).

  *Mono output of the P6 effects.* The output of the original is mono, with every effect (SM Polysix, KLM-368, PDF p. 9: each of the three mixer amplifiers has one output, and one signal leaves the board). `fx{k}.p6Output` chooses per slot; Stereo, the table above, is the default. With Mono the slot takes `x = m` on both sides, for the dry part of `fx.mix` too, and y is that of the original:

  | Effect | y on both sides with Mono |
  | --- | --- |
  | P6 Chorus | `m + 0.5·wet` |
  | P6 Phase | `m + wet` |
  | P6 Ensemble | `1.14·(w1 + w2 + w3)/2` |

  So left and right are the same at every `fx.mix`, also with a stereo input. For Phase and Ensemble this is (L + R)/2 of the stereo output. For the chorus it is not, because there the delayed signal cancels; it is the left side of the stereo output for a mono source. Rates, delays and filters are the same in both settings. For a mono source the level of a side, averaged over many frequencies, stays the same with chorus and phaser. That of the ensemble falls by about 2 dB: on each side of the stereo output two lines at 1 and 0.5 have the power 1.25, the three at 0.5 have 0.75 (−2.2 dB). A single note can differ more or less from that for a while, depending on the phases in which the lines meet. A change while the effect sounds crossfades over 50 ms. All styles does not change the setting.

  *Direction of J6 Chorus I+II.* The sources disagree, so the player chooses. In SM Juno-60 p. 7 (panel board B, chorus LFO) the stage in front of the second delay line (IC1a) inverts the modulation as long as the transistor TR2 conducts; with both buttons pressed TR2 is off and the stage no longer inverts, so both lines move together. A published analysis (TillySynth, chorus) says that they move in opposite directions, which stays the default. With Together the wet sound is the same on both sides, so a mono source stays mono. A change while the effect sounds takes 50 ms, in which the right line glides to its new course.

  CS Chorus and CS Tremolo are one circuit, shown in full on the boards OE1 and OE2 (SM CS-80 pp. 55–58). The mono sum runs through the two 512-stage halves of one MN3001 in series, which gives two taps. Two sine LFOs hang on one Speed knob. Four VCAs fade the taps against each other, tap 1 with +A on the left and −B on the right, tap 2 with +B on the left and −A on the right; the dry signal is added to both sides at the same level. The original's sum is mono, PolySub leaves the dry signal in stereo. Where the pages show two states of the boards, PolySub follows the later one (marked with a triangle).

| Point | Value | How sure |
| --- | --- | --- |
| Top of the tremolo | A 17.86 Hz, B 2 Hz | Adjustment Procedures p. 21, step 1: periods of 56 ms and 0.5 s at full speed; so A runs 8.93 times as fast |
| Delay | taps at 2.5 and 5 ms | p. 21, step 2: clock period 7–12.5 µs, set by ear. 256 periods for each half give 1.8–3.2 and 3.6–6.4 ms; D: the middle |
| Tap 2 against tap 1 | 0.89 | p. 21, step 4: the VCAs are set to 0.65 V for tap 1 and 0.58 V for tap 2 |
| Swing of the VCAs, c | ±70 % for the chorus, ±54 % for the tremolo at d = 1 | derived from the resistors of the later board; the voltage of the LFO chip is an estimate |
| Swing of the clock | a seventh of c: ±10 % and ±8 % per LFO, A and B against each other | that both LFOs reach the clock through equal resistors, A inverted, is confirmed; size and direction are estimates (no data for the BA617) |
| Lower end of the tremolo, range of the chorus | see the table above | estimates: the original's chorus gets 0–13 % of the knob's voltage and the tremolo 0–82 %, so the chorus stays slow; its A reaches roughly 0.2 to 1.3 Hz. The law of the LFO chip IG00150 is not given |
| Filters of the taps | table below | from the parts of the later board |
| Taps against the dry signal | tap 1: 1.4 times the dry signal at 1 kHz, where the filters pass most | estimate: the level in front of the board is not given. The levels on p. 21 and 29 and the gain of the later board allow about 0.7 to 2.9 |
| Levels 0.8 and 0.37 | | D: they keep the loudness of 1.1.0 |

  The rate shown for the Speed knob (status line, "Enter value…") is that of the fast LFO A; B follows. The knob of the chorus reaches beyond the estimate on both sides (the owner's decision: estimated, but adjustable), its centre gives 0.45 Hz; that of the tremolo ends at the original's top speed, its centre gives 3.66 Hz. Sounds of 1.1.0 keep the position of the knob, not the rate: there it was that of a single LFO, up to 3 and 30 Hz, for which this circuit has no counterpart.

  At s = 0.5 and d = 0.5 the three J6 effects have their reference rates and depths. A change of type clears the slot's delay lines and fades y in over 20 ms.

  Filters of the wet path, per effect:

| Effect | In front of the delay line | Behind the delay line | Source |
| --- | --- | --- | --- |
| J6 Chorus I, II, I+II | four-pole low-pass: 9.69 kHz with Q 0.55 and 10.38 kHz with Q 1.29; then one pole at 7.23 kHz | the same four-pole low-pass | SM Juno-60 p. 11, chorus board: two sections of 2 × 22 kΩ with 820/680 pF and 1.8 nF/270 pF on each side of the MN3009 (R83/84, R81/80 and R22/21, R24/26), and R15 10 kΩ with C7 2.2 nF at its input |
| P6 effects | none | two-pole Butterworth low-pass at 9 kHz | D |
| CS effects | two-pole low-pass at 14.39 kHz with Q 0.81; high-passes of one pole each at 159 Hz and 1.80 kHz | the same two-pole low-pass; low-pass of one pole at 499 Hz | SM CS-80 pp. 55–58, later board: 2 × 10 kΩ with 1.8 nF/680 pF in front of the MN3001 and behind each half; 0.1 µF into 10 kΩ behind that; 15 nF at each VCA with 27 kΩ and the 100 kΩ of the mixer; 10 nF behind the mixer into 10 kΩ and the 68 kΩ of the output amplifier. The high-passes stand behind the MN3001 in the original |

  The three J6 effects therefore lose 11 dB at 10 kHz and 36 dB at 15 kHz on the wet path. Their filters follow the analog curve up to 15 kHz at every host rate, averaged over the sweep of the delay; they delay the wet path by another 0.1 ms, as in the original. The delays in the table above are those of the delay line alone.

  The taps of the CS effects thus carry only the middle: they are loudest at 1 kHz, 3 dB weaker at 380 Hz and 2.7 kHz and 13 dB weaker at 10 kHz. The bass stays dry and steady. In the table of the effects w1 and w2 are normalized to 1 at 1 kHz (the filters pass 0.215 there).
- **Delay** (`dly.on`; not on any reference synth; the owner's requirement). One delay line per channel, both with the same time.
  - Time: free mode (`dly.sync` off): `dly.time`. Synced mode: `60/tempo × q × f` seconds, q = 1, 0.5, 0.25 quarter notes for `dly.note` = 1/4, 1/8, 1/16 and f = 1, 2/3, 1.5 for `dly.feel` = Straight, Triplet, Dotted; tempo as in R-A2. The time is clamped to 1 ms … 3,000 ms.
  - Loop: `w = x + fb·LP(line output)`, written to the line; `fb` = `dly.feedback`/100. `LP` is a one-pole low-pass at `20000·(500/20000)^decay` Hz, decay = `dly.decay`: at 0 the repeats keep their treble (20 kHz), at 1 each repeat is filtered at 500 Hz. So feedback sets how many repeats are heard, and decay sets how quickly they get darker.
  - `out = x + dly.mix·(line output)`.
  - A change of the delay time crossfades over 50 ms from the old tap to the new one; it does not bend the pitch of the repeats. Switching the delay off fades its repeats out over 5 ms and then clears the line.
- **Layer output:** `layer_L = G(layer.level)·min(1, 1 − layer.pan)·L`, `layer_R = G(layer.level)·min(1, 1 + layer.pan)·R`.
- **All styles** (§5.3) sets the effect chain as follows and leaves the effect controls otherwise untouched:

| Style | `ring.on` | `res.on` | `fx1.type` | `fx2.type` | `dly.on` |
| --- | --- | --- | --- | --- | --- |
| J6 | off | off | J6 Chorus I | Off | off |
| P6 | off | off | P6 Ensemble | Off | off |
| CS | off | off | CS Chorus | Off | off |
| PS | off | on | Off | Off | off |
| J8, P5, OB, M12, MM | off | off | Off | Off | off |

  The CS-80's ring modulator stays off because it is a special effect on the reference too.

**R-E19 Output.** `out = limit(10^(p.volume/20) · (gA·layerA + gB·layerB))`. A mono host bus gets (left + right)/2 of the limited signal.

The output never clips digitally (the owner's requirement); distortion is made in the filters, where it belongs to the sound. The limiter works at `fs` and has a fixed ceiling of 0.966 (−0.3 dBFS) and no parameters (D):

- It delays the signal by `D` = 1 ms, rounded to samples.
- For each input sample, `need = min(1, 0.966 / max(|left|, |right|))`; both channels get the same gain. `m` is the smallest `need` of the last `D` + 1 samples.
- `held` follows `m` downwards at once and upwards with a time constant of 200 ms. The gain is the mean of the last `D` + 1 values of `held`: a ramp that arrives when the peak leaves the delay.
- While nothing exceeds the ceiling the gain is exactly 1 and the output is the delayed input, bit by bit.

**R-E20 Voice variation.** All random values come from xorshift32 generators (shifts 13, 17, 5). Every use has its own generator, so that skipping an unused block (§9.1) never changes another one. A generator is seeded with `0x9E3779B9 · (1 + 4096·stream + 64·layer + voice)` modulo 2³², replaced by 1 if zero, layer A = 0, B = 1; its first 16 draws are discarded. `u` is one draw mapped to [−1, 1); `g` is 0.866 times the sum of four successive draws `u` (unit variance).

| Stream | Use | voice |
| --- | --- | --- |
| 0 | fixed deviations (below) | 0…15 |
| 1 | start phases | 0…15 |
| 2, 3, 4 | drift targets of Oscillators 1, 2, 3 | 0…15 |
| 5 | noise of the mixer | 0…15 |
| 6 | noise floor of the filter (R-E9) | 0…15 |
| 7…11 | Random and Noise values of LFO 1…5 | 0…15; 16 for Layer scope |
| 12 | vibrato Random | 16 |
| 13 | PS style: 12 fixed pitch-class values, then the drift targets of the pitch classes in the order C to B | 16 |
| 14 | arpeggiator Random (layer 0) | 16 |

 The fixed deviations are drawn once per voice at `prepare`, in this order: the oscillator spreads g for Oscillators 1–3; `cdev` = 20·g cents (cutoff); `rdev` = g (resonance: k, Q or K is multiplied by `1 + 0.03·v·rdev`, then limited as in R-E9); `tdev` = g (envelope times); `ldev` = g (level). The sizes of these deviations are D. `prepare` restarts all generators. With v = 0 all voices are identical except for start phases and noise.

**R-E21 Macros.** m1…m8 are the values of `p.macro{1…8}`, −1…+1. They act on both layers at each control step and do not change any other parameter.

| Macro | Name | Effect |
| --- | --- | --- |
| 1 | Brightness | cutoff exponent + 3·m1 octaves (R-E9) |
| 2 | Bite | resonance position + 0.5·m2 (R-E9) |
| 3 | Rise | T_A of Envelopes 1 and 2 × 2^(3·m3) |
| 4 | Tail | T_D and T_R of Envelopes 1 and 2 × 2^(3·m4) |
| 5 | Filter push | envelope amount to cutoff + 5·m5 octaves (R-E9) |
| 6 | Beating | Oscillator 2 + 25·m6 cents, Oscillator 3 − 25·m6 cents (R-E3) |
| 7 | Drift | voice variation + 0.5·m7, clamped to 0…1 |
| 8 | Effect | `fx1.mix`, `fx2.mix` and `dly.mix` + m8, each clamped to 0…1 |

### 7.2 Modulation

**R-M1 Sources**, in this order. "Voice" sources have one value per voice; "layer" sources one per layer.

| # | Source | Range | Kind |
| --- | --- | --- | --- |
| 0 | None | 0 | — |
| 1 | Key | `clamp((nk − 60)/60, −1, 1)` | voice |
| 2 | Lag | range of its input | voice |
| 3 | Velocity | vel, 0…1 | voice |
| 4 | Release velocity | 0 from note start to key-up, then the release velocity/127 | voice |
| 5 | Pressure | 0…1 (R-C4) | voice |
| 6–8 | Track 1, 2, 3 | 0…1 | voice |
| 9–12 | Ramp 1, 2, 3, 4 | 0…1 | voice |
| 13–17 | Env 1, 2, 3, 4, 5 | e_n (R-E11), −1…+1 | voice |
| 18–22 | LFO 1, 2, 3, 4, 5 | lfo_n, −1…+1; 0…P for the sawtooths and the square of P5, MM (P = 2) and OB (P = 1) (R-E12) | voice or layer (`lfo.scope`) |
| 23 | Vibrato | vib, −1…+1 | layer |
| 24 | Bend | −1…+1 | layer |
| 25 | Mod wheel | 0…1 | layer |
| 26 | Pedal 1 | 0…1 (CC 4) | layer |
| 27 | Pedal 2 | 0…1 (CC 11) | layer |

These are the 27 sources of the Matrix-12 (OM p.123) under their general names.

**R-M2 Destinations**, in this order, with the effect of a contribution c (R-M3):

| # | Destination | Effect of c |
| --- | --- | --- |
| 0 | None | — |
| 1 | Pitch | all three oscillators + 60·c semitones |
| 2–4 | Osc 1, 2, 3 pitch | that oscillator + 60·c semitones |
| 5–7 | Osc 1, 2, 3 pulse width | `mpw` + c (R-E4) |
| 8–10 | Osc 1, 2, 3 level | mixer gain + c, clamped to 0…1 |
| 11 | Sub level | mixer gain + c, clamped |
| 12 | Noise level | mixer gain + c, clamped |
| 13 | Cross-mod amount | `xmod.oscAmt` value + c, clamped to 0…1 |
| 14 | HPF cutoff | + 5·c octaves |
| 15 | Cutoff | + 5·c octaves |
| 16 | Resonance | position + c, clamped to 0…1 |
| 17 | Amp level | factor `clamp(1 + c, 0, 2)` |
| 18 | Pan | position + c, clamped to −1…+1 |
| 19 | Lag rate | position + c, clamped |
| 20–44 | Env 1…5, each: Delay, Attack, Decay, Release, Amp | times × 2^(4·c); Amp + c, clamped to 0…1 |
| 45–54 | LFO 1…5, each: Rate, Amp | rate × 2^(4·c); Amp + c, clamped to 0…1 |

The 47 destinations of the Matrix-12 (OM p.143–146) are all present; Pitch, Sub level, Noise level, HPF cutoff, Pan and the cross-mod amount are added. The Amount column of the Matrix view shows the full-scale effect in the destination's unit: semitones, octaves, percent or a factor.

**R-M3 Depth law and curves.**

- A depth control with a curve has the value `D = F · x^p`, F its full scale (§4.2), x its position, p the exponent of its curve: Linear 1, Soft 1.5, Quadratic 2, Cubic 3. All curves give 0 at x = 0 and F at x = 1. Example for F = 300 cents at x = 0.1: 30, 9.5, 3 and 0.3 cents.
- Changing the curve changes only the curve parameter. The position stays and the depth changes. Host automation and MIDI controllers address the position, so they need no special handling. The curve is stored in the patch like every parameter.
- A matrix slot with amount a (−1…+1) and curve exponent p contributes `c = sign(a)·|a|^p · source` to its destination. Contributions to the same destination add. There is no limit on the number of slots per destination.
- Background: in the owner's earlier plugins the LFO-to-pitch fader was never linear. VJN6 uses the power 1.5 on a 300-cent range; VSX-8 stacks a potentiometer loading, a transistor knee and the power 1.5 and behaves like a power of 2.5 to 3 on a 1200-cent range, which is why Cubic is the default here.

### 7.3 Arpeggiator and tempo

**R-A1 Arpeggiator.** While `p.arp.on` is on, keys in the range of the target layers (`p.arp.target`, R-E17) do not play directly; they form the note list. Keys in the range of a layer that is not a target play that layer directly.

- The pattern is built from the held keys: Up: ascending; Down: descending; Up/Down exclusive: ascending then descending, the top and bottom notes played once per cycle; Up/Down inclusive: ascending then descending, the top and bottom notes played twice in a row; Random: at each step a uniformly drawn note of the pattern. With `p.arp.range` = R the ascending pattern is the held keys repeated R times, each repetition one octave higher, and Down is its reverse (OM Jupiter-8: UP, DOWN, U&D, RND, range 1–4; OM Juno-60, Polysix: up, down, up/down). The modes are the owner's decision; other modes of the references (as played, first-to-last) are left out.
- Each step starts one note with the velocity of its key and ends it after `p.arp.gate` of the step length. At 100 % the note ends when the next begins, the new note starting first, so that Solo and Unison see a legato.
- Switching the arpeggiator on while keys are held ends their direct notes and puts them into the list. The sustain pedal and the Hold button defer the key-ups of the player's keys (R-E15), which keeps them in the list; they do not hold the notes that the arpeggiator plays.
- `p.arp.latch` on: when a key is pressed while no other key is held, the list is cleared first; released keys stay in the list (OM Jupiter-8: HOLD; OM Polysix: LATCH). Switching latch or the arpeggiator off releases all its notes.
- With `voice.chord` on, each arpeggio step plays the chord, except in Solo and Shared (R-E15).
- An empty list plays nothing. A list change takes effect at the next step; the pattern position is kept modulo the new length.

**R-A2 Tempo and note values.**

- Tempo: the host's tempo when the host provides one, else `p.tempo`.
- Division list, in this order, with its length in quarter notes: 8/1 = 32, 4/1 = 16, 2/1 = 8, 1/1 = 4, 1/2. = 3, 1/2 = 2, 1/2T = 4/3, 1/4. = 1.5, 1/4 = 1, 1/4T = 2/3, 1/8. = 0.75, 1/8 = 0.5, 1/8T = 1/3, 1/16. = 0.375, 1/16 = 0.25, 1/16T = 1/6, 1/32 = 0.125.
- While the host transport runs, synced arpeggiator steps and synced LFO phases are locked to the host position: a step starts whenever the position in quarter notes crosses a multiple of the step length. When the transport is stopped or absent, the arpeggiator clock starts with the first key; synced LFOs run freely at the tempo. An LFO with Retrigger Single or Multi is not locked to the host position: its phase is set at the note start as in R-E12 and then advances at the tempo.
- With `p.arp.sync` off, the arpeggiator runs at `p.arp.rate` steps per second, starting with the first key.

### 7.4 MIDI and controllers

**R-C1 Reserved controllers.** These controller numbers have fixed functions and cannot be learned: 1 mod wheel, 4 pedal 1, 11 pedal 2, 64 sustain pedal, 120 all sound off (all voices free at once), 123 all notes off (all keys up, hold cleared), 0 and 32 (bank select, ignored), 121 (reset controllers: wheel, bend, pressure, pedals to rest, sustain off), 122 and 124–127 (ignored).

**R-C2 CC map.** Any other controller number can be assigned to any parameter (F-8). A value n (0…127) sets the position n/127 for continuous parameters; for `CHOICE` and `INT` parameters with c values, the value index `min(c − 1, ⌊n·c/128⌋)`; for switches, on for n ≥ 64. The edit is reported to the host as a parameter change. Default map (layer A parameters): 7 `p.volume`, 74 `a.flt.cutoff`, 71 `a.flt.reso`, 73 `a.env2.attack`, 72 `a.env2.release`, 5 `a.glide.time`, 93 `a.fx1.mix`, 94 `a.dly.mix`. The CC map belongs to the settings, is saved in the plugin state and in `settings.json`, and is not changed by loading a preset. Controller messages are accepted on all channels.

**R-C3 Soft takeover.** With the setting on, a controller changes its parameter only after its value has passed or equalled the parameter's current position once since the parameter was last changed by anything else.

**R-C4 Performance messages.** Pitch bend: `bend = clamp((value − 8192)/8191, −1, 1)`. Channel pressure and polyphonic key pressure: value/127; a voice uses the polyphonic pressure of its key once one has arrived since its note start, else the channel pressure (OM CS-80: polyphonic after-touch). Release velocity is taken from note-off messages; a note-on with velocity 0 is a key-up with release velocity 64. Sustain pedal: on for values ≥ 64. Mod wheel, pedals: value/127. All of them act on both layers, filtered by `layer.channel`.

**R-C5 Velocity curve.** `vel = (velocity/127)^q`, q = 0.5 for Soft, 1 for Linear, 2 for Hard.

**R-C6 Program change.** With the setting on, program change n loads the n-th preset (0-based) of the browser's full list in its sort order (§5.2), as in F-2, always as a whole patch. Numbers beyond the list are ignored.

**R-C7 MIDI output.** The plugin sends no MIDI.

### 7.5 Interface

**R-U1 One control per parameter.** Every parameter of §4.2 and §4.3 has exactly one control, in the place named in §4 and §5. Continuous parameters are knobs (in the matrix: horizontal sliders); `CHOICE` parameters are selectors (two or three choices: a multi-way switch; more: a drop-down list); `SW` parameters are toggle buttons; `INT` parameters are knobs that step in whole numbers. Each control has a visible label. Where §5 names another form (the mode buttons and multi-way switches of the arpeggiator, the Free/Synced switches, the waveform buttons with icons, the character selectors, the curve buttons and the Fader curve dialog, the tracking points), §5 holds. The envelope and filter handles of R-U10 are a second way to set parameters that have their own knob. The Routing button, the page switches and the selected tab are display states of the instance, not parameters.

**R-U2 Operating a control.**

- Knob or slider: dragging 200 px moves the position from 0 to 1 (vertical for knobs); with Shift held 2,000 px. The mouse wheel changes the position by 0.01 per notch, with Shift by 0.001. A double click sets the default. With keyboard focus: Up/Right +0.01, Down/Left −0.01, with Shift ±0.001, Page Up/Down ±0.1, Home and End the ends, Delete the default, Enter opens "Enter value…".
- "Enter value…" accepts a number in the unit the control shows (Hz, kHz, ms, s, cents, semitones, octaves, %, dB) and sets the nearest position; an unreadable entry leaves the value unchanged.
- Selectors: a click opens the list (a divider in it cannot be chosen), a click on a position of a multi-way switch selects it; Up/Down change the choice; the mouse wheel steps.
- Toggle buttons: click or Space.
- Every gesture is one host gesture (begin, changes, end) and one undo step. Successive wheel notches or key presses on the same control less than 500 ms apart form one gesture.

**R-U3 Styles never change the set of controls.** (The entries of the filter mode list do depend on the style, §5.3.) No control appears, disappears or moves when a style or a filter mode changes, and no position changes. Controls without effect are dimmed and stay operable (§5.3). The only controls that come and go with a setting are the header knobs Split and A/B (§5.1). Routing (§5.3) swaps the waveform drawings of the oscillator columns for the routing switches at the player's request; it depends on no parameter.

**R-U4 Value display.** The status line shows the value in engine units, computed with the current style and curve: times in ms below 1 s and in s above, with three significant digits; frequencies in Hz below 1 kHz and kHz above; depths in cents below 100 cents and in semitones above; ratios in %. The delay of an LFO is followed by what the time means in the current style (R-E12): "2.00 s silent" or "5.00 s to full"; the words can be left out when typing. The Speed of an effect slot is shown and entered as the modulation rate in Hz that it gives with the chosen effect (for P6 Ensemble the slow rate); with the slot Off it is shown in %.

**R-U5 Host and engine feedback.** Controls follow parameter changes from the host, MIDI controllers, undo and preset loads within 50 ms. Meters, the playing step, pressed keys and assign-mode rings are refreshed at most 30 times per second from a lock-free snapshot; no drawing code runs on the audio thread. With the Animations setting off, pulsing and fades are replaced by static states and the refresh rate of meters drops to 10 per second.

**R-U6 Theme tokens.** Every colour, font size, corner radius and line width used by the interface comes from one table of named theme values, and every control is drawn by a look class that is separate from the class that handles its behaviour. Version 1 ships one theme; a later version can add themes and other control looks without touching behaviour.

**R-U7 Undo.** The plugin keeps the last 100 undo steps per instance: control gestures made in the editor, matrix assignments, edits of the patch name and patch information, preset loads, recipe loads, Set all, Init, Copy and Swap layer, chord learning. Parameter changes from the host or from MIDI controllers are not undo steps. Undo and Redo restore the affected values and report them to the host as parameter changes. A new step clears the redo list. The history is not saved in the state.

**R-U8 Modified mark.** The patch counts as modified from the first change of any parameter or patch datum after a load or save, whatever the origin of the change, until the next load or successful save.

**R-U9 Character chooser.** Every style parameter is operated through the character selector and the chooser of §5.5. The drawings and the fact lines on the cards are computed from the same tables as the engine (R-E5, R-E9, R-E11, R-E12) and from the layer's current positions, not from numbers of their own. Opening the chooser changes nothing; picking a card changes only that style parameter.

**R-U10 Drawings with handles.** The envelope drawings, the filter response display and the tracking drawings carry handles that are dragged with the pointer.

- *All handles.* A handle is a circle of 6 px radius (8 px while dragged) with a hit area of at least 24 × 24 px. On the press the handle keeps its offset from the pointer; parameters change only when the pointer moves. A drag is one host gesture (begin at the first change, end at the release) for each parameter it changes, and one undo step in total. While the pointer is on a handle or drags it, the status line shows the handle's text; during the drag the same text stands next to the handle inside the drawing. Values are clamped to positions 0 to 1.
- *Envelope drawing.* It shows the output of R-E11 for the current positions and the current style, without modulation: a level axis with the base line at output 0, the top line at output 1 and a lower band down to output −1 for a negative start level; and a time axis on which a segment of t seconds is `c·∛t` px wide, with the same c for delay, attack, decay and release, so that 10 ms and 10 s are both visible. c is the largest value up to 76 px (at a drawing width of 588 px, in proportion at other widths) with which the shape fits the drawing. The sustain plateau has a fixed width and stands for no time; in the mode DADR there is none. While a handle is dragged c is frozen, so the picture does not rescale under the pointer; it is fitted again at the release.

  | Handle | Sits at | Sideways sets | Up and down sets | Text |
  | --- | --- | --- | --- | --- |
  | Start | the end of the delay, at the start level | `env{n}.delay` | `env{n}.init`: `clamp(−o/max(amp, 0.05), 0, 1)` | "Delay <value> · Start <value>" |
  | Peak | the end of the attack | `env{n}.attack` | `env{n}.amp`: `clamp(o, 0, 1)` | "Attack <value> · Peak <value>" |
  | Corner | the end of the decay, at the sustain level | `env{n}.decay` | `env{n}.sustain`: `clamp((o/max(amp, 0.02) + I)/(1 + I), 0, 1)`, I = `env{n}.init` | "Decay <value> · Sustain <value>" |
  | End | the end of the release | `env{n}.release` | nothing | "Release <value>" |

  o is the output level under the handle. Sideways, the width w of the handle's segment gives the time `(w/c)³` s, and the parameter is set to the position at which its law, with the envelope's current style, gives that time. While a handle is dragged, a dashed vertical line with the caption "<label> limit" (for example "CS limit") marks where the handle's segment ends at position 1, if that lies inside the drawing. The Start handle is drawn filled when the envelope's style is M12 or CS and hollow for the other seven; when hollow, its status text ends with " (added by PolySub, not on the original <label>)". The other three handles are always filled, in the envelope's source colour.
- *Filter response display.* The filter handle sits at the cutoff position across the width (position 0 at the left edge, 1 at the right, which equals the frequency axis) and at the resonance position between the lower limit (0) and the upper limit (1) of its travel; dragging it sets `flt.cutoff` and `flt.reso`. Its text is "Cutoff <value> · Resonance <value>", followed on hover by ". Drag sideways for cutoff, up for resonance." The high-pass handle sits at the frequency of `hpf.cutoff` on the same axis (at the left edge for frequencies below 20 Hz) and, at 12 dB, at the height of `hpf.reso`, otherwise on the lower limit; dragging it sideways sets `hpf.cutoff` (to position 0 when it reaches the left edge), and at 12 dB dragging it up and down sets `hpf.reso`. Its text is "High-pass <value>", at 12 dB followed by " · Resonance <value>", and on hover by ". Drag sideways."
- *Tracking drawings.* The five points of a tracking generator stand at five fixed, evenly spaced horizontal places. Dragging a point up and down sets `trk{n}.p{j}`. The points are the controls of these parameters (R-U1): they take keyboard focus and the keys of R-U2, the context menu of §5.11, and show their name and value in the status line.

**R-U11 Derived texts and drawings.** These parts of the interface are computed from parameters and patch data, store nothing of their own, and follow every change within 50 ms (R-U5): the text and the lit button of the Set all row; the use captions and info lines of the envelope and LFO boxes; the waveform, envelope, LFO, filter, delay-repeat and cross-mod drawings; the cross-mod sentence; the resulting delay time; the entries of the filter mode list, the mode it shows and the text "Closest to …"; the chips of the modulation strip and their counts; the dots and rings on destination controls; "n of 20 in use" and "Set on the panel" in the Matrix view; the character summary of the browser rows and the layer summary of the Play view; the note-order drawing and its caption.

### 7.6 Presets and state

**R-P1 Loading** follows §4.5 for preset files, factory presets and the plugin state alike: unknown IDs are ignored, missing ones take their default, values are clamped, unknown choice labels take the default.

**R-P1a Format version 1.** Presets and states of PolySub 1.1.0 and older have version 1. Some ranges were changed after it: the envelope times of the styles OB and M12, the LFO rates of M12, CS and PS, the speed of the P6 Ensemble, `ring.speed` and `p.arp.rate`. When a file or state of version 1 is loaded, a stored position of these parameters is converted to the position that gives the same time, rate or speed today (`core/Upgrade.cpp` keeps the old ranges); one outside today's range goes to its end. Preset files hold `ring.speed` and `p.arp.rate` as values, which need no conversion. Host automation holds positions and cannot be converted. The speed of CS Chorus and CS Tremolo keeps its position although its range changed: the circuit behind the knob is a different one (R-E18).

**Corrected sounds** (the owner's decision of 30 December 2026). When a version corrects something that made a sound wrong, the settings of the factory presets and of stored sounds stay as they are and are played the corrected way. They are not adjusted to keep the wrong sound. So the pulse-width modulation of J8, J6 and P6, corrected in version 1.2.1 (R-E4), needs no conversion and no new format version.

`voice.mono` got a fourth choice after 1.1.0. Presets hold the name of a choice and states its index, so both keep the mode. The positions are now 0, 1/3, 2/3 and 1: automation of version 1.1.0 with the positions 0.5 (Solo) and 1 (Unison) selects Unison and Shared.

**R-P2 Round trip.** Saving the plugin state and loading it into a new instance restores every parameter position exactly, the patch data of §4.4, the settings of §4.6, the selected layer and view, and the modified mark. A render of the same MIDI input after the round trip equals the render before it, sample for sample.

**R-P3 Factory presets** cannot be overwritten, renamed or deleted. Saving a patch under a factory name creates a user preset.

**R-P4 Settings file.** `settings.json` is written within 1 s after a setting or the CC map changes, as a whole file through a temporary file and rename. A missing or unreadable file means defaults, without a message. A new instance reads the file; a restored instance uses its state instead.

## 8. Edge cases

| Case | Behaviour |
| --- | --- |
| No notes, no voices sounding | Output is digital silence (exactly 0) once every effect tail has fallen below −120 dBFS; effects are then not computed |
| More notes than voices | R-E15 stealing; the voice counter in the header never exceeds `voice.count` per layer |
| `voice.count` lowered while more voices sound | The voices with the highest numbers above the new count are released with T_R = 20 ms. In Shared, sharing out and level follow the new count at the next key press |
| `voice.uniVoices` greater than `voice.count` | U = `voice.count` (R-E15) |
| Key mode changed while notes sound | All voices of both layers get a 10 ms fade-out and become free; held keys do not sound until pressed again |
| `voice.mono` changed while notes sound | All voices of the layer are released; held keys do not sound until pressed again |
| `voice.chord` or the chord changed while notes sound | Sounding notes stay until their key is released; the change applies to the next key |
| `layer.transpose` changed while notes sound | The pitch follows at once; the range check applies to note starts only |
| Host bypass | The output is silent, all voices are free, effect lines are cleared; parameters keep working |
| Split point moved while notes sound | Sounding notes stay on their layer until released |
| Note-on for a note outside the layer's range after transpose | Ignored with its note-off |
| Note-off without a matching note-on | Ignored |
| All three oscillator levels, sub, noise and `amp.sine` at 0 | The voice is silent; envelopes and voice allocation work as usual |
| Oscillator with no waveform switched on | Silent; it still works as sync master and its phase still drives the sub-oscillator |
| Cross-modulation source oscillator with no waveform on | The oscillator part of the modulation is 0 |
| Resonance at 1 with a self-oscillating style and all levels 0 | The filter oscillates at fc as a sine-like tone, started by the noise floor of R-E9 |
| Cutoff modulation beyond the clamp | fc stays at the clamp; no instability, no NaN |
| Any parameter automated at audio-block rate between its extremes | No NaN, no infinity, output within ±1.0, no allocation |
| Style, mode or effect type automated every block | As above; the fades of R-E9 and R-E18 restart with each change |
| LFO synced, host tempo changes or jumps | The rate follows at the next control step; with the transport running the phase re-locks to the host position at once |
| Host transport loops or jumps | Arpeggiator notes that are sounding end at the jump; steps continue from the new position |
| Host tempo outside 30…300 BPM | Used as it is for steps, LFOs and the delay (with the delay's own clamp) |
| Host gives no tempo | `p.tempo` is used |
| Delay synced at a tempo that would need more than 3,000 ms | The delay time is 3,000 ms |
| Sample rate or block size changes | `prepare` runs: all voices free, effect lines cleared, parameters and patch kept |
| Block size 1 to 8,192 samples | Supported; the render result does not depend on it (R-E1) |
| Preset name with emoji or right-to-left text | Stored and shown as entered; the file name uses the same characters except the replaced ones of §4.5 |
| Preset names that differ only in case, on a case-insensitive file system | Treated as the same preset: the Replace question appears |
| Two instances save the same preset name at the same time | The last write wins; each write is a whole file (temporary file and rename), so the file is never half-written |
| Preset folder deleted while the plugin runs | The browser shows the factory presets; the next save recreates the folder |
| 2,000 or more user presets | §4.5: the first 2,000 by name are listed, with the notice |
| Preset file of 0 bytes or over 1 MB | Rejected as "not a PolySub preset" |
| State from a newer plugin version | Loaded with R-P1; unknown content is ignored; no message |
| MIDI controller assigned to a parameter of layer B while the key mode is Single | Works; the parameter changes although the layer does not sound |
| Sustain pedal held while the preset changes | Hold is cleared by the load (F-2) |
| Editor closed | The engine, MIDI, automation and state keep working; the undo history is kept until the instance is destroyed |
| Two editors' worth of changes from host automation while the player drags the same control | The last change wins per control step; the gesture's undo step restores the value before the drag |
| Chord learning while the arpeggiator is on | The pressed keys are captured for learning and do not feed the arpeggiator |

## 9. Non-functional requirements

### 9.1 Performance

Reference machine: Intel Core i7-4770 (the owner's stated target), one core, `fs` = 48 kHz, oversampling 2×, block size 256. The load is render time divided by audio time, measured by the benchmark tool `polysub_bench` over 20 s of audio after 2 s of warm-up.

| Benchmark | Patch and input | Limit |
| --- | --- | --- |
| Full load | Key mode Layer; both layers with `voice.count` 16 and 16 notes held each (32 voices): every oscillator with sawtooth and pulse on at level 1 and PWM from LFO 2 at depth 0.5; sub and noise at level 1; sync on; cross-modulation from Osc 3 at amount 0.3 to Osc 1 and the filter; high-pass 12 dB with link on; filter mode LP4 at resonance 0.5; all five envelopes and all five LFOs (scope Voice) used by matrix slots; all 20 matrix slots filled; ring modulator, resonators, both effect slots (P6 Ensemble, J6 Chorus I) and the delay on. Run nine times, each with every style selector of both layers set to one of the nine styles | ≤ 33 % in every run |
| Eight voices | Init patch with Osc 2 at level 1 and +7 cents, resonance 0.3, slot 1 J6 Chorus I; 8 notes held | ≤ 8 % |
| Idle | Init patch, no notes, after all tails have ended | ≤ 1 % |

- These limits are checked in CI on a GitHub-hosted `ubuntu-24.04` runner with the same numbers (D: the runner is taken as no slower per core than the reference machine; this is uncertain, so the owner confirms the limits once on the reference machine, §15). Because shared runners are noisy, each benchmark runs three times and the lowest load counts.
- High notes need more than the notes of the benchmark, because every edge of a waveform is computed on its own. With the full load of P6 and 16 semitones held, the build machine needs 15 % from C2 up and 20 % from A5 up (23 % in version 1.2.0). There is no limit for this case.
- **Only what sounds is computed** (binding): free voices; layer B in Single; an oscillator whose level is 0 and that is not needed as sync master, cross-modulation source, sub-oscillator clock or post-filter sine; sub, noise, high-pass and effect blocks that are off or at zero; envelopes 3–5, LFOs, ramps, tracking generators and the lag when no panel route and no matrix slot uses them. Skipping must not change the output of what does sound. A block that is needed again continues from the state it had when it was skipped.
- Voices are processed in groups with SIMD instructions in single precision: 8 voices per group on x86-64 processors with AVX2 and FMA (Intel since 2013, AMD since 2015), 4 with SSE2 on all others and with NEON on arm64. The engine chooses at run time, so one build runs on every x86-64 processor. More than four remaining voices fill a group of 8, up to four one of 4.
- Editor: while open and idle it uses at most 2 % of one core on the reference machine; with meters and animations running at most 5 %. Opening the editor takes at most 500 ms. No drawing on the audio thread (R-U5).
- Loading a preset takes at most 50 ms from the click to the new sound being playable. Filtering 2,000 presets in the browser takes at most 100 ms per keystroke.
- Memory: at most 200 MB per instance.
- **Aliasing and load belong to every change** (the owner's rule of 28 December 2026): the engine is built for little or no aliasing without a higher load, and every change to it is at least checked for both. AC-N1.5 compares the aliasing with stored values, AC-N1.1 the load with its limits. A change that brings a new source of aliasing (a waveform, a modulation at audio rate, a stage that saturates) adds its case to AC-N1.5. A value may only get worse on purpose, with the reason in `DECISIONS.md`.
- The audio thread never allocates, locks, logs or touches files (the template's `docs/REALTIME_RULES.md`).

### 9.2 Platforms and formats

- macOS 11 or later, universal binary: VST3, AU, Standalone. Windows 10 or later, x64: VST3, Standalone. Linux x64 (Ubuntu 24.04 or another distribution with glibc 2.39 or later, because the template builds on Ubuntu 24.04): VST3, LV2, Standalone. CLAP stays switched off (`TEMPLATE_ENABLE_CLAP=OFF`).
- One stereo output bus, no audio input, MIDI input, no MIDI output. Mono output layouts are supported (R-E19).
- `pluginval` at strictness level 10 passes for the VST3 on all three systems, the LV2 on Linux and the AU on macOS (the template's validation jobs).

### 9.3 Plugin identity

Set through the template's variables before the first build and never changed afterwards: company name "Marco Funk", bundle prefix `com.marcofunk`, manufacturer code `Mfnk`, plugin name and target `PolySub`, LV2 URI prefix and company website `https://github.com/wiz4rd-de`, plugin code `Psub`, type instrument. The template's placeholder check must pass. The version is the only part that changes: it is raised with every release (README, "Branches and releases") and is the same in the project and the plugin.

`add_template_plugin` of the pinned core switches keyboard focus for the editor off. PolySub overrides this after the call with `set_target_properties(PolySub PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE)`, as the owner's VSX-8 does: without keyboard focus the search field, the shortcuts and the computer keyboard of §5.2 do not work in every host. The core itself is not changed.

### 9.4 Binding technical constraints

- **Base:** this repository, which is the AudioPluginsTemplate (JUCE 9, CMake, C++20, AudioPluginsCore 2.0.0, Catch2, pluginval). The plugin is created with `scripts/new-plugin.sh PolySub Psub instrument`; the two example plugins are removed afterwards. The tests that the script copies from ExampleSynth are replaced: PolySub has no auxiliary outputs, starts notes on the control grid (R-E1) instead of on the exact sample, and has its own aliasing limits (AC-E4.2, AC-E7.1, AC-E9.8) instead of the template's −90 dB. The template's tests for state, bus layouts, odd block sizes and silence without notes are kept in adapted form. No source code is taken from any other project.
- **Engine library:** everything of §7.1 to §7.4 except host and file access lives in one static library `polysub_core` that does not include or link JUCE, so that it can later be compiled for other targets (a web version). The plugin target wraps it.
- **Interface:** native JUCE components. No web view.
- **One parameter table:** a single table in the code defines ID, name, law, default, discreteness and panel for all 832 parameters. The host parameter layout, the engine, the interface, the preset reader and the generated file `docs/PARAMETERS.md` all come from it.
- **Threads:** the engine is called only from the audio thread. The editor and the host talk to it through the parameter tree and through lock-free, allocation-free queues (the template's `tmpl::SpscQueue`). Patch data that are not parameters (the chords) are exchanged as whole immutable blocks.
- **No audio running:** the editor, presets, undo, MIDI learn and state calls work the same when the host does not call the audio callback.
- **Numerics:** no fast-math compiler options. With voice variation 0 and no modulation, every oscillator frequency is within ±0.2 cents of R-E3.
- **Test access:** test builds expose a test-only interface to inject a signal at the filter input, capture the signal at the mixer output, the high-pass output, the filter output and the voice output, read each voice's frequencies, fc, k (or Q, K), envelope levels and segments, LFO values and phases, and set the variation generator's results directly.

### 9.5 Accessibility

Full keyboard operation (F-14) with a visible focus ring (the envelope and filter handles are the one exception: their parameters are reached through the knobs); every control exposes its name and value text through the platform accessibility interface of JUCE; text contrast at least 4.5:1 against its background (dimmed controls excepted); every control is at least 24 × 24 px at 100 % scale; no information is carried by colour alone (source dots also show the source's initial letters in the tooltip and in the Matrix view).

### 9.6 Licences and other

- `docs/LICENSES.md` lists every shipped component with its licence (JUCE, VST3 SDK, the LV2 headers, the font, AudioPluginsCore). PolySub's own code is under the MIT licence of the repository; JUCE is used under its free Starter licence, as in the owner's VSX-8 (D). Nothing under a copyleft licence is linked or shipped.
- English only. No network access, no telemetry, no update check. The font is bundled; nothing is loaded at run time except presets and settings.

## 10. External services

None. The plugin uses no online service and needs no credentials. The host is the only external system: it supplies audio callbacks, MIDI, tempo and transport, parameter automation and state storage. Tests replace the host with the template's offline renderer (`tmpl_test`) and with `pluginval`.

## 11. Visual direction

- **Basis:** the clickable mockup approved by the owner (§5): three views, the signal path from left to right, the tab area and the modulation strip below it, a dark panel. The interface is flat and calm: no photo-realistic hardware, no wood, no screws.
- **Colours** (theme Standard, as named theme values, R-U6): window `#16191a`, panel `#232728`, inset (drawings, switch troughs) `#191c1d`, raised element `#33383a`, chip `#2d3234`, line `#45494b`, text `#f1efe9`, secondary text `#b9bcb8`, accent `#17666f`, accent highlight `#8fd6dd`, warning (limiter mark) `#ff9350`.
- **Source colours** on chips, dots, rings and on the envelope and LFO drawings: Env 1 `#ff9350`, Env 2 `#62c9ff`, Env 3–5 `#ffb98a`, LFO 1 `#cbe14e`, LFO 2 `#ff8dc0`, LFO 3–5 `#e3ee9a`, Velocity and Release velocity `#bca8ff`, Pressure `#ffd75e`, Mod wheel, Bend and Pedals `#6be3b9`, Key, Lag, Tracks, Ramps and Vibrato `#8fd6dd`.
- **Type:** Barlow Semi Condensed (SIL Open Font License), weights Regular, Medium and SemiBold, taken from the `ofl/barlowsemicondensed` folder of the Google Fonts repository on GitHub and committed to this repository with its licence text; labels 12 px, values 13 px, headings 15 px at 100 % scale.
- **Controls:** knobs are a ring with a pointer line and a value arc; the arc of a bipolar control starts at 12 o'clock. Character selectors look different from ordinary selectors: a filled accent button with the style label and a small arrow, so that the nine-way choice is recognisable at a glance in every panel. Waveforms are chosen with icon buttons. Drawings stand on the inset colour; their handles are circles in the drawing's colour, hollow for the Start handle of an envelope whose reference has no such control (R-U10). Dimmed controls are drawn at 42 % opacity.
- **Tone of text:** short, plain, musician's words ("Cutoff", "Resonance", "Glide"), sentence case, no jargon from circuit design.

**What the approved mockup changed against the first clickable draft.**

1. The header badge "Original / Free" and the chooser for a whole model are gone. Every stage has its own character selector, and the Sound view has the row "Set all to" with nine buttons.
2. The labels are the short codes J8 to PS with the reference named in the chooser, not city-and-year names. The interface says "character".
3. The top area of the Sound view holds oscillators, filters and amplifier. Envelopes, LFOs, effects, cross-modulation, performance, voice settings and modifiers are tabs below it; envelopes and LFOs are shown two at a time.
4. The effects are five boxes: ring modulator, resonators, two effect slots with named effects, and the delay with a drawing of its repeats. There is no flanger and no reverb.
5. The modulation strip shows eight main sources, the sources in use, and the rest behind "n more".
6. The cards of the chooser draw what each character does with the current settings.
7. The envelope, filter and tracking drawings have handles that are dragged.
8. The curve of an LFO depth has a visible button and a dialog that shows the four curves with the resulting depth.
9. The Play view has "Start from one synth" as nine buttons, a summary of the selected layer, and a drawing of the arpeggiator's note order.
10. All labels are English.
11. Unchanged: the three views Play, Sound and Matrix, layers A and B, the eight macros with their names, the preset search, assign-by-drag with rings and dots.

## 12. Out of scope

- Exact emulation of any reference instrument, component tolerances per unit, calibration procedures, and accuracy targets against hardware. That is the job of the dedicated VSX projects.
- Reverb (the owner's decision). Any effect not listed in R-E18.
- A web version, a mobile version, AAX, CLAP. The engine library is kept free of JUCE so that a web version can follow.
- Additional colour themes and alternative control looks (prepared by R-U6, not delivered).
- MPE, MIDI 2.0, NRPN, SysEx, MIDI output, MIDI clock input in the standalone (the standalone uses `p.tempo`).
- Microtuning files (Scala). The twelve pitch-class offsets are the tuning feature.
- More than two layers, more than 16 voices per layer, multitimbral operation beyond one MIDI channel per layer.
- Audio input, external signal processing, sidechain.
- Preset banks as single files, preset tags beyond the category, favourites, a preset exchange or cloud.
- Import of sound data from the reference instruments or from other plugins.
- User-assignable macros (the eight macros are fixed), macro learning.
- A step sequencer (the owner's decision for the first version; a candidate for a later one, Appendix C). Arpeggiator modes other than those of R-A1.
- Tape, cassette and trigger/CV interfaces of the reference instruments, their program sequencing (Memorymoog program chains), and their footswitch functions other than sustain.
- The features of Appendix C.

## 13. Acceptance criteria

Every criterion is an automated test whose name contains its ID. Engine criteria are Catch2 tests against `polysub_core` and, where they need the host side, against the plugin through the template's offline renderer. Interface criteria drive the real editor in a test process (under `xvfb` on Linux): they find controls by component ID, which equals the parameter ID, and send mouse and key events. Unless stated: `fs` = 48 kHz, oversampling 2×, voice variation 0, Init patch, layer A, note 60, velocity 127. "Within x %" refers to the value given by the rule. Tolerances for times include ± one control step.

### 13.1 Data

| ID | Criterion |
| --- | --- |
| AC-D1.1 | Given the built plugin, when its parameters are listed, then the processor has exactly 832 (parameters that a format wrapper adds by itself do not count), with the IDs, order, discreteness and defaults of §4.2 and §4.3, and `docs/PARAMETERS.md` lists the same |
| AC-D1.2 | Given every parameter with a law in §4, when its position is 0, 0.5 and 1, then its value is the law's value within 0.01 % (for example `flt.cutoff`: 20 Hz, 632.5 Hz, 20 kHz; `osc1.fine` at 0.75: +25 cents) |
| AC-D1.3 | Given a patch with name, category, author, comment and chords at their limits (§4.4), when it is saved as a preset and loaded, then all of them are restored unchanged; a 33-character name is cut to 32 |

### 13.2 Sound engine

| ID | Criterion |
| --- | --- |
| AC-E1.1 | Given a 10 s MIDI file with notes, controllers and parameter automation, when it is rendered by the engine library with block sizes 1, 64, 1,000 and 8,192 and every event at its sample position, then all renders are identical sample for sample |
| AC-E1.2 | Given the same input, when it is rendered twice in new instances, then the renders are identical sample for sample |
| AC-E1.3 | Given oversampling 2× and 4×, when the latency is read, then it equals the decimator's group delay plus the 1 ms of the limiter, and a change of the setting frees all voices |
| AC-E1.4 | Given `flt.cutoff` jumping from 200 Hz to 5 kHz, when fc is read per control step, then it reaches 63 % of the way after 5 ms ± 1 ms |
| AC-E2.1 | Given the Init patch, when one note is held, at note 60, then each output channel has an RMS of −23.8 dBFS ± 0.2 dB and a peak of −18.2 dBFS ± 0.5 dB |
| AC-E2.2 | Given one oscillator with sawtooth, pulse and triangle at full level, `pw` 0.4, fc = 20 kHz and `flt.reso` 0 in each filter style, then one note peaks below −9 dBFS and a chord of four notes does not reach the limiter |
| AC-E3.1 | Given notes 21, 60 and 108, each `feet`, `semi` −12/0/+12, `fine` ±100 cents, `layer.transpose` ±24, `layer.detune` ±100 cents, master tune ±100 cents and `p.scale` of the note's pitch class ±100 cents, one at a time, then the measured frequency is within ±0.2 cents of R-E3 |
| AC-E3.2 | Given `bend.up` 7 and `bend.down` 12, when bend is +1 and −1, then the pitch moves +7 and −12 semitones ± 1 cent; with `osc2.bendSw` off Oscillator 2 does not move |
| AC-E3.3 | Given `osc2.kbd` off and `osc2.low` on at 8′, then Oscillator 2 runs at 1.45 Hz (P5), 8.18 Hz (MM) or 2.04 Hz (other styles) ± 1 % for every key; given Oscillator 2 or 3 with `kbd` on, then the switch lowers it by 7.5, 5 or 7 octaves ± 0.2 cents |
| AC-E3.4 | Given J8 with `osc.envDepth` at its top and Envelope 1 at 1, then the pitch is 3 octaves higher ± 5 cents; given `osc.lfoDepth` at its top and a square of LFO 1, then it goes from +1 to −1 octave ± 5 cents (Appendix D.2) |
| AC-E4.1 | Given each waveform alone at 110 Hz in style J8, then harmonics 1–10 have the levels of the ideal waveform within ±0.5 dB (sawtooth 1/n; square 1/n odd; triangle 1/n² odd) and the sine has all other components below −60 dB |
| AC-E4.2 | Given a sawtooth at note 84, then every alias component below 20 kHz is at least 60 dB below the fundamental at 48 kHz and at least 70 dB below at 96 kHz |
| AC-E4.3 | Given each oscillator style, when `pw` is 0, 0.5 and 1, then the measured duty cycle is 0.5, (0.5 + pwMax)/2 and pwMax within ±0.005; for MM and P6 at `pw` = 1 the output is below −80 dBFS after 1 s |
| AC-E4.4 | Given each style and `pwmSrc` LFO 1 or LFO 2, then the duty cycle swings between 0.5 and pwMax, for J8, J6 and P6 with `pw` 0 and `pwmDepth` 1, for the others with 0.5 and 0.5; in J8, J6 and P6 the delay of the LFO does not hold it up; a waveform that only pushes upwards gives the same sweep in these three; given each style and each combination of enabled waveforms, the oscillator signal is the sum of the signals that the waveforms give alone, within 0.0001; given a triangle added to a sawtooth at a low level, the output gets 3.0 dB ± 0.2 dB louder |
| AC-E4.5 | Given J8 at note 60 and `pw` 1, then the narrow part of the pulse lasts 30 µs ± 5 %; given J6, then `pw` 0 and 1 give 50 and 95 % ± 0.5 % (Appendix D.2) |
| AC-E5.1 | Given v = 1, then each oscillator's fixed deviation read through the test interface equals σ·g of R-E5 and R-E20 for its style within 0.01 cent, and its drift stays within ± the style's drift; for J6 both are exactly 0 |
| AC-E5.2 | Given Oscillator 1 in style PS, v = 1, notes 48 and 60 held for 10 s, then the phase relation between the two voices' oscillators changes by less than 0.001 cycles; in style J8 it changes by more than 0.01 cycles |
| AC-E5.3 | Given `osc1.style` J6, `osc2.style` OB, `osc3.style` PS and v = 1, then Oscillator 1 has zero deviation, Oscillator 2 has its own per-voice deviation and Oscillator 3 the pitch-class deviation; with sync on, Oscillator 2's waveform repeats with Oscillator 1's period |
| AC-E5.4 | Given a held note, when an oscillator style changes, then the oscillator's phase is continuous across the change (no jump greater than one sample's advance) |
| AC-E5.5 | Given each waveform alone at a low level in every style, then the output in M12 differs from J8 by the ratio of 35.7 mV (sawtooth), 18.6 mV (pulse) and 56.3 mV (triangle) to 35.7 mV within ±0.1 dB, the pulse in OB by −2.3 ± 0.1 dB, and everything else by less than 0.1 dB; with sync on, Oscillator 2 in M12 and in OB is the signal of J8 times that ratio within 0.01; given Oscillator 2 as the source of cross-modulation with each combination of waveforms, Oscillator 1 is the same with M12, OB and J8 |
| AC-E6.1 | Given `sub.oct` −1 and −2, then the sub-oscillator's frequency is f1/2 and f1/4 and its edges fall within one oversampled sample of Oscillator 1's wraps |
| AC-E6.2 | Given noise alone, then its RMS before the filter is 0.4 ± 0.5 dB for both colours, and the pink spectrum falls by 3 dB ± 0.5 dB per octave between 100 Hz and 10 kHz |
| AC-E6.3 | Given the sine of three oscillators at level 1 with identical phase, then the mixer output peaks at 3.0 ± 0.1 before the filter; a level position of 0.5 gives a gain of 0.25. Given the filter style MM and three triangles at level 1 with identical phase, then the mixer output peaks at 1.35 ± 0.05; one triangle at level 1 and noise at level 1 pass without clipping |
| AC-E6.4 | Given noise alone at level 1 with each style on Oscillator 1 or 2, then its RMS before the filter is 0.4 ± 0.5 dB, and 4.8 ± 0.5 dB more where Oscillator 1 has J6; this holds for both colours |
| AC-E6.5 | Given J6 with the filter open, then the noise at level 1 keeps to the height of a pulse at level 1 for 99 % of the time ± 0.5 dB, and its highest peaks go beyond it (Appendix D.2) |
| AC-E6.6 | Given `osc.constantSum` on and sawtooths at level 1, then two oscillators reach the mixer with 0.5 each and three with 1/3 each; levels of 1 and 0.25 become 0.8 and 0.2; levels that add up to 1 or less stay; modulation of a level counts; an oscillator without a waveform takes no share; sub-oscillator and noise stay. With it off the levels are those set |
| AC-E7.1 | Given Oscillator 2 a fifth above Oscillator 1 with sync on, then Oscillator 2's signal is periodic with Oscillator 1's period, and AC-E4.2's 48 kHz limit holds for it at note 72 |
| AC-E7.2 | Given `xmod.envAmt` at +0.25 with `toOsc1` on and e1 = 1 (forced), then Oscillator 1 is 12 semitones ± 5 cents higher; with `invert` on, 12 lower; with `xmod.src` Osc 2 and only `toOsc2` on, `xmod.oscAmt` has no effect on Oscillator 2 |
| AC-E7.3 | Given `xmod.lin` on, `xmod.oscAmt` 1 and a source at a constant +0.5 (forced), then f1 is multiplied by 3.0 ± 0.1 %; given `toFlt` on and m = 0.2, fc rises by one octave ± 0.1 % |
| AC-E7.4 | Given an exponential modulation by a source at a constant +1 (forced) in each style of the modulated oscillator, then `xmod.oscAmt` at its centre and at its top raises the pitch by 12 and 48 semitones, in J8 by 36 and 72, ± 0.1; a source at −1 and `invert` lower it by the same amount at the centre (Appendix D.2) |
| AC-E7.5 | Given J8 at note 60 with sawtooth or pulse as the source and a sawtooth or sine as the modulated oscillator, `xmod.oscAmt` at its centre and the oscillator tuned to a mean frequency that is a multiple of the source's, then every alias component below 20 kHz is at least 65 dB below the partial at the frequency of the source at OS = 2 and at least 80 dB at OS = 4 |
| AC-E8.1 | Given the 6 dB and the 12 dB high-pass (Q for r = 0, 0.5, 1), then the response at 0.25, 0.5, 1, 2 and 4 × fh is within ±0.5 dB of R-E8 (fh = 500 Hz); with `hpf.link` on and `flt.envAmt` +2 octaves at e1 = 1, fh rises by 2 octaves |
| AC-E9.1 | Given each filter style, each mode it offers, r = 0 and r = 0.5, then the small-signal response at fc/16, fc/8, fc/4, fc/2, fc, 2·fc, 4·fc and 8·fc is within the tolerances of R-E9 (fc = 1 kHz); given M12 in the seven modes with three sections, the same holds at r = 1, and at r = 0.5 and 1 the peaks of LP1, HP1 and HP2 have the height of the table in R-E9 within ±0.5 dB and its place within ±6 % |
| AC-E9.2 | Given J6, P5, OB (LP4), M12, MM and P6 with no input signal and fc = 1 kHz: at the style's self-oscillation position + 0.03 (at most 1) the output after 2 s holds a tone within ±50 cents of fc at more than −50 dBFS; at r = 1 the tone is also within ±50 cents of fc; at that position − 0.05 it is below −80 dBFS. Given J8, CS, PS and OB (LP2) at r = 1: below −80 dBFS, for J8, PS and OB also with `voice.variation` 100 % and `rdev` forced to its largest value 3.464. Given a 440 Hz sawtooth of amplitude 3 at the input of each style in mode LP4 (OB also in LP2) at r = 1 and fc = 440 Hz for 5 s, then the filter output stays within ±15. Given M12 in each of the seven modes with three sections, r = 1, `voice.variation` 100 % and `rdev` 3.464: without an input signal the output is below −70 dBFS; with noise at the input, fc = 16 Hz, 1 kHz and 30 kHz and full audio-rate cutoff modulation the output stays within ±40 for amplitude 3 and finite for amplitude 9, and it is below −70 dBFS again 1 s after the noise stops. Given J8 in LP4, LP2, HP2 and Phase, r = 1, `voice.variation` 100 % and `rdev` 3.464, at `fo` = 88.2, 192 and 384 kHz: with noise of amplitude 3 at the input, fc = 16 Hz, 1 kHz and 30 kHz and with full audio-rate cutoff modulation the output stays within ±50; after the noise stops it is below −65 dBFS within 1 s, at fc = 16 Hz, where the ringing is slower, it keeps falling |
| AC-E9.3 | Given each term of the cutoff equation alone at two values (envelope amount, LFO depth with each curve, key tracking, velocity, bend, pressure, both keyboard scalings, cross-modulation, matrix, macros 1 and 5), then fc read through the test interface is within 0.1 % of R-E9, and the clamps hold |
| AC-E9.4 | Given style CS with `flt.mode` LP4, HP3, BP4 and Phase, then the responses are those of LP2, HP2, BP2 and Notch; given style PS, every mode gives the LP2 response of Core C; `flt.mode` keeps its value |
| AC-E9.5 | Given a held note with `flt.cutoff` 500 Hz, when the style changes from J8 to CS, then the voice output falls to 0 and returns within 10 ms ± one control step, and no two successive output samples differ by more than 0.05; when it changes from J8 to P5, there is no fade and the filter state is continuous; given M12, when `flt.mode` changes from LP4 to LP3 and back, both of which take the fourth section, then the output has no jump |
| AC-E9.6 | Given style OB and a 110 Hz sawtooth with fc = 2 kHz: in LP2 the output RMS at r = 0.8 is higher than at r = 0; in LP4 it is lower. Given style MM, fc = 5 kHz, r = 0 and a 110 Hz sine injected at the filter input, the total harmonic distortion at the filter output exceeds 5 % for an amplitude of 3 and is below 0.5 % for an amplitude of 0.05 |
| AC-E9.7 | Given each style, then the original and the additional modes together are exactly the modes it plays without a fallback, each once and in the order of the table; the original modes are those of "Modes per style" |
| AC-E9.8 | Given J8, J6, P5, OB, M12, MM and P6 in LP4 and OB in LP2, then the aliasing limits of R-E9 hold; given M12 in HP1 with fc = 20 Hz at 44.1 to 192 kHz, then a small sine from 500 Hz to 19.9 kHz passes within ±0.1 dB and one of 34 kHz is at least 55 dB down |
| AC-E9.9 | Given J6, r = 1 and fc = 1 kHz without an input signal, then the filter output peaks at the level of the pulse wave of one oscillator at level 1 (width 50 %, r = 0, filter open) within ±1 dB; the same holds at the output of the voice. Given a sine of amplitude 1 at the filter input in LP4 with fc = 1 kHz and r set for k = 3, then the gain is −3.0 dB at fc and −9.0 dB at fc/8 for J8, −1.5 and −6.0 dB for J6; with amplitude 2 it is −7.0 dB (J8) and −6.0 dB (J6) at fc, all ±0.5 dB (from an integration of the equations of R-E9 with small steps) |
| AC-E9.10 | Given M12 with fc = 1 kHz in Phase and in Phase+LP1, then at r = 0 a sine at √3·fc leaves the filter more than 45 dB down, at fc/8 it is 8.8 dB down within ±0.5 dB, and at fc/2, fc and 4·fc the level is that of `s·(s² + 3)/(1 + s)³`, with Phase+LP1 also times `1/(1 + s)`, within ±0.5 dB; the notch is at the same place at r = 0.5; given J8, J6, P5, OB, MM and P6 in Phase at r = 0, then every one of these frequencies passes within ±0.5 dB |
| AC-E9.11 | Given J8 in LP4 at r = 1 and a short, quiet click at the filter input (peak 0.05, a quarter of a cycle long), then the ringing falls to a quarter in 7 to 9 cycles at fc = 200 Hz, 1 kHz and 4 kHz and at each combination of host rates 44.1, 48, 96 and 192 kHz with OS = 2 and 4 |
| AC-E9.12 | Given P5 and OB in LP4 and OB in LP2 with r = 0 and a sine of 220 Hz, 3 dB below the clipping level C of R-E9, at the filter input (fc = 4 kHz), then the total harmonic distortion at the filter output is 0.05 to 0.3 % and the second harmonic is the strongest; with a sine at fc = 1 kHz that leaves the filter 6 dB below C or up to 2 dB less, it is at most 1 %, in LP4 with the second harmonic as the strongest. Given P5 at r = 0.8 and 1 and OB in LP4 at r = 1 without an input signal (fc = 1 kHz), then it is 0.2 to 1.5 % and the second harmonic is the strongest. Given the sine of 220 Hz at 2·C, then the distortion exceeds 15 %, and at 2·C and 10·C the output stays within ±1.05·C. In all these cases the mean of the output is below 0.001. Given a sine of 440 Hz and amplitude 1.5, r = 0 and 0.7, when the cutoff moves from 100 Hz to 10 kHz in 0.1 s, then what lies below 15 Hz stays more than 45 dB below the peak |
| AC-E9.13 | Given P6 in LP4, r = 0.8 and fc from 250 Hz to 4 kHz without an input signal, then the filter oscillates with a peak of 0.30 ± 0.02 times that of one sawtooth at level 1 (r = 0, filter open), at the filter output and at the output of the voice; from there to r = 1 its level keeps rising in steps that get smaller and stays below the sawtooth, and the tone stays within ±20 cents of fc. Given r = 1 and fc = 8 kHz at 48 kHz, then everything below 20 kHz that is no overtone of the tone is at least 55 dB below it at OS = 2 and 80 dB at OS = 4; with fc = 30 kHz, with and without a sawtooth, the filter output stays within ±4 |
| AC-E9.14 | Given OB in LP2 at r = 1 and one quiet cycle of a sine at fc at the filter input (peak 0.01), then the ringing falls to a quarter in 19 to 23 cycles (5.3 with the Q of 12 of version 1.1.0) at fc = 200 Hz, 1 kHz and 4 kHz and at each combination of host rates 44.1, 48, 96 and 192 kHz with OS = 2 and 4. Given a small sine at fc, then its gain is that of Q = 0.5·24^r within ±0.3 dB at r = 0.3 and 0.5. Given LP2, HP2, BP2 and Notch, r = 1, `voice.variation` 100 % and `rdev` 3.464, at `fo` = 88.2, 192 and 384 kHz: with noise of amplitude 3 and 9 at the input, fc = 16 Hz, 1 kHz and 30 kHz and with full audio-rate cutoff modulation the output stays within ±4; after the noise stops it is below −65 dBFS within 1 s, at fc = 16 Hz it falls by more than 15 dB in 0.6 s. Given a sine at fc = 1 kHz that leaves LP2 at r = 1 between 5 and 7 dB below C, then the total harmonic distortion is 0.2 to 1 %. Given a sawtooth at C4 through BP2 with fc = 262 Hz, then it is at most 12 dB quieter at r = 1 than at r = 0 |
| AC-E9.15 | Given P6 in LP4 at r = 1 without an input signal and OS = 4, then the filter oscillates at 10 to 25 Hz with `flt.cutoff` at position 0, within ±10 cents of 523 Hz with the cutoff there, and at 19 to 24 kHz at position 1, always with a peak above 0.3 times that of a sawtooth at level 1 (Appendix D.2) |
| AC-E9.16 | Given PS at r = 1 and fc = 5 kHz at each combination of host rates 44.1, 48, 96 and 192 kHz with OS = 2 and 4, then the ringing behind an edge has fallen to a tenth after 4.9 cycles for a small step and 4.0 for a pulse of one PS oscillator at level 1 (note 53), each ± 0.5; the drawing of the manual shows four to five (Appendix D.2) |
| AC-E10.1 | Given `amp.velAmt` 0.5 and velocity 64 (Linear curve), then the gain factor is 0.752 ± 0.002; given `amp.lfoDepth` at depth 0.5, the level swings between 0.5 and 1 in every LFO style and with each of the five shapes from Triangle to Square; `kbd.levelHigh` +1 at note 96 gives +12 dB ± 0.1; `press.level` 1 without pressure gives −12 dB ± 0.1 |
| AC-E10.2 | Given `amp.pan` −1, 0, +1, then left/right gains are (1, 0), (0.707, 0.707), (0, 1) ± 0.001; with `amp.spread` 1 voices 0 and 1 sit at −1/8 and +1/8 |
| AC-E10.3 | Given `amp.sine` at 1 and the filter closed (cutoff 20 Hz, all levels 0), then the output is a sine at Oscillator 1's pitch; given a square of Oscillator 1 through the open filter in style CS and then the sine alone, both at 1, both at 0.5 or both at 0.25, then the fundamental of the sine is π/4·1.25 times that of the square within 0.1 dB, and the sine has the same level in every style; given `amp.envMode` Gate, the level rises and falls in 2 ms ramps |
| AC-E10.4 | Given `env2.init` 0.3, then the output is silent while e2 is below 0; given `env2.delay` 0.5 s, mode Freerun and a key press of 50 ms, then the note is heard after 0.5 s; given a released note, then the voice is reported free one control step after its contour falls below 0.0005, and a free voice adds exactly 0 to the output |
| AC-E10.5 | Given the filter style MM, fc = 20 kHz, r = 0 and a triangle at note 48, then at an amplitude of 0.6 every harmonic of the output is at least 35 dB below the fundamental and at the filter output the 3rd is at −19 dB ± 1 dB; at amplitude 1 the 3rd is above −22 dB, and with three triangles in phase above −13 dB. At `env2.sustain` 0.1 the harmonics are the same within 0.5 dB. Given r = 1 without an input signal, then the harmonics at the filter output stay 30 dB below the tone; with `amp.sine` alone the output stays a sine |
| AC-E10.6 | Given the filter style MM with fc = 12 kHz and r = 0.65, and three oscillators at level 1 with the sawtooth, the pulse, or sawtooth, pulse and triangle together, at notes 60, 84, 96 and 108, then every alias component of the output below 20 kHz is at least 50 dB below the fundamental at OS = 2 and at least 80 dB at OS = 4 |
| AC-E10.7 | Given `MM Pure`, `Three makers` and `Moog ensemble` with the keys 48, 55, 60 and 64 at velocity 127, then the RMS of the first 1.5 s is −21.3, −22.2 and −18.5 dBFS ± 1 dB, as before the overdrive was added |
| AC-E11.1 | Given each envelope style and positions 0, 0.5 and 1, then the attack from 0 to 1 takes T_A within 2 %, and the decay toward sustain 0 has fallen to 1/e after T_D/5 within 2 %; likewise the release |
| AC-E11.2 | Given style M12, then the attack is a straight line (maximum deviation from the line 1 % of full scale); given the other styles, the level at T_A/2 is the exponential's value for the style's target within 1 % |
| AC-E11.3 | Given Freerun and a key released during the attack, then decay completes before the release starts; given DADR and a held key, the release starts T_D after the decay began; given `reset` on, a retriggered envelope starts from 0; off, from its current level |
| AC-E11.4 | Given `trig` Single in Solo with legato playing, then the envelope does not restart; Multi restarts; LFO 1 with `gated` on restarts at each wrap of LFO 1 only while the key is held |
| AC-E11.5 | Given `env.init` 0.3 and `env.amp` 0.8, then the output starts at −0.24, peaks at 0.8 and returns to −0.24; `env.keyFollow` 1 at note 96 halves the times; `env.delay` 0.5 s delays the attack by 0.5 s |
| AC-E11.6 | Given a note in its decay, when its envelope's style changes, then the level is continuous and the remaining decay uses the new style's time for the unchanged position |
| AC-E11.7 | Given style M12 with attack and release at position 1, then the attack takes 16 s within 2 %, the sound has fallen by 43 dB 90 s after the key-up and the voice is free after 137 s. Given style OB, then the attack takes 25 s, the sound has fallen by 43 dB after 85 s and the voice is free after 129 s; at position 0 the attack takes 1.7 ms and the release falls to 1/e in 1.2 ms. Given a matrix slot that asks for 16 times the longest time, then M12 takes 60 s for the attack and 180 s for the release, OB 60 s and 170 s, J8 and P5 take 60 s for both |
| AC-E11.8 | Given CS and attack positions 0.2 and 0.7, then Envelopes 1 and 2 reach their peak after 4 and 125 ms ± 5 %; given J8 and position 1, then after 6 s ± 2 %; given `env.delay` at its top, then the note is heard after 9 to 11 s (Appendix D.2) |
| AC-E12.1 | Given each LFO style and rate positions 0, 0.5 and 1, then the frequency is within 1 % of the table; the delay time at position 1 is the table's value and the gain follows the delay law of the style |
| AC-E12.2 | Given each waveform, then its shape matches R-E12 (maximum error 0.02 at control-step resolution; within one control step of a jump the value lies between both sides); Random changes only at wraps; Sample holds the sampled source value; `lag` smooths with τ = 0.1/f within 10 % |
| AC-E12.3 | Given scope Voice and Layer and retrigger Off, Single and Multi, then phases follow R-E12 (two voices started 100 ms apart share the phase in Layer scope and differ in Voice scope with Multi) |
| AC-E12.4 | Given `lfo.sync` on at 120 BPM and 1/4, then the rate is 2 Hz for every style; with the host transport running and Retrigger Off the phase is 0 at every quarter-note position; with Retrigger Multi it is `lfo.phase` at each note start |
| AC-E12.5 | Given `vib.wheel` at depth 100 cents, the wheel at 1 and `vib.rise` 1 s, then the vibrato depth rises linearly to ±100 cents in 1 s; with `osc2.lfoSw` off Oscillator 2 has none |
| AC-E12.6 | Given each LFO style with the delay at maximum and a note whose level follows the LFO, then the sound is steady for 4 s (J8), 2 s (J6), 8 s (P6) and a quarter of the delay time (others) after the key, and its modulation reaches full depth after 8 s, 3 s, 8.15 s and the whole delay time (3 % and 97 % of the depth within 0.1 s) |
| AC-E12.7 | Given `osc.lfoDepth` at 100 cents on a held note and each LFO style, then the sawtooths and the square move the pitch between the played note and +200 cents (P5, MM) or +100 cents (OB), and between −100 and +100 cents in the other styles; Triangle and Sine do the latter in every style (± 3 cents). With the delay the pitch starts at the played note, with `lfo.amp` 0.5 it reaches half the height, with `lag` it stays between 0 and the highest value, and with Retrigger Multi and start phase 0 Saw up begins at the played note |
| AC-E12.8 | Given the PS style at the top of its range and rates from 97.3 to 200 Hz at `fs` = 44.1 and 48 kHz, then the frequency is right within 0.1 % and every component of the LFO signal that is no harmonic of the rate lies at least 40 dB (Triangle, Sine) or 30 dB (Saw up, Saw down, Square) below its strongest harmonic; the pitch of a sine that follows the LFO over ±77 cents has no such component above −60 dB |
| AC-E12.9 | Given a pulse wave of 1 kHz with a width of 30 % that follows an LFO of style CS (Sine), when `lfo.rate` is at 0.5 and 1, then the strongest side line of its fundamental lies 6.32 and 200 Hz ± 1 % away from it |
| AC-E13.1 | Given a ramp of 1 s, then its value is 0.5 after 0.5 s and 1 from 1 s on; Single does not restart it on a legato note |
| AC-E13.2 | Given tracking points 0, 1, 0, 1, 0 and a source sweeping its range, then the output is the triangle pattern through those points; for a bipolar source the centre maps to p3; an envelope at level 0.5 maps to p3; a sawtooth of an LFO in the styles P5, OB and MM sweeps all five points, also through the lag; sampled by an LFO with the waveform Sample it covers the upper half of the range, p3 to p5 |
| AC-E13.3 | Given the lag with a step input and T_L = 1 s, then Linear reaches the target after 1 s on a straight line, Exponential has covered 63 % after 0.33 s, Equal time reaches it after 1 s for a small and a large step |
| AC-E14.1 | Given a patch with 20 used slots, when the slots are stored in reverse order, then the two renders differ by less than −80 dBFS |
| AC-E15.1 | Given 4 voices and notes played one at a time: Rotate uses voices 0, 1, 2, 3, 0; Reset always uses voice 0; Reassign gives a repeated note its former voice |
| AC-E15.2 | Given `flt.cutoff` 500 Hz, 4 voices, 4 held notes and a fifth, then the voice whose note started first is taken, its envelope continues from its level and no output sample jumps by more than 0.2 |
| AC-E15.3 | Given `voice.damp` on and a chord in a 5 s release, when a new detached note starts, then the old voices are free within 150 ms |
| AC-E15.4 | Given Solo with keys 60, 64, 67 held in that order: Last sounds 67, Low 60, High 67; releasing 67 with Last returns to 64; with `voice.legato` on the return does not restart the envelopes |
| AC-E15.5 | Given Unison with 4 voices and 10 cents detune, then the voices sit at −10, −3.33, +3.33, +10 cents and each has the gain 0.5; with `voice.count` 1 the single voice has no detune and the gain 1 |
| AC-E15.6 | Given a learned chord 0, 4, 7 and `voice.chord` on in Poly, then one key starts three voices at those offsets; in Unison with 6 voices each offset gets two voices |
| AC-E15.7 | Given the sustain pedal down, then released keys keep sounding until the pedal goes up; controller 123 releases everything; controller 120 frees all voices within one control step |
| AC-E15.8 | Given Shared with 8 voices and keys pressed one after the other, then they get 8; 4, 4; 3, 3, 2; 2, 2, 2, 2; and so on to 1 each for eight keys, also with 1, 5 and 16 voices; a ninth key is silent until a key is released and sounds then; a released key fades and its voices are shared out at the next key press; the voices of each key sit evenly between −detune and +detune, and those that a held key keeps do not start again; priority, Legato, Unison voices and chord change nothing |
| AC-E15.9 | Given Shared with 8 voices, then the RMS level over 8 s with 1, 3 and 8 keys differs by less than 1 dB and is within 1 dB of one note in Poly, with J8 and with PS oscillators; with releasing voices when a new key is pressed it stays within 2 dB; 16 voices forced in phase on one key are 12 dB above one voice, below a chord of 16 keys in Poly, and the output stays below ±1.0 |
| AC-E15.10 | Given Shared with the sustain pedal, `voice.count` changed while keys are held, Split and Layer, the arpeggiator at a gate of 50 and 100 %, glide, or 4,000 random actions, then every press has all voices sounding, no key sounds that is not held, and after the last release no voice is held |
| AC-E16.1 | Given `glide.time` 1 s and a jump of 24 semitones: Linear arrives after 2 s, Equal time after 1 s, Exponential has covered 95 % after 1 s (± 2 %); Legato glides only when a key is held; `glide.gliss` gives 24 distinct semitone steps |
| AC-E17.1 | Given Split at 60, then note 59 sounds only layer B and note 60 only layer A; Layer sounds both; Single only A; `b.layer.channel` 2 makes B ignore channel 1; `p.balance` +1 silences B and leaves A at unity |
| AC-E18.1 | Given the ring modulator at depth 1 and 100 Hz on a 1 kHz sine, then the output holds 900 Hz and 1,100 Hz and the 1 kHz component is at least 40 dB below them; `ring.envDepth` 2 octaves raises the frequency to 400 Hz at the envelope's peak; at the bottom of `ring.speed` the level of the sound has a null every 2.5 s ± 1 % |
| AC-E18.2 | Given the resonators at mix 1, then the response peaks at `res.f1…3` within 2 % with a gain of 1.31 ± 3 % (at 1 kHz) and a −3 dB width of f/5 ± 10 %; with all three at 60 Hz the response from 20 to 400 Hz is that of the high-pass and the band-passes of R-E18 within 0.3 dB; at mix 0 the response from 20 to 400 Hz is that of the high-pass alone within 0.3 dB, and switched off the output equals the input; switched off and on again during a tone they start without a jump and with empty filters; with depth 1 octave resonators 1 and 3 move up while 2 moves down |
| AC-E18.3 | Given `fx1.type` CS Chorus and then CS Tremolo, when `fx1.speed` is at 0, 0.5 and 1, then the rate of the fast LFO is 0.1, 0.45 and 2 Hz and 0.75, 3.66 and 17.86 Hz within 1 %, the status line shows it in Hz, and "Enter value…" with "2 Hz" sets a rate of 2 Hz for either effect; given P6 Ensemble at speed 0, 0.5 and 1, then the slow rate is 0.028, 0.183 and 1.2 Hz; given each of the eight slot effects at speed 0.5 and depth 0.5, then the modulation rate is within 1 % and the minimum and maximum delay within 2 % of R-E18 (read through the test interface); at `fx.mix` 0 the slot's output equals its input sample for sample; the same effect in both slots works |
| AC-E18.4 | Given J6 Chorus I or P6 Ensemble on a mono source, then the correlation between left and right is below 0.9; with the slot Off it is 1 |
| AC-E18.5 | Given the delay in free mode at 250 ms, feedback 50 %, decay 0 and a 50 ms burst of a 500 Hz sine at its input, then repeats arrive every 250 ms ± 1 sample and the RMS level of each is 6.0 dB ± 0.5 dB below the previous; with decay 1 and a burst of white noise the spectral centroid of each repeat is lower than that of the previous one |
| AC-E18.6 | Given the delay synced at 120 BPM, then the times are 500, 250 and 125 ms for 1/4, 1/8, 1/16 Straight, two thirds of those for Triplet and 1.5 times for Dotted, within 1 sample; at 30 BPM with 1/4 Dotted the time is 3,000 ms |
| AC-E18.7 | Given a sounding repeat, when `dly.time` changes from 250 to 300 ms, then the pitch of the repeats does not change (the measured frequency of a sine in the line stays within 1 cent) and the change completes in 50 ms ± one control step |
| AC-E18.8 | Given All styles set to each of the nine styles, then `ring.on`, `res.on`, `fx1.type`, `fx2.type` and `dly.on` have the values of the table in R-E18 and every `osc`, `flt`, `env` and `lfo` style of the layer is that style; no other parameter changed |
| AC-E18.9 | Given each of the three J6 effects at speed 0.5 and depth 0.5 and a sine at its input, at host rates of 44.1, 48, 96 and 192 kHz, then the level of the wet path from 1 to 15 kHz is within 2 dB of the filters in R-E18, −11 dB at 10 kHz and −36 dB at 15 kHz; given J6 Chorus II at depth 1, at 44.1 and 48 kHz, then the images of the interpolation are at least 33 dB below a full-level sine of 3 to 20 kHz at its input; given P6 Chorus, then its wet path is 3 dB down at 9 kHz against its level at low frequencies |
| AC-E18.10 | Given J6 Chorus I+II at speed 0.5 and depth 1 on a mono source, then with `fx{k}.j6Motion` Opposite the two delays always add up to 6.6 ms and the sides differ; with Together both delays are equal, each runs from 2.9 to 3.7 ms at 9.5 Hz, and left equals right sample for sample; the other effects give the same samples with both settings; a change while it sounds makes no step in the delay |
| AC-E18.11 | Given P6 Ensemble at mix 1 and a click at its input, then nothing leaves the slot before its shortest delay, and the mono sum of the output holds three clicks of equal size within 2 %; at mix 0.5 the click also comes through at once, at half its size; at speed 0.5 the delays of the clicks swing at 0.184 and 3.80 Hz within 3 %, the fast swing being 1/12 of the slow one within 10 %; given two octaves of sines, then each side is 2.1 ± 1 dB louder than the input, as in 1.1.0; given two P6 Ensembles in series at depth 1 and silence after a click, then the click still arrives in full; at 44.1 and 48 kHz everything outside the sweep of a full-level sine of 3 to 17 kHz is at least 35 dB below it |
| AC-E18.12 | Given P6 Chorus at mix 1 and depth 1 and clicks at its input, then each click comes through at once at full size, followed by one delayed click of half its size (± 2 %), positive on the left and negative on the right, which arrives after 2.0 to 5.6 ms (± 0.1 ms) over a sweep; given two octaves of sines, then each side is 1 ± 0.5 dB louder than the input; given P6 Phase at mix 1 and depth 0 and a click, then exactly one delayed click of the same size (± 2 %) follows after 1 ms on both sides and nothing after it, and a sine at the first notch is at least 40 dB below one at the first peak, which is 6 ± 0.2 dB above the input; at 44.1 and 48 kHz, depth 1 and speed 0.5 everything outside the sweep of a full-level sine of 3 to 17 kHz is at least 30 dB below it with either effect |
| AC-E18.13 | Given `hpf.j6Step` 1, 2 and 3, at host rates of 44.1, 48, 96 and 192 kHz, then the layer's response from 50 Hz to 15 kHz is within 0.1 dB of R-E18; at 0 the samples are those of the input. Given a chord with staggered releases, then the output with the high-pass is the output without it, filtered afterwards, within −100 dBFS; the other layer does not change; with the ring modulator on, a 100 Hz tone loses its level before it is modulated. Given a full-level 50 Hz tone and every change between the steps, also during the last change, then no click is added (the third difference of the signal stays below 0.004, a hard switch gives more than 1) |
| AC-E18.14 | Given each of the three P6 effects in either slot with `fx{k}.p6Output` Mono and different signals left and right, at `fx.mix` 1 and 0.5, then left equals right sample for sample and is, within −120 dBFS, the output of R-E18: for Phase and Ensemble (L + R)/2 of the stereo output, for the chorus the left side of the stereo output that (L + R)/2 at the input gives; with Stereo a click delayed by the chorus is negative on the right, with Mono positive on both sides; the other effects give the same samples with both settings. Given two octaves of sines on a mono source, then Mono changes the level of a side by 0 ± 0.3 dB with chorus and phaser and by −2.2 ± 0.5 dB with the ensemble. Given a full-level 50 Hz tone and changes of the setting, then no click is added (the third difference of the signal stays below 0.0001, and below 0.001 when it is switched back during the last change, where a hard switch gives more than 0.1); at 44.1 and 48 kHz everything outside the sweep of a full-level sine of 3 to 17 kHz is as far below it as in AC-E18.11 and AC-E18.12 |
| AC-E18.15 | Given CS Chorus and CS Tremolo at mix 1 and depth 1 and short clicks at its input, then two delayed clicks follow on both sides, the second at twice the delay of the first (apart from what the delay moves in between), and over the sweep the gains of the four paths are those of R-E18 within 3 %, tap 1 left against tap 2 right and tap 2 left against tap 1 right; both LFOs show in these gains and in the delay with the rates fA and fA/8.93 within 1 %, for the tremolo at speed 1 17.86 and 2 Hz. Given one tap alone, then its level from 50 Hz to 10 kHz is within 1.5 dB of the filters of R-E18 at host rates of 44.1, 48, 96 and 192 kHz. Given two octaves of sines at depth 0.5, then each side is 2.4 dB louder with the chorus and 4.7 dB quieter with the tremolo than the input, each ± 1 dB, as in 1.1.0; given two of them in series at depth 1 and silence after a click, then the click still arrives in full; at 44.1 and 48 kHz everything outside the sweep of a full-level sine of 3 to 17 kHz is at least 45 dB below it. A sound of version 1 keeps the position of its Speed knob |
| AC-E18.16 | Given a sine tone and the ring modulator at depth 1 with a speed of one cycle in 150 ms and in 5 ms, then the strongest line of the output lies 6.67 and 200 Hz ± 5 % beside the tone, which itself is at least 40 dB lower; given `ring.attack` 31 ms, then the frequency is highest 31 ms ± 5 % after the key (Appendix D.2) |
| AC-E19.1 | Given 32 loud voices, then no output sample exceeds 0.966; `p.volume` −6 dB halves the output; a mono bus carries (L + R)/2 |
| AC-E19.2 | Given a 997 Hz sine at the limiter at 44.1, 48 and 192 kHz, then below the ceiling the output is the input delayed by 1 ms, sample for sample; 8 and 16 dB above it no sample exceeds 0.966, both channels keep their ratio and harmonics 2, 3, 5 and 7 are at least 60 dB below the tone; once the peaks are over it is a pure delay again |
| AC-E20.1 | Given v = 0 and two voices playing the same note with forced equal phases and noise off, then their outputs are identical; given v = 1, the drawn deviations equal those of a reference implementation of R-E20's generator in the test |
| AC-E21.1 | Given each macro at +1 and −1, then the affected quantity changes as in R-E21 (for example macro 1: fc × 8 and ÷ 8; macro 3: T_A of Envelopes 1 and 2 × 8 and ÷ 8) and no parameter position changes |

### 13.3 Modulation

| ID | Criterion |
| --- | --- |
| AC-M1.1 | Given each of the 27 sources routed to Cutoff with amount 1 and curve Linear, and `flt.cutoff` 632 Hz, when the source is driven over its range, then fc, where it is not clamped, moves by 5 octaves times the source's range of R-M1 |
| AC-M2.1 | Given each of the 54 destinations with a constant source of 1 (Velocity 127), amount +0.5 and a base value from which the result stays inside the clamps, then the destination changes by half its full scale of R-M2 within 0.5 % |
| AC-M3.1 | Given `osc.lfoDepth` at position 0.5, then the depth is 600, 424.3, 300 and 150 cents (± 0.5 %) for Linear, Soft, Quadratic and Cubic; at 0 it is 0 and at 1 it is 1,200 for all four; changing `osc.lfoCurve` leaves the position of `osc.lfoDepth` unchanged. The same holds for `flt.lfoDepth` (5 octaves), `amp.lfoDepth` (100 %) and the three vibrato depths |
| AC-M3.2 | Given a slot with amount −0.5 and curve Quadratic, then its contribution is −0.25 × source; two slots to the same destination add |
| AC-M3.3 | Given host automation writing position 0.3 to `osc.lfoDepth`, then the depth is 1,200 × 0.3^p cents for the current curve; a MIDI controller value of 64 sets position 64/127 |

### 13.4 Arpeggiator and tempo

| ID | Criterion |
| --- | --- |
| AC-A1.1 | Given keys 60, 64, 67 held and range 2, then one cycle is: Up 60 64 67 72 76 79; Down 79 76 72 67 64 60; Up/Down exclusive 60 64 67 72 76 79 76 72 67 64; Up/Down inclusive 60 64 67 72 76 79 79 76 72 67 64 60; Random only notes of that set, and over 600 steps each of the six notes between 50 and 150 times |
| AC-A1.2 | Given gate 50 % at 1/8 and 120 BPM, then each note lasts 125 ms; at 100 % it ends when the next starts |
| AC-A1.3 | Given keys held when the arpeggiator is switched on, then they stop sounding directly and the pattern plays them; given the sustain pedal down and the keys released, the pattern goes on and each step still ends after its gate; given latch on, then released keys keep playing; a key pressed after all were released starts a new list; switching the arpeggiator off ends all its notes |
| AC-A2.1 | Given every entry of the division list at 120 BPM, then the step length is its quarter-note length × 500 ms within 1 sample; with the host transport running, steps start on the host grid |
| AC-A2.2 | Given no host tempo, then `p.tempo` sets the step length; given `p.arp.sync` off and `p.arp.rate` 8, then steps are 125 ms apart, and 2.5 s at 0.4, the lowest rate |

### 13.5 MIDI

| ID | Criterion |
| --- | --- |
| AC-C1.1 | Given learning is active, when controller 1, 64 or 123 arrives, then no entry is created and the status line shows the reserved message |
| AC-C2.1 | Given a new instance, then the CC map is the default of R-C2; controller 74 at 127 sets `a.flt.cutoff` to position 1; a controller on a `CHOICE` with 9 values maps 0…127 to the nine values in equal ranges; loading a preset leaves the map unchanged; a state round trip restores it |
| AC-C3.1 | Given soft takeover on and a parameter at 0.8, when a controller sends 20, 40, 105, 110, then the parameter stays at 0.8 until the third message (which passes 0.8) and follows from there |
| AC-C4.1 | Given pitch bend values 0, 8192, 16383, then bend is −1, 0, +1; given polyphonic pressure 127 on note 60 only, then only that voice's Pressure source is 1; given a note-off velocity of 100, Release velocity is 0.787 after key-up |
| AC-C5.1 | Given velocity 64, then vel is 0.710, 0.504 and 0.254 (± 0.002) for Soft, Linear and Hard |
| AC-C6.1 | Given the setting on, program change 3 loads the fourth preset of the list; a number beyond the list does nothing; with the setting off nothing loads |
| AC-C7.1 | Given any input, then the plugin's MIDI output buffer is empty |

### 13.6 Interface

| ID | Criterion |
| --- | --- |
| AC-U1.1 | Given the editor, when every view and tab is visited (all three pages of Envelopes and LFOs, Routing off and on, the key modes Single, Layer and Split, the Tuning and Fader curve dialogs), then every parameter ID has exactly one control (for `trk{n}.p{j}` its point, for the curve parameters the control named in §5.12), in the place named in §4 and §5, fully inside the 1280 × 800 area, at least 24 × 24 px, with a label; and the areas of the measurement table in §5 have their sizes within ± 8 px |
| AC-U2.1 | Given a knob at position 0.5: a 100 px upward drag gives 1.0; with Shift 0.55; a wheel notch +0.01 (its gesture ends 500 ms later); a double click the default; Page Up +0.1; "Enter value…" with "440 Hz" on `flt.cutoff` sets 440 Hz; an unreadable entry changes nothing; each gesture sends one begin and one end to the host |
| AC-U3.1 | Given the Sound view, when every style selector and `flt.mode` is stepped through all its values, then the number, IDs and bounds of all controls and the positions of all other parameters stay the same |
| AC-U3.2 | Given `hpf.mode` 6 dB, then `hpf.reso` is drawn dimmed and still changes when operated; `fx{k}.j6Motion` likewise with every effect type but J6 Chorus I+II, and `fx{k}.p6Output` with every type but the three P6 effects; in the voice mode Shared the six controls named in R-E15 are dimmed |
| AC-U3.3 | Given the key mode Single, then the header shows neither Split nor A/B; in Layer it shows A/B; in Split it shows both; with Routing lit each oscillator column shows its routing switches in place of its waveform drawing and all other controls keep their bounds |
| AC-U3.4 | Given the Sound view with each of the nine filter styles, then the block "High-pass" holds the controls of `hpf.cutoff`, `hpf.reso`, `hpf.mode`, `hpf.link` and `hpf.j6Step` and no other, its switches set 6 dB and 12 dB and the steps 0 to 3 of the Juno high-pass and nothing else, and the response display is lowered by that high-pass |
| AC-U4.1 | Given `env1.attack` at position 0.5, then the status line shows the time of the envelope's current style (77.5 ms for J8, 31.6 ms for CS) and changes when the style changes |
| AC-U5.1 | Given the open editor, when the host changes a parameter, then its control shows the new value within 50 ms; with Animations off no control pulses |
| AC-U6.1 | Given the source code, then no colour, font size or line width literal appears in interface code outside the theme table (checked by a script in CI) |
| AC-U7.1 | Given three control gestures, a preset load and a matrix assignment, then five Undo steps restore the starting state exactly and five Redo steps the end state; a host automation change creates no undo step; after 101 steps the first cannot be undone |
| AC-U8.1 | Given a loaded preset, when any parameter changes (by control, host or controller), then the header shows the modified mark; after Save it is gone |
| AC-U9.1 | Given the character chooser of each of the 14 stages, then it is titled "<stage> character", shows nine cards in the order of §5.5 with the labels, reference names, that stage's sentences and fact lines, a drawing on filter, envelope and LFO cards and none on oscillator cards, and the footer line of §5.5; opening and closing it without a pick changes no parameter |
| AC-U9.2 | Given `env1.attack` at position 0.5, then the J8 card of the Env 1 chooser reads "Attack to 6.00 s, here 77.5 ms" and the CS card "Attack to 1.00 s, here 31.6 ms"; the drawing of each filter card equals the response display of §5.3 computed with that card's style and the current positions |
| AC-U10.1 | Given Envelope 2 with style J8 and `env2.attack` at position 0.5, when the Peak handle is dragged 20 px to the left and 10 px down, then only `env2.attack` and `env2.amp` change and both decrease, their knobs show the new values, the host receives one begin and one end gesture for each of the two parameters, and one Undo restores both; a press and release without movement changes nothing and creates no undo step |
| AC-U10.2 | Given a drag of the Corner handle to the right, then the Peak handle keeps its place during the drag (the time scale is frozen), a dashed line captioned "J8 limit" appears where the decay segment ends at position 1 if that lies inside the drawing, `env2.decay` stops at position 1 when the pointer goes beyond it, and after the release the shape again fits the drawing |
| AC-U10.3 | Given each handle of an envelope with any of the nine styles, random positions and `env.amp` at 0.2 or more, when the handle is dragged by (+15 px, −8 px) and back by (−15 px, +8 px) in one gesture, then every position is within 0.005 of its start; the Start handle is filled for M12 and CS and hollow for the other seven, and its status text then ends with "(added by PolySub, not on the original <label>)" |
| AC-U10.4 | Given the filter display, when the filter handle is dragged to the horizontal centre and to its upper limit, then `flt.cutoff` is at position 0.5 (632 Hz) and `flt.reso` at 1; when the high-pass handle is dragged at 6 dB, then only `hpf.cutoff` changes; at 12 dB dragging it up changes `hpf.reso`; at the left edge `hpf.cutoff` is at position 0 |
| AC-U10.5 | Given Track 2, when its third point is dragged to the top, then `trk2.p3` is 1 and no other parameter changes; with keyboard focus on the point, Up raises it by 0.01 and Shift+F10 opens its context menu |
| AC-U10.6 | Given an envelope with style M12, attack 10 ms, decay 100 ms and the longest release, then the Peak, Corner and End handles can each be grabbed on their own and the End handle reads "Release 90.0 s"; with the release at its default position the "M12 limit" line stands inside the drawing; with all times at position 1 the shape fits the drawing |
| AC-U11.1 | Given the factory bank, then the browser row of `J6 Pure` shows "all J6", a hybrid shows its distinct labels in the order of §5.2, and the search text "ob" lists exactly the presets whose name, author, comment or character summary contain it |
| AC-U11.2 | Given a layer whose 14 stages are J6, then the Set all row reads "Characters: All Juno-6/60" and J6 is lit; after `lfo3.style` changes to P5 it reads "Characters: Mixed" and no button is lit; the change shows within 50 ms |
| AC-U11.3 | Given the arpeggiator list C4, E4, G4 and range 1: Up/Down exclusive draws 8 bars for two cycles of C E G E with the caption "Your keys, 4 steps, then repeats"; Up/Down inclusive draws 12 bars with "6 steps"; Random ends the caption with ", random order"; with an empty list the caption starts "Example C E G" |
| AC-U11.4 | Given `dly.sync` Synced, 1/8, Dotted at 120 BPM, then the Delay box shows "375 ms at 120 BPM" |
| AC-U11.5 | Given a layer whose slots use only Ramp 2 and LFO 4, then the strip shows Env 1, Env 2, LFO 1, LFO 2, Velocity, Pressure, Mod wheel, Key, Ramp 2, LFO 4 and the button "17 more", and the chips of Ramp 2 and LFO 4 show their counts |
| AC-U11.6 | Given `flt.envSrc` Env 2 and `amp.envMode` Env 2, then Envelope 1 is captioned "Free source" and Envelope 2 "Filter and amp"; with `amp.envMode` Gate, Envelope 2 is captioned "Filter" |
| AC-U11.7 | Given `flt.style` J8, then the mode list reads "Low-pass 12 dB/oct", "Low-pass 24 dB/oct", a divider and the thirteen other modes; with M12 it has all fifteen and no divider. Given `flt.mode` HP3 and style CS, then the list reads "Low-pass 12 dB/oct", a divider, "High-pass 12 dB/oct", "Band-pass 6 dB/oct per side", "Notch", the selector shows "High-pass 12 dB/oct" and the display "Closest to High-pass 18 dB/oct"; with PS the list has the one entry "Low-pass 12 dB/oct"; with P6 the selector shows "High-pass 18 dB/oct" again |
| AC-U11.8 | Given `osc1.style` M12 and one waveform at a time, then the drawing of the pulse is 0.52 ± 0.02 and that of the triangle 1.58 ± 0.03 times as high as that of the sawtooth; with OB the pulse is 0.77 ± 0.02 times as high; every combination of waveforms in every style stays inside the drawing area |
| AC-U11.9 | Given the waveform Square, then the drawing of the LFO box and the cards of the LFO chooser show it on both sides of the zero line for J8, J6, M12, CS, P6 and PS and standing on that line for P5, OB and MM, all inside the drawing; a change of the style redraws the box. Given `osc.lfoDepth` at 300 cents and `flt.lfoDepth` at 1 octave with style MM, then "Set on the panel" reads "0 to +6.00 st" and "0 to +2.00 oct"; with style J8 or the waveform Triangle "±3.00 st" and "±1.00 oct" |

### 13.7 Presets and state

| ID | Criterion |
| --- | --- |
| AC-P1.1 | Given a preset file with an unknown ID, a missing ID, a value out of range and an unknown choice label, then it loads with ignore, default, clamp and default; given invalid JSON, another `format`, `version` 3, 0 bytes or more than 1 MB, the message of §5.9 appears and the patch is unchanged |
| AC-P1.2 | Given a preset file and a plugin state of version 1 with one of the ranges named in R-P1a at positions 0.3, 0.5 and 0.8, when it is loaded, then the time, rate or speed is that of version 1.1.0 within 0.01 %; for M12 a stored attack of 20 s becomes 16 s and a rate of 40 Hz becomes 25 Hz, for OB a stored attack of 1 ms becomes 1.7 ms and a stored decay or release of 2 ms becomes 6 ms, the ends of today's ranges; a file or state of version 2 is taken as it is; Poly, Solo and Unison of version 1 stay what they are |
| AC-P1.3 | Given a preset file or a state of version 1 or 2 with an oscillator of J8, J6 or P6 whose pulse width follows an LFO, when it is loaded, then `pw` and `pwmDepth` have the stored values; `J6 Pure` has those of version 1.2.0 |
| AC-P2.1 | Given a modified patch with chord, CC map and settings, when the state is saved and loaded into a new instance, then all positions and data are equal and a 5 s render is identical sample for sample |
| AC-P3.1 | Given the factory bank, then it holds the 65 presets of §4.5 with the values of Appendix A, and every category has a preset; saving as "Init" creates a user file and leaves the factory preset unchanged |
| AC-P3.2 | Given each factory preset except `Init`, when four notes (one in Solo) are held at velocity 100, then its loudness is within 0.7 dB of Appendix A.13; with eight notes at velocity 127 the limiter has nothing to do |
| AC-P3.3 | Given the further sounds of Appendix A.11, then `Cross-mod bell` is within 3 cents of its key from C3 to C6, `Polysix arpeggio` plays one note at a time over two octaves, `Solo glide bass` sounds one voice for three keys, `Shared unison lead` eight voices for one key, and `Split bass and pad` plays layer B below C4 and layer A from C4 upwards |
| AC-P3.4 | Given the 36 sounds of Appendix A.12, then all stages of each layer that sounds have the character of its original; `Go-getter sync` and the last part of `Poly-Mod clang` are within 3 cents of their key; `Expanding stack` sounds six voices for one key |
| AC-P3.5 | Given `Grand tour` and one held chord of four keys, then all 32 voices sound after 5 s, all nine styles are in use, and no slot of the matrix is empty in either layer |
| AC-P4.1 | Given a changed setting, then `settings.json` holds it within 1 s; a new instance starts with it; a damaged file gives defaults without a message |
| AC-P5.1 | Given 2,001 user preset files, then the browser lists 2,000 plus the notice, and a search keystroke is answered within 100 ms |

### 13.8 Flows

| ID | Criterion |
| --- | --- |
| AC-F1.1 | Given no settings file and no preset folder, when the editor opens, then it shows Init, layer A, the Play view and the full list; nothing is written to disk; a note sounds |
| AC-F2.1 | Given a held chord, when a preset is selected, then the old sound ends within 10 ms, the name changes, no key sounds until pressed again, and Undo restores the previous patch |
| AC-F2.2 | Given key mode Layer or Split and layer B selected, when a preset is selected, then only layer B changes, in one undo step, and the header and the browser show it for that layer; the same holds for layer A, unless both layers belong to one preset; of a preset with two layers the first goes into the layer; in Single and with a program change the whole patch is replaced |
| AC-F2.3 | Given each factory preset loaded into one layer at three patch volumes, then this layer is as loud as the preset alone and the other as loud as before, within 0.001 dB |
| AC-F3.1 | Given the Save dialog: an empty name disables Save; an existing name asks to replace; Cancel keeps the old file; a write-protected folder shows the message and keeps the dialog open |
| AC-F4.1 | Given layer B selected, when the button P5 of "Start from one synth" is pressed, then every `b.` parameter equals Appendix A.3, `a.` parameters are unchanged and the name is unchanged; the button CS sets both layers and Key mode Layer; one Undo restores the patch; the button CS and then J8 with layer A selected leaves Key mode Single |
| AC-F5.1 | Given a held note, when a style card is clicked, then only that style parameter changes and the note keeps sounding |
| AC-F5.2 | Given a layer with mixed styles and a held note, when the Set all button CS is pressed, then its 14 style parameters are CS, the effect chain equals the CS row of the table in R-E18, no other parameter has changed, the note keeps sounding, and one Undo restores all of it |
| AC-F6.1 | Given assign mode for LFO 2, when the Cutoff knob is dragged up by 50 px, then the first free slot holds LFO 2, Cutoff, amount +0.25, Linear (200 px are 1.0), the cutoff position is unchanged and the knob shows a ring and a dot; a drag back to 0 clears the slot; with 20 used slots the status line shows the message |
| AC-F7.1 | Given the Matrix view, when a row is edited and cleared, then the parameters follow and the cleared row is None, None, 0, Linear |
| AC-F8.1 | Given Learn on `a.amp.pan`, when controller 20 arrives, then the map holds (20, `a.amp.pan`) and the dialog lists it; Escape or 30 s without a message ends learning unchanged |
| AC-F9.1 | Given `osc.lfoDepth` at 0.5 with Cubic, when the button "Curve: Cubic" is pressed and the card Quadratic is clicked, then the position is still 0.5, the depth changes from 150 to 300 cents, the button reads "Curve: Quadratic", the dialog stays open with the line "The fader stays at 5.0 of 10. The depth changes." and its four cards show the depths 600, 424.3, 300 and 150 cents in the format of R-U4; the same dialog opens from "Depth curve…" on `vib.wheel` and then sets `vib.curve` |
| AC-F10.1 | Given Learn chord, when keys 60, 63, 67 are pressed and released, then the chord is 0, 3, 7 and `voice.chord` is on |
| AC-F11.1 | Given different layers, then Copy A to B makes all `b.` parameters equal `a.`, Swap exchanges them, Init loads Init, and each is one undo step |
| AC-F12.1 | Given a user preset, then Rename changes its file name and list entry, and Delete removes the file after the question; a factory row has neither command |
| AC-F13.1 | Given a `.polysub` file dropped on the editor, then it loads without being copied to the preset folder; Export writes a file that loads to the same patch, every position within 10⁻⁶ |
| AC-F14.1 | Given only the keyboard, then Tab reaches every control of every view, the shortcuts of F-14 work, and a modulation can be assigned through "Add modulation…" |
| AC-F15.1 | Given the filter handle is dragged, then during the drag the Cutoff and Resonance knobs turn with it and the status line reads "Cutoff <value> · Resonance <value>"; after the release one Undo restores both parameters |

### 13.9 Style combinations and pure combinations

| ID | Criterion |
| --- | --- |
| AC-X1.1 | Given every one of the 729 combinations of (style of all three oscillators, filter style, style of all five envelopes), with LFO styles equal to the oscillator style, when the chord 48-60-67 is held 0.5 s and released, then the output is finite, exceeds −40 dBFS RMS while held, never exceeds ±1.0 and all voices are free within 20 s |
| AC-X1.2 | Given 500 patches whose 14 style selectors per layer are drawn independently from a seeded generator, with random `flt.mode`, both effect slots random and `flt.cutoff` 500 Hz, then AC-X1.1's conditions hold |
| AC-X1.3 | Given each filter style with each of the 15 values of `flt.mode` at r = 0.9 and `flt.cutoff` 500 Hz, then AC-X1.1's conditions hold |
| AC-X2.1 | Given each of the nine recipes, then every style selector of its layer has the recipe's style, its effect chain matches the table in R-E18, and its signature checks of Appendix A hold |
| AC-X2.2 | Given the recipe J8 and then All styles set to J6 with Oscillator 2's level at 0, then the filter self-oscillates at r = 1 (which it does not in J8), all voices have zero pitch spread, and `fx1.type` is J6 Chorus I |

### 13.10 Non-functional

| ID | Criterion |
| --- | --- |
| AC-N1.1 | Given the three benchmarks of §9.1 in CI, then the loads (best of three) are at most 33 % (all nine runs), 8 % and 1 %; the numbers are printed in the CI log and in REPORT.md |
| AC-N1.2 | Given the Full load benchmark with an allocation and lock detector on the audio thread, then no allocation, lock or system call for files occurs during rendering |
| AC-N1.3 | Given a patch with unused envelopes, LFOs and silent oscillators, when it is rendered normally and with the test switch "compute everything", then the outputs are identical sample for sample |
| AC-N1.4 | Given the editor open and idle, then its process uses at most 2 % of one core over 10 s (measured in CI as a regression number, limit 5 % there) |
| AC-N1.5 | Given the oscillators, sync, cross-modulation, the filters of every style with one and three sawtooths and under modulation (one voice, and eight voices that fill a group of §9.1), complete voices and the ring modulator, each at OS = 2 and 4 and with every kernel the processor can run (§9.1), then the loudest alias of each is at most 2 dB above its value in `tests/core/alias-baseline.txt`; aliases below −90 dB count as −90 dB. No case is louder than −90 dB |
| AC-N1.6 | Given each recipe and the Full load patch of each style with 1, 5 and 16 keys, when it is rendered in groups of 4 and of 8 voices, then the outputs differ by less than −60 dB, a single voice of a recipe by less than −90 dB |
| AC-N1.7 | Given the build on Linux, then the object file of the AVX2 kernel defines no function that code for other processors could be linked to |
| AC-N2.1 | Given the built VST3 on each system and the AU on macOS, then `pluginval` at strictness 10 passes |
| AC-N3.1 | Given the build configuration, then company, codes and bundle ID are those of §9.3 and the template's placeholder check passes |
| AC-N4.1 | Given the source tree, then no file of `polysub_core` includes a JUCE header and the library builds and passes its tests without JUCE |
| AC-N5.1 | Given every control, then the accessibility interface reports its name and its value text |
| AC-N6.1 | Given any parameter driven to random values every block for 60 s with 32 voices, including styles, modes and effect types, then the output stays finite and within ±1.0 |

Traceability: R-E1–E21 → AC-E1–E21; R-M1–M3 → AC-M; R-A1, R-A2 → AC-A; R-C1–C7 → AC-C; R-U1–U11 → AC-U1–U11 (R-U3 also AC-X); R-P1–P4 → AC-P; F-1–F-15 → AC-F1–F15; §4 → AC-D; §9 → AC-N.

## 14. Implementer's latitude

Free to decide, as long as every acceptance criterion holds:

- **Internal design:** classes, files and data layout inside the limits of §9.4; how the parameter table is written; how patch data cross threads.
- **Filter solver:** any zero-delay-feedback method that meets AC-E9.x. Built: trapezoidal integrators with two Newton steps per sample, starting from the previous sample. At 2·fo one step is enough up to 15 kHz; in Core A it starts from the line through the last two samples, which keeps the self-oscillation in tune within 5 cents. Above 15 kHz Core A with four sections takes one step up to a feedback of 2 (it oscillates at 4), one step and a correction for the bend of the hyperbolic tangents up to 3, and two steps beyond. While the cutoff is modulated at audio rate, the highest value it can reach decides, not the one it has: each way leaves its own small error, and a change between them at audio rate would be heard as aliasing.
- **Band-limiting:** any method that meets AC-N1.5. Built: residuals of a piecewise polynomial kernel over eight samples.
- **Decimator, interpolation in delay lines, pink-noise filter:** any design that meets the stated numbers.
- **Math functions:** own approximations of `tanh`, `exp2`, `sin` and others, as long as the pitch and response tolerances hold.
- **SIMD beyond the minimum:** wider groups, run-time selection of AVX2, layout of voice data. Extra audio threads are not allowed.
- **Envelope and LFO stepping:** closed-form steps or per-sample integration, within the time tolerances.
- **Layout inside the areas of §5:** exact positions and spacing of controls within their panel, as close to the approved mockup as the measurements of §5 and the completeness rule R-U1 allow, the drawing of knobs and selectors within §11, icons, pointer shapes, the look of pulses and fades.
- **Texts not given here:** tooltips of ordinary controls, hint lines, the wording of the two notices in the browser beyond the quoted ones.
- **Tests:** how each criterion is automated, test data and helper tools.
- **Order of work** and the content of PLAN.md.

Not latitude: parameters, laws, constants, rules, texts quoted in §5, file formats, the factory presets and everything in §9.4.

## 15. Delivery

- **Build and test** as in the template's README: `cmake --preset linux-release`, `cmake --build --preset linux-release`, `ctest --preset linux-release` (and the macOS and Windows presets). The README gets a PolySub section with these commands, the location of the built plugins and the standalone, and how to run `polysub_bench`.
- **Products:** VST3, AU (macOS), LV2 (Linux), Standalone, plus the formats the template adds, built by the template's CI on all three systems.
- **Repository content at the end:** the plugin in `plugins/PolySub/` (engine library, plugin, editor, tests, factory presets), the example plugins removed, `docs/PARAMETERS.md` (generated), `docs/LICENSES.md`, `DECISIONS.md`, `PLAN.md`, `REPORT.md`.
- **Seed data:** the 65 factory presets of Appendix A.
- **Checks that stay with the owner after the build:** (1) the three benchmarks on the Core i7-4770; (2) listening to the nine pure combinations and saying which stage misses its reference most; (3) loading the plugin in the owner's host.

## Appendix A. Pure recipes and factory presets

A recipe is written as differences from the Init patch (all defaults of §4). "Styles: X" means that All styles is set to X for the layer, which also sets the effect chain (R-E18). Values with a unit are parameter values; values written "x = …" are positions of controls whose value depends on the style. Each recipe uses layer A only and leaves layer B at Init, except CS. The settings aim at one typical sound of the reference and are D; they are built as written, and the owner may retune them after listening. As factory presets the recipes also set `p.volume` (A.13); the nine buttons load only the layer and leave the volume of the patch alone.

The **signature checks** belong to AC-X2.1.

### A.1 `J8 Pure` — category Brass

Styles: J8. `osc1.level` 0.7, `osc2.level` 0.7, `osc2.fine` +6 cents, `flt.mode` LP4, `flt.cutoff` 800 Hz, `flt.reso` 0.2, `flt.envAmt` +4 octaves, `flt.keyTrack` 70 %, `env1.attack` x = 0.25, `env1.decay` x = 0.55, `env1.sustain` 0.4, `env1.release` x = 0.45, `env2.attack` x = 0.05, `env2.decay` x = 0.5, `env2.sustain` 0.8, `env2.release` x = 0.45, `voice.count` 8, `glide.curve` Exponential.

Signature: two sawtooth oscillators 6 cents apart; with `flt.reso` set to 1 and the oscillator levels to 0 the output stays below −80 dBFS (no self-oscillation); no effect is on.

### A.2 `J6 Pure` — category Pad

Styles: J6. `osc1.pulse` on, `osc1.pw` 0.5, `osc1.pwmSrc` LFO 1, `osc1.pwmDepth` 0.4, `sub.level` 0.5, `flt.cutoff` 1.2 kHz, `flt.reso` 0.15, `flt.envAmt` +3 octaves, `flt.keyTrack` 50 %, Envelopes 1 and 2 both: attack x = 0.1, decay x = 0.5, sustain 0.6, release x = 0.4 (the reference has one envelope), `lfo1.rate` x = 0.6, `lfo1.delay` x = 0.3, `lfo1.retrig` Single, `voice.count` 6. Effect: slot 1 J6 Chorus I at speed 0.5, depth 0.5, mix 1.

Signature: only Oscillator 1 and the sub-oscillator sound (`osc2.level` = `osc3.level` = 0); all voices have zero pitch deviation; left/right correlation below 0.9; with `flt.reso` 1 and all levels 0 the filter oscillates.

### A.3 `P5 Pure` — category Keys

Styles: P5. `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +8 cents, `flt.cutoff` 600 Hz, `flt.reso` 0.25, `flt.envAmt` +4.5 octaves, `flt.keyTrack` 100 %, `env1.decay` x = 0.5, `env1.sustain` 0.3, `env1.release` x = 0.45, `env2.decay` x = 0.5, `env2.sustain` 0.8, `env2.release` x = 0.45, `xmod.src` Osc 2, `vib.wheel` x = 0.4, `voice.count` 5.

Signature: five voices; with `flt.reso` 0.75 and all levels 0 the filter oscillates, with 0.6 it does not.

### A.4 `OB Pure` — category Brass

Styles: OB. `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +10 cents, `flt.mode` LP2, `flt.cutoff` 1.5 kHz, `flt.reso` 0.3, `flt.envAmt` +3 octaves, `flt.keyTrack` 100 %, `env1.attack` x = 0, `env1.decay` x = 0.3985, `env1.sustain` 0.5, `env1.release` x = 0.3518, `env2.attack` x = 0, `env2.decay` x = 0.3985, `env2.release` x = 0.3518, `amp.spread` 0.6, `lfo1.wave` Sine, `glide.curve` Linear, `voice.count` 8.

Signature: the filter runs on Core B (two poles); the eight voices sit at eight different pan positions; raising `flt.reso` from 0 to 0.8 raises the output level.

### A.5 `M12 Pure` — category Pad

Styles: M12. `osc1.level` 0.7, `osc2.saw` off, `osc2.pulse` on, `osc2.pw` 0.3, `osc2.fine` +4 cents, `osc2.level` 0.7, `flt.mode` LP4, `flt.cutoff` 900 Hz, `flt.reso` 0.2, `flt.envAmt` +3 octaves, `env1.attack` x = 0.3581, `env1.decay` x = 0.5209, `env1.release` x = 0.4341, `env2.attack` x = 0.3069, `env2.release` x = 0.4341, `lfo1.rate` and `lfo2.rate` x = 0.8186, `voice.count` 12, matrix: slot 01 Velocity → Cutoff +0.3 Linear; slot 02 Pressure → Cutoff +0.2 Linear; slot 03 LFO 2 → Osc 2 pulse width +0.3 Linear; slot 04 Mod wheel → LFO 1 Amp +1.0 Linear, with `lfo1.amp` 0, `osc.lfoDepth` x = 0.4.

Signature: twelve voices; the attack of Envelope 2 is a straight line; four matrix slots are in use.

### A.6 `CS Pure` — category Strings (both layers)

`p.keyMode` Layer. Both layers, Styles: CS, with: `osc1.pulse` on, `osc1.pw` 0.6, `osc1.pwmSrc` LFO 2, `osc1.pwmDepth` 0.3, `lfo2.rate` x = 0.2458, `hpf.mode` 12 dB, `hpf.cutoff` 80 Hz, `hpf.reso` 0.2, `hpf.link` on, `flt.mode` LP2, `flt.cutoff` 2 kHz, `flt.reso` 0.3, `flt.envAmt` +2.5 octaves, `flt.velAmt` +1.5 octaves, `env1.init` 0.3, `env1.attack` x = 0.3, `env1.decay` x = 0.5, `env1.sustain` 0.23, `env1.release` x = 0.4, `env2.attack` x = 0.15, `env2.decay` x = 0.5, `env2.sustain` 0.8, `env2.release` x = 0.5, `amp.velAmt` 0.6, `press.cutoff` +1 octave, `press.level` 0.3, `vib.press` x = 0.3, `glide.curve` Linear, `voice.count` 8. Layer B in addition: `layer.detune` +8 cents. Effect on both layers: slot 1 CS Chorus.

Signature: one key sounds two voices (one per layer), 8 cents apart; both filters (high-pass 12 dB and low-pass 12 dB) move with Envelope 1; polyphonic pressure on one key brightens only that key; with `flt.reso` 1 there is no self-oscillation.

### A.7 `MM Pure` — category Bass

Styles: MM. `osc1.feet` 16′, `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +7 cents, `osc3.saw` off, `osc3.pulse` on, `osc3.level` 0.8, `osc3.fine` −7 cents, `flt.cutoff` 500 Hz, `flt.reso` 0.2, `flt.envAmt` +4 octaves, `flt.keyTrack` 67 %, `env1.decay` x = 0.5, `env1.sustain` 0.3, `env1.release` x = 0.4, `env2.decay` x = 0.5, `env2.sustain` 0.9, `env2.release` x = 0.4, `xmod.src` Osc 3, `glide.curve` Linear, `voice.count` 6.

Signature: three oscillators sound, six voices, and the clipping of the mixer holds the signal at the filter input of a held note between 1.3 and 1.6, although the oscillators add up to 1.92.

### A.8 `P6 Pure` — category Strings

Styles: P6. `sub.level` 0.4, `flt.cutoff` 1 kHz, `flt.reso` 0.2, `flt.envAmt` +3.5 octaves, `flt.keyTrack` 100 %, Envelopes 1 and 2 both: attack x = 0.05, decay x = 0.5, sustain 0.5, release x = 0.45 (the reference has one envelope), `lfo1.delay` x = 0.3, `voice.count` 6. Effect: slot 1 P6 Ensemble at speed 0.5 (0.183 and 3.79 Hz, the rates of the original), depth 0.6, mix 1.

Signature: one oscillator and the sub-oscillator sound; left/right correlation below 0.9; with `flt.reso` 1 and all levels 0 the filter oscillates.

### A.9 `PS Pure` — category Organ

Styles: PS. `osc1.level` 0.8, `osc2.feet` 4′, `osc2.level` 0.5, `flt.mode` LP2, `flt.cutoff` 1.2 kHz, `flt.reso` 0.4, `flt.keyTrack` 100 %, `flt.lfoDepth` x = 0.15, `lfo1.rate` x = 0.6816, `env2.attack` x = 0.2, `env2.release` x = 0.35, `voice.count` 16, `voice.assign` Reset, `res.f1` 400 Hz, `res.f2` 1.2 kHz, `res.f3` 2.8 kHz, `res.mix` 0.5, `res.rate` 0.5 Hz, `res.depth` 0.3 octaves (the resonators are switched on by Styles: PS).

Signature: sixteen voices; notes an octave apart keep their phase relation (AC-E5.2); the resonators are on and no slot effect is on; with `flt.reso` 1 there is no self-oscillation.

### A.10 Hybrids

Each is a pure recipe plus changes.

| Name | Category | Base | Changes |
| --- | --- | --- | --- |
| `Juno into OB` | Pad | A.2 | `flt.style` OB, `flt.mode` LP2, `env1.style` CS, `env2.style` CS (the owner's example: J6 oscillator, OB filter, CS envelopes) |
| `Twin DCO` | Keys | A.1 | `osc1.style` J6, `osc2.style` J6 (the owner's example: two J6 oscillators in an otherwise J8 voice) |
| `Three makers` | Lead | A.7 | `osc1.style` J8, `osc2.style` J6, `osc3.style` OB, `env1.style` P5, `env2.style` P5 (the owner's example: three oscillators of three makers into the MM filter) |
| `Moog ensemble` | Strings | A.7 | `osc1.feet` 8′, `env1.style` CS, `env2.style` CS, `env2.attack` x = 0.3, `env2.release` x = 0.5, `fx1.type` P6 Ensemble, `fx1.speed` 0.5 (0.183 Hz, the original) |
| `Prophet sync delay` | Lead | A.3 | `osc.sync` on, `osc2.semi` +7, `xmod.envAmt` +0.4, `xmod.toOsc2` on, `dly.on` on, `dly.sync` on, `dly.note` 1/8, `dly.feel` Dotted, `dly.feedback` 40 %, `dly.decay` 0.5, `dly.mix` 0.3 |
| `PS resonator pad` | Pad | A.9 | `flt.style` M12, `flt.mode` BP2, `fx1.type` J6 Chorus II, `amp.level` 0.28, `env2.attack` x = 0.4, `env2.release` x = 0.55 |

`Init` has the category Other. All factory presets have the author "PolySub".

### A.11 Further sounds

Twelve sounds for the categories and functions that the recipes and hybrids leave out (the choice of sounds is the owner's decision of 28 December 2026, the settings are D). Written like the recipes, as differences from the Init patch; layer A only unless both are named. Each one has a comment for the player.

| Name | Category | Settings | Comment |
| --- | --- | --- | --- |
| `Juno pluck` | Pluck | Styles: J6, `osc1.pulse` on, `sub.level` 0.3, `flt.cutoff` 250 Hz, `flt.reso` 0.3, `flt.envAmt` +4 octaves, `flt.velAmt` +1.5 octaves, `flt.keyTrack` 75 %, `env1.decay` x = 0.17, `env1.sustain` 0, `env1.release` x = 0.15, `env2.decay` x = 0.27, `env2.sustain` 0, `env2.release` x = 0.17, `amp.velAmt` 0.6. | Play harder to open the filter. |
| `Cross-mod bell` | Bell | Styles: J8, `osc1.saw` off, `osc1.tri` on, `osc1.level` 0.8, `osc1.semi` −8, `osc1.fine` −2 cents, `osc2.saw` off, `osc2.sine` on, `osc2.level` 0.12, `osc2.feet` 4′, `osc2.semi` +10, `xmod.src` Osc 2, `xmod.toOsc1` on, `xmod.oscAmt` 0.12, `flt.cutoff` 1.5 kHz, `flt.envAmt` +3 octaves, `flt.velAmt` +1.5 octaves, `flt.keyTrack` 60 %, `env1.decay` x = 0.72, `env1.sustain` 0, `env1.release` x = 0.7, `env2.decay` x = 0.83, `env2.sustain` 0, `env2.release` x = 0.78, `amp.velAmt` 0.7, `amp.spread` 0.4, `voice.count` 16. | Oscillator 2 modulates the pitch of Oscillator 1. The Cross-mod amount changes the metal, and the pitch with it. |
| `Polysix arpeggio` | Sequence | `p.arp.on` on, `p.arp.range` 2, `p.arp.gate` 45 %. Styles: P6, `sub.level` 0.5, `amp.level` 1, `flt.cutoff` 350 Hz, `flt.reso` 0.45, `flt.envAmt` +3.5 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 60 %, `env1.decay` x = 0.57, `env1.sustain` 0.1, `env1.release` x = 0.5, `env2.decay` x = 0.65, `env2.sustain` 0.4, `env2.release` x = 0.55, `lfo1.sync` on, `lfo1.div` 4/1, `flt.lfoDepth` x = 0.45, `fx1.depth` 0.6, `dly.on` on, `dly.sync` on, `dly.feel` Dotted, `dly.mix` 0.25. | Hold a chord. The arpeggiator and the delay follow the tempo of the host. |
| `Ring mod drone` | Effect | `p.keyMode` Layer. Both layers: Styles: CS, `osc1.feet` 16′, `noise.level` 0.12, `flt.mode` LP2, `flt.cutoff` 500 Hz, `flt.reso` 0.6, `flt.envAmt` +2 octaves, `press.cutoff` +1.5 octaves, `env1.attack` x = 0.95, `env1.decay` x = 0.9, `env1.sustain` 0.4, `env1.release` x = 0.85, `env2.attack` x = 0.9, `env2.release` x = 0.85, `lfo1.rate` x = 0, `flt.lfoDepth` x = 0.45, `ring.on` on, `ring.depth` 0.7, `ring.speed` 87 Hz, `ring.envDepth` +1.5 octaves, `ring.attack` 2 s, `ring.decay` 5 s, `layer.pan` −0.6. Layer B in addition: `ring.speed` 131 Hz, `layer.pan` 0.6, `layer.detune` +9 cents, `osc1.feet` 8′. | Hold one or two low keys. Pressure opens the filter. |
| `Solo glide bass` | Bass | Styles: MM, `osc1.feet` 16′, `osc1.level` 0.8, `osc2.feet` 16′, `osc2.level` 0.7, `osc2.fine` +6 cents, `osc3.feet` 16′, `osc3.saw` off, `osc3.pulse` on, `osc3.pw` 0.2, `osc3.level` 0.6, `osc3.fine` −5 cents, `amp.level` 1, `flt.cutoff` 200 Hz, `flt.reso` 0.15, `flt.envAmt` +4 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 67 %, `env1.decay` x = 0.58, `env1.sustain` 0.35, `env1.release` x = 0.4, `env2.decay` x = 0.6, `env2.sustain` 0.8, `env2.release` x = 0.4, `voice.mono` Solo, `voice.legato` on, `glide.mode` Legato, `glide.time` 0.09 s, `glide.curve` Linear. | One voice. Tied notes glide without a new attack. |
| `Shared unison lead` | Lead | Styles: J8, `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +5 cents, `amp.level` 1, `flt.cutoff` 1.3 kHz, `flt.reso` 0.25, `flt.envAmt` +2.5 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 80 %, `env1.attack` x = 0.1, `env1.decay` x = 0.65, `env1.sustain` 0.4, `env1.release` x = 0.5, `env2.attack` x = 0.1, `env2.decay` x = 0.6, `env2.sustain` 0.85, `env2.release` x = 0.5, `voice.count` 8, `voice.mono` Shared, `voice.uniDetune` 14 cents, `amp.spread` 0.7, `glide.mode` On, `glide.time` 0.06 s, `glide.curve` Exponential, `dly.on` on, `dly.time` 380 ms, `dly.feedback` 25 %, `dly.decay` 0.5, `dly.mix` 0.15. | One key gets all eight voices, two keys get four each, and so on. The mod wheel adds vibrato. |
| `CS brass swell` | Brass | `p.keyMode` Layer. Both layers: Styles: CS, `osc1.level` 0.9, `flt.mode` LP2, `flt.cutoff` 450 Hz, `flt.reso` 0.2, `flt.envAmt` +2.5 octaves, `flt.velAmt` +1.5 octaves, `flt.keyTrack` 70 %, `press.cutoff` +1.8 octaves, `press.level` 0.4, `env1.init` 0.2, `env1.attack` x = 0.72, `env1.decay` x = 0.75, `env1.sustain` 0.6, `env1.release` x = 0.6, `env2.attack` x = 0.55, `env2.decay` x = 0.7, `env2.sustain` 0.85, `env2.release` x = 0.6, `amp.velAmt` 0.6, `vib.press` x = 0.28, `voice.count` 8. Layer A in addition: `layer.pan` −0.35. Layer B in addition: `layer.detune` +8 cents, `env1.attack` x = 0.8, `layer.pan` 0.35. | Press the keys down after playing: every note gets brighter, louder and adds vibrato on its own. |
| `Prophet clav` | Keys | Styles: P5, `osc1.saw` off, `osc1.pulse` on, `osc1.pw` 0.75, `osc1.level` 0.9, `osc2.saw` off, `osc2.pulse` on, `osc2.pw` 0.4, `osc2.level` 0.8, `osc2.fine` +4 cents, `hpf.cutoff` 120 Hz, `amp.level` 1, `flt.cutoff` 700 Hz, `flt.reso` 0.4, `flt.envAmt` +2.5 octaves, `flt.velAmt` +2 octaves, `flt.keyTrack` 90 %, `env1.decay` x = 0.4, `env1.sustain` 0.1, `env1.release` x = 0.25, `env2.decay` x = 0.53, `env2.sustain` 0, `env2.release` x = 0.28, `amp.velAmt` 0.75. | Short and dry. Play harder for more bite. |
| `Matrix phase pad` | Pad | Styles: M12, `osc1.level` 0.7, `osc2.level` 0.7, `osc2.fine` +7 cents, `flt.mode` Phase+LP1, `flt.cutoff` 900 Hz, `flt.reso` 0.5, `flt.keyTrack` 40 %, `lfo1.rate` x = 0.25, `flt.lfoDepth` x = 0.6, `env2.attack` x = 0.7, `env2.decay` x = 0.6, `env2.sustain` 0.9, `env2.release` x = 0.6, `lfo2.rate` x = 0.3, `lfo2.scope` Voice, matrix slot 01 LFO 2 → Pan +0.6, matrix slot 02 Pressure → Cutoff +0.3, `voice.count` 12. | LFO 1 sweeps the phaser filter, and every voice wanders in the stereo field. |
| `Juno strings` | Strings | Styles: J6, `osc1.pulse` on, `osc1.pwmSrc` LFO 1, `osc1.pwmDepth` 0.5, `osc1.level` 0.8, `lfo1.rate` x = 0.2, `hpf.j6Step` 2, `flt.cutoff` 3.5 kHz, `flt.reso` 0.05, `flt.envAmt` +0.8 octaves, `flt.keyTrack` 40 %, `env1.attack` and `env2.attack` x = 0.32, `env1.decay` and `env2.decay` x = 0.4, `env1.sustain` and `env2.sustain` 0.85, `env1.release` and `env2.release` x = 0.28, `voice.count` 12, `fx1.type` J6 Chorus II. | The four-step high-pass takes out the low end. Step 0 brings it back. |
| `Juno organ` | Organ | Styles: J6, `osc1.saw` off, `osc1.pulse` on, `osc1.level` 0.6, `sub.level` 0.6, `flt.cutoff` 900 Hz, `flt.reso` 0.45, `flt.envAmt` +1.5 octaves, `flt.keyTrack` 100 %, `env1.decay` x = 0.08, `env1.sustain` 0, `env1.release` x = 0.05, `amp.envMode` Gate, `amp.velAmt` 0, `voice.count` 16, `fx1.type` J6 Chorus I+II. | Chorus I and II together stand in for the rotating speaker. Every note is equally loud. |
| `Split bass and pad` | Other | `p.keyMode` Split, `p.split` C4. Layer A: Styles: OB, `osc1.level` 0.6, `osc2.level` 0.6, `osc2.fine` +9 cents, `flt.mode` LP2, `flt.cutoff` 1.1 kHz, `flt.reso` 0.15, `flt.envAmt` +1.5 octaves, `flt.keyTrack` 50 %, `env1.attack` x = 0.6, `env1.decay` x = 0.55, `env1.sustain` 0.6, `env1.release` x = 0.5, `env2.attack` x = 0.52, `env2.decay` x = 0.5, `env2.sustain` 0.9, `env2.release` x = 0.52, `amp.spread` 0.7, `fx1.type` J6 Chorus I. Layer B: Styles: MM, `osc1.feet` 16′, `osc1.level` 0.7, `osc2.feet` 16′, `osc2.level` 0.6, `osc2.saw` off, `osc2.pulse` on, `osc2.fine` +5 cents, `flt.cutoff` 220 Hz, `flt.reso` 0.25, `flt.envAmt` +3 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 67 %, `env1.decay` x = 0.58, `env1.sustain` 0.2, `env1.release` x = 0.4, `env2.decay` x = 0.7, `env2.sustain` 0.7, `env2.release` x = 0.4. | Below C4 plays the bass (layer B), from C4 upwards the pad (layer A). |

`Cross-mod bell` uses the exponential cross-modulation of the Jupiter-8. A sine raises the mean of an exponentially modulated frequency by a fixed ratio, here by 8.02 semitones on every key, so Oscillator 1 is tuned down by that much. The modulator stands at 3.56 times the note, which gives the overtones of a bell.

### A.12 Four sounds per original

Each original gets four sounds beside its recipe (the owner's decision of 28 December 2026; the settings are D): two typical ones, one in the manner of a sound the instrument is well known for, and one that shows what only this instrument can do. Name and comment name no artist, song or film; a name may be a loose hint (the owner's decision of the same day). Written like the recipes; layer A only unless both are named.

| Original | Kind | Name | Category | Settings | Comment |
| --- | --- | --- | --- | --- | --- |
| Jupiter-8 | typical | `J8 strings` | Strings | Styles: J8, `osc1.level` 0.7, `osc2.level` 0.7, `osc2.fine` +9 cents, `hpf.cutoff` 220 Hz, `flt.cutoff` 2.8 kHz, `flt.reso` 0.1, `flt.envAmt` +1 octave, `flt.keyTrack` 50 %, `env1.attack` x = 0.7, `env1.decay` x = 0.7, `env1.sustain` 0.7, `env1.release` x = 0.68, `env2.attack` x = 0.66, `env2.decay` x = 0.6, `env2.sustain` 0.9, `env2.release` x = 0.68, `lfo1.rate` x = 0.74, `osc.lfoDepth` x = 0.15, `osc1.lfoSw` off, `amp.spread` 0.6, `voice.count` 12. | Two sawtooths behind a gentle high-pass. The mod wheel adds vibrato. |
| Jupiter-8 | typical | `J8 poly keys` | Keys | Styles: J8, `osc1.level` 0.7, `osc2.saw` off, `osc2.pulse` on, `osc2.pw` 0.3, `osc2.level` 0.6, `osc2.fine` −5 cents, `flt.mode` LP2, `flt.cutoff` 500 Hz, `flt.reso` 0.3, `flt.envAmt` +3 octaves, `flt.velAmt` +1.2 octaves, `flt.keyTrack` 70 %, `env1.decay` x = 0.68, `env1.sustain` 0.1, `env1.release` x = 0.55, `env2.decay` x = 0.82, `env2.sustain` 0.2, `env2.release` x = 0.58, `amp.velAmt` 0.65, `voice.count` 12. | The 12 dB filter mode: brighter and softer at the same time. |
| Jupiter-8 | well known | `Wolf run` | Sequence | `p.arp.on` on, `p.arp.range` 2, `p.arp.gate` 40 %. Styles: J8, `osc1.saw` off, `osc1.pulse` on, `osc1.pw` 0.8, `osc1.level` 1, `osc2.saw` off, `osc2.pulse` on, `osc2.pw` 0.7, `osc2.level` 1, `osc2.fine` +3 cents, `hpf.cutoff` 250 Hz, `amp.level` 1, `amp.spread` 0.8, `flt.cutoff` 900 Hz, `flt.reso` 0.45, `flt.envAmt` +3 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 50 %, `env1.decay` x = 0.55, `env1.sustain` 0.1, `env1.release` x = 0.45, `env2.decay` x = 0.72, `env2.sustain` 0.4, `env2.release` x = 0.4, `amp.velAmt` 0.8, `dly.on` on, `dly.sync` on, `dly.note` 1/16, `dly.feedback` 40 %, `dly.mix` 0.15. | Hold a chord. Thin pulses run over it in sixteenths, in the tempo of the host. |
| Jupiter-8 | only here | `Six-octave growl` | Effect | Styles: J8, `osc1.level` 1, `osc2.saw` off, `osc2.tri` on, `osc2.feet` 16′, `osc2.semi` +5, `xmod.src` Osc 2, `xmod.toOsc1` on, `xmod.oscAmt` 1, `xmod.contour` on, `flt.cutoff` 1.4 kHz, `flt.reso` 0.5, `flt.envAmt` +2.5 octaves, `amp.level` 1, `flt.keyTrack` 60 %, `env1.attack` x = 0.84, `env1.decay` x = 0.9, `env1.sustain` 0.25, `env1.release` x = 0.8, `env2.attack` x = 0.4, `env2.release` x = 0.78, `voice.mono` Shared, `voice.count` 4, `voice.uniDetune` 20 cents, `amp.spread` 1. | Cross-modulation at full depth, opened by Envelope 1. Play one low key and wait. |
| Juno | typical | `J6 bass` | Bass | Styles: J6, `osc1.level` 0.9, `sub.level` 0.7, `fx1.type` Off, `flt.cutoff` 180 Hz, `flt.reso` 0.3, `flt.envAmt` +4 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 50 %, `env1.decay` x = 0.2, `env1.sustain` 0.2, `env1.release` x = 0.1, `env2.decay` x = 0.35, `env2.sustain` 0.6, `env2.release` x = 0.1, `voice.count` 6. | Sawtooth and sub-oscillator, dry. |
| Juno | typical | `J6 stab` | Keys | Styles: J6, `osc1.pulse` on, `osc1.pw` 0.4, `osc1.level` 0.9, `sub.level` 0.4, `hpf.j6Step` 1, `flt.cutoff` 600 Hz, `flt.reso` 0.35, `flt.envAmt` +3 octaves, `flt.velAmt` +1.5 octaves, `flt.keyTrack` 50 %, `env1.decay` x = 0.24, `env1.sustain` 0.05, `env1.release` x = 0.16, `env2.decay` x = 0.32, `env2.sustain` 0.25, `env2.release` x = 0.16. | Short chords with Chorus I. |
| Juno | well known | `After hours pad` | Pad | Styles: J6, `osc1.saw` off, `osc1.pulse` on, `osc1.pwmSrc` LFO 1, `osc1.pwmDepth` 0.55, `osc1.level` 0.9, `sub.level` 0.35, `lfo1.rate` x = 0.22, `flt.cutoff` 750 Hz, `flt.reso` 0.1, `flt.envAmt` +1 octave, `flt.velAmt` +0.8 octaves, `flt.keyTrack` 50 %, `env1.attack` and `env2.attack` x = 0.23, `env1.decay` and `env2.decay` x = 0.45, `env1.sustain` and `env2.sustain` 0.75, `env1.release` and `env2.release` x = 0.3, `voice.count` 12. | Warm and quiet at the edges, for slow songs. |
| Juno | only here | `Sub ocean` | Pad | Styles: J6, `osc1.saw` off, `osc1.pulse` on, `osc1.pw` 0.6, `osc1.level` 0.5, `sub.level` 0.9, `noise.level` 0.12, `fx1.type` J6 Chorus II, `flt.cutoff` 500 Hz, `flt.reso` 0.5, `flt.keyTrack` 60 %, `lfo1.rate` x = 0, `flt.lfoDepth` x = 0.45, `env2.attack` x = 0.55, `env2.decay` x = 0.5, `env2.sustain` 0.9, `env2.release` x = 0.45, `voice.count` 12. | One steady oscillator, its sub-oscillator and noise. Chorus II makes them wide. |
| Prophet-5 | typical | `P5 brass` | Brass | Styles: P5, `osc1.level` 0.85, `osc2.level` 0.85, `osc2.fine` +6 cents, `flt.cutoff` 320 Hz, `flt.reso` 0.15, `flt.envAmt` +3 octaves, `flt.velAmt` +1.5 octaves, `flt.keyTrack` 80 %, `env1.attack` x = 0.3, `env1.decay` x = 0.55, `env1.sustain` 0.6, `env1.release` x = 0.4, `env2.attack` x = 0.2, `env2.decay` x = 0.5, `env2.sustain` 0.85, `env2.release` x = 0.4, `voice.count` 8. | Play harder for a brighter attack. |
| Prophet-5 | typical | `P5 pulse pad` | Pad | Styles: P5, `osc1.saw` off, `osc1.pulse` on, `osc1.pwmSrc` LFO 1, `osc1.pwmDepth` 0.6, `osc1.level` 0.8, `osc2.saw` off, `osc2.pulse` on, `osc2.pw` 0.3, `osc2.pwmSrc` LFO 2, `osc2.pwmDepth` 0.5, `osc2.level` 0.8, `osc2.fine` +7 cents, `lfo1.rate` x = 0.45, `lfo2.rate` x = 0.38, `flt.cutoff` 900 Hz, `flt.reso` 0.2, `flt.envAmt` +1.5 octaves, `flt.keyTrack` 60 %, `env1.attack` x = 0.5, `env1.decay` x = 0.6, `env1.sustain` 0.6, `env1.release` x = 0.55, `env2.attack` x = 0.44, `env2.release` x = 0.55, `voice.count` 10, `amp.spread` 0.5. | Two pulses whose width moves slowly. |
| Prophet-5 | well known | `Go-getter sync` | Lead | Styles: P5, `osc.sync` on, `osc1.level` 0, `osc2.pulse` on, `osc2.pw` 0.4, `osc2.saw` off, `osc2.level` 1, `osc2.semi` +9, `xmod.envAmt` 0.396, `xmod.toOsc2` on, `flt.cutoff` 9 kHz, `flt.keyTrack` 50 %, `amp.level` 1, `env1.decay` x = 0.74, `env1.sustain` 0, `env1.release` x = 0.74, `env2.release` x = 0.22, `voice.mono` Solo, `glide.mode` Legato, `glide.time` 0.04 s. | Oscillator 2 in sync, its pitch falls slowly with Envelope 1. One voice; the mod wheel adds vibrato. |
| Prophet-5 | only here | `Poly-Mod clang` | Bell | Styles: P5, `osc1.saw` off, `osc1.pulse` on, `osc1.pw` 0.3, `osc1.level` 0.9, `osc2.saw` off, `osc2.tri` on, `osc2.feet` 4′, `osc2.semi` +6, `osc2.level` 0, `xmod.src` Osc 2, `xmod.oscAmt` 0.35, `xmod.contour` on, `xmod.toOsc1` on, `xmod.toPw1` on, `xmod.toFlt` on, `flt.cutoff` 1 kHz, `flt.reso` 0.4, `flt.envAmt` +2 octaves, `flt.velAmt` +1.5 octaves, `flt.keyTrack` 80 %, `env1.decay` x = 0.55, `env1.sustain` 0, `env1.release` x = 0.55, `env2.decay` x = 0.76, `env2.sustain` 0, `env2.release` x = 0.62, `amp.velAmt` 0.7, `amp.level` 1, `voice.count` 10. | Oscillator 2 moves the pitch and pulse width of Oscillator 1 and the filter at once, as far as Envelope 1 lets it. |
| OB-Xa | typical | `OB strings` | Strings | Styles: OB, `osc1.level` 0.7, `osc2.level` 0.7, `osc2.fine` +12 cents, `flt.mode` LP4, `flt.cutoff` 2.6 kHz, `flt.reso` 0.1, `flt.envAmt` +1 octave, `flt.keyTrack` 60 %, `env1.attack` x = 0.6, `env1.decay` x = 0.5, `env1.sustain` 0.7, `env1.release` x = 0.48, `env2.attack` x = 0.57, `env2.decay` x = 0.5, `env2.sustain` 0.9, `env2.release` x = 0.5, `hpf.cutoff` 150 Hz, `amp.spread` 1, `voice.count` 12. | Every voice sits at its own place in the stereo field. |
| OB-Xa | typical | `OB bass` | Bass | Styles: OB, `osc1.level` 0.8, `osc2.feet` 16′, `osc2.saw` off, `osc2.pulse` on, `osc2.level` 0.7, `osc2.fine` +5 cents, `flt.mode` LP2, `flt.cutoff` 170 Hz, `flt.reso` 0.4, `flt.envAmt` +3.5 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 50 %, `env1.decay` x = 0.42, `env1.sustain` 0.15, `env1.release` x = 0.25, `env2.decay` x = 0.5, `env2.sustain` 0.7, `env2.release` x = 0.22, `voice.count` 8. | The two-pole filter keeps the low end, even with resonance. |
| OB-Xa | well known | `Leap brass` | Brass | Styles: OB, `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +14 cents, `flt.mode` LP2, `flt.cutoff` 4.5 kHz, `flt.reso` 0.1, `flt.envAmt` +1.5 octaves, `flt.keyTrack` 50 %, `env1.attack` x = 0.2, `env1.decay` x = 0.42, `env1.sustain` 0.5, `env1.release` x = 0.38, `env2.attack` x = 0.12, `env2.decay` x = 0.4, `env2.sustain` 0.9, `env2.release` x = 0.38, `amp.spread` 0.8, `voice.variation` 70 %. | Wide open and straight ahead. Big chords, short notes. |
| OB-Xa | only here | `Two-pole bloom` | Pad | Styles: OB, `osc1.level` 0.6, `osc2.level` 0.6, `osc2.fine` +8 cents, `flt.mode` LP2, `flt.cutoff` 250 Hz, `flt.reso` 0.78, `flt.envAmt` +3.5 octaves, `flt.keyTrack` 60 %, `env1.attack` x = 0.76, `env1.decay` x = 0.65, `env1.sustain` 0.15, `env1.release` x = 0.6, `env2.attack` x = 0.5, `env2.release` x = 0.58, `env1.keyFollow` 0.6, `amp.spread` 1, `voice.count` 10. | The resonance of the two-pole filter lifts one overtone after the other. Hold the chord. |
| Matrix-12 | typical | `M12 glass keys` | Keys | Styles: M12, `osc1.saw` off, `osc1.tri` on, `osc1.level` 0.7, `osc2.saw` off, `osc2.pulse` on, `osc2.pw` 0.5, `osc2.feet` 2′, `osc2.fine` +4 cents, `osc2.level` 0, matrix slot 01 Env 3 → Osc 2 level +0.35, matrix slot 02 Velocity → Cutoff +0.35, matrix slot 03 Velocity → Env 3 Amp +0.7, `env3.amp` 0.3, `env3.decay` x = 0.53, `env3.sustain` 0, `env3.release` x = 0.5, `flt.mode` LP2, `flt.cutoff` 1.2 kHz, `flt.envAmt` +1.5 octaves, `flt.keyTrack` 70 %, `env1.decay` x = 0.6, `env1.sustain` 0, `env1.release` x = 0.5, `env2.decay` x = 0.72, `env2.sustain` 0, `env2.release` x = 0.52, `amp.velAmt` 0.6, `amp.spread` 0.5, `voice.count` 12. | Triangle and a high pulse. Velocity decides how much glass there is. |
| Matrix-12 | typical | `M12 brass` | Brass | Styles: M12, `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +6 cents, `flt.mode` LP3, `flt.cutoff` 380 Hz, `flt.reso` 0.2, `flt.envAmt` +3 octaves, `flt.keyTrack` 60 %, `env1.attack` x = 0.48, `env1.decay` x = 0.55, `env1.sustain` 0.65, `env1.release` x = 0.45, `env2.attack` x = 0.36, `env2.release` x = 0.45, matrix slot 01 Velocity → Cutoff +0.3, `lfo1.scope` Voice, `lfo1.rate` x = 0.77, `lfo1.amp` 0, `osc.lfoDepth` x = 0.2, `ramp1.time` 1.5 s, matrix slot 02 Ramp 1 → LFO 1 Amp +1, `voice.count` 12. | Every note swells into its own vibrato, which Ramp 1 fades in. |
| Matrix-12 | well known | `Expanding stack` | Lead | Styles: M12, `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +11 cents, `amp.level` 1, `flt.mode` LP4, `flt.cutoff` 1.5 kHz, `flt.reso` 0.25, `flt.envAmt` +2 octaves, `flt.keyTrack` 70 %, `env1.decay` x = 0.62, `env1.sustain` 0.45, `env1.release` x = 0.5, `env2.release` x = 0.48, `lfo1.rate` x = 0.2, `flt.lfoDepth` x = 0.4, matrix slot 01 Mod wheel → Cutoff +0.4, `vib.wheel` x = 0, `voice.mono` Unison, `voice.uniVoices` 6, `voice.uniDetune` 22 cents, `amp.spread` 1, `voice.count` 12, `dly.on` on, `dly.sync` on, `dly.feel` Dotted, `dly.feedback` 40 %, `dly.mix` 0.2. | Unison: six voices with two sawtooths each on every key. One note at a time. |
| Matrix-12 | only here | `Modulation maze` | Effect | Styles: M12, `osc1.level` 0.45, `osc2.saw` off, `osc2.pulse` on, `osc2.level` 0.45, `osc2.fine` +8 cents, `flt.mode` HP2+LP1, `flt.cutoff` 700 Hz, `flt.reso` 0.6, `flt.keyTrack` 40 %, `amp.level` 1, `lfo1.wave` Random, `lfo1.scope` Voice, `lfo1.sync` on, `lfo1.div` 1/16, `lfo2.wave` Random, `lfo2.scope` Voice, `lfo2.sync` on, `lfo2.div` 1/8, `lfo2.lag` on, `lfo3.scope` Voice, `lfo3.rate` x = 0.3, `env2.attack` x = 0.4, `env2.release` x = 0.52, `env3.attack` x = 0.85, `env3.sustain` 1, `ramp1.time` 4 s, matrix slot 01 LFO 1 → Cutoff +0.35, matrix slot 02 LFO 2 → Pan +0.9, matrix slot 03 LFO 3 → Osc 2 pulse width +0.8, matrix slot 04 LFO 2 → Resonance +0.2, matrix slot 05 Ramp 1 → LFO 1 Amp +0.5, `lfo1.amp` 0.5, matrix slot 06 LFO 1 → Amp level +0.5, matrix slot 07 Env 3 → Cutoff +0.2, matrix slot 08 Velocity → Cutoff +0.2, matrix slot 09 LFO 3 → LFO 2 Rate +0.1, matrix slot 10 Pressure → Cutoff +0.4, `voice.count` 12. | Ten connections in the matrix: chance moves filter, pan and pulse width of every voice on its own. |
| CS-80 | typical | `CS flute` | Lead | Styles: CS, `fx1.type` Off, `osc1.saw` off, `osc1.pulse` on, `osc1.pw` 0.2, `osc1.level` 0.35, `amp.sine` 0.8, `noise.level` 0.25, `hpf.mode` 12 dB, `hpf.cutoff` 500 Hz, `flt.mode` LP2, `flt.cutoff` 1.1 kHz, `flt.reso` 0.3, `flt.envAmt` +1 octave, `flt.keyTrack` 90 %, `env1.init` 0.3, `env1.attack` x = 0.6, `env1.decay` x = 0.5, `env1.sustain` 0.4, `env2.attack` x = 0.65, `env2.decay` x = 0.6, `env2.sustain` 0.85, `env2.release` x = 0.5, `press.cutoff` +1 octave, `press.level` 0.3, `vib.press` x = 0.33, `vib.rate` 5 Hz, `voice.count` 8. | The sine behind the filter carries the tone, noise gives the breath. Pressure adds vibrato. |
| CS-80 | typical | `CS funky keys` | Keys | Styles: CS, `fx1.type` Off, `osc1.pulse` on, `osc1.pw` 0.5, `osc1.level` 0.9, `hpf.mode` 12 dB, `hpf.cutoff` 110 Hz, `hpf.reso` 0.5, `hpf.link` on, `flt.mode` LP2, `flt.cutoff` 500 Hz, `flt.reso` 0.8, `flt.envAmt` +2 octaves, `flt.velAmt` +1.5 octaves, `flt.keyTrack` 50 %, `env1.attack` x = 0.3, `env1.decay` x = 0.42, `env1.sustain` 0, `env1.release` x = 0.4, `env2.decay` x = 0.6, `env2.sustain` 0.2, `env2.release` x = 0.32, `amp.velAmt` 0.7, `amp.level` 1. | Both filters snap shut together. The harder you play, the more they quack. |
| CS-80 | well known | `Neon rain brass` | Brass | `p.keyMode` Layer. Both layers: Styles: CS, `osc1.pulse` on, `osc1.pwmSrc` LFO 2, `osc1.pwmDepth` 0.5, `lfo2.rate` x = 0.12, `osc1.level` 0.9, `flt.mode` LP2, `flt.cutoff` 480 Hz, `flt.reso` 0.25, `flt.envAmt` +2.5 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 60 %, `press.cutoff` +1.5 octaves, `press.level` 0.3, `vib.press` x = 0.25, `env1.init` 0.3, `env1.attack` x = 0.94, `env1.decay` x = 0.97, `env1.sustain` 0.4, `env1.release` x = 0.9, `env2.attack` x = 0.8, `env2.decay` x = 0.76, `env2.sustain` 0.6, `env2.release` x = 0.75, `amp.velAmt` 0.5. Layer B in addition: `osc1.feet` 4′, `layer.detune` −6 cents, `layer.level` 0.55. | Slow, lonely and grand. Hold the notes, and lean into the keys. It loves a reverb behind it. |
| CS-80 | only here | `Pressure choir` | Pad | `p.keyMode` Layer. Both layers: Styles: CS, `osc1.pulse` on, `osc1.pw` 0.6, `osc1.level` 0.9, `hpf.mode` 12 dB, `hpf.cutoff` 300 Hz, `hpf.reso` 0.5, `flt.mode` LP2, `flt.cutoff` 550 Hz, `flt.reso` 0.7, `flt.keyTrack` 25 %, `press.cutoff` +1.6 octaves, `press.level` 0.8, `vib.press` x = 0.3, `env2.attack` x = 0.92, `env2.release` x = 0.86, `vib.rate` 4.8 Hz, `amp.level` 1. Layer A in addition: `layer.pan` −0.4. Layer B in addition: `hpf.cutoff` 700 Hz, `flt.cutoff` 1.05 kHz, `layer.detune` +10 cents, `layer.pan` 0.4. | Needs polyphonic pressure to shine: each finger opens its own voice from a hum to an ah. |
| Memorymoog | typical | `MM strings` | Strings | Styles: MM, `osc1.level` 0.6, `osc2.level` 0.6, `osc2.fine` +8 cents, `osc3.feet` 4′, `osc3.level` 0.35, `osc3.fine` −6 cents, `hpf.cutoff` 120 Hz, `flt.cutoff` 2.2 kHz, `flt.reso` 0.05, `flt.envAmt` +1 octave, `flt.keyTrack` 50 %, `env1.attack` x = 0.68, `env1.decay` x = 0.6, `env1.sustain` 0.7, `env1.release` x = 0.62, `env2.attack` x = 0.65, `env2.decay` x = 0.6, `env2.sustain` 0.9, `env2.release` x = 0.62, `voice.count` 10, `amp.spread` 0.6, `amp.level` 1. | Three detuned sawtooths, one of them an octave higher. |
| Memorymoog | typical | `MM brass` | Brass | Styles: MM, `osc1.level` 0.7, `osc2.level` 0.7, `osc2.fine` +6 cents, `osc3.feet` 16′, `osc3.level` 0.5, `osc3.fine` −4 cents, `amp.level` 1, `flt.cutoff` 350 Hz, `flt.reso` 0.1, `flt.envAmt` +3.5 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 67 %, `env1.attack` x = 0.4, `env1.decay` x = 0.6, `env1.sustain` 0.55, `env1.release` x = 0.5, `env2.attack` x = 0.28, `env2.decay` x = 0.6, `env2.sustain` 0.85, `env2.release` x = 0.5, `voice.count` 8. | Heavy section with the third oscillator an octave down. |
| Memorymoog | well known | `Pastel night` | Lead | Styles: MM, `osc1.level` 1, `osc2.level` 1, `osc2.fine` +7 cents, `osc3.saw` off, `osc3.pulse` on, `osc3.pw` 0.3, `osc3.level` 0.7, `osc3.fine` −6 cents, `amp.level` 1, `flt.cutoff` 1.4 kHz, `flt.reso` 0.2, `flt.envAmt` +2 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 80 %, `env1.attack` x = 0.15, `env1.decay` x = 0.65, `env1.sustain` 0.5, `env1.release` x = 0.45, `env2.attack` x = 0.15, `env2.release` x = 0.5, `voice.mono` Solo, `voice.legato` on, `glide.mode` Legato, `glide.time` 0.07 s, `glide.curve` Linear, `dly.on` on, `dly.sync` on, `dly.feel` Dotted, `dly.feedback` 35 %, `dly.decay` 0.5, `dly.mix` 0.25. | A singing lead with an echo. One voice; tied notes glide, the mod wheel adds vibrato. |
| Memorymoog | only here | `Triple overdrive` | Bass | Styles: MM, `amp.level` 1, `osc2.fine` +5 cents, `osc3.fine` −7 cents, `osc1.pulse`, `osc2.pulse` and `osc3.pulse` on, `osc1.pw`, `osc2.pw` and `osc3.pw` 0.25, `osc1.level`, `osc2.level` and `osc3.level` 1, `osc3.feet` 16′, `flt.cutoff` 260 Hz, `flt.reso` 0.5, `flt.envAmt` +3.5 octaves, `flt.keyTrack` 67 %, `env1.decay` x = 0.62, `env1.sustain` 0.3, `env1.release` x = 0.4, `env2.release` x = 0.38, `voice.mono` Unison, `voice.uniVoices` 3, `voice.uniDetune` 6 cents. | All three oscillators with two waveforms at full level: the mixer clips and the filter growls. |
| Polysix | typical | `P6 brass` | Brass | Styles: P6, `fx1.type` P6 Chorus, `fx1.depth` 0.5, `osc1.level` 1, `sub.level` 0.25, `flt.cutoff` 380 Hz, `flt.reso` 0.2, `flt.envAmt` +3 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 70 %, `env1.attack` and `env2.attack` x = 0.42, `env1.decay` and `env2.decay` x = 0.58, `env1.sustain` and `env2.sustain` 0.65, `env1.release` and `env2.release` x = 0.52, `voice.count` 8. | One oscillator and the chorus are enough. |
| Polysix | typical | `P6 phaser keys` | Keys | Styles: P6, `fx1.type` P6 Phase, `fx1.speed` 0.35, `fx1.depth` 0.7, `osc1.saw` off, `osc1.pulse` on, `osc1.pw` 0.2, `osc1.pwmSrc` LFO 1, `osc1.pwmDepth` 0.4, `lfo1.rate` x = 0.45, `osc1.level` 1, `sub.level` 0.2, `amp.level` 0.9, `flt.cutoff` 900 Hz, `flt.reso` 0.25, `flt.envAmt` +2.2 octaves, `flt.velAmt` +1.2 octaves, `flt.keyTrack` 70 %, `env1.decay` x = 0.65, `env1.sustain` 0.1, `env1.release` x = 0.55, `env2.decay` x = 0.78, `env2.sustain` 0.25, `env2.release` x = 0.55, `amp.velAmt` 0.6, `voice.count` 8. | Pulse width and phaser move at different speeds. |
| Polysix | well known | `Thyme stab` | Pluck | Styles: P6, `fx1.type` P6 Chorus, `fx1.depth` 0.4, `osc1.level` 1, `sub.level` 0.35, `amp.level` 1, `flt.cutoff` 450 Hz, `flt.reso` 0.5, `flt.envAmt` +4 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 50 %, `env1.decay` x = 0.6, `env1.sustain` 0, `env1.release` x = 0.5, `env2.decay` x = 0.74, `env2.sustain` 0.1, `env2.release` x = 0.52, `voice.count` 8, `dly.on` on, `dly.sync` on, `dly.feel` Dotted, `dly.feedback` 45 %, `dly.decay` 0.5, `dly.mix` 0.25. | Short chords for the dance floor, with an echo in tempo. |
| Polysix | only here | `One-oscillator orchestra` | Strings | Styles: P6, `fx1.speed` 0.6, `fx1.depth` 0.9, `osc1.level` 1, `sub.level` 0.2, `sub.oct` −2, `hpf.cutoff` 160 Hz, `flt.cutoff` 2.6 kHz, `flt.reso` 0.05, `flt.envAmt` +0.8 octaves, `flt.keyTrack` 50 %, `env1.attack` and `env2.attack` x = 0.62, `env1.decay` and `env2.decay` x = 0.65, `env1.sustain` and `env2.sustain` 0.85, `env1.release` and `env2.release` x = 0.68, `voice.count` 12. | The ensemble turns a single oscillator into a string section. Turn the macro Effect down to hear what is left. |
| PS-3300 | typical | `PS strings` | Strings | Styles: PS, `osc1.level` 0.6, `osc2.feet` 4′, `osc2.level` 0.35, `osc3.feet` 16′, `osc3.level` 0.25, `hpf.cutoff` 130 Hz, `flt.mode` LP2, `flt.cutoff` 1.8 kHz, `flt.reso` 0.1, `flt.keyTrack` 50 %, `env2.attack` x = 0.74, `env2.decay` x = 0.5, `env2.sustain` 0.9, `env2.release` x = 0.62, `voice.count` 16, `voice.assign` Reset, `res.f1` 500 Hz, `res.f2` 1.5 kHz, `res.f3` 3.5 kHz, `res.mix` 0.3, `res.rate` 0.25 Hz, `res.depth` 0.4. | Three octaves from the same twelve oscillators, for big chords with both hands. |
| PS-3300 | typical | `PS wooden keys` | Keys | Styles: PS, `osc1.saw` off, `osc1.pulse` on, `osc1.pw` 0.4, `osc1.level` 0.8, `osc2.saw` off, `osc2.tri` on, `osc2.feet` 4′, `osc2.level` 0.4, `flt.mode` LP2, `flt.cutoff` 600 Hz, `flt.reso` 0.2, `flt.envAmt` +2.5 octaves, `flt.velAmt` +1.2 octaves, `flt.keyTrack` 70 %, `env1.decay` x = 0.6, `env1.sustain` 0, `env1.release` x = 0.45, `env2.decay` x = 0.76, `env2.sustain` 0.1, `env2.release` x = 0.48, `amp.velAmt` 0.65, `voice.count` 16, `res.f1` 280 Hz, `res.f2` 850 Hz, `res.f3` 2.2 kHz, `res.mix` 0.6, `res.depth` 0. | The resonators stand still here and act like the body of an instrument. |
| PS-3300 | well known | `Tokyo sparks` | Pluck | Styles: PS, `osc1.saw` off, `osc1.pulse` on, `osc1.pw` 0.7, `osc1.level` 0.75, `osc2.saw` off, `osc2.tri` on, `osc2.feet` 2′, `osc2.level` 0.5, `flt.mode` LP2, `flt.cutoff` 1.2 kHz, `flt.reso` 0.4, `flt.envAmt` +3 octaves, `flt.velAmt` +1 octave, `flt.keyTrack` 80 %, `env1.decay` x = 0.52, `env1.sustain` 0, `env1.release` x = 0.42, `env2.decay` x = 0.72, `env2.sustain` 0, `env2.release` x = 0.56, `amp.velAmt` 0.65, `voice.count` 16, `res.f1` 700 Hz, `res.f2` 1.9 kHz, `res.f3` 4.2 kHz, `res.mix` 0.7, `res.rate` 2.5 Hz, `res.depth` 0.5. | Small bright strikes with a colourful tail. Fast runs suit it. |
| PS-3300 | only here | `Speaking resonators` | Pad | Styles: PS, `osc1.pulse` on, `osc1.pw` 0.7, `osc1.level` 0.6, `osc2.level` 0.5, `osc2.fine` +6 cents, `flt.mode` LP2, `flt.cutoff` 3.5 kHz, `flt.reso` 0.1, `flt.keyTrack` 40 %, `env2.attack` x = 0.68, `env2.release` x = 0.62, `voice.count` 16, `voice.assign` Reset, `res.f1` 560 Hz, `res.f2` 1.25 kHz, `res.f3` 2.7 kHz, `res.mix` 1, `res.rate` 0.4 Hz, `res.depth` 0.9. | Three moving resonators form vowels, as if the chord were trying to talk. |

What makes the last sound of each group its own: the cross-modulation of the Jupiter-8 reaches six octaves; the Juno has one oscillator without drift, which only the chorus widens; Poly-Mod sends Oscillator B and the filter envelope to pitch, pulse width and filter; the two-pole filter of the OB-Xa keeps its low end under resonance; the Matrix-12 has fifteen filter modes and a free matrix; the CS-80 has pressure for each key, a high-pass with resonance and two layers; the mixer of the Memorymoog clips with three oscillators; the ensemble of the Polysix makes a section out of one oscillator; the PS-3300 has three moving resonators.

### A.13 Loudness of the factory presets

`p.volume` brings all sounds to the same loudness (the owner's decision of 28 December 2026). It changes no sound, because it stands behind the layers and in front of the limiter (R-E19). The measure is the loudest 0.4 s in LUFS (ITU-R BS.1770, momentary) of the notes 48, 55, 60 and 64 held for 5 s at velocity 100. The target is −18 LUFS, which leaves room for eight notes at velocity 127 below the limiter. Some sounds are quieter: those in Solo at −21 LUFS (one voice, measured with note 36), `Prophet clav` at −20.5 LUFS and `Tokyo sparks` at −22 LUFS (their loud first milliseconds would reach the limiter). `Init` stays at the defaults and is 2.7 dB louder.

| `p.volume` | Presets |
| --- | --- |
| +6 dB | `Polysix arpeggio`, `Solo glide bass` |
| +5.5 dB | `Wolf run`, `Six-octave growl` |
| +5 dB | `Thyme stab`, `Grand tour` |
| +4.5 dB | `Prophet clav`, `Tokyo sparks` |
| +4 dB | `P5 Pure`, `Cross-mod bell`, `Shared unison lead` |
| +3.5 dB | `J8 Pure`, `Twin DCO`, `J8 poly keys`, `J6 stab`, `P6 brass`, `PS wooden keys` |
| +3 dB | `P6 Pure`, `Juno pluck`, `Speaking resonators` |
| +2.5 dB | `PS resonator pad`, `OB strings` |
| +2 dB | `Juno strings`, `J8 strings`, `Poly-Mod clang`, `Triple overdrive` |
| +1.5 dB | `M12 Pure`, `Three makers`, `Expanding stack`, `PS strings` |
| +1 dB | `MM Pure`, `PS Pure`, `Prophet sync delay` |
| +0.5 dB | `J6 bass`, `P5 brass`, `CS flute` |
| 0 dB | `CS brass swell`, `M12 glass keys`, `M12 brass`, `CS funky keys`, `Pastel night` |
| −1 dB | `Moog ensemble`, `Ring mod drone`, `One-oscillator orchestra` |
| −1.5 dB | `Neon rain brass`, `MM brass` |
| −2 dB | `OB bass`, `Modulation maze`, `MM strings` |
| −2.5 dB | `Juno into OB`, `Matrix phase pad`, `Split bass and pad`, `Leap brass`, `P6 phaser keys` |
| −3 dB | `CS Pure` |
| −3.5 dB | `J6 Pure` |
| −4 dB | `OB Pure`, `Sub ocean`, `P5 pulse pad` |
| −5 dB | `Juno organ`, `After hours pad`, `Pressure choir` |
| −5.5 dB | `Go-getter sync` |
| −6 dB | `Two-pole bloom` |

### A.14 `Grand tour` — category Pad

The showpiece of the bank (the owner's decision of 30 December 2026): every section of PolySub is on in both layers and all nine characters are in use, so it also puts nearly the full load of §9.1 on a computer. One held chord keeps all 32 voices busy. Comment: "Hold one chord: all 32 voices play. Layer A shares 16 among your keys, layer B lets an arpeggio ring. Wheel: growl. Pressure: brighter, louder."

| | Layer A: slow, wide pad | Layer B: ringing arpeggio, one octave higher |
| --- | --- | --- |
| Oscillators 1 to 3 | MM, OB (a fifth higher, synced), CS | J8, P5 (an octave higher, synced), PS at 4′ |
| Filter | MM, 800 Hz, `flt.reso` 0.15 | P6, 650 Hz, `flt.reso` 0.38 |
| Envelopes 1 to 5 | CS, OB, M12, PS, P6 | J6, M12, J8, P5, MM |
| LFOs 1 to 5 | J8, M12, P5, J6, OB | P6, CS, J8, M12, PS |
| Voices | 16, Shared, glide 0.22 s | 16, Poly, chord of an octave |
| Effects | P6 Ensemble, CS Chorus, delay 1/4 dotted | P6 Phase, J6 Chorus II, delay 1/8 dotted |

`p.keyMode` Layer, `p.volume` +5 dB, `p.tempo` 100 BPM; the arpeggiator plays layer B in Up/Down exclusive over two octaves in 1/16 at a gate of 70 %. Cross-modulation, sub-oscillator, noise, high-pass, ring modulator, resonators and all 20 matrix slots are in use in both layers. The other values are those of `grandTour()` in `core/FactoryBank.cpp`.

## Appendix B. Stage by synth

### B.1 The matrix

Each cell says what the reference has at that stage and where its values are defined. "—" means the reference does not have the stage; the note below the table says what PolySub does then.

| Stage | J8 | J6 | P5 | OB | M12 | CS | MM | P6 | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Oscillators on the reference | 2 VCO | 1 DCO | 2 VCO | 2 VCO | 2 VCO | 1 VCO per channel, 2 channels | 3 VCO | 1 VCO | dividers, 3 units |
| Oscillator character | R-E5 row J8 | R-E5 row J6 | R-E5 row P5 | R-E5 row OB | R-E5 row M12 | R-E5 row CS | R-E5 row MM | R-E5 row P6 | R-E5 row PS and the divider rule |
| Waveforms on the reference | tri, saw, pulse, square; sine and noise on VCO 2 | saw, pulse | saw, pulse; tri on B | saw, pulse | tri, saw, pulse | saw, pulse, sine after the filter | tri, saw, pulse | saw, pulse | six waveform modes |
| Sub-oscillator | — | square −1 octave | — | — | — | — | — | square −1 or −2 octaves | — |
| Noise | white (as VCO 2 waveform) | white | white | pink | white | white | pink | — | white and pink (in MG-1) |
| Sync | 2 to 1 | — | A to B | 2 to 1 | 2 to 1 | — | 2 to 1 | — | — |
| Cross-modulation | VCO 2 → VCO 1 | — | Poly-Mod | F-ENV → Osc 2 | FM → VCO 1 or filter | — | Voice Modulation | — | — |
| High-pass | 6 dB | 6 dB, 4 steps | — | — | modes of the filter | 12 dB resonant | — | — | — |
| Filter | R-E9 row J8: 4 OTA sections, 12/24 dB | row J6: same core, oscillates | row P5: 4-pole | row OB: 2-pole or 4-pole | row M12: 4-pole, 15 modes | row CS: 2-pole state-variable | row MM: ladder | row P6: 4-pole | row PS: Sallen-Key 2-pole |
| Envelopes on the reference | 2 ADSR | 1 ADSR | 2 ADSR | 2 ADSR | 5 DADSR | filter: IL, AL, A, D, R; amp: ADSR | 2 ADSR with switches | 1 ADSR | A, D, S and a release switch |
| Envelope character | R-E11 row J8 | row J6 | row P5 | row OB | row M12 | row CS | row MM | row P6 | row PS |
| LFO | R-E12 row J8; sine, saw, square, random; delay | row J6; triangle; delay | row P5; saw, tri, square | row OB; sine, square, S&H | row M12; 7 shapes, 5 LFOs | row CS; sine, saw, inverted saw, square, noise | row MM; tri, saws, square, S&H | row P6; triangle; delay | row PS; six shapes incl. noise |
| Amplifier contour | envelope 2 | envelope or gate | envelope 2 | envelope 2 | envelope 2 (two amplifiers in series) | own ADSR | envelope 2 | envelope or gate | own envelope |
| Effects | — | Chorus I, II, I+II | — | — | — | chorus, tremolo, ring modulator | — | chorus, phase, ensemble | three resonators |
| Voices on the reference | 8 | 6 | 5 | 8 | 12 | 8 | 6 | 6 | 48 keys |
| Unison / chord | unison | — | unison | unison, chord | unison | — | 1–6 voice mono, chord | unison, chord | — |
| Glide | exponential | — (106: yes) | in unison | linear, quantised | lag, equal time | linear, glissando | linear | — | — |
| Arpeggiator | up, down, up/down, random | up, up/down, down | — | — | — | — | several modes | up, down, up/down | — |
| Layers on the reference | split, dual | — | — | split, double | 6 zones | 2 channels | — | — | 3 units |

**A stage the reference lacks.** Oscillator, filter, envelope and LFO exist on all nine, so their style selectors always do something. Where a reference lacks a block (sub-oscillator on the J8, cross-modulation on the J6, effects on the P5), the block is a part of PolySub that this reference's recipe leaves off; it stays available in every combination. Choosing a style never switches a block off, with one exception: All styles sets the effect chain to the reference's own effects, or to none (R-E18).

**Counts are not part of a style.** The number of oscillators, envelopes and voices is the same in every style. A recipe sets the levels and `voice.count` to match its reference (Appendix A).

### B.2 How the PS-3300 fits

The PS-3300 is built differently from the other eight: three complete polyphonic units, every key with its own filter and envelope in each unit, and oscillators that are dividers from twelve master oscillators.

- **Dividers:** the PS oscillator style (R-E5) keeps twelve master phases per layer and starts every note phase-locked to its pitch class, with tuning deviations per pitch class. The twelve temperament controls are `p.scale{k}`.
- **Three units:** inside one layer, Oscillators 1 to 3 in PS style stand for the three units' signal generators, sharing one filter and one envelope (the shortcut used by the recipe A.9). For two units with independent filters, envelopes and resonators, both layers are used in key mode Layer. A third independent unit is not available.
- **Full polyphony:** 16 voices per layer instead of 48 keys. This is the main shortcut, taken for the processor budget.
- **Per-unit blocks:** PS filter style (Core C), PS envelope style with a continuous release control in place of the reference's three-position release switch (an extension), resonators, tremolo by `amp.lfoDepth`, keyboard balances by `kbd.*`.
- **Mixer section:** the sample-and-hold is the LFO waveform Sample; the general envelope generator is a ramp or an envelope with Single trigger; the two modulation generators are LFOs in PS style.
- Not carried over: patch points and external signals, the voltage processors, the X-Y manipulator, the third independent unit.

### B.3 What is not carried over from the references

| Reference | Not carried over | What to use |
| --- | --- | --- |
| Jupiter-8 | Arpeggio modes "hold lower/upper" as such; external clock and trigger jacks; the four fixed steps of amplifier LFO depth | `p.arp.target` and latch; host tempo; continuous `amp.lfoDepth` |
| Juno-6/60/106 | The bass boost of the Juno-106 at high-pass position 0; DCO range limited to 16′–4′ | `hpf.j6Step` 0 is flat, as on the Juno-6/60; five ranges |
| Prophet-5 | A-440 tone; the release switch; wheel-mod source mix as one knob; sync direction (A slaved to B) | Release control; Mod wheel → LFO Amp in the matrix and LFO waveform Noise; here Oscillator 2 is the slave |
| OB-Xa | One shared pulse-width control; portamento offset; program split/double memories | Two pulse-width controls; presets store key mode and both layers |
| Matrix-12 | Zones 3–6 and multi patches; external trigger; the limit of six sources per destination | Two layers with their own MIDI channel; no limit |
| CS-80 | External input to the sub-oscillator; the ribbon as hardware; preset tabs and memory panels; sustain modes as such | Pitch bend; presets; `voice.damp` |
| Memorymoog | Arpeggiator modes beyond R-A1 and auto-trigger (the owner's decision); program sequences; the Plus sequencer (the owner's decision); footswitch assignments | Arpeggiator of R-A1; presets |
| Polysix | Arpeggiator range "full"; the amplifier attenuator in dB steps | Range 1–4; `amp.level` |
| PS-3300 | See B.2 | |

## Appendix C. Features left out of version 1

None of these is built. The list is kept as a source for later versions. C.1 lists features that exist only on other synths of the feature table (`/mnt/project-files/reference/classic-polysynths.xlsx`, 66 synths; many cells of that table are uncertain, so the synths named are examples, not a verified list). C.2 lists later additions that came up in the project.

### C.1 Found only on other synths

| Feature | Example synths in the table | Effort if added |
| --- | --- | --- |
| Ring modulator per voice (oscillator 1 × oscillator 2 before the filter) | Elka Synthex | Small: one more mixer source |
| Flanger as an effect | Korg Trident | Small: one more slot effect |
| Graphic or tone equaliser after the voices | Korg PS-3200, Rhodes Chroma | Small |
| Band-pass filter with 6 dB slopes as its own filter type | Elka Synthex | None: BP2 of the 15 modes already gives it |
| Non-resonant 24 dB high-pass | Roland Jupiter-6, Vermona Tiracon | Small: one more `hpf.mode` |
| Dedicated pitch envelope | Sequential Max, Six-Trak, Yamaha GX-1 | None: Envelope 3 to Pitch in the matrix; a panel shortcut would be small |
| Multi-segment or ADR/DADR-only envelopes | Rhodes Chroma, Vermona Tiracon | DADR exists; more segments would be medium |
| Joystick with X/Y modulation | Elka Synthex, Korg Trident, Poly-61 | Small: two more matrix sources fed by two controllers |
| External audio input through filter and effects | Akai AX60, AX73, VX600 | Medium: needs an input bus, which is fixed after the first release |
| Twelve multitimbral parts | several late-1980s models | Large: against the two-layer design |
| Sequencer with up to 8 tracks or 128 steps | Roland JX-3P and others | Large; see C.2 |

### C.2 Later additions named in the project

| Feature | Status |
| --- | --- |
| Step sequencer | Taken out of the first version by the owner; a candidate for a later one |
| Colour themes and alternative control looks | Later option; prepared by R-U6 |
| Web version | Later; prepared by the JUCE-free engine library (§9.4) |
| More arpeggiator modes (as played, first-to-last) | Left out by the owner |
| MPE | Later at the earliest; would fit the polyphonic pressure path |

## Appendix D. Sources

### D.1 Documents

Project files, read for this spec. Page numbers are PDF pages unless marked "printed".

| Reference | Document | Pages used |
| --- | --- | --- |
| Jupiter-8 | Owner's manual; Service notes, 2nd edition | OM p.12 (unison), 30–31 (specifications). SN p.11, 12 (LFO and voice circuit), 26–29 (adjustments), 33–37, 46 (as analysed for the owner's VSX-8) |
| Juno-6/60/106 | Owner's manuals; Juno-60 and Juno-6 service notes | Juno-60 OM p.34–35 (specifications); SN p.5, 7, 9, 11, 23–24 (adjustments); Juno-6 SN p.9 |
| Prophet-5 | Operation manual CM1000D (2/82); Service manual TM1000D.2 | OM printed p.17–20, 24–25, 38; SM p.2-8, 2-9, 3-14, 3-17 |
| CEM3320 (Prophet-5, OB-Xa) | Data sheet of the V3320, a clone of the chip (https://akizukidenshi.com/goodsaffix/v3320.pdf) | p.3–4 (electrical characteristics) |
| CEM3310 (OB-Xa) | Data sheet of the AS3310, a clone of the chip (https://www.ericasynths.lv/media/AS3310.pdf) | control law of the times |
| OB-Xa | Owner's manual, 3rd edition; Service manual, 3rd edition; Engineering Change Orders | OM p.15–19, printed p.27; SM printed p.1, 18, 20, PDF p.44, sheets 1516C, 1517C, 1520C, 1521C; Engineering Change Orders, ECO 145 |
| Matrix-12 | Owner's manual, 1st edition; Service manual; Xpander owner's manual (the same voice); Xpander service manual | OM printed p.10, 108–146; OM Xpander printed p.30, 32, 45; SM Xpander printed p.18–28; SM Matrix-12 PDF p.4 |
| CS-80 | Owner's manual; Service manual; Adjustment Procedures | OM p.17, 19, 36, 43, 53 (specifications); SM p.41–42, printed p.55–58; Adjustment Procedures printed p.7, 13, 15, 17, 19, 21 (PDF page = printed page + 2) |
| Memorymoog | Owner's manual; Service information; Schematics; Memorymoog Plus sequencer operation | OM specifications and panel chapters; SM p.18–24, printed p.18, 45–46 (adjustments); schematics sheets 1 and 2; sequencer manual p.2–6 |
| Polysix | Owner's manual; Service manual | OM whole; SM p.1, 2, 6–9, 20–24 (adjustments) |
| PS-3300 | Owner's manual (Japanese/English); PS-3200 service notes, which name the points that also hold for the PS-3300; schematics | OM p.13–28, 44 (specifications); PS-3200 SN p.1, 5, 6, 8; schematics p.2, 8, 11–14 |

Further inputs: the owner's decisions in the project chat of 25 December 2026; the findings document "Service Manuals der sieben Referenzmodelle"; the first clickable draft "PolySub – Oberfläche" and the approved clickable mockup (https://claude.ai/artifact/RTR7SrvjqabyWCgJBwAEM8); the feature table of 66 synths; the specs of the owner's VSX-8 and VJN6 for control laws that proved right there (no code was taken). Most service manuals are scans of schematics; where a value could not be read from them it is tagged D or estimate in the rules. The direction of J6 Chorus I+II also uses a published analysis (TillySynth, chorus).

### D.2 Calibration values

What the service documents set or check on the instrument with a number, compared with PolySub at the output of the engine. Volts are used only where the same document gives another signal at the same point to compare with. J8: SN p.26–29; J6: SM Juno-60 p.23–24; CS: Adjustment Procedures, printed pages; P6: SM p.21; PS: SN PS-3200; MM: SM, printed pages.

| Style | Original | PolySub | Test |
| --- | --- | --- | --- |
| J8 | Item 8: the envelope moves the VCOs by 3 octaves at 10 | 3 octaves | AC-E3.4 |
| J8 | Item 22: the LFO swings the VCOs over 2 octaves at 10 | ±1 octave | AC-E3.4 |
| J8 | Item 11: narrowest pulse 30 µs at C2 | 30.6 µs | AC-E4.5 |
| J8 | Item 17: ringing at full resonance, 8 to 9 cycles from 8 divisions to 2 | 8.3 cycles | AC-E9.11 |
| J8 | Item 20: longest attack 6 s | 6 s | AC-E11.8 |
| J8 | Item 21: LFO 30 Hz at the top, delay about 4 s | 30 Hz, 4 s | AC-E12.1, AC-E12.6 |
| J8 | Item 10: cross-modulation at 5 of 10 shifts VCO 1 by 3 octaves | 3 octaves at the centre of `xmod.oscAmt`, 6 at the top | AC-E7.4 |
| J6 | Items 9-1 and 9-2: pulse width 50 and 95 % | 50 and 95 % | AC-E4.5 |
| J6 | Items 5-1 and 8-1: pulse and self-oscillation 4 V peak to peak each | 0.6 dB apart | AC-E9.9 |
| J6 | Item 7-4: LFO silent for 2 s | 2 s | AC-E12.6 |
| J6 | Item 6: noise 4 V peak to peak, like the pulse. The mark in the drawing spans the dense part of the noise | 99 % of the noise lie within the height of the pulse, the highest peaks go 2.4 dB beyond it | AC-E6.5 |
| J6 | Item 7-1: LFO 22 Hz at the top | 20 Hz, as in the owner's manual | none: differs |
| CS | p.7 and 13: attack 4 ms at 8 V and 125 ms at 3 V, ± 5 % | 4.0 and 126 ms | AC-E11.8 |
| CS | p.19: ring modulator, one cycle in 150 ms at the centre and in 5 ms at the top, attack 31 ms at the centre, each ± 5 % | reached at other positions of the knobs | AC-E18.16 |
| CS | p.17: pulse-width modulator, one cycle in 150 ms ± 5 % at the centre and in 5 ms at the top | 158 ms (the owner chose 0.2 Hz as the lower end) and 5 ms | AC-E12.9 |
| CS | p.21: LFOs of the tremolo at the top, 56 ms and 0.5 s | the same | AC-E18.15 |
| CS | p.15: sine 1.00 V, square 0.80 V behind the amplifier | the same ratio | AC-E10.3 |
| MM | p.46, step XI: LFO from 10.0 s to 10 ms per cycle | the same | AC-E12.1 |
| MM | p.45, step VI: self-oscillation 6.9 V peak to peak at the output of a voice (R143) | about 2 dB below a sawtooth at level 1, at the output of the voice | none: the manual gives no level of an oscillator at R143 |
| P6 | KLM-366, item 3: self-oscillation at 8 of 10 with 0.3 times the sawtooth | the same | AC-E9.13 |
| P6 | KLM-366, item 4: at 10 the filter oscillates at 523 Hz ± 10 cents, 10 to 25 Hz with the cutoff at 0 and 19 to 24 kHz at 10, at least as loud as at 8 | 5 cents sharp at 523 Hz, 20 Hz, 20.7 kHz (OS = 4) | AC-E9.15 |
| P6 | KLM-367, MG: 50 Hz at the top, 10 to 40 s per cycle at 0, delay 8 to 12 s | 50 Hz, 30 s, 8 s | AC-E12.1, AC-E12.6 |
| PS | p.5, item 5: four to five cycles of ringing at Peak 10 | 4.0 to 4.9 cycles | AC-E9.16 |
| PS | p.6, item 8-1: MG-1 0.1 Hz or less, 100 Hz or more | 0.1 to 200 Hz | AC-E12.1 |
| PS | p.8: delay of the general envelope 9 to 11 s | 10 s | AC-E11.8 |

The row marked "differs" is a known difference. It stays until the owner decides on it.
