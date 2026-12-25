# PolySub: Product Spec

*The One!*

Dec 25, 2026 · Marco Funk · v0.1, **draft for approval**

This document says what PolySub must be when it is finished, and how we will know that it is. [PLAN.md](PLAN.md) says in which order we get there. No plugin code is written before Marco has approved this spec.

The spec stands on its own. Someone who has only this repository can work from it. The sources named in the appendices are provenance.

## How to read and approve this

| Mark | Meaning |
| --- | --- |
| **[M-n]** | Marco has decided this. The decisions are listed in §2. Only Marco changes them. |
| **[Q-n]** | Open question for Marco, listed in §16 with a recommendation. |
| **[T-n]** | A number that can only be fixed by a measurement. §15 says when and how. |
| no mark | A proposal. It becomes binding when Marco approves this spec. |

**What an approval settles.** These proposals shape everything else, so they deserve a look before the details:

1. PolySub models nine reference synths from their schematics. The other 57 synths on the list contribute functions and variants. PolySub does not promise 66 emulations (§1, §5).
2. Every reference model gets a **model sheet** with its circuit values before it is coded, and Marco approves each sheet (§5.4). This spec deliberately does not contain the circuit values of the seven new models, because they have not been extracted from the manuals yet.
3. A few features of the list are reduced or dropped, each with a reason (Appendix A).
4. The shared circuit core must first reproduce VSX-8 and VJN6. If it fails that test, the approach is reconsidered before more models are built (§13, AC-S1).

None of the open questions in §16 blocks the first stage.

## 1. Goal

**PolySub is one virtual analog polysynth that unites the functions of 66 classic polysynths of the 1970s and 80s, sounds like the nine that define their circuit families, and stays light on the host and easy to use.** It runs as VST3 and AU plugin and as a standalone app **[M-1]**.

### 1.1 What must be true at version 1.0

PolySub has reached its goal when all of these hold. Each one is checked by the acceptance criteria in §13.

| ID | Goal | Reached when |
| --- | --- | --- |
| **G-1** | **It covers the list.** | Every row of the feature list (Appendix A) is implemented as stated there, or is marked there as dropped with a reason Marco has accepted. |
| **G-2** | **It sounds like its references.** | Each of the nine reference models meets the numbers of its approved model sheet. The Jupiter-8 and Juno-60 models also match VSX-8 and VJN6. |
| **G-3** | **Everything combines.** | Any oscillator module works with any filter, envelope and effect module: stable, at a sensible level, without clicks when switched. |
| **G-4** | **It is light on the host.** | On Marco's Core i7-4770: at most 8 % of one core for 8 voices and at most 30 % at full load **[M-9]**. |
| **G-5** | **It stays usable.** | Someone who only plays presets needs one view. Someone who has never seen PolySub completes the four tasks of AC-U1 without help. |
| **G-6** | **Projects keep working.** | A DAW project saved with any public release opens and sounds the same in every later one. |
| **G-7** | **It runs where it should.** | VST3 on Windows, macOS and Linux, AU on macOS, standalone on all three. pluginval and auval pass. |

### 1.2 What PolySub is not

- **Not 66 emulations.** Only the nine reference models claim to sound like a particular instrument.
- **Not bit-exact or measured.** None of the nine instruments is available for recording **[M-4]**. The models rest on schematics, calibration procedures and data sheets. Values these do not give are our own choice and are marked as such.
- **Not a sampler, FM, phase-distortion, additive or wavetable synth [M-13].**
- **Not a workstation.** The DAW records, sequences and mixes.

## 2. Decisions so far

These are Marco's own decisions, taken in the project on Dec 25, 2026.

| ID | Decision |
| --- | --- |
| **M-1** | The product is a VST3/AU plugin and a standalone app. |
| **M-2** | The base is the GitHub template [AudioPluginsTemplate](https://github.com/wiz4rd-de/AudioPluginsTemplate). This repository was created from it. |
| **M-3** | The nine reference models: Jupiter-8, Juno-60, Prophet-5 Rev 3, OB-Xa, Matrix-12, CS-80, Memorymoog, Polysix, PS-3300. |
| **M-4** | No access to any of these instruments. Recordings of our own are not possible. |
| **M-5** | 16 voices with up to two layers, so 32 sounding voices, plus the PS mode with 48 keys. |
| **M-6** | The interface needs a solid concept that keeps a synth this complex accessible and usable. The clickable draft is accepted as its basis. |
| **M-7** | Every control can be reached by computer keyboard, and MIDI CCs can be assigned to controls as well. |
| **M-8** | Eye-candy such as exchangeable colour schemes and control styles is an option for later, on the condition that PolySub does not weigh heavily on the host. |
| **M-9** | CPU budget on Marco's computer: at most 30 % at full load and at most 8 % with 8 voices. Full load means all voices, all oscillators and the most expensive filters at once (exact definition in §10.1). |
| **M-10** | The web version comes later, not with the first release. The plan it was agreed on places it after stage 3. |
| **M-11** | Name: **PolySub**. Punch line: **The One!** |
| **M-12** | A full spec and a plan come before any implementation. |
| **M-13** | The reference list holds only analog and DCO synths that are truly polyphonic, meaning that every note has its own filter and envelope. |

## 3. Glossary

Every term is used with exactly this meaning.

| Term | Definition |
| --- | --- |
| **Reference list** | The 66 synths and their functions, collected in the project's table `classic-polysynths.xlsx`. Appendix A holds the function list, Appendix C the synths. |
| **Reference model** | One of the nine synths of M-3, modelled from its service documents. |
| **Model sheet** | The document `docs/models/<model>.md` with all circuit values, laws and test numbers of one reference model (§5.4). |
| **Core** | The C++ library `polysub_core` that owns the whole synth and does not depend on JUCE. |
| **Kernel** | One DSP algorithm in the core, for example the four-stage filter. A kernel knows no brand. |
| **Parameter set** | The values that turn a kernel into a particular synth's circuit: levels, resonance path, ranges, control laws. |
| **Module** | What the user picks for a slot: a kernel together with a parameter set. |
| **Slot** | A place in the signal path that takes a module: oscillator, filter, envelope, effect. |
| **Quality tier** | *Reference*, *Derived* or *Function* (§5.3). Shown for every module. |
| **Original / Free** | The two states of a layer (§6.2). |
| **Voice** | One complete signal path that plays one note in one layer. |
| **Layer** | One complete sound with up to 16 voices. There are two, **A** and **B**. |
| **Sounding voice** | A voice that is not silent. Two layers of 16 voices make 32. |
| **PS mode** | The operating mode with 48 keys sounding at the same time from shared oscillators, as in the Korg PS series (§6.6). |
| **Preset** | One saved sound: both layers and everything in §8.1. |
| **Group** | Four or eight voices computed by the same processor instructions. |
| **Control step** | 32 samples at the host rate, counted from the start of processing and independent of the host's block size. |
| **Fixed path** | A modulation connection that runs at audio rate and has its own control, for example cross-mod. |
| **Matrix route** | A connection of one source to one destination with an amount, computed per control step. |

## 4. Users and use

- **The preset player** searches for a sound, turns a few large controls and plays.
- **The sound designer** builds sounds from modules and modulation.
- **The enthusiast** wants "the Prophet" or "the Polysix" as a whole, with its own ranges and quirks.

There is one local user. PolySub has no accounts, no telemetry and no network access at runtime. It works in a DAW as an instrument, or standalone with audio and MIDI devices. Several instances are independent of each other.

## 5. Sound: from 66 synths to a few circuits

### 5.1 The approach

Manufacturers often bought the same filter chips. 57 of the 66 synths fall into seven filter families, and these need only three filter kernels. What sets a Prophet-5 apart from an OB-Xa lies mostly in the circuit around the chip.

**R-S1. The difference between two synths is modelled on three levels, and each has its own place:**

| Level | Contents | Where it lives |
| --- | --- | --- |
| Chip | Topology and saturation | Kernel |
| Circuit around the chip | Input level, resonance path, compensation, taps, control laws | Parameter set |
| Individual unit | Tolerances and drift per voice | Spread and drift (R-S7) |

Our own code supports this. VSX-8 and VJN6 both model the Roland IR3109. In volts, the chip values are practically equal and the circuit values are not:

| Value | VSX-8 (Jupiter-8) | VJN6 (Juno-60) | Level |
| --- | --- | --- | --- |
| Saturation per stage | 6.35 V | 6.36 V | Chip |
| Saturation of the feedback | 3.50 V | 3.54 V | Chip |
| Maximum resonance k | 3.8, does not self-oscillate | 4.35, self-oscillates | Circuit |
| Resonance path | through a 3.4 Hz high-pass | direct | Circuit |
| Cutoff span | 8.97 octaves | 10.5 octaves | Circuit |
| Outputs | 12 and 24 dB | 24 dB | Circuit |

### 5.2 Kernels

**R-S2. Filter kernels.**

| Kernel | Used by | Must provide |
| --- | --- | --- |
| **Four-stage** | Jupiter-8, Juno-60, Prophet-5, OB-Xa 24 dB, Matrix-12, Polysix, Memorymoog | Zero-delay feedback, saturation per stage and in the feedback, taps after each stage, mixing of the stage outputs. The Memorymoog's transistor ladder is a variant with its own saturation. |
| **State-variable** | OB-Xa 12 dB, CS-80 | 12 dB low-pass, high-pass, band-pass, notch; two in series for the CS-80 |
| **Sallen-Key** | PS-3300 (Korg 35) | 12 dB low-pass with the Korg-35 feedback path |

The OB-Xa has two separate filter circuits per voice, one for 12 dB and one for 24 dB. It is modelled as two filters and not as one with a switchable slope.

Together with a one-pole high-pass in front, the kernels must provide every response of the list: low-pass 6, 12, 18 and 24 dB, high-pass 6, 12, 18 and 24 dB, band-pass 6, 12 and 24 dB, notch, phase shift, and the 15 filter modes of the Matrix-12.

**R-S3. Oscillator kernels.**

| Kernel | Used by | Must provide |
| --- | --- | --- |
| **VCO** | 39 synths of the list | Saw, pulse with PWM, triangle, sine; tuning error and drift; hard sync; cross-mod |
| **DCO** | 23 synths | Exact pitch from a divided clock, analog waveforms, suboscillator |
| **Divider** | 4 synths (PS-3100, PS-3200, PS-3300, Polymoog) | All notes from twelve shared generators and dividers |

Each voice has up to three oscillators, a suboscillator and a noise source. Discontinuities are band-limited, also under sync.

**R-S4. Envelope kernels.** *Analog*: capacitor charge curves as in the IR3R01, CEM3310, SSM2056 and the discrete circuits. *Digital*: envelopes computed in software, as in the Matrix-12, and multi-stage envelopes. ADSR, ADS, ADR, DAR, DADR and DADSR are settings of these two. The start level of the Yamaha filter envelopes is an option of the analog kernel.

**R-S5. Effects.** Chorus, ensemble, phaser, flanger, tremolo, equalizer and resonator bank. Each layer has one effect slot and its own equalizer. The Juno chorus comes from VJN6. The Polysix ensemble and phaser, and the PS-3300 resonators, are modelled from their schematics.

**R-S6. One unit for levels.** All kernels compute in the same unit, 1.0 = 5 V, as in VSX-8. Every filter module knows the level it was built for. A CS-80 oscillator then overdrives a Moog filter as the circuit would, and not by accident.

**R-S7. Spread and drift.** Tolerances per voice are deterministic, seeded and scalable from 0 to 100 %, as in VSX-8 and VJN6. Slow drift of the VCOs is added on top and has its own amount. At 0 % all voices are identical. DCOs do not drift.

### 5.3 Quality tiers

**R-S8.** Every module shows how well it is supported:

| Tier | Rests on | Claim |
| --- | --- | --- |
| **Reference** | Approved model sheet from the service documents, tested against its numbers | "Sounds like this instrument, as far as the documents allow" |
| **Derived** | Same kernel, values from a schematic or data sheet, not verified further | "A close relative" |
| **Function** | Only the feature set; the sound comes from the nearest kernel | "Can do what this synth could" |

### 5.4 Model sheets

**R-S9. No reference model is coded before its model sheet is approved.** A model sheet contains:

1. The signal path of one voice, block by block, with a page reference for each block.
2. Every circuit value with its **provenance**: **SM** service manual or schematic, **OM** owner's manual, **DS** data sheet or published circuit analysis, **PM** published measurement, **D** decided by us.
3. The control laws: what each front-panel control does between its end points.
4. The analytic response of filter, envelopes and modulation depths, from which the tests take their expected values.
5. The numbers the tests check, with tolerances.
6. What the model leaves out, and every D value listed separately, so that a later measurement can replace it.

Jupiter-8 and Juno-60 already have such documents: the `SPEC.md` files of [VSX-8](https://github.com/wiz4rd-de/VSX-8) (commit `8d365f9`) and [VJN6](https://github.com/wiz4rd-de/VJN6) (commit `4e50acd`). Their model sheets refer to these commits and add only the conversion to PolySub's units. The Juno-60 sheet covers VJN6's 60 mode.

**R-S10. Values from the documents are never bent to make a test pass.** If a test fails, a D value is retuned by the smallest change that works, and the change is recorded in `DECISIONS.md`.

**R-S11. The nine reference models and what each must bring:**

| Model | Must bring | Known gap in the documents |
| --- | --- | --- |
| Jupiter-8 | IR3109, two VCOs with sync and cross-mod, 6 dB high-pass | none that blocks; see VSX-8 §15.4 |
| Juno-60 | DCO, suboscillator, four-position high-pass, chorus | none that blocks; see VJN6 §15.4 |
| Prophet-5 Rev 3 | CEM3320, Poly-Mod including filter FM | none known; the manual covers Rev 3.0 to 3.2 |
| OB-Xa | Two CEM3320 filter circuits, 12 and 24 dB | 13 resistors carry only an asterisk. The OB-8 manual explains the asterisk as matched 100 kΩ, 1 %. Used as D until confirmed. No parts list. |
| Matrix-12 | 15 filter modes, matrix, five envelopes, FM | Envelopes, LFOs and lag are software. Their curves need the firmware or published measurements, otherwise they are D. |
| CS-80 | High-pass and low-pass in series, sine, ring modulator, ribbon, polyphonic aftertouch | The insides of the Yamaha chips are not drawn, but their behaviour is described with numbers. |
| Memorymoog | Transistor ladder, three VCOs | none known |
| Polysix | SSM2044, ensemble, phaser | A few characters failed in print; the parts list helps. |
| PS-3300 | Divider oscillators, Korg 35, resonators, patch panel | No parts list. The inside of the Korg-35 module is taken from a published study. |

Pages and links are in Appendix B.

## 6. Functions

### 6.1 Signal path

```
 Voice (up to 16 per layer)                                         Layer         Instance

 OSC 1 ─┐                                                       ┌─ 16 voices
 OSC 2 ─┤                                                       │  summed
 OSC 3 ─┤                                                       ▼
 SUB   ─┼─► MIXER ─► HIGH-PASS ─► FILTER ─► VCA ─► PAN ─────► EFFECT ─► EQ ─► LEVEL ─► A + B ─► VOLUME ─► OUT
 NOISE ─┤                            ▲        ▲
 RING  ─┤     fixed paths: sync, cross-mod, oscillator FM, filter FM
 INPUT ─┘     matrix: envelopes, ramps, LFOs, controllers ─► any destination
```

- **R-F1.** The filter slot holds one filter module. The CS-80 module contains both of its filters.
- **R-F2.** Fixed paths run at audio rate: sync, cross-mod, linear and exponential oscillator FM, filter FM from an oscillator, ring modulation. The matrix runs per control step. Poly-Mod of the Prophet-5 is a combination of both.
- **R-F3.** The external input reaches the mixer through an optional stereo input bus that is off by default. Its signal passes the filter of every sounding voice, so it is heard only while notes sound.

### 6.2 Original and Free

- **R-F4. Original** sets a complete reference model: its oscillator, filter, envelope and effect modules, its ranges and its control laws. A layer shows only what that instrument has.
- **R-F5. Free** combines modules at will. It is entered automatically when the user swaps a module or unlocks something the model does not have, such as a second oscillator on the Juno-60. There is no switch to understand first.
- **R-F6.** "To original" restores the model's modules with one click. Values that exist in both are kept.
- **R-F7. The stored value of a common control has the same meaning in every module.** Cutoff is stored in hertz, times in seconds, resonance as a percentage of what the module can do. In Original the control uses the scale of the instrument, in Free a uniform scale. Both show the same stored value. When a filter is swapped, the frequency stays and only the character changes, and existing automation keeps its meaning.
- **R-F8.** Swapping a module while notes sound crossfades within 20 ms, without a click. There is no morphing between circuit values, because the steps in between would match no schematic.
- **R-F9.** The CS-80 has two complete signal paths per key. Its Original therefore uses layers A and B together.

### 6.3 Voices, layers and play modes

- **R-F10.** Each layer has its own 16 voices **[M-5]**. Layer modes: *Single* (A only), *Layer* (each note plays A and B), *Split* (notes below the split point play A, the others B).
- **R-F11.** Each layer has a voice limit from 1 to 16, default 16. It serves CPU load and the feel of the original voice counts.
- **R-F12.** Assignment: rotating with stealing of the oldest released voice first, then of the oldest held one; unison with 1 to 16 voices and detune; solo with low, high or last-note priority; chord memory.
- **R-F13.** Portamento per voice, with constant time or constant rate, and glissando in semitones.
- **R-F14.** Arpeggiator: up, down, up and down, random, as played; 1 to 4 octaves; hold; internal tempo, host tempo or MIDI clock.
- **R-F15.** Sequencer: scope is open **[Q-4]**.
- **R-F16.** A hold function and the sustain pedal (CC64) keep notes sounding.

### 6.4 Modulation

**R-F17. Sources per layer:**

| Kind | Sources |
| --- | --- |
| Envelopes | 5 per voice. Envelope 2 drives the VCA unless the user changes that. |
| Ramps | 4 per voice |
| LFOs | 5, each switchable between one per voice and one per layer, plus 1 vibrato LFO. Sine, triangle, saw up and down, square, random, noise. Rate free or tempo-synced, fade-in delay, key reset. |
| Note | Velocity, release velocity, key position, random per note |
| Controllers | Channel aftertouch, polyphonic aftertouch, mod wheel, pitch bend, ribbon, second lever, pedal, two freely assigned CCs |
| Processors | 3 tracking generators, 1 lag, as in the Matrix-12 |

**R-F18.** The matrix has **32 routes per layer**. That equals the Matrix-12, which has 12 permanent and 20 free routes. Every continuous control of the layer is a possible destination, and so is the amount of another route. Several routes to one destination add up.

**R-F19.** Routes with amount zero, and sources without a route, cost no CPU time.

### 6.5 Common controls

**R-F20.** These controls exist in every module that has the function, always at the same place in the interface, and always with these stored ranges. An instrument's own control covers the part of the range that the original covered.

| Block | Controls and stored range |
| --- | --- |
| Oscillator 1, 2, 3 | Octave 32′ to 2′ · semitone ±12 · fine ±100 cents · waveform · pulse width 50 to 99 % · level 0 to 100 % |
| Sub, noise, ring, input | Level 0 to 100 % each |
| High-pass | Frequency 5 Hz to 20 kHz |
| Filter | Cutoff 5 Hz to 40 kHz · resonance 0 to 100 % of the module's maximum · mode · envelope amount ±10 octaves · key follow 0 to 150 % |
| VCA | Level · pan · velocity amount |
| Envelope | Delay 0 to 10 s · attack 0.5 ms to 20 s · decay and release 1 ms to 60 s · sustain 0 to 100 % |
| LFO | Rate 0.02 to 50 Hz or note values · fade-in 0 to 10 s · waveform |
| Effect | Type · rate · depth · mix, and up to four controls of the type |
| Layer | Level · voice limit · unison · portamento · spread · drift · transpose |

If a model sheet shows that an original exceeds a range, the range is widened here before the parameters are frozen (R-D6).

**R-F21.** What only one model has appears in a separate panel called *Specials*, for example Poly-Mod, cross-mod or the CS-80's second filter control.

### 6.6 PS mode

- **R-F22.** 48 keys can sound at the same time **[M-5]**, from shared divider oscillators. Every key has its own filter, envelope and VCA.
- **R-F23.** The PS-3300 has three complete sets, so 48 keys mean **144 filter paths**. Each set has its own waveform, level, filter and resonator settings.
- **R-F24.** Tuning per note: each of the twelve semitones can be detuned separately in each set. The three resonators have their own modulation. The patch panel is shown as such, and its connections are stored with the preset.
- **R-F25.** PS mode uses the whole instance. Layers A and B are not available at the same time.
- **R-F26.** If the load cannot be brought within R-N4, the number of simultaneously sounding keys is limited first. Sound quality is not lowered.
- **R-F27.** The divider oscillator and the Korg-35 filter are also available as modules in normal layers.

### 6.7 MIDI

- **R-F28. Received:** notes 0 to 127 with velocity and release velocity, pitch bend, channel and polyphonic aftertouch, control changes, program change, clock with start, continue and stop. PolySub sends no MIDI.
- **R-F29. Every control and every switch can be assigned to a MIDI CC [M-7].** Right-click, choose "Learn MIDI CC", move the hardware control. The number can also be typed, and the same menu removes the assignment.
- **R-F30.** A list shows all assignments with number, channel, target and range. The range can be limited or inverted. One CC can move several controls.
- **R-F31. The assignment belongs to the controller, not to the sound.** It survives a change of preset. It is also saved in the DAW project. Several sets can be stored under their own names.
- **R-F32.** A CC on cutoff works with every filter. If the current module lacks the target, the assignment rests until the target is back.
- **R-F33.** An assignment acts on the layer in which it was learned, or optionally on the layer shown.
- **R-F34.** If hardware and screen differ, the control either jumps or waits until the hardware reaches its value (setting, default: wait). Steps are smoothed.
- **R-F35. Defaults**, all changeable except the last row:

| CC | Target | CC | Target |
| --- | --- | --- | --- |
| 1 | Mod wheel (source) | 73, 75, 76, 72 | Amp envelope A, D, S, R |
| 2, 4 | Assignable CC 1, pedal | 102, 103, 104, 105 | Filter envelope A, D, S, R |
| 5, 65 | Portamento time, on/off | 3, 9 | LFO 1 rate, fade-in |
| 7, 8, 10 | Volume, layer balance, pan | 27, 29, 70 | High-pass, filter envelope amount, key follow |
| 74, 71 | Cutoff, resonance | **64, 120 to 127** | **Sustain, channel mode: fixed** |

The numbers follow VSX-8 where both have the control.

## 7. Interface

### 7.1 Principle

**R-U1. The interface shows only what the current sound uses, and every control keeps its place [M-6].** The clickable draft is the basis: [draft](https://claude.ai/artifact/9A5269S3dB1BGPU6fKx8dM) (private link). Its content is described here completely, so that the spec does not depend on it. The draft is in German; the interface language is open **[Q-5]**.

### 7.2 Three views

| View | For | Shows |
| --- | --- | --- |
| **Play** | Finding and adapting a sound | Search by name and category, the preset list, eight large controls, on-screen keyboard with the performance strip |
| **Sound** | Building a sound | The signal path from left to right: oscillators, mixer, filter, VCA, effects. Below it the modulation bar. |
| **Matrix** | Checking all connections | One line per route: source, destination, amount |

- **R-U2.** A preset player never has to leave *Play*.
- **R-U3.** The header is the same in all views: name, view buttons, preset with previous and next, Original or Free with "To original", layer A or B, undo and redo, compare, settings.
- **R-U4.** The eight large controls have everyday names: brightness (cutoff), bite (resonance), attack and fade-out (amp envelope), filter punch (envelope amount), beating (detune), drift, effect. A preset may assign them differently.
- **R-U5.** The performance strip holds split, layer, unison, portamento, arpeggiator, hold and chord memory.

### 7.3 Six rules

1. **R-U6. Common controls never move.** Cutoff, resonance, envelope amount and key follow are at the same place for every filter. Their values survive a swap.
2. **R-U7. Special things have their own panel.** Only the *Specials* panel changes when a module is swapped.
3. **R-U8. Modules are chosen by sound, not by chip.** The chooser shows all modules at once, each with one sentence about its character. Circuit and quality tier are in small print below.
4. **R-U9. Modulation stays visible.** All sources sit in a fixed bar, each with its own colour and its number of targets. Dots on a control show what moves it. A ring shows how far the selected source moves it.
5. **R-U10. Assigning happens on the control.** Select a source, press "Assign", drag on the target. The matrix is for checking and is never the only way.
6. **R-U11. What is missing is explained.** If the original has only one oscillator, the interface says so and offers a button to unlock the second.

### 7.4 Details

- **R-U12.** The bar shows two envelopes and two LFOs at first. More appear when they are added or when the model brings them.
- **R-U13.** Hovering shows value and unit, in Original also the scale of the instrument. Double-click resets, Shift is fine adjustment, right-click opens the MIDI menu. A value can be typed.
- **R-U14.** A search finds controls. Typing "sync" highlights the control, or says which modules have it.
- **R-U15.** Undo and redo cover at least 50 steps. Compare switches between two versions of the current sound.
- **R-U16. Every control is reachable by computer keyboard [M-7]**, in visual order, with a visible focus. Every control has an accessible name. Text has a contrast of at least 4.5:1.
- **R-U17.** The computer keyboard can play notes. This is on in the standalone and off in the plugin by default.
- **R-U18.** The layout is 1280 × 800 and scales steplessly from 50 to 200 %. The window size is remembered.
- **R-U19.** In PS mode the three views remain. Tuning per note, resonators and patch panel are under *Specials* and open a larger area.

### 7.5 Names of the models

**R-U20.** Trademarks do not appear in the interface, the plugin metadata or the preset names. The draft uses place and year: Osaka 81 (Jupiter-8), Osaka 82 (Juno-60), San José 78 (Prophet-5), Los Angeles 80 (OB-Xa), Los Angeles 85 (Matrix-12), Hamamatsu 77 (CS-80), Buffalo 82 (Memorymoog), Tokyo 81 (Polysix), Tokyo 77 (PS-3300). Confirmation is open **[Q-3]**.

### 7.6 Prepared for later

Exchangeable colour schemes and control styles are not part of 1.0 **[M-8]**. Two things are prepared now because they cost almost nothing:

- **R-U21.** Colours, fonts and spacing are defined in one place and not in the individual controls.
- **R-U22.** Every control separates behaviour from appearance.

Rules for everything decorative, now and later:

- **R-U23.** Nothing decorative runs on the audio thread or changes the sound. Only what changes is drawn, at most 30 times per second, and nothing is drawn while the window is closed. Animations can be switched off.

## 8. Presets, state and compatibility

### 8.1 What is stored where

| Item | Preset | DAW project | User settings |
| --- | --- | --- | --- |
| Both layers, modules with version, matrix, effects, play modes, PS mode | yes | yes | |
| Assignment of the eight large controls | yes | yes | |
| Master volume, master tune | | yes | standalone |
| MIDI CC assignment | | yes | yes |
| Oversampling, multi-core switch | | yes | default |
| Window size, animations, later: colour scheme | | | yes |

### 8.2 Presets and files

- **R-D1.** Presets are single files with the extension `.polysub`, in JSON, in a folder of the user. Banks are `.polysubbank`. The number of user presets is not limited.
- **R-D2.** PolySub ships its own factory presets: at least 16 for each of the nine models and at least 48 in Free, so at least 192. No original factory patches are shipped.
- **R-D3.** Every preset has a name, a category, tags and an author.
- **R-D4.** Reading a damaged or foreign file changes nothing and shows a message.

### 8.3 Compatibility

After the first public release, hosts have stored parameter values in projects. The template's [FIXED_DECISIONS.md](docs/FIXED_DECISIONS.md) applies in full. In addition:

- **R-D5. Lists with reserve.** The choice lists for oscillator, filter, envelope and effect modules have 64 fixed places from the start. Otherwise a new filter type would shift every stored automation.
- **R-D6. Fixed parameter list.** Before the first public release, `docs/PARAMETERS.md` lists every host parameter with ID, range, scale and default. It contains the parameters of **all** stages, also of those not built yet, and 16 reserve parameters per layer.
- **R-D7. Versioned modules.** A preset stores the module and its version. If a circuit value is improved later, that becomes a new version. Old presets and projects keep the old one unless the user updates them.
- **R-D8.** State is saved with the template's versioned state (`tmpl::saveVersionedState`). Every migration has a test with a real old state.
- **R-D9.** Bus layout from the start: stereo out, plus the optional external input, which is off by default.

## 9. Architecture

- **R-T1.** `polysub_core` is a C++20 library without JUCE. The plugin, the standalone, the tests and later the web version use the same core. VTX-3 is the pattern for embedding such a core in the template.
- **R-T2.** From the template and AudioPluginsCore v2.0.0 come the build, CI, JUCE 9.0.7, Catch2, pluginval, the aliasing measurement and the state versioning.
- **R-T3.** The interface is written in Svelte and TypeScript and runs in a WebView, as in VSX-8. It talks to the core only through lock-free queues.
- **R-T4.** The shared kernels live in this repository. VSX-8, VJN6 and VTX-3 stay unchanged and serve as comparison.
- **R-T5.** The rules of [REALTIME_RULES.md](docs/REALTIME_RULES.md) apply: no allocation, no locks, no I/O, no waiting on the audio thread. A test checks this.

**These must be in the structure from the first kernel on, because they can hardly be added later:**

- **R-T6. One source, three versions.** Every kernel is written once and compiled for one, four and eight voices. The single version in double precision is the reference against which the fast ones are measured.
- **R-T7. Memory in groups.** The same value of four or eight voices lies side by side.
- **R-T8. Voices are packed densely.** Sounding voices move into as few groups as possible.
- **R-T9. Single precision in the filter, exact phase in the oscillator.** Oscillator phase uses double precision or at least 32 fractional bits.
- **R-T10. Only what sounds is computed.** Free voices, silent oscillators, switched-off effects and unused modulation cost nothing.
- **R-T11. Kernel choice per block.** Every combination runs through a precompiled loop without branches at sample rate.
- **R-T12. Fixed control step of 32 samples.** The result does not depend on the host's block size.
- **R-T13. Coefficients are recomputed only when something moves.**
- **R-T14. Own math functions** for exponential, tangent and saturation, for all group sizes. No `fast-math`, so that a sound does not depend on platform and compiler version.
- **R-T15. AVX2 is chosen at runtime.** The plugin contains the versions for four and eight voices and picks at start. It runs on processors without AVX2 too. Apple processors use groups of four.
- **R-T16. Groups are independent of each other.** They are mixed only at the end, so that a multi-core switch can be added without a rebuild.

**R-T17. Multi-core** is an optional switch, off by default. It is meant for full load, PS mode and the standalone. The result is identical with and without it. The budget of §10.1 must hold on one core. On macOS as AU it uses Apple's audio workgroups. For VST3, Steinberg stated in 2023 that no such interface is planned; this is checked again before the switch is built.

**R-T18. WebAssembly.** The core and its tests also run as WebAssembly from stage 1 on, so that the later web version **[M-10]** needs no rebuild of the core.

**R-T19. Oversampling** is 2× by default and 4× as an option. The latency is reported to the host.

## 10. Non-functional requirements

### 10.1 CPU budget

Measured on the Core i7-4770 at 48 kHz with 2× oversampling, one instance, one core, as a share of real time:

| ID | Case | At most |
| --- | --- | --- |
| **R-N1** | 8 voices in one layer, sound otherwise as at full load | **8 %** **[M-9]** |
| **R-N2** | Full load, 32 sounding voices | **30 %** **[M-9]** |
| **R-N3** | No note sounding | 1 % |
| **R-N4** | PS mode, 48 keys, three sets | 60 % |

**Full load** is the most expensive sound that can be set:

- all 32 voices sound at the same time, in both layers
- all oscillators run, with sync, cross-mod and noise
- the most expensive pair of oscillator and filter module, with high resonance and filter FM
- all envelopes, LFOs and matrix routes are in use
- the most expensive effect runs in both layers

The benchmark finds the most expensive pair itself by measuring all pairs. 4× oversampling is measured and reported separately.

**This is demanding.** VSX-8 needs 14.2 % for 8 voices on that computer, after optimisation. Extrapolated, 32 such voices would need 57 %, and that does not include a third oscillator, effects or the matrix. In a preliminary test with 32 simplified filters, groups of four were 2.2 times as fast as today's code and groups of eight 3.6 times. The whole synth will gain less than that. Stage 1 therefore tests the 8 % early.

R-N4 is a proposal from a rough estimate: about 1 % per filter path in today's code gives 144 %, and the two factors above bring that to between 40 and 65 %. Stage 5 confirms or corrects it **[T-6]**.

- **R-N5.** Every kernel has its own benchmark with a fixed limit in CI, and so has the whole synth. CI machines differ from the i7-4770, so the CI limit is set relative to a calibration kernel measured in the same run. The absolute numbers of R-N1 to R-N4 are measured on the i7-4770 at the end of every stage.
- **R-N6.** If the budget is missed, these measures follow in this order: oversampling only in filter, sync and cross-mod; 2× while playing and 4× for export; a shorter list of combinations that may run at full voice count. A higher budget needs Marco's decision.

### 10.2 Sound quality limits

- **R-N7. Aliasing.** The template's limit of −90 dB relative to the fundamental applies to oscillators without sync, cross-mod and FM. VSX-8's band-limiting reaches about −78 dB at note 96 under its own test conditions, so a better method is probably needed. Sync, cross-mod and filter FM get their own limits **[T-3]**.
- **R-N8. Precision.** The fast versions differ from the reference version by at most −90 dB for cutoff frequencies from 100 Hz and at most −70 dB at 20 Hz. The preliminary test measured −105 and −75 dB.
- **R-N9. Stability.** No combination of modules and settings produces invalid numbers, runaway levels or a hanging note, at 44.1 to 192 kHz.
- **R-N10. Same sound everywhere.** For the same processor path, Windows, macOS and Linux render identically. Different paths stay within R-N8.

### 10.3 Platforms

| | Windows 10 22H2 and 11, x64 | macOS 13 and later, universal | Linux x64 (Ubuntu 24.04) |
| --- | --- | --- | --- |
| VST3 | yes | yes | yes |
| AU | | yes | |
| Standalone | yes | yes | yes |
| LV2 | | | yes, comes with the template |

CLAP stays off, as in the template. Windows needs WebView2, Linux webkit2gtk-4.1. If the WebView is missing, the plugin still plays and shows a message instead of the interface.

### 10.4 Identity

Proposed as in the earlier plugins, to be confirmed before the first public release **[Q-6]**: manufacturer Marco Funk, manufacturer code `Mfnk`, plugin code `Plsb`, bundle ID `com.marcofunk.PolySub`, product name `PolySub`. A trademark check of the name is still to be done before publication; a quick web search found no synth or plugin called PolySub.

### 10.5 Licences and sources

- **R-N11.** This repository is public. It contains numbers and page references from service manuals, but no scans, drawings, text passages or firmware.
- **R-N12.** No code, tables or presets from other emulations. Open-source projects may serve as a source of numbers if this is stated.
- **R-N13.** `docs/LICENSES.md` lists every shipped component. The licence of PolySub itself is open **[Q-2]**.

## 11. Web version

It is not part of 1.0 and comes after stage 3 **[M-10]**. In the three earlier plugins the web code made up 4 to 8 % of the total, and the CPU load in the browser was about 6 to 10 % higher. The difficulty is the voice count, because groups of eight and several threads are not readily available there. The web version may therefore have fewer voices. Until then only R-T18 applies.

## 12. Out of scope for 1.0

- The web version, and exchangeable colour schemes and control styles (both later)
- MPE, MIDI output, more than two parts at the same time
- Sampling, wavetables, FM or additive synthesis
- Recreations of the original front panels
- Reading or writing the memory formats of the originals
- iOS, AAX, CLAP
- Reproducing memory cards, tape interfaces, CV/gate and DCB (Appendix A)
- Installers and code signing are prepared for the release but are not part of the synth's acceptance

## 13. Acceptance criteria

Every criterion is an automated test whose name contains its ID, unless "by hand" is stated. A criterion that did not run is never reported as passed.

### 13.1 Per stage

Every stage ends with a playable plugin. It is passed only when its criteria **and all earlier ones** hold.

| ID | Stage | Passed when |
| --- | --- | --- |
| **AC-S1** | 1 Proof | The shared core matches VSX-8 and VJN6 (AC-E1 to AC-E3), and 8 voices stay within R-N1 in the Jupiter-8 and Juno-60 configurations. |
| **AC-S2** | 2 Curtis and Oberheim | Prophet-5 and OB-Xa meet their model sheets. Every combination of the modules built so far is stable and within the aliasing limits. |
| **AC-S3** | 3 Modulation | The Matrix-12 meets its model sheet. Full load, with everything built so far, stays within R-N2. The interface test AC-U1 is passed with the real interface. |
| **AC-S4** | 4 Character | CS-80, Memorymoog and Polysix meet their model sheets. R-N2 still holds. |
| **AC-S5** | 5 PS mode | 48 keys in three sets sound for 10 minutes without a dropout on the i7-4770, within R-N4. The PS-3300 meets its model sheet. |
| **AC-S6** | 6 Breadth | Every row of Appendix A is covered as stated or dropped with Marco's consent. All goals of §1.1 are met. |

### 13.2 Sound

| ID | Criterion |
| --- | --- |
| **AC-E1** | **Filter against VSX-8 and VJN6.** Same input, cutoff and resonance, at 24 settings from 50 Hz to 10 kHz and resonance 0, 50, 90 and 100 %: magnitude response within ±0.5 dB down to 60 dB below its maximum, resonance peak within ±5 cents and ±0.5 dB. VJN6's self-oscillation within ±5 cents. The Jupiter-8 set does not self-oscillate. |
| **AC-E2** | **Oscillators and envelopes against VSX-8 and VJN6.** Pitch within ±0.5 cent, harmonics within ±0.5 dB down to −60 dB, envelope times within ±2 %, modulation depths within ±1 %. |
| **AC-E3** | **Whole voice against VSX-8 and VJN6.** Eight patches each, including high resonance, sync and cross-mod, without spread, noise and effects: third-octave levels within ±1 dB in every 100 ms window above −60 dB. In addition, by hand: Marco compares the renders by ear and accepts them. |
| **AC-E4** | **Model sheets.** For every reference model, all numbers of its approved model sheet are met within the tolerances stated there. |
| **AC-E5** | **Fast against exact.** Groups of four and eight match the reference version within R-N8, for every kernel. |
| **AC-E6** | **Combinations.** All pairs of oscillator and filter kernels with all parameter sets, at minimum, medium and maximum resonance, drive and modulation, at 44.1, 48, 96 and 192 kHz: R-N9 holds. |
| **AC-E7** | **Levels.** With every pair at default settings, one voice differs by at most ±6 dB in loudness from the Jupiter-8 pair. |
| **AC-E8** | **Swapping.** Swapping modules during a held note produces no step larger than those of the steady signal. The stored cutoff in hertz stays the same. |
| **AC-E9** | **Aliasing** within R-N7. |
| **AC-E10** | **Block sizes.** Output is identical for host block sizes of 1, 7, 64, 513 and 4096 samples. |
| **AC-E11** | **Real-time rules.** No allocation and no lock on the audio thread during 60 s of notes, parameter changes, module swaps and preset changes. |

### 13.3 Load

| ID | Criterion |
| --- | --- |
| **AC-N1** | R-N1 to R-N4, measured on the i7-4770, median of five runs of 10 s each. By hand at the end of each stage. |
| **AC-N2** | CI limits of R-N5 hold for every kernel and for the whole synth. |
| **AC-N3** | With the window open and all displays moving, the audio load rises by at most 1 percentage point. |

### 13.4 Functions, MIDI, state

| ID | Criterion |
| --- | --- |
| **AC-F1** | Every row of Appendix A marked *Full* or *Reduced* names at least one test, and that test passes. |
| **AC-F2** | Layer, split, unison, solo, chord memory, portamento, glissando and arpeggiator behave as in §6.3, with sample-accurate note starts. |
| **AC-F3** | All 32 routes work at the same time, including the modulation of route amounts. Zero amount equals no route, bit by bit. |
| **AC-F4** | CC learn, typed assignment, range, inversion, several targets, waiting mode, resting assignment and preset change behave as in R-F29 to R-F35. |
| **AC-F5** | Save and load restores the identical state. States of all earlier public versions load and render as before (R-D7). |
| **AC-F6** | The parameter list of the build equals `docs/PARAMETERS.md`. |
| **AC-F7** | pluginval at strictness 10 for VST3 and LV2, auval and pluginval for AU. |
| **AC-F8** | Damaged, truncated and foreign preset files change nothing and produce a message. |

### 13.5 Interface

| ID | Criterion |
| --- | --- |
| **AC-U1** | **By hand.** Three to five people who do not know PolySub get four tasks without explanation: find a bass and make it darker, swap the filter, put an LFO on the pulse width, return to the original. Wherever two of them get stuck, the design is changed. First with the clickable draft, then again with the real interface. |
| **AC-U2** | Common controls have the same position for every module. |
| **AC-U3** | Every control is reachable and usable by keyboard and has an accessible name. Contrast is at least 4.5:1. |
| **AC-U4** | A change from the host, MIDI or a preset is visible within 100 ms. |
| **AC-U5** | No trademark from R-U20 occurs in the interface, metadata or presets. |

### 13.6 From goal to test

| Goal | Criteria |
| --- | --- |
| G-1 Covers the list | AC-F1, AC-F2, AC-F3, AC-S6 |
| G-2 Sounds like its references | AC-E1 to AC-E5 |
| G-3 Everything combines | AC-E6 to AC-E9 |
| G-4 Light on the host | AC-N1 to AC-N3, AC-S5 |
| G-5 Usable | AC-U1 to AC-U4, AC-F4 |
| G-6 Projects keep working | AC-F5, AC-F6, AC-F8, AC-E10 |
| G-7 Runs where it should | AC-F7, AC-E11, AC-U5 |

## 14. Risks

| Risk | Consequence | Answer |
| --- | --- | --- |
| The shared core does not match both VSX-8 and VJN6 | The whole approach is in question | Tested first, in stage 1. If it fails, we decide before anything else is built. |
| The 30 % at full load are not reached | Fewer voices or a higher budget | Structure of R-T6 to R-T16 from the start, measured at every stage, order of measures in R-N6 |
| No instrument for comparison | A model can follow its documents and still sound different | Provenance for every value, D values listed, published measurements can replace them later. The quality tier states the claim honestly. |
| Matrix-12 envelopes are software | Curves are not in the schematic | Look for firmware analyses and published measurements in stage 3. Otherwise D values within the ranges of the manual. |
| OB-Xa: 13 resistors without value | Affected parts of the voice are uncertain | 100 kΩ after the OB-8 plan, marked D |
| The number of combinations explodes | Errors in rare combinations | All kernel pairs are tested automatically (AC-E6), not every preset combination |
| The parameter list is frozen too early | Later stages lack parameters | List for all stages plus reserve (R-D6), model sheets of the later models are drafted before the freeze |
| Trademarks | Trouble at publication | R-U20, check of the name before release |

## 15. Values fixed by measurement

| ID | Value | Fixed | How |
| --- | --- | --- | --- |
| **T-1** | Tolerances of AC-E1 to AC-E3 | Start of stage 1, before the comparison runs | VSX-8 is compared with itself at 2× and 4× oversampling, and VJN6 likewise. If that alone exceeds a tolerance, the tolerance is adjusted once and Marco is told. |
| **T-2** | Most expensive module pair | Every stage | Benchmark over all pairs |
| **T-3** | Aliasing limits for sync, cross-mod and filter FM | End of stage 1 and 2 | Measured with 2× and 4×, judged by ear, recorded with the reason in `DECISIONS.md` |
| **T-4** | CI limits per kernel | With each kernel | Measured value plus 15 % |
| **T-5** | Default amounts of spread and drift per model | With each model | Tolerances in the documents, otherwise by ear |
| **T-6** | Budget of PS mode (R-N4) | Early in stage 5 | Prototype with 144 filter paths |

## 16. Open questions for Marco

Approving the spec without comment accepts the recommendations.

| ID | Question | Recommendation | Needed by |
| --- | --- | --- | --- |
| **Q-1** | After which stage is the first public release? From then on, parameters and state are frozen. | After stage 3, as version 0.x. The modulation is then complete, and the parameter list no longer rests on guesses. 1.0 follows after stage 6. | End of stage 2 |
| **Q-2** | Which licence? The template leaves this open on purpose. The MIT file in this repository comes from the template. | As in VSX-8: own code under MIT, JUCE under the free Starter licence. It only applies below JUCE's revenue limit, so it must be checked before selling anything. | First public release |
| **Q-3** | Do the model names by place and year stay? | Yes. They are recognisable and avoid trademarks. | First public release |
| **Q-4** | How much sequencer? 16 synths on the list have one, up to 8 tracks. | One polyphonic track with up to 128 steps, in stage 6. A DAW does multi-track better. | Parameter freeze |
| **Q-5** | Interface in English or German? | English, as in VSX-8, VJN6 and VTX-3. | Start of the interface in stage 1 |
| **Q-6** | Do the codes and IDs of §10.4 fit? | Yes, same manufacturer as the earlier plugins. | First public release |

---

## Appendix A: Coverage of the feature list

The function list combines all 66 synths. A function is on it as soon as one synth has it, and numbers are the highest value found on any synth. **These numbers are not targets.** "Synths" says how many of the 66 have the function according to the sources; for many functions the sources are incomplete, so the true number may be higher.

*Full*: implemented as listed. *Reduced*: present, with less than the maximum. *Replaced*: the purpose is met in another way. *Dropped*: not implemented. The stage says when it arrives.

| Function | Highest or type | Synths | PolySub | Stage |
| --- | --- | --- | --- | --- |
| **Voices** | | | | |
| Voices | 144 | 66 | Reduced: 16 per layer, 32 sounding **[M-5]**. In PS mode 48 keys with 144 filter paths. | 1, 2, 5 |
| Multitimbral parts | 12 | 48 | Reduced: 2 layers. More parts are separate plugin instances. | 2 |
| **Oscillators** | | | | |
| VCO | yes | 43 | Full. 39 with a VCO per voice, 4 with dividers. | 1, 5 |
| DCO | yes | 23 | Full | 1 |
| Oscillators per voice | 3 | 66 | Full | 4 |
| Sub-oscillator | yes | 15 | Full | 1 |
| **Waveforms** | | | | |
| Saw | yes | 64 | Full | 1 |
| Pulse / square | yes | 64 | Full | 1 |
| Triangle | yes | 31 | Full | 1 |
| Sine | yes | 5 | Full. In stage 1 as in VSX-8, in stage 4 as in the CS-80. | 1, 4 |
| Noise | yes | 58 | Full | 1 |
| Pulse-width modulation | yes | 58 | Full | 1 |
| **Oscillator modulation** | | | | |
| Oscillator sync | yes | 33 | Full | 1 |
| Cross-mod / oscillator FM | yes | 24 | Full: exponential in stage 1, linear in stage 3 | 1, 3 |
| Ring modulation | yes | 11 | Full | 4 |
| Filter FM | yes | 11 | Full | 2 |
| **Filters** | | | | |
| Low-pass 6 dB | resonant | 2 | Full | 3 |
| Low-pass 12 dB | resonant | 16 | Full | 1, 2 |
| Low-pass 18 dB | resonant | 2 | Full | 3 |
| Low-pass 24 dB | resonant | 51 | Full | 1 |
| Low-pass, slope not found | open | 5 | Full, through the slopes above. The PS-3300 is settled by its model sheet. | 5, 6 |
| High-pass 6 dB | resonant | 3 | Full: non-resonant in stage 1, resonant in stage 3 | 1, 3 |
| High-pass 12 dB | resonant | 10 | Full | 2 |
| High-pass 18 dB | resonant | 2 | Full | 3 |
| High-pass 24 dB | non-resonant | 2 | Full | 6 |
| High-pass, slope not found | open | 19 | Full, through the slopes above | 6 |
| Band-pass 6 dB | resonant | 1 | Full | 6 |
| Band-pass 12 dB | resonant | 9 | Full | 2 |
| Band-pass 24 dB | resonant | 2 | Full | 3 |
| Band-pass, slope not found | open | 2 | Full, through the slopes above | 6 |
| Notch | resonant | 4 | Full | 2 |
| Phase shift | resonant | 2 | Full | 3 |
| **Envelopes** | | | | |
| Envelopes per voice | 5 | 66 | Full | 3 |
| ADSR | 4 | 50 | Full | 1 |
| ADS | 3 | 4 | Full | 5 |
| ADR | 2 | 2 | Full | 6 |
| DADR | 2 | 1 | Full | 6 |
| DAR | 1 | 2 | Full | 5 |
| DADSR | 5 | 3 | Full | 3 |
| Multi-stage | 2 | 6 | Full | 6 |
| Filter EG with start level | 2 | 4 | Full | 4 |
| Ramp / decay generator | 4 | 4 | Full | 3 |
| Dedicated pitch envelope | yes | 4 | Full, as one of the five envelopes routed to pitch | 3 |
| **LFO** | | | | |
| LFOs | 6 | 66 | Full: 5 plus vibrato per layer | 3 |
| LFO sine | yes | 23 | Full | 1 |
| LFO triangle | yes | 38 | Full | 1 |
| LFO saw / ramp | yes | 32 | Full | 1 |
| LFO square / pulse | yes | 45 | Full | 1 |
| LFO random / sample & hold | yes | 27 | Full | 1 |
| LFO noise | yes | 6 | Full | 4 |
| Extra vibrato LFO | yes | 4 | Full | 3 |
| **Modulation** | | | | |
| Modulation matrix | yes | 5 | Full, 32 routes per layer | 3 |
| Patch panel | yes | 3 | Full in PS mode. In normal layers the matrix does this. | 5 |
| External audio input | yes | 3 | Full | 6 |
| **Keyboard and controllers** | | | | |
| Keys | 122 | 58 | Replaced: notes 0 to 127 by MIDI, plus on-screen keyboard | 1 |
| Velocity | yes | 32 | Full | 1 |
| Release velocity | yes | 3 | Full | 3 |
| Aftertouch | yes | 24 | Full | 3 |
| Polyphonic aftertouch | yes | 2 | Full | 4 |
| Ribbon controller | yes | 5 | Full, on screen and by CC | 4 |
| Joystick | yes | 3 | Full, as pitch bend and second lever, on screen and by CC | 3 |
| Tuning per note | yes | 2 | Full, in PS mode | 5 |
| **Play modes** | | | | |
| Split | yes | 30 | Full | 2 |
| Layer | yes | 25 | Full | 2 |
| Unison | yes | 32 | Full | 2 |
| Chord memory | yes | 13 | Full | 4 |
| Portamento | yes | 28 | Full | 2 |
| Polyphonic portamento | yes | 6 | Full | 2 |
| Glissando | yes | 5 | Full | 6 |
| **Arpeggiator and sequencer** | | | | |
| Arpeggiator | yes | 16 | Full | 4 |
| Arpeggiator random mode | yes | 4 | Full | 4 |
| Arpeggiator hold | yes | 9 | Full | 4 |
| Sequencer | yes | 16 | Full, if **[Q-4]** is answered as recommended | 6 |
| Sequencer tracks | 8 | 11 | Reduced: 1 track **[Q-4]** | 6 |
| Sequencer notes | 10200 | 10 | Reduced: 128 steps with up to 16 notes each **[Q-4]** | 6 |
| Sequencer steps | 128 | 1 | Full **[Q-4]** | 6 |
| **Effects** | | | | |
| Chorus | yes | 21 | Full | 2 |
| Ensemble | yes | 5 | Full | 4 |
| Phaser | yes | 1 | Full | 4 |
| Flanger | yes | 1 | Full | 6 |
| Tremolo | yes | 2 | Full | 6 |
| Equalizer | yes | 2 | Full | 6 |
| Fixed resonator bank | yes | 3 | Full | 5 |
| **Memory** | | | | |
| Factory presets | 800 | 22 | Reduced: at least 192, all newly made | 3 to 6 |
| User memories | 200 | 53 | Full: not limited | 2 |
| Card or cartridge | yes | 8 | Replaced by preset and bank files | 2 |
| **Interfaces** | | | | |
| MIDI | yes | 41 | Full, receive only | 1 |
| CV/gate | yes | 20 | Dropped: a hardware connection without meaning in a plugin. The host or a MIDI interface does this. | none |
| Roland DCB | yes | 2 | Dropped, for the same reason. MIDI replaced it. | none |

## Appendix B: Service documents of the reference models

All seven voice schematics were checked and are legible. The files are in the project's own storage and, for copyright reasons, not in this repository (R-N11).

| Model | Documents | Where to find the voice |
| --- | --- | --- |
| Jupiter-8 | [VSX-8](https://github.com/wiz4rd-de/VSX-8) `SPEC.md` at `8d365f9` | §7.1 there |
| Juno-60 | [VJN6](https://github.com/wiz4rd-de/VJN6) `SPEC.md` at `4e50acd` | §7.1 there, 60 mode |
| Prophet-5 Rev 3 | [Service manual TM1000D.2](https://archive.org/details/synthmanual-prophet-5-service-manual), Oct 1981 | Oscillator CEM3340 p. 2-8; filter CEM3320, envelope CEM3310, VCA CA3280 p. 2-9; schematic of voice 1 p. 3-17 (PDF 50); calibration from 4-10, filter from 4-14; parts section 5. **Not** TM1000C, which describes the older version with SSM chips. |
| OB-Xa | [Service notes, 3rd edition](https://archive.org/details/synthmanual-oberheim-ob-xa-service-notes-3rd-ed); [engineering change orders](https://archive.org/details/JL11382); [OB-8 manual](https://archive.org/details/oberheim_OB-8_SERVICE_MANUAL) for the asterisk | Voice card PDF 44, assembly PDF 56; calibration printed pages 13 to 18 (PDF +2). Without value: R16, R17, R35, R36, R86, R87, R88, R90, R92, R95, R98, R99, R107. ECO 145 allows a factory-selected resistor for the resonance of the 12 dB filter. |
| Matrix-12 | [Matrix-12 service manual](https://archive.org/details/oberheim_MATRIX-12_SERVICE_MANUAL); [Xpander service manual](https://archive.org/stream/oberheim_Oberheim_Xpander_Service_Manual/Oberheim_Xpander_Service_Manual_djvu.txt) | Matrix-12: voice board PDF 2 to 5. Xpander: CEM3374 and CEM3372 pp. 22 to 24, 15 filter modes pp. 25 to 27, calibration from p. 32, voice pp. 55 and 56, parts pp. 65 to 67. RX51 at the VCA is 10 kΩ in the Matrix-12 and 18 kΩ in the Xpander. |
| CS-80 | [Service manual](https://www.therogoffs.com/cs80/manuals/CS80_Service_Manual/index.html); [adjustment](https://www.therogoffs.com/cs80/CS80%20Adjustment%20Procedures%20and%20updates.PDF); [parts list](https://www.therogoffs.com/cs80/cs80_parts_list.pdf); [CS-60 service notes](https://archive.org/details/synthmanual-cs-60-service-notes) | Voice p. 41, chips pp. 42 and 52, tuning p. 43. VCO IG00153, waveshaper IG00158, high-pass and low-pass IG00156, VCA IG00151, filter envelope IG00152, VCA envelope IG00159. Filter Q 0.5 to 5, attack 1 ms to 1 s. |
| Memorymoog | [Service manual](https://archive.org/details/moog_Moog_Memorymoog_Service_Manual); [schematics](https://www.synthxl.com/moog-memorymoog/) | Voice sheet 1, envelopes (CEM3310) sheet 3; text pp. 18, 19, 22 to 24, 27; calibration pp. 43 to 47; parts pp. 53, 54, 58; correction to the DMUX board p. 48. Resistor values are only in the schematic. |
| Polysix | [Service manual](https://archive.org/details/korg_POLYSIX_SERVICE_MANUAL) | PDF pages: voices 6 (old production) and 7 (new), control 8, effects 9, calibration 20 to 24, parts 25 to 27. SSM2044, SSM2056. Self-oscillation is calibrated to 523 Hz. |
| PS-3300 | [PS-3100 schematics](https://archive.org/details/synthmanual-korg-ps-3100-schematics), shared with the PS-3300; [PS-3200 service notes](https://archive.org/details/synthmanual-korg-ps-3200-service-notes); [Stinchcombe's study of the Korg 35](https://www.timstinchcombe.co.uk/synth/MS20_study.pdf) | Schematic PDF pages: resonators 2, modulation and noise 8, oscillators 11 and 12, filter, envelope and VCA 14. Calibration in the PS-3200 notes pp. 1 to 9, filter p. 5. |

## Appendix C: The 66 synths by filter family

The assignment comes from chip lists and circuit analyses. It is checked against the schematic before a synth gets a module of the *Derived* tier. Bold: reference model.

| Family | Synths | Number | Kernel |
| --- | --- | --- | --- |
| Roland IR3109, IR3R05 | Jupiter-4, **Jupiter-8**, MKS-80, Juno-6, **Juno-60**, Juno-106, JX-3P, MKS-30, Alpha Juno-1, Alpha Juno-2, MKS-50, JX-8P, JX-10, MKS-70 | 14 | Four-stage |
| Curtis CEM3320 | **Prophet-5** (Rev 3), Prophet-10, OB-SX, **OB-Xa**, OB-8, Synthex | 6 | Four-stage; OB-Xa at 12 dB state-variable |
| Later Curtis chips (CEM3328, 3372, 3394, 3396) | AX80, AX60, Prophet-600, Prophet-T8, Six-Trak, MAX, MultiTrak, Split-8, Chroma Polaris, Xpander, **Matrix-12**, Matrix-6, Matrix-1000, EK-22, MS6, Bit One, Bit 99 | 17 | Four-stage; Xpander and Matrix-12 mix the stage outputs |
| SSM2044 | **Polysix**, Trident, SX-210, SX-240, Opera 6, DK600, Voyetra Eight, Banana | 8 | Four-stage |
| Moog transistor ladder | **Memorymoog** | 1 | Four-stage, other saturation |
| State-variable, 12 dB | Four Voice, Eight Voice, OB-X, Jupiter-6, Chroma, CS-50, CS-60, **CS-80** | 8 | State-variable |
| Korg 35 | PS-3100, PS-3200, **PS-3300** | 3 | Sallen-Key |
| Not settled | Tiracon 6V, AX73, VX600, Poly-61, Polykobol II, SX-400, Polymoog, GX-1, CS-70M | 9 | Tier *Function* until the circuit is known |

Later findings on uncertain cases: AX73 probably CEM3394 and VX600 probably CEM3378, each from chip lists. Bit One had SSM2044 early and CEM3328 later. Prophet-5 before Rev 3 had SSM2040 and is not modelled.
