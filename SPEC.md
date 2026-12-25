# PolySub — Product Spec

**"The One!"** One software synthesizer that holds the features of nine classic polyphonic analog synthesizers, with freely combinable oscillator, filter and envelope styles.

Status: draft for the owner's approval. No plugin code exists yet. Building starts only after approval.

**How to read the source tags.** Every number in this spec carries one of these tags, so that nobody takes a design choice for a fact from a manual:

| Tag | Meaning |
| --- | --- |
| OM | Owner's manual of the reference synth, in `/mnt/project-files/manuals/` or `/mnt/project-files/memorymoog/` (page numbers in Appendix D) |
| SM | Service manual or service notes of the reference synth, same folders |
| LIT | Well-known fact about the hardware that was not confirmed in the project's manuals. Treat as uncertain |
| D | Decision made in this spec. The goal is to catch the gist of the reference, not to copy it |
| P | Proposal that the owner has not confirmed yet. It is built as written unless the owner changes it before the build starts |

**Assumptions the owner should check before approving.** They are built as written.

1. The user interface is built natively with JUCE, not as a web view (confirmed by the owner). Reason: the template (`add_template_plugin` in AudioPluginsCore 2.0.0) compiles with `JUCE_WEB_BROWSER=0`, and a native UI is the lightest on the host. The sound engine is a separate C++ library without JUCE, so a later web version can reuse the engine; its user interface would then be written again.
2. Every stage has its own selector for the character of one of the nine reference synths: each of the three oscillators, the filter, each of the five envelopes and each of the five LFOs. Oscillator 1 can be J8, Oscillator 2 J6 and Oscillator 3 OB. The two layers are independent.
3. The nine styles are labelled `J8, J6, P5, OB, M12, CS, MM, P6, PS` in the interface, with the full wording "in the style of …" in the tooltip. This replaces the city-and-year names of the clickable draft.
4. The PS-3300's three units and full 48-key polyphony are covered by two layers of 16 voices each and the divider oscillator style, not by a third layer or 48 voices.
5. The Matrix-12's six zones are covered by the two layers, each with its own MIDI channel setting.
6. There is no step sequencer in the first version (the owner's decision). The arpeggiator has the modes up, down, up/down and random; up/down comes in an exclusive and an inclusive version (the owner's decision).
7. Default depth curves: cubic for LFO to pitch and for the vibrato, quadratic for LFO to filter and to level, linear for pulse-width modulation (P).
8. Every modulation matrix slot has the same curve choice as the LFO depth controls (P: the owner asked for the choice on LFO depth; extending it to all slots is this spec's proposal).
9. Effects are chosen by effect, not by synth (the owner's decision): a layer has a ring modulator (CS-80), resonators (PS-3300), two effect slots that each hold one of the Juno, Polysix or CS-80 modulation effects, and a delay, in this fixed order. Two slots and the fixed order are this spec's proposal (P).
10. The plugin identity follows the owner's earlier plugins: company "Marco Funk", manufacturer code `Mfnk`, plugin code `Psub`, bundle prefix `com.marcofunk`.
11. One control, "All styles", sets every stage of the selected layer to one synth and loads that synth's effects, or none if it has none (P).
12. The nine pure combinations are the reference presets and the listening tests (P): each recipe of Appendix A uses the components of one synth only.
13. Delay: feedback sets how many repeats are heard, decay sets how quickly the repeats get darker (confirmed by the owner). Dotted note values in the synced mode are an addition (P). There is no reverb (the owner's decision).

## 1. Overview

PolySub is a polyphonic virtual-analog synthesizer plugin (VST3, AU, Standalone; the template also builds LV2 and CLAP) for musicians who want the sounds of the big polysynths of the 1970s and 1980s from one instrument. It combines every sound-shaping feature of nine reference synths: Roland Jupiter-8, Roland Juno-6/60, Sequential Prophet-5, Oberheim OB-Xa, Oberheim Matrix-12, Yamaha CS-80, Moog Memorymoog, Korg Polysix and Korg PS-3300.

It is one synth, not nine emulations. A patch has two layers. Each layer is a complete voice architecture with 16 voices: three oscillators, sub-oscillator, noise, cross-modulation, high-pass filter, main filter, amplifier, five envelopes, five LFOs, a vibrato LFO, four ramps, three tracking generators, a lag processor, a 20-slot modulation matrix and an effect chain of ring modulator, resonators, two effect slots and a delay. At every stage the player picks the character of one of the nine reference synths: for each oscillator, the filter, each envelope and each LFO, in any combination. Effects are picked by name (for example "J6 Chorus I" or "P6 Ensemble") and can be combined. A J6 oscillator into an OB filter shaped by a CS envelope is a normal patch. Setting every stage to the same synth gives that synth's sound as closely as a shared engine allows; shortcuts that keep the processor load low are accepted as long as the result stays recognisably close. A style changes how a stage behaves; it never adds or removes controls.

The core loop: pick a preset or a starting recipe, play it, turn a few macro knobs on the Play view, go to the Sound view to change the signal path, assign modulation by pressing a source and dragging on a target, save the patch.

## 2. Glossary

- **Patch** — one complete sound: two layers plus the patch settings (key mode, macros, arpeggiator, tuning table). The unit that presets store.
- **Layer** — one of the two complete synth parts of a patch, called A and B.
- **Voice** — one note's worth of signal path inside a layer. Each layer has 16.
- **Key mode** — how keys reach the layers: Single (A only), Layer (A and B on every key) or Split.
- **Stage** — one block of the signal or modulation path that has a style selector: an oscillator, the filter, an envelope, an LFO.
- **Style** — the named set of laws and constants that gives a stage the character of one reference synth. Every stage offers the same nine styles.
- **Pure combination** — a layer whose stages all use the same style.
- **Filter mode** — the response of the main filter (for example LP4 or BP2), chosen separately from the Filter style.
- **Recipe** — the settings that give the typical sound of one reference synth. Each of the nine recipes ships as a factory preset and can be loaded into one layer.
- **Control** — one knob, selector, switch or stepper in the interface. Each control belongs to exactly one parameter.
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
| `BIP(p; m)` | with `u = 2x − 1`: `m · sign(u) · |u|^p`. The centre x = 0.5 is exactly 0 |
| `GAIN` | `x²` as a linear gain factor (0 = silent, 1 = unity) |
| `INT(a, b)` | integers a…b in equal steps |
| `CHOICE(v0, v1, …)` | a list; the stored value is the index |
| `SW` | switch, off = 0, on = 1 |
| `CURVE` | `CHOICE(Linear, Soft, Quadratic, Cubic)` with exponent p = 1, 1.5, 2, 3 (R-M3) |
| `STYLE` | `CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS)` |

Defaults are given as values, not positions. "Smoothed" parameters (all `LIN`, `EXP`, `POW`, `BIP`, `GAIN` parameters except envelope, ramp and lag times) are smoothed as in R-E1; all others take effect at the next control step. Every parameter is a host parameter and can be automated and assigned to a MIDI controller. `CHOICE`, `INT` and `SW` parameters are reported to the host as discrete.

The column **Panel** names the place in the interface where the control sits (§5).

### 4.2 Layer parameters

**Oscillators (panel OSC)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `osc.sync` | Sync (Oscillator 2 is hard-synced to Oscillator 1) | `SW` | off |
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

**Cross-modulation (panel XMOD)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `xmod.src` | Audio-rate source | `CHOICE(Osc 2, Osc 3)` | Osc 2 |
| `xmod.oscAmt` | Amount of the source oscillator | `POW(2; 0, 1)` | 0 |
| `xmod.envAmt` | Amount of Envelope 1 | `BIP(2; 1)` | 0 |
| `xmod.contour` | Source amount is multiplied by Envelope 1 | `SW` | off |
| `xmod.invert` | Inverts both amounts | `SW` | off |
| `xmod.lin` | Linear instead of exponential frequency modulation | `SW` | off |
| `xmod.toOsc1`, `xmod.toOsc2`, `xmod.toPw1`, `xmod.toPw2`, `xmod.toFlt` | Destination switches | `SW` | off |

**High-pass filter and filter (panel FILTER)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `hpf.mode` | High-pass slope | `CHOICE(6 dB, 12 dB)` | 6 dB |
| `hpf.cutoff` | High-pass cutoff | `EXP(10 Hz, 10 kHz)` | 10 Hz |
| `hpf.reso` | High-pass resonance (12 dB only) | `LIN(0, 1)` (R-E8) | 0 |
| `hpf.link` | High-pass follows all cutoff modulation of the filter | `SW` | off |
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

**Amplifier (panel AMP)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `amp.level` | Voice level | `GAIN` | 0.64 (x = 0.8) |
| `amp.envMode` | Amplifier contour | `CHOICE(Env 2, Gate)` | Env 2 |
| `amp.lfoDepth` | LFO 1 to level (tremolo) | depth law with `amp.lfoCurve`, full scale 100 % | 0 |
| `amp.lfoCurve` | Depth curve of `amp.lfoDepth` | `CURVE` | Quadratic |
| `amp.velAmt` | Velocity to level | `LIN(0, 1)` | 0.5 |
| `amp.pan` | Pan | `BIP(1; 1)` (−1 left, +1 right) | 0 |
| `amp.spread` | Stereo spread of the voices | `LIN(0, 1)` | 0 |
| `amp.sine` | Sine of Oscillator 1 added after the filter | `GAIN` | 0 |

**Envelopes (panel ENV), n = 1…5.** Envelope 1 is wired to the filter and Envelope 2 to the amplifier by default; all five are matrix sources.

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

**LFOs (panel LFO), n = 1…5**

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

**Vibrato and touch (panel PERFORM)**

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

**Voices and glide (panel VOICE)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `voice.count` | Number of voices | `INT(1, 16)` | 8 |
| `voice.assign` | Assignment | `CHOICE(Rotate, Reassign, Reset)` | Rotate |
| `voice.damp` | A new detached note shortens the releases of older notes | `SW` | off |
| `voice.mono` | Mode | `CHOICE(Poly, Solo, Unison)` | Poly |
| `voice.priority` | Note priority in Solo and Unison | `CHOICE(Last, Low, High)` | Last |
| `voice.legato` | Single trigger in Solo and Unison | `SW` | off |
| `voice.uniVoices` | Voices per note in Unison | `INT(2, 16)` | 4 |
| `voice.uniDetune` | Unison detune | `POW(2; 0, 50 cents)` | 10 cents (x = 0.447) |
| `voice.variation` | Voice variation | `LIN(0 %, 100 %)` | 50 % |
| `voice.chord` | Chord memory on | `SW` | off |
| `glide.mode` | Glide | `CHOICE(Off, On, Legato)` | Off |
| `glide.time` | Glide time T | `POW(2; 0, 5 s)` | 0.2 s (x = 0.2) |
| `glide.curve` | Glide curve | `CHOICE(Linear, Exponential, Equal time)` | Exponential |
| `glide.gliss` | Glide in semitone steps | `SW` | off |

**Modifiers (panel MODIFIERS)**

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

**Modulation matrix (view MATRIX), nn = 01…20**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `mx{nn}.src` | Source | `CHOICE` of the source list (R-M1) | None |
| `mx{nn}.dst` | Destination | `CHOICE` of the destination list (R-M2) | None |
| `mx{nn}.amt` | Amount | `BIP(1; 1)` | 0 |
| `mx{nn}.curve` | Depth curve | `CURVE` | Linear |

**Layer effects (panel EFFECTS)**, in signal order

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `ring.on` | Ring modulator on | `SW` | off |
| `ring.depth` | Ring modulator depth | `LIN(0, 1)` | 0.5 |
| `ring.speed` | Ring modulator frequency | `EXP(0.5 Hz, 3 kHz)` | 100 Hz |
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
| `dly.on` | Delay on | `SW` | off |
| `dly.sync` | Delay time follows the tempo | `SW` | off |
| `dly.time` | Delay time in free mode | `EXP(1 ms, 2000 ms)` | 350 ms |
| `dly.note` | Note value in synced mode | `CHOICE(1/4, 1/8, 1/16)` | 1/8 |
| `dly.feel` | Note feel in synced mode | `CHOICE(Straight, Triplet, Dotted)` | Straight |
| `dly.feedback` | Feedback | `LIN(0 %, 95 %)` | 35 % |
| `dly.decay` | Decay: treble loss per repeat | `LIN(0, 1)` (R-E18) | 0.3 |
| `dly.mix` | Delay mix | `LIN(0, 1)` | 0.3 |

**Layer output (panel LAYER)**

| ID | Control | Law | Default |
| --- | --- | --- | --- |
| `layer.level` | Layer level | `GAIN` | 1.0 |
| `layer.pan` | Layer pan | `BIP(1; 1)` | 0 |
| `layer.transpose` | Transpose | `INT(−24, +24)` semitones | 0 |
| `layer.detune` | Detune | `BIP(2; 100 cents)` | 0 |
| `layer.channel` | MIDI channel | `CHOICE(All, 1, …, 16)` | All |

A layer has 393 parameters: oscillators 57, cross-modulation 11, filters 14, amplifier 8, envelopes 65, LFOs 60, vibrato and touch 16, voices and glide 14, modifiers 34, matrix 80, effects 29, layer output 5. Two layers make 786.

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
| `p.arp.rate` | Rate when not synced | `EXP(1, 50)` steps per second | 8 | Play |
| `p.arp.gate` | Gate length | `LIN(5 %, 100 %)` | 50 % | Play |
| `p.arp.latch` | Latch | `SW` | off | Play |
| `p.arp.target` | Layers played by the arpeggiator | `CHOICE(A, B, Both)` | Both | Play |

The patch has 34 parameters of its own. The plugin has 820 parameters in total, in this order: all `a.` parameters in the order of §4.2, all `b.` parameters, then the `p.` parameters in the order of this table.

### 4.4 Patch data that are not parameters

Stored in the patch, not automatable:

- **Name** — 1 to 32 characters, any Unicode; leading and trailing spaces are removed. Default "Init".
- **Category** — one of: Bass, Lead, Pad, Strings, Brass, Keys, Pluck, Organ, Bell, Effect, Sequence, Other. Default Other.
- **Author** — 0 to 32 characters. **Comment** — 0 to 200 characters.
- **Chord** — per layer, up to 8 semitone offsets (−24…+24) from the lowest note, always containing 0. Default: just 0.

### 4.5 Presets

- A preset file has the extension `.polysub` and holds one patch as UTF-8 JSON: `{"format": "polysub-patch", "version": 1, "meta": {name, category, author, comment}, "params": {"<id>": <value>, …}, "chord": {"a": […], "b": […]}}`. Parameter values are stored as values (not positions): numbers in the unit of §4.2, choices as their label text, switches as `true`/`false`.
- Loading: an unknown parameter ID is ignored; a missing ID takes its default; a number outside its range is clamped; an unknown choice label takes the default. A file that is not valid JSON, has another `format`, or a `version` above 1 is rejected with the message of §5.9 and the current patch stays.
- **Factory bank**: 16 read-only presets compiled into the plugin: `Init`, the nine pure recipes of Appendix A, and the six hybrids of Appendix A.10.
- **User presets** are files in the user preset folder: `~/Library/Audio/Presets/Marco Funk/PolySub/` (macOS), `%APPDATA%\Marco Funk\PolySub\Presets\` (Windows), `~/.config/Marco Funk/PolySub/Presets/` (Linux). Sub-folders are not scanned. At most 2,000 files are listed; further files are ignored and the browser shows "Showing the first 2,000 presets".
- A user preset's identity is its file name, which is the patch name with the characters `\ / : * ? " < > |` replaced by `_`, plus `.polysub`. Saving under an existing file name asks before overwriting (F-3).

### 4.6 Settings

Not part of a patch. Stored in the plugin state (so a DAW project restores them) and, as the default for new instances, in `settings.json` in the parent folder of the user preset folder.

| Setting | Values | Default |
| --- | --- | --- |
| Master tune | −100…+100 cents | 0 |
| Oversampling | 2×, 4× | 2× |
| Interface scale | 75 %, 100 %, 125 %, 150 %, 200 % | 100 % |
| Animations | on, off | on |
| Velocity curve | Soft, Linear, Hard | Linear |
| Soft takeover for MIDI controllers | on, off | off |
| Program change selects presets | on, off | on |
| CC map | list of (controller number, parameter ID) | R-C2 |
| Theme | Standard (the only theme in version 1) | Standard |

### 4.7 Plugin state

The host state holds: state version, the patch (as §4.5), the settings of §4.6, the selected layer and view, and the name of the preset the patch came from. Loading follows the rules of §4.5. The state root is named `PolySub`. Parameter IDs, ranges, laws and their order never change after the first release (the template's `docs/FIXED_DECISIONS.md`); every parameter has version hint 1.

## 5. Screens

The editor has a fixed logical size of 1280 × 800 px, drawn at the interface scale of §4.6. It is not freely resizable. All text is English.

### 5.1 Frame (always visible)

**Header**, top, 56 px high, left to right:

1. The word mark "PolySub". Clicking it opens About (§5.10).
2. Preset field: the patch name, followed by " •" while the patch differs from the loaded preset. Clicking it switches to the Play view and puts the focus in the search field. Left of it are the buttons Previous and Next (step through the current result list of the browser, wrapping at the ends), right of it Save (F-3).
3. Undo and Redo buttons (R-U7).
4. Layer selector: two buttons A and B. The selected layer is the one the Sound and Matrix views show. A layer that the key mode does not play (B in Single) is still selectable and editable; its button carries the label "off".
5. Key mode selector (`p.keyMode`), split point (`p.split`, shown as a note name, C4 = 60; visible only in Split), `p.balance`, `p.volume`.
6. View tabs: Play, Sound, Matrix.
7. Meter group: number of sounding voices as "n/32", the CPU load of the audio callback in percent (averaged over 1 s), a MIDI activity dot that lights for 100 ms on any incoming MIDI message, and a stereo peak meter with a clip mark that holds for 2 s.
8. Menu button with the entries: Settings…, MIDI controllers…, Tuning…, Init patch, Copy layer A to B, Copy layer B to A, Swap layers, Import preset…, Export preset…, About.

**Status line**, bottom, 28 px high: left, the name of the control under the pointer or with keyboard focus, its value with unit, and "CC n" if a controller is assigned; right, a one-line hint for the current context (for example "Drag on a control to set the amount" in assign mode). When no control is addressed it shows the patch name and category.

### 5.2 Play view

Three columns above an on-screen keyboard.

- **Browser** (left, 400 px): search field; a row of category chips (All plus the twelve categories of §4.4); two source chips, Factory and User; the result list. Each row shows name, category and "F" or "U". The list is sorted by name, case-insensitive, factory and user mixed. Search matches a substring of name, author or comment, case-insensitive, with diacritics folded. Selecting a row (click, or Up/Down then Enter) loads the preset (F-2). A user row has a context menu with Rename, Delete and Show file.
  - Empty: with no user presets and the User chip alone active, the list shows "No user presets yet. Save a patch to create one."
  - No match: "No preset matches '<text>'."
  - Overflow: the list scrolls; names longer than the row are cut with an ellipsis and shown in full as a tooltip.
  - Error: files that cannot be read are skipped; if any were skipped the list ends with the row "n files could not be read", whose tooltip names them.
- **Macros and start** (centre, 480 px): the eight macro knobs in two rows of four, labelled Brightness, Bite, Rise, Tail, Filter push, Beating, Drift, Effect (R-E21). Below them the button "Start from…" (F-4) and the patch information: name, category, author and comment, each editable in place.
- **Arpeggiator** (right, 400 px): all `p.arp.*` controls and `p.tempo` (shown greyed with the host tempo while a host tempo is available). While the arpeggiator runs, a row of dots shows the pattern length and the playing position.
- **Keyboard** (bottom, 120 px): 61 keys C1 to C6 (notes 36 to 96), a pitch-bend strip that springs back, a mod-wheel strip that stays, and a Hold button (equal to the sustain pedal). Clicking a key plays it with a velocity from 20 at the top edge of the key to 127 at its bottom edge. Keys played by MIDI or the arpeggiator are shown pressed. The computer keyboard plays notes while the keyboard has focus: the row A W S E D F T G Y H U J K is C to C, Z and X shift the octave down and up within C0 to C7, velocity 100.

### 5.3 Sound view

Shows the selected layer. Above the top area, at the left, sits the selector **All styles** (P): it shows the common style when every stage of the layer has the same style and "Mixed" otherwise. Choosing a style there sets `osc{1…3}.style`, `flt.style`, `env{1…5}.style` and `lfo{1…5}.style` of the selected layer to it and sets the effect chain to that synth's effects (R-E18, last table), as one undo step, and changes nothing else.

- **Top area** (360 px high), three panels left to right, all controls visible without scrolling:
  - **OSC**: three columns for Oscillators 1 to 3, each with its own style chooser (§5.5) at the top and all other `osc{n}.*` controls; a fourth column with `sub.*`, `noise.*`, `osc.sync`, `osc.lfoDepth`, `osc.envDepth`. Each oscillator column shows a small drawing of one cycle of its summed waveform, updated when a waveform switch or the pulse width changes.
  - **FILTER**: `hpf.*`, the Filter style chooser, `flt.*`, and a response display: the magnitude response from 20 Hz to 20 kHz (logarithmic) and −48 to +24 dB of the high-pass and the filter in series, computed from the small-signal formulas of R-E8 and R-E9 for the current positions without modulation, redrawn at most 30 times per second.
  - **AMP**: `amp.*` and `layer.*`.
- **Tab area** (296 px high) with seven tabs; the selected tab is remembered per instance:
  - **ENV**: an envelope selector 1 to 5 (with the fixed captions "1 Filter" and "2 Amp", each tab also showing its style label); the style chooser and the 12 other controls of the selected envelope; a drawing of its shape for a 1 s key press, computed from R-E11.
  - **LFO**: an LFO selector 1 to 5 (each tab showing its style label); the style chooser and the 11 other controls of the selected LFO; a drawing of two cycles of its waveform.
  - **XMOD**: all `xmod.*` controls.
  - **EFFECTS**: five boxes in signal order from left to right: Ring modulator (`ring.*`), Resonators (`res.*`), Effect 1 and Effect 2 (`fx{k}.*`), Delay (`dly.*`). Each box has its on switch or type selector at the top. The type selector of a slot lists the effects grouped under the headings J6, P6 and CS. In the Delay box, `dly.time` is dimmed while `dly.sync` is on, and `dly.note` and `dly.feel` are dimmed while it is off; next to them the box shows the resulting delay time in ms.
  - **PERFORM**: `vib.*`, `bend.*`, `press.*`, `kbd.*`.
  - **VOICE**: `voice.*`, `glide.*`, and the chord display with the button Learn chord (F-10).
  - **MODIFIERS**: `ramp{n}.*`, `trk{n}.*` (with a five-point line drawing per tracking generator), `lag.*`.
- **Modulation strip** (44 px high): one chip per matrix source in the order of R-M1, without None. Each chip shows the source name, a colour (§11) and the number of slots that use it in this layer. Clicking a chip starts assign mode for that source (F-6). A chip's context menu lists its slots as "→ destination, amount" with Remove for each.

A control that is a matrix destination in at least one slot shows one coloured dot per source (at most four dots, then "+n"). In assign mode it shows a ring whose arc is the amount of the active source.

A control that has no effect with the current settings (for example `hpf.reso` at 6 dB, `p.split` outside Split, `osc{n}.pw` with the pulse off, `fx{k}.speed` with the slot's type Off, a filter mode the style does not offer) is drawn dimmed. It stays operable and keeps its value (R-U3).

### 5.4 Matrix view

Shows the selected layer.

- **Slots**: a table of 20 rows with the columns number, Source, Destination, Amount (bipolar slider with value in the destination's unit, R-M2), Curve, and Clear. Unused rows show "—" in Source and Destination. Rows keep their slot number; there is no sorting.
- **Panel routes**: a read-only list of the panel depth controls whose value is not zero, written as "LFO 1 → Pitch, ±300 cents (Cubic)". Its entries are: `osc.lfoDepth`, `osc.envDepth`, `osc{n}.pwmDepth` with their source, `xmod.oscAmt` and `xmod.envAmt` with their destinations, `flt.envAmt`, `flt.lfoDepth`, `flt.keyTrack`, `flt.velAmt`, `amp.lfoDepth`, `amp.velAmt`, `vib.depth`, `vib.wheel`, `vib.press`, `bend.flt`, `press.cutoff`, `press.level`, the four `kbd.*`. Clicking an entry opens the Sound view with that control focused.
  - Empty: "No panel modulation is active."

### 5.5 Style chooser

A button that shows the label of the current style (for example "J6"). Clicking it opens a popup with nine cards in a 3 × 3 grid. Each card shows the label, the line "in the style of the <reference name>" and one sentence from the table below. The current style is marked. Clicking a card selects the style and closes the popup; Escape closes without change. The popup has the footer line "A style changes how this block behaves. All control positions stay as they are."

| Label | Reference name | Oscillator | Filter | Envelope | LFO |
| --- | --- | --- | --- | --- | --- |
| J8 | Roland Jupiter-8 | Stable VCOs with a little drift | 4-pole low-pass that rings but never howls, with a 2-pole tap | Fast and snappy, up to 6 s attack | 0.03 to 30 Hz, delay up to 4 s |
| J6 | Roland Juno-6/60 | Perfectly stable DCO, sub locked to the oscillator | 4-pole low-pass that self-oscillates cleanly | Soft slider law, up to 3 s attack | 0.3 to 20 Hz, delay up to 2 s |
| P5 | Sequential Prophet-5 | Lively VCOs | 4-pole low-pass, thins the bass as resonance rises | Very wide time range, up to 30 s | 0.04 to 20 Hz |
| OB | Oberheim OB-Xa | Loosely tuned VCOs, wide and fat | 2-pole filter that gets louder with resonance, or 4-pole | Punchy, up to 10 s attack | 0.1 to 20 Hz |
| M12 | Oberheim Matrix-12 | Auto-tuned VCOs, nearly perfect pitch | 4-pole core with all 15 modes, clean | Computed envelopes with straight attack | 0.05 to 40 Hz, computed |
| CS | Yamaha CS-80 | Individually tuned voices, clearly uneven | Gentle 2-pole filter, resonance never takes over | Short attack range, long decays | 0.7 to 60 Hz |
| MM | Moog Memorymoog | Drifting VCOs, strong low end | Ladder filter, saturates when driven | Up to 10 s attack, 20 s decay | 0.1 to 100 Hz |
| P6 | Korg Polysix | Steady VCO, pulse can close completely | Bright 4-pole low-pass, self-oscillates | Even time range up to 15 s | 0.03 to 50 Hz, delay up to 8 s |
| PS | Korg PS-3300 | Divider oscillators, octaves locked in phase | 2-pole low-pass with a rough peak, no self-oscillation | Slow and organ-like | 0.1 to 100 Hz |

The popup shows the sentence of the stage it belongs to.

### 5.6 Save dialog

Fields Name (pre-filled with the patch name), Category, Author, Comment; buttons Save and Cancel. Save is disabled while Name is empty after trimming. Messages: §5.9.

### 5.7 Settings dialog

One control per row of §4.6 except the CC map, plus the read-only paths of the user preset folder and the settings file with a button Open folder. Changes apply at once; there is no OK button, only Close.

### 5.8 MIDI controllers dialog

A table with one row per CC map entry: controller number, parameter name with layer, the last received value, and Remove. Above it: Learn… (F-8 without a preselected control: the next control touched is the target), Reset to defaults, Clear all. Sorted by controller number.

- Empty: "No controllers assigned. Right-click any control and choose Learn MIDI controller."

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
| Init patch, Copy layer, Swap layers, Start from… | no question; the action can be undone (R-U7) |
| Learn: controller is reserved (R-C1) | status line: "CC <n> is reserved and cannot be assigned." |

### 5.10 Tuning and About

- **Tuning dialog**: the twelve `p.scale{k}` controls labelled C to B, the buttons Reset (all 0) and the read-only master tune with a link to Settings.
- **About**: name, the line "The One!", version, the build's git commit, the licences of §9.6, and the sentence "PolySub is not affiliated with or endorsed by the makers of the instruments that inspired it. All product names are trademarks of their owners."

### 5.11 Context menu of a control

Right-click or Shift+F10 on any control opens: the parameter name and value (disabled header); Enter value…; Reset to default; Learn MIDI controller; Remove MIDI controller (only if assigned, with the number); for a depth control with a curve, the sub-menu Depth curve with the four curves; Copy to other layer (layer parameters only); and, if the parameter is a matrix destination, Add modulation… which opens the Matrix view with the first free slot preset to this destination.

## 6. Flows

**F-1 First launch.** 1. The plugin opens with the factory preset Init, layer A selected, the Play view, the search field empty and the full preset list. 2. If `settings.json` does not exist, defaults apply; the file and the preset folder are created on the first change of a setting or the first save, not at launch. 3. A note played now sounds a single sawtooth voice.

**F-2 Load a preset.** 1. The player selects a row in the browser or presses Previous/Next. 2. All sounding voices get a 10 ms fade-out, the patch is replaced, the arpeggiator stops and its latched notes are cleared. 3. The header shows the new name without the mark. Held keys do not sound until pressed again. No question is asked even if the old patch was modified; Undo restores it.

**F-3 Save a preset.** 1. Save opens the Save dialog. 2. Save writes the file. If a user preset with the same file name exists, the Replace question appears; Cancel returns to the dialog with the fields kept. 3. On success the dialog closes, the browser list is refreshed and the modified mark disappears. On a write error the message appears and the dialog stays open. Cancel or Escape closes the dialog without saving.

**F-4 Start from a recipe.** 1. "Start from…" opens a popup with the nine recipes, labelled as in §5.5 with the reference name. 2. Choosing one loads the recipe's layer settings (Appendix A) into the selected layer only: all layer parameters of that layer are set to the recipe's values. For the CS recipe, which uses both layers, both layers and `p.keyMode` are set. 3. The patch name does not change; the modified mark appears. Escape closes the popup without change.

**F-5 Change a style.** 1. The player opens the style chooser of a stage and picks a card, or picks a style in All styles (§5.3), which does the same for every stage of the layer at once. 2. The style parameter changes at the next control step. No other parameter changes. Sounding voices keep sounding under the new laws without a restart (R-E5, R-E9, R-E11). 3. Controls that the new style makes ineffective are dimmed; values shown in units (times, frequencies) are recomputed.

**F-6 Assign modulation by dragging.** 1. The player clicks a source chip; it lights, and every control that is a matrix destination shows a ring. 2. The player drags vertically on a destination control. If a slot with this source and destination exists, its amount is edited; otherwise the first slot with Source None is taken, set to this source and destination with curve Linear, and its amount follows the drag. The control's own value does not move. 3. Releasing ends the gesture as one undo step. An amount of exactly 0 at release clears a slot that this gesture created. 4. Clicking the chip again, clicking empty space or pressing Escape leaves assign mode. If all 20 slots are in use, the status line shows "All 20 slots are in use." and nothing changes.

**F-7 Edit the matrix.** In the Matrix view the player sets Source, Destination, Amount and Curve of a row directly. Clear sets the row to None, None, 0, Linear. Two rows can have the same source and destination; their effects add.

**F-8 Learn a MIDI controller.** 1. The player chooses Learn MIDI controller on a control. The control pulses and the status line shows "Move a controller…". 2. The first controller message with a number that is not reserved creates the entry (controller, parameter) and ends learning. An existing entry for that controller number is replaced; several controllers can drive the same parameter. 3. Escape, a click elsewhere, or 30 s without a message ends learning without change.

**F-9 Change a depth curve.** 1. The player picks a curve in the context menu of a depth control or in a matrix row. 2. The curve parameter changes; the control's position stays where it is and the sounding depth changes to the new law (R-M3). The value shown in the status line is recomputed.

**F-10 Learn a chord.** 1. The player presses Learn chord; the button lights. 2. The player presses 1 to 8 keys. When all keys are up again, the pressed notes, as semitone offsets from the lowest, become the layer's chord; `voice.chord` switches on and the button goes dark. More than 8 keys: the 8 lowest count. 3. Pressing the button again before any key cancels.

**F-11 Copy, swap and init.** Copy layer A to B sets every `b.` parameter and B's chord to A's values. Swap exchanges them. Init patch loads the factory preset Init. Each is one undo step.

**F-12 Rename and delete a user preset.** Rename opens the Save dialog fields for the name only and renames the file; an existing name gives the Replace question. Delete asks (§5.9) and removes the file. If the deleted preset is the loaded one, the patch stays in memory and shows the modified mark.

**F-13 Import and export.** Import preset… opens a file chooser for `.polysub` files and loads the chosen file as in F-2 without copying it to the preset folder. Dropping one `.polysub` file on the editor does the same; dropping several loads the first. Export preset… opens a save chooser and writes the current patch to the chosen path.

**F-14 Keyboard operation.** Tab and Shift+Tab move the focus through all controls of the current view in reading order, then the header. The keys of R-U2 change the focused control. Ctrl/Cmd+1, 2, 3 select the views, Ctrl/Cmd+L toggles the layer, Ctrl/Cmd+S saves, Ctrl/Cmd+Z and Ctrl/Cmd+Shift+Z undo and redo. Every action of this spec can be reached without a pointing device; drag assignment has the keyboard equivalent "Add modulation…" of §5.11.

## 7. Rules

### 7.1 Sound engine

Symbols used throughout: `fs` host sample rate; `OS` oversampling factor (2 or 4); `fo = OS·fs`; `nk` a voice's key as a fractional note number after glide (R-E16); `vel` the note-on velocity after the velocity curve (R-C5), 0…1; `e1`…`e5` the envelope outputs (R-E11); `lfo1`…`lfo5` the LFO outputs (R-E12); `v` the voice variation, `voice.variation`/100 plus macro 7, clamped to 0…1.

**R-E1 Rates and timing.**

- The engine runs at host rates from 44.1 to 192 kHz. The voice path (R-E4 to R-E10) runs at `fo`. A half-band decimator with at least 90 dB stop-band attenuation and a pass band flat within ±0.1 dB up to 18 kHz brings it to `fs` (SM-free, D). Layer effects (R-E18) and the output (R-E19) run at `fs`.
- **Control step:** 16 host samples for `fs` ≤ 50 kHz, 32 for `fs` ≤ 100 kHz, 64 above. Glide, lag, ramps, LFOs, envelopes, tracking generators, the matrix, drift, macros and parameter smoothing are computed once per control step. Their results for pitch, pulse width, cutoff, resonance, levels and pan are linearly interpolated for every oversampled sample. Sync and cross-modulation are computed per oversampled sample.
- **Smoothing:** each smoothed parameter (§4.1) passes a one-pole low-pass with τ = 5 ms on its value, computed per control step. All other parameters take their new value at the next control step.
- **Events:** MIDI events and parameter changes take effect at the first control step at or after their sample position, so a render does not depend on the host block size.
- **Latency** is the decimator's group delay in host samples, reported to the host. Changing the oversampling setting stops all voices and reports the new latency.
- **Determinism:** the same build renders the same MIDI, parameter and settings input to the same samples on every run.

**R-E2 Levels.** Every oscillator waveform spans ±1.0. The voice output factor is 0.25 (R-E10). With the Init patch, one note at velocity 127 peaks at −15.9 dBFS ± 0.5 dB (0.64 × 0.25 = 0.16). The output is clipped to ±1.0 (R-E19); the patch volume is the remedy for clipping.

**R-E3 Pitch.** For oscillator n of a voice, in semitones:

```
st_n = base_n + feet_n + semi_n + layer.transpose + bend_n + mod_n
       + ( fine_n + layer.detune + masterTune + scale[pc] + uni + dev_n + beat_n ) / 100
fi   = 440 · 2^((st_n − 69)/12)
f_n  = fi / (1 + v·τh·fi)        clamped to 0.01 Hz … 0.45·fo
```

- `base_n = nk` when the oscillator follows the keyboard (Oscillator 1 always; Oscillators 2 and 3 when `kbd` is on), else 60. With `low` on, 84 is subtracted, so an 8′ oscillator that ignores the keyboard runs at 2.04 Hz (OM Jupiter-8: low-frequency range; value from SM).
- `feet`: 32′ = −24, 16′ = −12, 8′ = 0, 4′ = +12, 2′ = +24.
- `scale[pc]` is `p.scale{k}` for the pitch class k of the voice's target note (OM Prophet-5: scale mode; OM PS-3300: temperament adjust). `masterTune` is the setting of §4.6.
- `bend_n` = 0 when `bendSw` is off; otherwise `bend·bend.up` for bend ≥ 0 and `bend·bend.down` for bend < 0, bend = −1…+1 (R-C4).
- `uni` is the unison offset (R-E15); `dev_n` the spread and drift of R-E5; `τh` the style's constant of R-E5; `beat_n` = +25·m6 for Oscillator 2, −25·m6 for Oscillator 3, 0 for Oscillator 1, with m6 the value of macro 6.
- `mod_n` = `lfoSw_n`·(D_osc·lfo1 + vibCents·vib)/100 + `envSw_n`·`osc.envDepth`·e1 + cross-modulation (R-E7) + matrix Pitch and Osc n pitch (R-M2). `D_osc` is the depth of `osc.lfoDepth` in cents (R-M3); `vibCents` and `vib` are defined in R-E12.

**R-E4 Oscillator waveforms.** Each oscillator has a phase p ∈ [0, 1) that advances by `f_n/fo` per oversampled sample, kept in double precision or in fixed point with at least 32 fractional bits.

| Waveform | Definition |
| --- | --- |
| Sawtooth | `2p − 1` |
| Pulse | +1 for p < duty, else −1 |
| Triangle | `1 − 4·|p − 0.5|` |
| Sine | `−cos(2πp)` |

- The oscillator's signal `w_n` is the sum of its enabled waveforms divided by √m, m the number of enabled waveforms (D). With none enabled it is silent.
- **Pulse width:** `duty = clamp(0.5 + (pwMax − 0.5)·(pw + pwmDepth·s + xpw + mpw), 1 − pwMax, pwMax)`. `s` is the PWM source: 0 for Off, the LFO output (−1…+1) for LFO 1 or LFO 2, e1 for Env 1. `xpw` is the cross-modulation term (R-E7), `mpw` the matrix term. `pwMax` comes from the style (R-E5). Pulse-width modulation depth is linear in its position in every style (D; the owner's two earlier plugins use a linear law here).
- **Band-limiting:** every step and slope discontinuity (sawtooth reset, pulse edges, triangle corners, sync resets of all waveforms) is band-limited. With sync and cross-modulation off, the alias components below 20 kHz of a sawtooth at note 84 (1046.5 Hz) are at least 60 dB below its fundamental at `fs` = 48 kHz, OS = 2, and at least 70 dB below at `fs` = 96 kHz, OS = 2.
- **Start phase:** oscillators behave as free-running. When a note starts on a voice that was free, each oscillator phase is drawn from the voice's variation generator (R-E20). When a note starts on a voice that is still sounding, the phases continue. The PS style differs (R-E5).

**R-E5 Oscillator styles.** Each oscillator has its own style (`osc{n}.style`), which sets these constants for that oscillator. Values are for v = 1; spread and drift scale linearly with v.

| Style | Spread σ (cents) | Drift (± cents) | τh (µs) | pwMax | Source of the choice |
| --- | --- | --- | --- | --- | --- |
| J8 | 1.5 | 1.0 | 0.4 | 0.992 | SM: narrowest pulse 0.79 %; computer-tuned VCOs (OM). Rest D |
| J6 | 0 | 0 | 0 | 0.95 | DCO: no drift, no spread (OM Juno-60). pwMax LIT |
| P5 | 3.0 | 2.5 | 1.0 | 0.99 | OM: pulse width about 1–99 %. Rest D |
| OB | 5.0 | 3.0 | 1.0 | 0.99 | D |
| M12 | 0.7 | 0.5 | 0.2 | 0.98 | SM Xpander p.20: VCOs are tuned by the processor with interpolated correction. Values D |
| CS | 6.0 | 3.0 | 0.8 | 0.90 | OM p.53: pulse width 50–90 %; one trimmed oscillator per voice and channel. Rest D |
| MM | 4.0 | 5.0 | 1.5 | 1.00 | OM: pulse width 0–100 %. Rest D |
| P6 | 2.5 | 2.0 | 0.6 | 1.00 | OM: at the top of the knob the pulse disappears. Rest D |
| PS | 3.0 | 2.0 | 0 | 0.95 | Divider oscillators (OM p.44). Values D |

- **Spread:** a fixed offset `σ·v·g` cents per voice and oscillator, g drawn once at `prepare` (R-E20).
- **Drift:** per voice and oscillator, a value that moves in straight segments of 2 s from its current value to a new target drawn uniformly in ± drift·v cents.
- With pwMax = 1.00 the pulse becomes a constant at `pw` = 1 and vanishes behind the DC blocker of R-E6. That is intended.
- **PS style (divider):** spread and drift are drawn per pitch class (12 values per layer), not per voice and oscillator, so all PS-style oscillators of one pitch class share one deviation. The layer keeps 12 master phases `M_k`, k = 0…11, in double precision, each advancing at the frequency of pitch class k in the octave of notes 120–131, computed from R-E3 without `bend`, `mod`, `uni`, `fine` and `beat`. When a note starts on a free voice, each oscillator's phase is set to `frac(M_k / 2^j)`, with k and j the pitch class and the number of octaves below notes 120–131 of the oscillator's unmodulated pitch rounded to a semitone. Octaves of the same pitch class therefore start phase-locked and stay locked as long as nothing modulates them differently (OM PS-3300: one set of twelve oscillators with dividers).
- **Mixed styles.** The three oscillators can have three different styles. The sub-oscillator is clocked by Oscillator 1's phase (R-E6) and therefore follows Oscillator 1's style in pitch stability. Sync resets Oscillator 2's phase at Oscillator 1's wraps whatever the two styles are; a PS-style Oscillator 2 gets its divider start phase and is then reset by the first wrap. Cross-modulation uses the source's signal as it is; the styles of source and destination play no part.
- **Style change while notes sound:** the constants change at the next control step. Phases are not touched. The PS start-phase rule applies to notes that start after the change.

**R-E6 Sub-oscillator, noise, mixer.**

- **Sub-oscillator:** a square wave (±1) that toggles at every wrap of Oscillator 1's phase for `sub.oct` = −1 and at every second wrap for −2, band-limited like the pulse. It is therefore phase-locked to Oscillator 1 in every style (OM Juno-60, Polysix).
- **Noise:** one generator per voice. White: uniform samples scaled to an RMS of 0.4, one new value per host-rate sample, held for the oversampled samples in between. Pink: the same through a filter with a slope of −3 dB ± 0.5 dB per octave between 100 Hz and 10 kHz, scaled to an RMS of 0.4 (OM Memorymoog: pink noise; others white).
- **Mixer:** `x = Σ g_n·w_n + g_sub·sub + g_noise·noise`, each g the `GAIN` value of its level plus the matrix term of R-M2, clamped to 0…1. Then a one-pole DC blocker at 5 Hz. The mixer does not limit: three oscillators at full level reach ±3 and drive the filter into saturation (OM Memorymoog: mixer levels above about 5 overdrive the filter).

**R-E7 Sync and cross-modulation.**

- **Sync** (`osc.sync`): at every wrap of Oscillator 1, Oscillator 2's phase is set to the value it would have reached from 0 since the sub-sample instant of the wrap. The reset is band-limited (R-E4).
- **Cross-modulation.** Let `s` be `w_n` of the source oscillator (`xmod.src`), taken before its mixer level, from the previous oversampled sample. Let `q` = −1 if `xmod.invert` is on, else +1. `a_o = q · (xmod.oscAmt + matrix) · (e1 if xmod.contour is on, else 1)`; `a_e = q · xmod.envAmt`; `m = a_o·s + a_e·e1`.
  - `toOsc1`, `toOsc2`: `mod_n` gets `48·m` semitones. With `xmod.lin` on, the oscillator part is linear instead: `f_n` is multiplied by `max(0, 1 + 4·a_o·s)` and only `48·a_e·e1` is added to `mod_n`.
  - An oscillator never modulates itself: if the destination is the source oscillator, only the envelope part applies.
  - `toPw1`, `toPw2`: `xpw = m`.
  - `toFlt`: the cutoff exponent of R-E9 gets `5·m` octaves.
  - Sources: OM Prophet-5 Poly-Mod (filter envelope and oscillator B to frequency A, pulse width A, filter); OM Memorymoog Voice Modulation (adds oscillator 2 destinations, contoured amount and invert); OM Jupiter-8 cross-modulation; OM Matrix-12 FM (linear, to VCO 1 or the filter); OM OB-Xa F-ENV (envelope to oscillator 2 pitch). Full scales are D.

**R-E8 High-pass filter.** Runs before the main filter at `fo`.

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

*Cores.* There are three filter cores. `ω = 2π·fc`, x is the output of the high-pass filter.

- **Core A, four-section cascade** with section outputs y1…y4 and the input node y0:
  - OTA form: `yi' = ω·Vs·tanh((y(i−1) − yi)/Vs)`. Ladder form: `yi' = ω·Vs·(tanh(y(i−1)/Vs) − tanh(yi/Vs))`.
  - `y0 = g_in·x − k·Vf·tanh(y4/Vf)`, `g_in = 1 + c·k`.
  - Output `y = Σ a_i·y_i` with the mode's coefficients below.
  - Small-signal response, with `X = 1/(1 + s)`, s = jf/fc: `H = g_in · Σ a_i·X^i / (1 + k·X^4)`. It self-oscillates at fc when k ≥ 4.
- **Core B, two-pole state-variable:** `hp = g_in·x − Vs·tanh(bp/Vs)/Q − lp`, `bp' = ω·hp`, `lp' = ω·bp`, g_in = 1. Outputs: LP2 = lp, HP2 = hp, BP2 = bp/Q, Notch = lp + hp. It does not self-oscillate.
- **Core C, Sallen-Key low-pass:** `y1' = ω·(x + K·Vs·tanh((y1 − y2)/Vs) − y1)`, `y2' = ω·(y1 − y2)`, output y2. Small-signal: `H = 1/(s² + (2 − K)·s + 1)`.
- White noise with an RMS of 10⁻⁵ from the voice's generator is added to x in every core, so that a self-oscillating filter starts without an input signal.
- All cores are solved as zero-delay-feedback systems at `fo` (§14 gives the latitude for the solver). The stated small-signal responses hold within ±0.5 dB for inputs of 0.01 peak, from 20 Hz to 0.25·fo.

*Modes of Core A* (derived from the pole-mixing network of the Matrix-12, SM Xpander p.26–27: the output is a weighted sum of the input node and the four section outputs, which gives fifteen responses from one four-pole filter; the weights are D, computed from the transfer functions):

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
| HP2+LP1 | 0 | 1 | −2 | 1 | 0 | 2.6 | 12 dB high-pass with 6 dB low-pass |
| HP3+LP1 | 0 | 1 | −3 | 3 | −1 | 3.08 | 18 dB high-pass with 6 dB low-pass |
| Notch+LP1 | 0 | 1 | −2 | 2 | 0 | 1 | notch with 6 dB low-pass |
| Phase+LP1 | 0 | 1 | −6 | 12 | −8 | 1 | all-pass with 6 dB low-pass |

The a_i are multiplied by Scale. The scales set the peak of the band-pass responses to 0 dB at k = 0.

*Filter styles.*

| Style | Core | Form | Vs | Vf | k(r) or Q(r), K(r) | c | Self-oscillation | Source of the choice |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| J8 | A | OTA | 1.27 | 0.70 | k = 3.8·r | 0.23 | never | SM Jupiter-8: four OTA sections, taps at sections 2 and 4, no oscillation in normal use. Constants from the circuit analysis done for the owner's VSX-8 |
| J6 | A | OTA | 1.27 | 0.70 | k = 4.35·r^1.5 | 0.23 | from r = 0.95 | OM Juno-60: resonance up to self-oscillation. Constants from the owner's VJN6 |
| P5 | A | OTA | 1.0 | 1.0 | k = 5.7·r | 0 | from r = 0.70 | OM Prophet-5: 4-pole low-pass that oscillates above about 7 on the knob. SM p.2-9: CEM3320. Rest D |
| OB | A, or B for LP2, HP2, BP2, Notch | OTA | 1.0 (A), 2.0 (B) | 1.0 | A: k = 4.3·r. B: Q = 0.5·24^r | 0 | A: from r = 0.93. B: never | OM OB-Xa: 2-pole and 4-pole switch; resonance raises the level in 2-pole and lowers it in 4-pole. Rest D |
| M12 | A | OTA | 1.5 | 1.5 | k = 4.06·r | 0.15 | from r = 0.985 | OM Matrix-12 p.113: oscillates at resonance 63; 15 modes. SM Xpander p.21, 23: CEM3372. Rest D |
| CS | B | — | 3.0 | — | Q = 0.5·10^r | — | never | OM CS-80: 12 dB low-pass with its own resonance. SM p.42: Q 0.5–5 |
| MM | A | Ladder | 0.8 | 2.0 | k = 5.0·r | 0 | from r = 0.80 | OM Memorymoog: 24 dB ladder, emphasis up to oscillation. Rest D |
| P6 | A | OTA | 1.1 | 0.9 | k = 4.6·r^1.2 | 0.10 | from r = 0.89 | OM Polysix: 24 dB low-pass, self-oscillating. SM: SSM2044. Rest D |
| PS | C | — | 0.6 | — | K = 1.85·r | — | never | OM PS-3300: 12 dB low-pass with PEAK. Schematics: one two-transistor Sallen-Key filter per key. Rest D |

*Modes per style.* J8, J6, P5, M12, MM and P6 offer all fifteen modes through Core A. OB offers all fifteen: LP2, HP2, BP2 and Notch through Core B, the other eleven through Core A. CS offers LP2, HP2, BP2 and Notch. PS offers LP2 only. The references themselves use: J8 LP4 and LP2; J6, P5, MM, P6 LP4; OB LP2 and LP4; M12 all; CS LP2; PS LP2.

When `flt.mode` holds a mode that the style does not offer, the parameter keeps its value and the engine uses the fallback: for CS, LP1/LP3/LP4/Phase+LP1 → LP2, HP1/HP3 → HP2, BP4/HP2+LP1/HP3+LP1 → BP2, Phase/Notch+LP1 → Notch; for PS, every mode → LP2. The mode selector lists the modes the style offers first and the others below a divider with the note "plays as <fallback>".

*Change of style or mode while notes sound.* If the core stays the same, constants and coefficients change at the next control step and the filter state is kept. If the core changes, each sounding voice fades its output to zero over 5 ms, switches to the new core with zeroed state, and fades back over 5 ms.

**R-E10 Amplifier and pan.**

```
voice = ( y + G(amp.sine)·sin1 ) · A · 0.25
A = contour · G(amp.level) · gv · trem · gk · gp · gm · gu · (1 + 0.035·v·ldev)
```

- `sin1` is the sine of Oscillator 1 (`−cos(2πp)` of its phase), added after the filter whether or not `osc1.sine` is on (OM CS-80: sine added after the filter). G is the `GAIN` law.
- `contour` is e2 for `amp.envMode` = Env 2. For Gate it is 1 while the key is held and 0 otherwise, with linear ramps of 2 ms (OM Juno-60, Polysix).
- `gv = 1 − amp.velAmt·(1 − vel)`.
- `trem = 1 − D_amp·(1 − lfo1)/2`, D_amp the depth of `amp.lfoDepth` (R-M3), 0…1.
- `gk = 10^(12·(kbd.levelLow·max(0, −d) + kbd.levelHigh·max(0, d))/20)`, d as in R-E9 (OM CS-80: keyboard control; OM PS-3300: keyboard volume balance).
- `gp = 1 − 0.75·press.level·(1 − pressure)` (OM CS-80: after-touch level).
- `gm = clamp(1 + matrix Amp level, 0, 2)`. `gu` is the unison factor (R-E15). `ldev`: R-E20.
- **Pan:** position `pp = clamp(amp.pan + amp.spread·sv + matrix Pan, −1, 1)`; for voice number j = 0…15, `sv = (+1 if j is odd, else −1) · (⌊j/2⌋ + 1)/8`. Left gain `cos((pp + 1)·π/4)`, right gain `sin((pp + 1)·π/4)`.
- A voice is **free** when its key is up and its contour has been below 0.0005 for one control step. A free voice is not computed.

**R-E11 Envelopes.** Five per voice. Each has its own style (`env{n}.style`), a level e in 0…1 and the segments Delay, Attack, Decay, Sustain, Release.

*Times.* The envelope's style gives the time for a position x:

| Style | Attack T_A(x) | Decay T_D(x) and Release T_R(x) | Attack target t | Attack shape | Source of the choice |
| --- | --- | --- | --- | --- | --- |
| J8 | `EXP(0.001, 6)` s | `EXP(0.001, 12)` s | 1.5 | exponential | SM: attack calibrated to 6 s at the top; exponential time control. Decay range and target from the owner's VSX-8 |
| J6 | `POW(2; 0.001, 3)` s | `POW(2; 0.002, 12)` s | 1.5 | exponential | OM Juno-60: 1 ms–3 s, 2 ms–12 s. Law from the owner's VJN6 |
| P5 | `0.001·30000^(x^0.73)` s | same | 1.3 | exponential | OM: about 1 ms to 30 s, about 0.5 s at knob centre. Target D |
| OB | `EXP(0.001, 10)` s | `EXP(0.002, 15)` s | 1.3 | exponential | D (the manual gives no times) |
| M12 | `EXP(0.001, 20)` s | `EXP(0.001, 20)` s | — | linear | SM Xpander p.28: envelopes are computed by the voice processor. Values D |
| CS | `EXP(0.001, 1)` s | `EXP(0.01, 10)` s | 1.2 | exponential | OM p.53: attack 1 ms–1 s, decay and release 10 ms–10 s. Target D |
| MM | `EXP(0.001, 10)` s | `EXP(0.002, 20)` s | 1.3 | exponential | OM: 1 ms–10 s, 2 ms–20 s. Target D |
| P6 | `EXP(0.001, 15)` s | `EXP(0.001, 15)` s | 1.3 | exponential | OM: 1 ms to more than 15 s. Target D |
| PS | `EXP(0.001, 5)` s | `EXP(0.005, 10)` s | 1.1 | exponential | D (uncertain; the manual gives no times). The reference has no release knob, only a switch Damped / Half damped / Release (OM p.10); the continuous release is an extension. The three switch positions correspond to release positions 0, 0.5 and the decay position |

Each time is then multiplied by `2^(−env.keyFollow·(nk − 60)/36)` (OM Jupiter-8, Memorymoog: keyboard follow), by `2^(0.05·v·tdev)` (R-E20), by its matrix factor (R-M2) and, for Envelopes 1 and 2, by the macro factors of R-E21. The result is clamped to 0.0005 s … 60 s. The delay time `env.delay` takes its matrix factor only.

*Shape.*

- **Attack, exponential:** `e' = (t − e)/τA`, `τA = T_A / ln(t/(t − 1))`; the segment ends when e reaches 1. From e = 0 it therefore takes exactly T_A. **Attack, linear:** `e' = 1/T_A`.
- **Decay:** `e' = (S − e)/τD`, `τD = T_D/5`, S = `env.sustain`. **Release:** `e' = −e/τR`, `τR = T_R/5` (D: a time is five time constants).
- **Delay:** the level holds its value for `env.delay`, then the attack starts.

*Start and end.*

- A **start** sets the segment to Delay. With `env.reset` on, the level is set to 0 at the start (OM Memorymoog: return to zero; OM Matrix-12: RESET); otherwise the attack continues from the current level.
- `env.trig` = Multi: every note start on the voice is a start. Single: a note start is a start only if the voice was free, or if no other key of the layer was held when the note started (OM Matrix-12, Memorymoog: single and multiple triggering). LFO n: starts happen at every phase wrap of that LFO instead of at note starts; with `env.gated` on only while the voice's key is held (OM Matrix-12: LFOTRIG, GATED).
- `env.mode` = Normal: key-up moves to Release from any segment. Freerun: a key-up during Delay, Attack or Decay is remembered; the envelope continues to the end of Decay, which is T_D after its start, and only then moves to Release (OM Matrix-12: FREERUN; OM Memorymoog: unconditional contour). DADR: there is no Sustain segment; T_D after the start of Decay the envelope moves to Release even if the key is held; a key-up before that moves to Release at once (OM Matrix-12: DADR).

*Output.* `e_n = A_n·(e·(1 + I) − I)`, with `A_n = clamp(env.amp + matrix, 0, 1)` and I = `env.init`. With I = 0 this is the plain envelope. With I > 0 the envelope starts and ends below the base line and crosses zero on the way (OM CS-80: initial level and attack level of the filter envelope).

*Style change while notes sound.* Times are recomputed from the unchanged positions at the next control step; levels and segments continue.

**R-E12 LFOs and vibrato.**

- **Rate and delay time** come from the LFO's style (`lfo{n}.style`) for the positions x of `lfo.rate` and `lfo.delay`:

  | Style | Rate f0(x) | Delay Td(x) | Source of the choice |
  | --- | --- | --- | --- |
  | J8 | `30·2^(−9.8·(1 − x))` Hz (0.034–30 Hz) | `POW(2; 0, 4)` s | SM: 30 Hz at the top, 9.8 octaves; delay 4 s at the top. Delay law D |
  | J6 | `EXP(0.3, 20)` Hz | `POW(2; 0, 2)` s | OM Juno-60: 0.3–20 Hz, delay 0–2 s. Laws from the owner's VJN6 |
  | P5 | `EXP(0.04, 20)` Hz | `POW(2; 0, 5)` s | OM: 0.04–20 Hz. The reference has no delay; range D |
  | OB | `EXP(0.1, 20)` Hz | `POW(2; 0, 5)` s | OM: 0.1–20 Hz. Delay D |
  | M12 | `EXP(0.05, 40)` Hz | `POW(2; 0, 5)` s | D (the manual gives steps 0–63, no frequencies; uncertain) |
  | CS | `EXP(0.7, 60)` Hz | `POW(2; 0, 5)` s | OM p.53: sub-oscillator 0.7–60 Hz. Delay D |
  | MM | `EXP(0.1, 100)` Hz | `POW(2; 0, 5)` s | OM: 0.1–100 Hz. Delay D |
  | P6 | `EXP(0.033, 50)` Hz | `POW(2; 0, 8)` s | OM Polysix: modulation generator range and delay up to about 8 s |
  | PS | `EXP(0.1, 100)` Hz | `POW(2; 0, 5)` s | OM PS-3300: MG-1 reaches the audio range, MG-2 0.3–10 Hz. Range and delay D |

  `f = f0 · 2^(4·matrix)`, clamped to 0.01…200 Hz. With `lfo.sync` on, the LFO runs one cycle per note value of `lfo.div` at the current tempo (R-A2), and style and matrix do not affect the rate. A style change while notes sound changes rate and delay time at the next control step; the phase continues.
- **Waveforms** over the phase φ ∈ [0, 1), output −1…+1: Triangle `4φ` for φ < 0.25, `2 − 4φ` for φ < 0.75, else `4φ − 4`; Sine `sin(2πφ)`; Saw up `2φ − 1`; Saw down `1 − 2φ`; Square +1 for φ < 0.5, else −1; Random: a new uniform value in −1…+1 at every phase wrap, held; Noise: a new uniform value at every control step; Sample: at every phase wrap the value of `lfo.sampleSrc`, clamped to −1…+1, held (OM Matrix-12 p.132–138; OM Jupiter-8, OB-Xa, Memorymoog, CS-80 for the single shapes).
- **Lag** (`lfo.lag`): the waveform passes a one-pole low-pass with τ = 0.1/f.
- **Scope:** Voice: every voice has its own phase and delay; at `prepare` the phase of voice j is j/16. Layer: one phase and one delay for all voices of the layer; phase 0 at `prepare`.
- **Retrigger:** Off: the phase runs freely. Single: the phase is set to `lfo.phase` when a note starts while no other key of the layer is held (Layer scope) or when a note starts on a free voice (Voice scope). Multi: at every note start of the layer or the voice.
- **Delay:** `g = clamp((t/Td − 0.25)/0.75, 0, 1)`, Td from the table above, t the time since the last delay start; g = 1 for Td = 0. A delay start is a note start under the Single condition above, whatever `lfo.retrig` says (OM Juno-60, Jupiter-8, Polysix: delay restarts with the first key).
- **Output:** `lfo_n = wave · g · clamp(lfo.amp + matrix, 0, 1)`.
- **Vibrato LFO:** one per layer, free-running, rate `vib.rate`, waveforms Sine, Triangle, Square and Random as above; its value is `vib`. Depth in cents: `vibCents = c(vib.depth) + rise·( c(vib.wheel)·wheel + c(vib.press)·pressure )`, c the depth law with `vib.curve` and full scale 1200 cents (R-M3). `rise` runs linearly from 0 to 1 in `vib.rise` from the moment wheel or pressure leaves 0, and returns to 0 when both are 0 (OM Jupiter-8: LFO modulation with rise time; OM OB-Xa: performance LFO on the lever; OM Matrix-12: vibrato LFO; OM CS-80: after-touch to the sub-oscillator depth).

**R-E13 Ramps, tracking generators, lag.**

- **Ramp** (four per voice): the value rises linearly from 0 to 1 in `ramp.time` after its trigger and stays at 1. Triggers follow the Single, Multi and LFO rules of R-E11, including `gated` (OM Matrix-12 p.139–141).
- **Tracking generator** (three per voice): the input source value s is mapped to u: u = s for sources with the range 0…1, u = (s + 1)/2 for sources with the range −1…+1. The output is the straight-line interpolation through (0, p1), (0.25, p2), (0.5, p3), (0.75, p4), (1, p5), range 0…1 (OM Matrix-12 p.122–127).
- **Lag** (one per voice): follows the value of `lag.src`. With `T_L = 0.001·30000^(clamp(lag.rate + matrix, 0, 1))` s: Linear: the output moves toward the input at 1/T_L per second; Exponential: one-pole low-pass with τ = T_L/3; Equal time: each input change of more than 0.001 starts a straight segment that reaches the new value after T_L. With `lag.legato` on, the output jumps to the input at every note start under the Single condition of R-E11 (OM Matrix-12 p.117–122).

**R-E14 Order of evaluation.** At each control step, per voice: glide, then lag, ramps, LFOs, envelopes, tracking generators. Every matrix sum and every panel modulation uses the source values of the previous control step, so the result does not depend on the order of the slots.

**R-E15 Voices.** Per layer; `voice.count` voices are available, numbered 0 upward.

- **Poly, note start:** Rotate: take the free voice that has been free for the longest time. Reassign: if a voice, free or releasing, last played this note, take it; otherwise as Rotate. Reset: take the free voice with the lowest number (OM Matrix-12: ROTATE, REASSIGN, RESET; OM Memorymoog: cyclic, cyclic with memory, reset).
- **No free voice:** take the releasing voice with the lowest contour; if none is releasing, the voice whose note started first. The voice is not faded: its envelopes continue from their levels under the start rules of R-E11, its filter state stays, its pitch moves to the new note under R-E16.
- **Same note again:** a note start for a note that a voice of this layer still holds restarts that voice.
- **Damp** (`voice.damp`): when a note starts while no other key of the layer is held, every releasing voice of the layer gets T_R = 20 ms for its Envelope 2 (OM Jupiter-8: POLY 2; OM CS-80: sustain mode II).
- **Solo:** one voice. The layer keeps the list of held keys; the sounding key is the last pressed, the lowest or the highest (`voice.priority`). When the sounding key is released and others are held, the pitch moves to the next one by priority. With `voice.legato` off every change of the sounding key is a note start; with it on, a change while another key is held moves the pitch without a note start (OM Jupiter-8: SOLO; OM Memorymoog: MONO with priorities and single or multiple triggering).
- **Unison:** like Solo, but U = min(`voice.uniVoices`, `voice.count`) voices play the key. Voice i = 0…U−1 gets `uni = voice.uniDetune·(2i/(U − 1) − 1)` cents and `gu = 1/√U`. Outside Unison, uni = 0 and gu = 1 (OM Jupiter-8, Prophet-5, OB-Xa, Polysix: UNISON; OM Memorymoog: 1 to 6 voices).
- **Chord** (`voice.chord` on): in Poly every key starts one voice per offset of the layer's chord (§4.4), at key + offset. In Unison the U voices are dealt to the chord offsets in turn (voice i plays offset i mod the number of offsets). In Solo the chord is ignored (OM Polysix, OB-Xa, Memorymoog: chord memory).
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

**R-E18 Layer effects.** At `fs`, on the stereo sum of the layer's voices, in the fixed order ring modulator, resonators, effect slot 1, effect slot 2, delay. A block that is off is bypassed and costs no processing.

- **Ring modulator** (`ring.on`; OM CS-80 p.53: ring modulator on the summed signal with SPEED, MODULATION and an attack/decay envelope on the speed): `out = x·((1 − d) + d·sin(2π·θ))`, d = `ring.depth`, θ' = `ring.speed · 2^(ring.envDepth·ar)`. `ar` rises linearly from its current value to 1 in `ring.attack`, then falls with `ar' = −ar/(ring.decay/5)`; it starts when a note starts while no other key of the layer is held. Ranges are D.
- **Resonators** (`res.on`; OM PS-3300: three band-pass resonators per unit, modulated by a triangle generator): per channel, three band-pass filters (state-variable, Q = 5, peak gain 1) in parallel at `f_i = res.f{i} · 2^(±res.depth·tri)`, tri a triangle LFO (−1…+1) at `res.rate`, with the sign + for resonators 1 and 3 and − for resonator 2. `out = (1 − mix)·x + 1.5·mix·(bp1 + bp2 + bp3)`. Q, sign pattern and gains are D.
- **Effect slots 1 and 2** (`fx{k}.type`). The two slots are identical and run in series; the same effect can be chosen in both. s = `fx{k}.speed`, d = `fx{k}.depth`. Every wet path is a delay line with at least linear interpolation, followed by a two-pole low-pass at 9 kHz. `m` is the mono sum (L + R)/2 of the slot's input. `out = (1 − fx.mix)·x + fx.mix·y`, y as below.

| Effect | Modulation | Delay | Output y | Source of the choice |
| --- | --- | --- | --- | --- |
| J6 Chorus I | triangle, `0.513·4^(s − 0.5)` Hz | L: `3.3 + 3.8·d·tri` ms, R: `3.3 − 3.8·d·tri` ms, floor 0.5 ms | `yL = x_L + 1.12·wet_L`, `yR = x_R + 1.12·wet_R`, both wet paths fed with m | OM Juno-60: chorus I. Values from the owner's VJN6 |
| J6 Chorus II | triangle, `0.863·4^(s − 0.5)` Hz | as Chorus I | as Chorus I | as above |
| J6 Chorus I+II | sine, `9.5·4^(s − 0.5)` Hz | L: `3.3 + 0.4·d·sin` ms, R: `3.3 − 0.4·d·sin` ms | as Chorus I | as above |
| P6 Chorus | triangle, `EXP(0.2, 8)` Hz over s | `6 + 6·d·tri` ms, floor 1 ms, one line fed with m | `yL = x_L + wet`, `yR = x_R − wet` | OM Polysix: effects chorus, phase, ensemble with SPEED/INTENSITY. Values D |
| P6 Phase | triangle, `EXP(0.1, 10)` Hz | `1 + 1.6·d·tri` ms, floor 0.2 ms, one line fed with m plus 0.3 × its own output | `yL = x_L + wet`, `yR = x_R + wet` | as above |
| P6 Ensemble | three phases i at 0°, 120°, 240°; slow sine `0.6·4^(s − 0.5)` Hz and fast sine `6·4^(s − 0.5)` Hz | line i: `5 + 2·d·(1.5·sin_slow,i + 0.25·sin_fast,i)` ms, each fed with m | `yL = x_L + 0.7·(w1 + 0.5·w2)`, `yR = x_R + 0.7·(w3 + 0.5·w2)` | as above |
| CS Chorus | sine, `EXP(0.5, 5)` Hz | L: `4 + 4·d·sin` ms, R: `4 − 4·d·sin` ms, floor 0.5 ms | `yL = (x_L + wet_L)·(1 − 0.2·d·(1 + sin)/2)`, `yR = (x_R + wet_R)·(1 − 0.2·d·(1 − sin)/2)` | OM CS-80 p.53: tremolo/chorus section, chorus about 0.5–5 Hz. Values D |
| CS Tremolo | sine, `EXP(5, 20)` Hz | none | `yL = x_L·(1 − d·(1 + sin)/2)`, `yR = x_R·(1 − d·(1 − sin)/2)` | OM CS-80 p.53: tremolo about 5–20 Hz. Values D |

  At s = 0.5 and d = 0.5 the three J6 effects have their reference rates and depths. A change of type clears the slot's delay lines and fades y in over 20 ms.
- **Delay** (`dly.on`; not on any reference synth; the owner's requirement). One delay line per channel, both with the same time.
  - Time: free mode (`dly.sync` off): `dly.time`. Synced mode: `60/tempo × q × f` seconds, q = 1, 0.5, 0.25 quarter notes for `dly.note` = 1/4, 1/8, 1/16 and f = 1, 2/3, 1.5 for `dly.feel` = Straight, Triplet, Dotted; tempo as in R-A2. The time is clamped to 1 ms … 3,000 ms.
  - Loop: `w = x + fb·LP(line output)`, written to the line; `fb` = `dly.feedback`/100. `LP` is a one-pole low-pass at `20000·(500/20000)^decay` Hz, decay = `dly.decay`: at 0 the repeats keep their treble (20 kHz), at 1 each repeat is filtered at 500 Hz. So feedback sets how many repeats are heard, and decay sets how quickly they get darker.
  - `out = x + dly.mix·(line output)`.
  - A change of the delay time crossfades over 50 ms from the old tap to the new one; it does not bend the pitch of the repeats. Switching the delay off mutes its output at once and clears the line.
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

**R-E19 Output.** `out = 10^(p.volume/20) · (gA·layerA + gB·layerB)`, then clipped to ±1.0. A mono host bus gets (left + right)/2.

**R-E20 Voice variation.** All random values come from xorshift32 generators (shifts 13, 17, 5), one per layer and voice, seeded with `0x9E3779B9 · (1 + 64·layer + voice)` modulo 2³², replaced by 1 if zero. `u` is one draw mapped to [−1, 1); `g` is `0.866·(u + u + u + u)` (unit variance). Drawn once per voice at `prepare`, in this order: the oscillator spreads g for Oscillators 1–3; `cdev` = 20·g cents (cutoff); `rdev` = g (resonance: k, Q or K is multiplied by `1 + 0.03·v·rdev`); `tdev` = g (envelope times); `ldev` = g (level). The PS style draws its 12 pitch-class values from a generator seeded with `0x9E3779B9 · (4096 + layer)`. Start phases, drift targets, noise and random LFO values use the voice's generator afterwards. With v = 0 all voices are identical except for start phases and noise.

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
| 18–22 | LFO 1, 2, 3, 4, 5 | lfo_n, −1…+1 | voice or layer (`lfo.scope`) |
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

**R-A1 Arpeggiator.** While `p.arp.on` is on, keys in the range of the target layers (`p.arp.target`, R-E17) do not play directly; they form the note list.

- The pattern is built from the held keys: Up: ascending; Down: descending; Up/Down exclusive: ascending then descending, the top and bottom notes played once per cycle; Up/Down inclusive: ascending then descending, the top and bottom notes played twice in a row; Random: at each step a uniformly drawn note of the pattern. With `p.arp.range` = R the ascending pattern is the held keys repeated R times, each repetition one octave higher, and Down is its reverse (OM Jupiter-8: UP, DOWN, U&D, RND, range 1–4; OM Juno-60, Polysix: up, down, up/down). The modes are the owner's decision; other modes of the references (as played, first-to-last) are left out.
- Each step starts one note with the velocity of its key and ends it after `p.arp.gate` of the step length. At 100 % the note ends when the next begins.
- `p.arp.latch` on: when a key is pressed while no other key is held, the list is cleared first; released keys stay in the list (OM Jupiter-8: HOLD; OM Polysix: LATCH). Switching latch or the arpeggiator off releases all its notes.
- With `voice.chord` on, each arpeggio step plays the chord (R-E15).
- An empty list plays nothing. A list change takes effect at the next step; the pattern position is kept modulo the new length.

**R-A2 Tempo and note values.**

- Tempo: the host's tempo when the host provides one, else `p.tempo`.
- Division list, in this order, with its length in quarter notes: 8/1 = 32, 4/1 = 16, 2/1 = 8, 1/1 = 4, 1/2. = 3, 1/2 = 2, 1/2T = 4/3, 1/4. = 1.5, 1/4 = 1, 1/4T = 2/3, 1/8. = 0.75, 1/8 = 0.5, 1/8T = 1/3, 1/16. = 0.375, 1/16 = 0.25, 1/16T = 1/6, 1/32 = 0.125.
- While the host transport runs, synced arpeggiator steps and synced LFO phases are locked to the host position: a step starts whenever the position in quarter notes crosses a multiple of the step length. When the transport is stopped or absent, the arpeggiator clock starts with the first key; synced LFOs run freely at the tempo.
- With `p.arp.sync` off, the arpeggiator runs at `p.arp.rate` steps per second, starting with the first key.

### 7.4 MIDI and controllers

**R-C1 Reserved controllers.** These controller numbers have fixed functions and cannot be learned: 1 mod wheel, 4 pedal 1, 11 pedal 2, 64 sustain pedal, 120 all sound off (all voices free at once), 123 all notes off (all keys up, hold cleared), 0 and 32 (bank select, ignored), 121 (reset controllers: wheel, bend, pressure, pedals to rest, sustain off), 122 and 124–127 (ignored).

**R-C2 CC map.** Any other controller number can be assigned to any parameter (F-8). A value n (0…127) sets the position n/127 for continuous parameters; for `CHOICE` and `INT` parameters with c values, the value index `min(c − 1, ⌊n·c/128⌋)`; for switches, on for n ≥ 64. The edit is reported to the host as a parameter change. Default map (layer A parameters): 7 `p.volume`, 74 `a.flt.cutoff`, 71 `a.flt.reso`, 73 `a.env2.attack`, 72 `a.env2.release`, 5 `a.glide.time`, 93 `a.fx1.mix`, 94 `a.dly.mix`. The CC map belongs to the settings, is saved in the plugin state and in `settings.json`, and is not changed by loading a preset. Controller messages are accepted on all channels.

**R-C3 Soft takeover.** With the setting on, a controller changes its parameter only after its value has passed or equalled the parameter's current position once since the parameter was last changed by anything else.

**R-C4 Performance messages.** Pitch bend: `bend = clamp((value − 8192)/8191, −1, 1)`. Channel pressure and polyphonic key pressure: value/127; a voice uses the polyphonic pressure of its key once one has arrived since its note start, else the channel pressure (OM CS-80: polyphonic after-touch). Release velocity is taken from note-off messages; a note-on with velocity 0 is a key-up with release velocity 64. Sustain pedal: on for values ≥ 64. Mod wheel, pedals: value/127. All of them act on both layers, filtered by `layer.channel`.

**R-C5 Velocity curve.** `vel = (velocity/127)^q`, q = 0.5 for Soft, 1 for Linear, 2 for Hard.

**R-C6 Program change.** With the setting on, program change n loads the n-th preset (0-based) of the browser's full list in its sort order (§5.2), as in F-2. Numbers beyond the list are ignored.

**R-C7 MIDI output.** The plugin sends no MIDI.

### 7.5 Interface

**R-U1 One control per parameter.** Every parameter of §4.2 and §4.3 has exactly one control, in the panel named in §4 and §5. Continuous parameters are knobs (in the header and the matrix: horizontal sliders); `CHOICE` parameters are selectors (two or three choices: a segmented switch; more: a drop-down list); `SW` parameters are toggle buttons; `INT` parameters are steppers with a number. Each control has a visible label.

**R-U2 Operating a control.**

- Knob or slider: dragging 200 px moves the position from 0 to 1 (vertical for knobs); with Shift held 2,000 px. The mouse wheel changes the position by 0.01 per notch, with Shift by 0.001. A double click sets the default. With keyboard focus: Up/Right +0.01, Down/Left −0.01, with Shift ±0.001, Page Up/Down ±0.1, Home and End the ends, Delete the default, Enter opens "Enter value…".
- "Enter value…" accepts a number in the unit the control shows (Hz, kHz, ms, s, cents, semitones, octaves, %, dB) and sets the nearest position; an unreadable entry leaves the value unchanged.
- Selectors and steppers: a click opens the list or steps; Up/Down change the choice; the mouse wheel steps.
- Toggle buttons: click or Space.
- Every gesture is one host gesture (begin, changes, end) and one undo step.

**R-U3 Styles never change the set of controls.** No control appears, disappears or moves when a style or a mode changes, and no position changes. Controls without effect are dimmed and stay operable (§5.3).

**R-U4 Value display.** The status line shows the value in engine units, computed with the current style and curve: times in ms below 1 s and in s above, with three significant digits; frequencies in Hz below 1 kHz and kHz above; depths in cents below 100 cents and in semitones above; ratios in %.

**R-U5 Host and engine feedback.** Controls follow parameter changes from the host, MIDI controllers, undo and preset loads within 50 ms. Meters, the playing step, pressed keys and assign-mode rings are refreshed at most 30 times per second from a lock-free snapshot; no drawing code runs on the audio thread. With the Animations setting off, pulsing and fades are replaced by static states and the refresh rate of meters drops to 10 per second.

**R-U6 Theme tokens.** Every colour, font size, corner radius and line width used by the interface comes from one table of named theme values, and every control is drawn by a look class that is separate from the class that handles its behaviour. Version 1 ships one theme; a later version can add themes and other control looks without touching behaviour.

**R-U7 Undo.** The plugin keeps the last 100 undo steps per instance: control gestures made in the editor, matrix assignments, preset loads, recipe loads, Init, Copy and Swap layer, chord learning. Parameter changes from the host or from MIDI controllers are not undo steps. Undo and Redo restore the affected values and report them to the host as parameter changes. A new step clears the redo list. The history is not saved in the state.

**R-U8 Modified mark.** The patch counts as modified from the first change of any parameter or patch datum after a load or save, whatever the origin of the change, until the next load or successful save.

### 7.6 Presets and state

**R-P1 Loading** follows §4.5 for preset files, factory presets and the plugin state alike: unknown IDs are ignored, missing ones take their default, values are clamped, unknown choice labels take the default.

**R-P2 Round trip.** Saving the plugin state and loading it into a new instance restores every parameter position, the patch data of §4.4, the settings of §4.6, the selected layer and view, and the modified mark. A render of the same MIDI input after the round trip equals the render before it, sample for sample.

**R-P3 Factory presets** cannot be overwritten, renamed or deleted. Saving a patch under a factory name creates a user preset.

**R-P4 Settings file.** `settings.json` is written within 1 s after a setting or the CC map changes, as a whole file through a temporary file and rename. A missing or unreadable file means defaults, without a message. A new instance reads the file; a restored instance uses its state instead.

## 8. Edge cases

| Case | Behaviour |
| --- | --- |
| No notes, no voices sounding | Output is digital silence (exactly 0) once every effect tail has fallen below −120 dBFS; effects are then not computed |
| More notes than voices | R-E15 stealing; the voice counter in the header never exceeds `voice.count` per layer |
| `voice.count` lowered while more voices sound | The voices with the highest numbers above the new count are released with T_R = 20 ms |
| `voice.uniVoices` greater than `voice.count` | U = `voice.count` (R-E15) |
| Key mode changed while notes sound | All voices of both layers get a 10 ms fade-out and become free; held keys do not sound until pressed again |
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
| Full load | Key mode Layer; both layers with `voice.count` 16 and 16 notes held each (32 voices): every oscillator with sawtooth and pulse on at level 1 and PWM from LFO 2 at depth 0.5; sub and noise at level 1; sync on; cross-modulation from Osc 3 at amount 0.3 to Osc 1 and the filter; high-pass 12 dB with link on; filter mode LP4 at resonance 0.5; all five envelopes and all five LFOs (scope Voice) used by matrix slots; all 20 matrix slots filled; ring modulator, resonators, both effect slots (P6 Ensemble, J6 Chorus I) and the delay on. Run nine times, each with every style selector of both layers set to one of the nine styles | ≤ 30 % in every run |
| Eight voices | Init patch with Osc 2 at level 1 and +7 cents, resonance 0.3, slot 1 J6 Chorus I; 8 notes held | ≤ 8 % |
| Idle | Init patch, no notes, after all tails have ended | ≤ 1 % |

- These limits are checked in CI on a GitHub-hosted `ubuntu-24.04` runner with the same numbers (D: the runner is taken as no slower per core than the reference machine; this is uncertain, so the owner confirms the limits once on the reference machine, §15).
- **Only what sounds is computed** (binding): free voices; layer B in Single; an oscillator whose level is 0 and that is not needed as sync master, cross-modulation source, sub-oscillator clock or post-filter sine; sub, noise, high-pass and effect blocks that are off or at zero; envelopes 3–5, LFOs, ramps, tracking generators and the lag when no panel route and no matrix slot uses them. Skipping must not change the output of what does sound.
- Voices are processed in groups with SIMD instructions (at least 4 voices per group with SSE2 on x86-64 and NEON on arm64) in single precision.
- Editor: while open and idle it uses at most 2 % of one core on the reference machine; with meters and animations running at most 5 %. Opening the editor takes at most 500 ms. No drawing on the audio thread (R-U5).
- Loading a preset takes at most 50 ms from the click to the new sound being playable. Filtering 2,000 presets in the browser takes at most 100 ms per keystroke.
- Memory: at most 200 MB per instance.
- The audio thread never allocates, locks, logs or touches files (the template's `docs/REALTIME_RULES.md`).

### 9.2 Platforms and formats

- macOS 11 or later, universal binary: VST3, AU, Standalone. Windows 10 or later, x64: VST3, Standalone. Linux x64 (Ubuntu 22.04 or later): VST3, LV2, Standalone. Further formats that the template builds without extra work (CLAP) are included.
- One stereo output bus, no audio input, MIDI input, no MIDI output. Mono output layouts are supported (R-E19).
- `pluginval` at strictness level 10 passes for the VST3 on all three systems and for the AU on macOS (the template's validation jobs).

### 9.3 Plugin identity

Set through the template's variables before the first build and never changed afterwards: company name "Marco Funk", bundle prefix `com.marcofunk`, manufacturer code `Mfnk`, plugin name and target `PolySub`, plugin code `Psub`, type instrument, version 1.0.0, description "Polyphonic synthesizer with nine classic characters". The template's placeholder check must pass.

### 9.4 Binding technical constraints

- **Base:** this repository, which is the AudioPluginsTemplate (JUCE 9, CMake, C++20, AudioPluginsCore 2.0.0, Catch2, pluginval). The plugin is created with `scripts/new-plugin.sh PolySub Psub instrument`; the two example plugins are removed. No source code is taken from any other project.
- **Engine library:** everything of §7.1 to §7.4 except host and file access lives in one static library `polysub_core` that does not include or link JUCE, so that it can later be compiled for other targets (a web version). The plugin target wraps it.
- **Interface:** native JUCE components. No web view.
- **One parameter table:** a single table in the code defines ID, name, law, default, discreteness and panel for all 820 parameters. The host parameter layout, the engine, the interface, the preset reader and the generated file `docs/PARAMETERS.md` all come from it.
- **Threads:** the engine is called only from the audio thread. The editor and the host talk to it through the parameter tree and through lock-free, allocation-free queues (the template's `tmpl::SpscQueue`). Patch data that are not parameters (the chords) are exchanged as whole immutable blocks.
- **No audio running:** the editor, presets, undo, MIDI learn and state calls work the same when the host does not call the audio callback.
- **Numerics:** no fast-math compiler options. With voice variation 0 and no modulation, every oscillator frequency is within ±0.2 cents of R-E3.
- **Test access:** test builds expose a test-only interface to inject a signal at the filter input, capture the signal at the mixer output, the high-pass output, the filter output and the voice output, read each voice's frequencies, fc, k (or Q, K), envelope levels and segments, LFO values and phases, and set the variation generator's results directly.

### 9.5 Accessibility

Full keyboard operation (F-14) with a visible focus ring; every control exposes its name and value text through the platform accessibility interface of JUCE; text contrast at least 4.5:1 against its background; every control is at least 24 × 24 px at 100 % scale; no information is carried by colour alone (source dots also show the source's initial letters in the tooltip and in the Matrix view).

### 9.6 Licences and other

- `docs/LICENSES.md` lists every shipped component with its licence (JUCE, VST3 SDK, the font, AudioPluginsCore). The repository's licence stays as in the template; this spec does not change it.
- English only. No network access, no telemetry, no update check. The font is bundled; nothing is loaded at run time except presets and settings.

## 10. External services

None. The plugin uses no online service and needs no credentials. The host is the only external system: it supplies audio callbacks, MIDI, tempo and transport, parameter automation and state storage. Tests replace the host with the template's offline renderer (`tmpl_test`) and with `pluginval`.

## 11. Visual direction

- **Basis:** the clickable draft "PolySub – Oberfläche" (three views, signal path from left to right, modulation strip, dark panel). The interface is flat and calm: no photo-realistic hardware, no wood, no screws.
- **Colours** (theme Standard, as named theme values, R-U6): window `#16191a`, panel `#232728`, raised element `#33383a`, line `#45494b`, text `#f1efe9`, secondary text `#b9bcb8`, accent `#17666f`, accent highlight `#8fd6dd`, warning (clip mark) `#ff9350`.
- **Source colours** on chips, dots and rings: Env 1 `#ff9350`, Env 2 `#62c9ff`, Env 3–5 `#ffb98a`, LFO 1 `#cbe14e`, LFO 2 `#ff8dc0`, LFO 3–5 `#e3ee9a`, Velocity and Release velocity `#bca8ff`, Pressure `#ffd75e`, Mod wheel, Bend and Pedals `#6be3b9`, Key, Lag, Tracks, Ramps and Vibrato `#8fd6dd`.
- **Type:** Barlow Semi Condensed (SIL Open Font License), bundled; labels 12 px, values 13 px, headings 15 px at 100 % scale.
- **Controls:** knobs are a ring with a pointer line and a value arc; the arc of a bipolar control starts at 12 o'clock. Style choosers look different from ordinary selectors: a filled accent button with the style label, so that the nine-way character choice is recognisable at a glance in every panel.
- **Tone of text:** short, plain, musician's words ("Cutoff", "Resonance", "Glide"), sentence case, no jargon from circuit design.

**What changes against the clickable draft.**

1. The header badge "Original / Free" and the chooser for a whole model are gone. In their place every stage has its own style chooser, and the Sound view has the All styles selector.
2. Style labels are the short codes J8 to PS with the reference named in the chooser, not city-and-year names.
3. The effects panel no longer has one selector (Off/Chorus/Ensemble/Phaser/Flanger/Resonator). It has five boxes: ring modulator, resonators, two effect slots with named effects, and the delay. There is no flanger.
4. The top area of the Sound view holds oscillators, filters and amplifier; envelopes, LFOs, cross-modulation, effects, performance, voice settings and modifiers are tabs below it, because five envelopes and five LFOs do not fit a single row.
5. The modulation strip shows all 27 sources, not seven.
6. All labels are English.
7. Unchanged: the three views Play, Sound and Matrix, layers A and B, the eight macros with their names, the preset search by name and category, assign-by-drag with rings and dots.

## 12. Out of scope

- Exact emulation of any reference instrument, component tolerances per unit, calibration procedures, and accuracy targets against hardware. That is the job of the dedicated VSX projects.
- Reverb (the owner's decision). Any effect not listed in R-E18.
- A web version, a mobile version, AAX. The engine library is kept free of JUCE so that a web version can follow.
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
- The features of Appendix C, unless the owner moves them into scope before the build starts.

## 13. Acceptance criteria

Every criterion is an automated test whose name contains its ID. Engine criteria are Catch2 tests against `polysub_core` and, where they need the host side, against the plugin through the template's offline renderer. Interface criteria drive the real editor in a test process (under `xvfb` on Linux): they find controls by component ID, which equals the parameter ID, and send mouse and key events. Unless stated: `fs` = 48 kHz, oversampling 2×, voice variation 0, Init patch, layer A, note 60, velocity 127. "Within x %" refers to the value given by the rule. Tolerances for times include ± one control step.

### 13.1 Data

| ID | Criterion |
| --- | --- |
| AC-D1.1 | Given the built plugin, when its parameters are listed, then there are exactly 820, with the IDs, order, discreteness and defaults of §4.2 and §4.3, and `docs/PARAMETERS.md` lists the same |
| AC-D1.2 | Given every parameter with a law in §4, when its position is 0, 0.5 and 1, then its value is the law's value within 0.01 % (for example `flt.cutoff`: 20 Hz, 632.5 Hz, 20 kHz; `osc1.fine` at 0.75: +25 cents) |
| AC-D1.3 | Given a patch with name, category, author, comment and chords at their limits (§4.4), when it is saved as a preset and loaded, then all of them are restored unchanged; a 33-character name is cut to 32 |

### 13.2 Sound engine

| ID | Criterion |
| --- | --- |
| AC-E1.1 | Given a 10 s MIDI file with notes, controllers and parameter automation, when it is rendered with block sizes 1, 64, 1,000 and 8,192, then all renders are identical sample for sample |
| AC-E1.2 | Given the same input, when it is rendered twice in new instances, then the renders are identical sample for sample |
| AC-E1.3 | Given oversampling 2× and 4×, when the latency is read, then it equals the decimator's group delay reported by the test interface, and a change of the setting frees all voices |
| AC-E1.4 | Given `flt.cutoff` jumping from 200 Hz to 5 kHz, when fc is read per control step, then it reaches 63 % of the way after 5 ms ± 1 ms |
| AC-E2.1 | Given the Init patch, when one note is held, then the output peak is −15.9 dBFS ± 0.5 dB |
| AC-E3.1 | Given notes 21, 60 and 108, each `feet`, `semi` −12/0/+12, `fine` ±100 cents, `layer.transpose` ±24, `layer.detune` ±100 cents, master tune ±100 cents and `p.scale` of the note's pitch class ±100 cents, one at a time, then the measured frequency is within ±0.2 cents of R-E3 |
| AC-E3.2 | Given `bend.up` 7 and `bend.down` 12, when bend is +1 and −1, then the pitch moves +7 and −12 semitones ± 1 cent; with `osc2.bendSw` off Oscillator 2 does not move |
| AC-E3.3 | Given `osc2.kbd` off and `osc2.low` on at 8′, then Oscillator 2 runs at 2.04 Hz ± 1 % for every key |
| AC-E4.1 | Given each waveform alone at 110 Hz, then harmonics 1–10 have the levels of the ideal waveform within ±0.5 dB (sawtooth 1/n; square 1/n odd; triangle 1/n² odd) and the sine has all other components below −60 dB |
| AC-E4.2 | Given a sawtooth at note 84, then every alias component below 20 kHz is at least 60 dB below the fundamental at 48 kHz and at least 70 dB below at 96 kHz |
| AC-E4.3 | Given each oscillator style, when `pw` is 0, 0.5 and 1, then the measured duty cycle is 0.5, (0.5 + pwMax)/2 and pwMax within ±0.005; for MM and P6 at `pw` = 1 the output is below −80 dBFS after 1 s |
| AC-E4.4 | Given `pwmSrc` LFO 1, `pw` 0.5 and `pwmDepth` 0.5, then the duty cycle swings between 0.5 and pwMax; given two enabled waveforms, the oscillator signal is their sum divided by √2 within 0.1 dB |
| AC-E5.1 | Given v = 1, then each oscillator's fixed deviation read through the test interface equals σ·g of R-E5 and R-E20 for its style within 0.01 cent, and its drift stays within ± the style's drift; for J6 both are exactly 0 |
| AC-E5.2 | Given Oscillator 1 in style PS, v = 1, notes 48 and 60 held for 10 s, then the phase relation between the two voices' oscillators changes by less than 0.001 cycles; in style J8 it changes by more than 0.01 cycles |
| AC-E5.3 | Given `osc1.style` J6, `osc2.style` OB, `osc3.style` PS and v = 1, then Oscillator 1 has zero deviation, Oscillator 2 has its own per-voice deviation and Oscillator 3 the pitch-class deviation; with sync on, Oscillator 2's waveform repeats with Oscillator 1's period |
| AC-E5.4 | Given a held note, when an oscillator style changes, then the oscillator's phase is continuous across the change (no jump greater than one sample's advance) |
| AC-E6.1 | Given `sub.oct` −1 and −2, then the sub-oscillator's frequency is f1/2 and f1/4 and its edges fall within one oversampled sample of Oscillator 1's wraps |
| AC-E6.2 | Given noise alone, then its RMS before the filter is 0.4 ± 0.5 dB for both colours, and the pink spectrum falls by 3 dB ± 0.5 dB per octave between 100 Hz and 10 kHz |
| AC-E6.3 | Given three oscillators at level 1 with identical phase, then the mixer output peaks at 3.0 ± 0.1 before the filter; a level position of 0.5 gives a gain of 0.25 |
| AC-E7.1 | Given Oscillator 2 a fifth above Oscillator 1 with sync on, then Oscillator 2's signal is periodic with Oscillator 1's period, and AC-E4.2's 48 kHz limit holds for it at note 72 |
| AC-E7.2 | Given `xmod.envAmt` at +0.25 with `toOsc1` on and e1 = 1 (forced), then Oscillator 1 is 12 semitones ± 5 cents higher; with `invert` on, 12 lower; with `xmod.src` Osc 2 and only `toOsc2` on, `xmod.oscAmt` has no effect on Oscillator 2 |
| AC-E7.3 | Given `xmod.lin` on, `xmod.oscAmt` 1 and a source at a constant +0.5 (forced), then f1 is multiplied by 3.0 ± 0.1 %; given `toFlt` on and m = 0.2, fc rises by one octave ± 0.1 % |
| AC-E8.1 | Given the 6 dB and the 12 dB high-pass (Q for r = 0, 0.5, 1), then the response at 0.25, 0.5, 1, 2 and 4 × fh is within ±0.5 dB of R-E8; with `hpf.link` on and `flt.envAmt` +2 octaves at e1 = 1, fh rises by 2 octaves |
| AC-E9.1 | Given each filter style, each mode it offers, r = 0 and r = 0.5, then the small-signal response at nine frequencies from fc/16 to 16·fc is within ±0.5 dB of R-E9 (fc = 1 kHz) |
| AC-E9.2 | Given J6, P5, OB (LP4), M12, MM and P6 with no input signal: at the style's self-oscillation position + 0.03 (at most 1) the output after 2 s holds a tone within ±50 cents of fc at more than −40 dBFS; at that position − 0.05 it is below −80 dBFS. Given J8, CS, PS and OB (LP2) at r = 1: below −80 dBFS |
| AC-E9.3 | Given each term of the cutoff equation alone at two values (envelope amount, LFO depth with each curve, key tracking, velocity, bend, pressure, both keyboard scalings, cross-modulation, matrix, macros 1 and 5), then fc read through the test interface is within 0.1 % of R-E9, and the clamps hold |
| AC-E9.4 | Given style CS with `flt.mode` LP4, HP3, BP4 and Phase, then the responses are those of LP2, HP2, BP2 and Notch; given style PS, every mode gives the LP2 response of Core C; `flt.mode` keeps its value |
| AC-E9.5 | Given a held note, when the style changes from J8 to CS, then the voice output falls to 0 and returns within 10 ms ± one control step, and no two successive output samples differ by more than 0.05; when it changes from J8 to P5, there is no fade and the filter state is continuous |
| AC-E9.6 | Given style OB and a 110 Hz sawtooth with fc = 2 kHz: in LP2 the output RMS at r = 0.8 is higher than at r = 0; in LP4 it is lower. Given style MM, fc = 5 kHz, r = 0 and a 110 Hz sine injected at the filter input, the total harmonic distortion at the filter output exceeds 5 % for an amplitude of 3 and is below 0.5 % for an amplitude of 0.05 |
| AC-E10.1 | Given `amp.velAmt` 0.5 and velocity 64 (Linear curve), then the gain factor is 0.752 ± 0.002; given `amp.lfoDepth` at depth 0.5, the level swings between 0.5 and 1; `kbd.levelHigh` +1 at note 96 gives +12 dB ± 0.1; `press.level` 1 without pressure gives −12 dB ± 0.1 |
| AC-E10.2 | Given `amp.pan` −1, 0, +1, then left/right gains are (1, 0), (0.707, 0.707), (0, 1) ± 0.001; with `amp.spread` 1 voices 0 and 1 sit at −1/8 and +1/8 |
| AC-E10.3 | Given `amp.sine` at 1 and the filter closed (cutoff 20 Hz, all levels 0), then the output is a sine at Oscillator 1's pitch; given `amp.envMode` Gate, the level rises and falls in 2 ms ramps |
| AC-E10.4 | Given a released note, then the voice is reported free one control step after its contour falls below 0.0005, and a free voice adds exactly 0 to the output |
| AC-E11.1 | Given each envelope style and positions 0, 0.5 and 1, then the attack from 0 to 1 takes T_A within 2 %, and the decay toward sustain 0 has fallen to 1/e after T_D/5 within 2 %; likewise the release |
| AC-E11.2 | Given style M12, then the attack is a straight line (maximum deviation from the line 1 % of full scale); given the other styles, the level at T_A/2 is the exponential's value for the style's target within 1 % |
| AC-E11.3 | Given Freerun and a key released during the attack, then decay completes before the release starts; given DADR and a held key, the release starts T_D after the decay began; given `reset` on, a retriggered envelope starts from 0; off, from its current level |
| AC-E11.4 | Given `trig` Single in Solo with legato playing, then the envelope does not restart; Multi restarts; LFO 1 with `gated` on restarts at each wrap of LFO 1 only while the key is held |
| AC-E11.5 | Given `env.init` 0.3 and `env.amp` 0.8, then the output starts at −0.24, peaks at 0.8 and returns to −0.24; `env.keyFollow` 1 at note 96 halves the times; `env.delay` 0.5 s delays the attack by 0.5 s |
| AC-E11.6 | Given a note in its decay, when its envelope's style changes, then the level is continuous and the remaining decay uses the new style's time for the unchanged position |
| AC-E12.1 | Given each LFO style and rate positions 0, 0.5 and 1, then the frequency is within 1 % of the table; the delay time at position 1 is the table's value and the gain follows the delay law |
| AC-E12.2 | Given each waveform, then its shape matches R-E12 (maximum error 0.02 at control-step resolution); Random changes only at wraps; Sample holds the sampled source value; `lag` smooths with τ = 0.1/f within 10 % |
| AC-E12.3 | Given scope Voice and Layer and retrigger Off, Single and Multi, then phases follow R-E12 (two voices started 100 ms apart share the phase in Layer scope and differ in Voice scope with Multi) |
| AC-E12.4 | Given `lfo.sync` on at 120 BPM and 1/4, then the rate is 2 Hz for every style; with the host transport running the phase is 0 at every quarter-note position |
| AC-E12.5 | Given `vib.wheel` at depth 100 cents, the wheel at 1 and `vib.rise` 1 s, then the vibrato depth rises linearly to ±100 cents in 1 s; with `osc2.lfoSw` off Oscillator 2 has none |
| AC-E13.1 | Given a ramp of 1 s, then its value is 0.5 after 0.5 s and 1 from 1 s on; Single does not restart it on a legato note |
| AC-E13.2 | Given tracking points 0, 1, 0, 1, 0 and a source sweeping its range, then the output is the triangle pattern through those points; for a bipolar source the centre maps to p3 |
| AC-E13.3 | Given the lag with a step input and T_L = 1 s, then Linear reaches the target after 1 s on a straight line, Exponential has covered 63 % after 0.33 s, Equal time reaches it after 1 s for a small and a large step |
| AC-E14.1 | Given a patch with 20 used slots, when the slots are stored in reverse order, then the render is identical sample for sample |
| AC-E15.1 | Given 4 voices and notes played one at a time: Rotate uses voices 0, 1, 2, 3, 0; Reset always uses voice 0; Reassign gives a repeated note its former voice |
| AC-E15.2 | Given 4 voices, 4 held notes and a fifth, then the voice whose note started first is taken, its envelope continues from its level and no output sample jumps by more than 0.2 |
| AC-E15.3 | Given `voice.damp` on and a chord in a 5 s release, when a new detached note starts, then the old voices are free within 150 ms |
| AC-E15.4 | Given Solo with keys 60, 64, 67 held in that order: Last sounds 67, Low 60, High 67; releasing 67 with Last returns to 64; with `voice.legato` on the return does not restart the envelopes |
| AC-E15.5 | Given Unison with 4 voices and 10 cents detune, then the voices sit at −10, −3.33, +3.33, +10 cents and each has the gain 0.5 |
| AC-E15.6 | Given a learned chord 0, 4, 7 and `voice.chord` on in Poly, then one key starts three voices at those offsets; in Unison with 6 voices each offset gets two voices |
| AC-E15.7 | Given the sustain pedal down, then released keys keep sounding until the pedal goes up; controller 123 releases everything; controller 120 frees all voices within one control step |
| AC-E16.1 | Given `glide.time` 1 s and a jump of 24 semitones: Linear arrives after 2 s, Equal time after 1 s, Exponential has covered 95 % after 1 s (± 2 %); Legato glides only when a key is held; `glide.gliss` gives 24 distinct semitone steps |
| AC-E17.1 | Given Split at 60, then note 59 sounds only layer B and note 60 only layer A; Layer sounds both; Single only A; `b.layer.channel` 2 makes B ignore channel 1; `p.balance` +1 silences B and leaves A at unity |
| AC-E18.1 | Given the ring modulator at depth 1 and 100 Hz on a 1 kHz sine, then the output holds 900 Hz and 1,100 Hz and the 1 kHz component is at least 40 dB below them; `ring.envDepth` 2 octaves raises the frequency to 400 Hz at the envelope's peak |
| AC-E18.2 | Given the resonators at mix 1, then the response peaks at `res.f1…3` within 2 % with a −3 dB width of f/5 ± 10 %; with depth 1 octave resonators 1 and 3 move up while 2 moves down |
| AC-E18.3 | Given each of the eight slot effects at speed 0.5 and depth 0.5, then the modulation rate is within 1 % and the minimum and maximum delay within 2 % of R-E18 (read through the test interface); at `fx.mix` 0 the slot's output equals its input sample for sample; the same effect in both slots works |
| AC-E18.4 | Given J6 Chorus I on a mono source, then the correlation between left and right is below 0.9; with the slot Off it is 1 |
| AC-E18.5 | Given the delay in free mode at 250 ms, feedback 50 %, decay 0 and an impulse-like note, then repeats arrive every 250 ms ± 1 sample and each is 6.0 dB ± 0.5 dB below the previous; with decay 1 the spectral centroid of each repeat is lower than that of the previous one |
| AC-E18.6 | Given the delay synced at 120 BPM, then the times are 500, 250 and 125 ms for 1/4, 1/8, 1/16 Straight, two thirds of those for Triplet and 1.5 times for Dotted, within 1 sample; at 30 BPM with 1/4 Dotted the time is 3,000 ms |
| AC-E18.7 | Given a sounding repeat, when `dly.time` changes from 250 to 300 ms, then the pitch of the repeats does not change (the measured frequency of a sine in the line stays within 1 cent) and the change completes in 50 ms ± one control step |
| AC-E18.8 | Given All styles set to each of the nine styles, then `ring.on`, `res.on`, `fx1.type`, `fx2.type` and `dly.on` have the values of the table in R-E18 and every `osc`, `flt`, `env` and `lfo` style of the layer is that style; no other parameter changed |
| AC-E19.1 | Given 32 loud voices, then no output sample exceeds ±1.0; `p.volume` −6 dB halves the output; a mono bus carries (L + R)/2 |
| AC-E20.1 | Given v = 0 and two voices playing the same note with forced equal phases and noise off, then their outputs are identical; given v = 1, the drawn deviations equal those of a reference implementation of R-E20's generator in the test |
| AC-E21.1 | Given each macro at +1 and −1, then the affected quantity changes as in R-E21 (for example macro 1: fc × 8 and ÷ 8; macro 3: T_A of Envelopes 1 and 2 × 8 and ÷ 8) and no parameter position changes |

### 13.3 Modulation

| ID | Criterion |
| --- | --- |
| AC-M1.1 | Given each of the 27 sources routed to Cutoff with amount 1 and curve Linear, when the source is driven over its range, then fc moves by 5 octaves times the source's range of R-M1 |
| AC-M2.1 | Given each of the 54 destinations with a constant source of 1 (Velocity 127) and amount +0.5, then the destination changes by half its full scale of R-M2 within 0.5 % |
| AC-M3.1 | Given `osc.lfoDepth` at position 0.5, then the depth is 600, 424.3, 300 and 150 cents (± 0.5 %) for Linear, Soft, Quadratic and Cubic; at 0 it is 0 and at 1 it is 1,200 for all four; changing `osc.lfoCurve` leaves the position of `osc.lfoDepth` unchanged. The same holds for `flt.lfoDepth` (5 octaves), `amp.lfoDepth` (100 %) and the three vibrato depths |
| AC-M3.2 | Given a slot with amount −0.5 and curve Quadratic, then its contribution is −0.25 × source; two slots to the same destination add |
| AC-M3.3 | Given host automation writing position 0.3 to `osc.lfoDepth`, then the depth is 1,200 × 0.3^p cents for the current curve; a MIDI controller value of 64 sets position 64/127 |

### 13.4 Arpeggiator and tempo

| ID | Criterion |
| --- | --- |
| AC-A1.1 | Given keys 60, 64, 67 held and range 2, then one cycle is: Up 60 64 67 72 76 79; Down 79 76 72 67 64 60; Up/Down exclusive 60 64 67 72 76 79 76 72 67 64; Up/Down inclusive 60 64 67 72 76 79 79 76 72 67 64 60; Random only notes of that set, and over 600 steps each of the six notes between 50 and 150 times |
| AC-A1.2 | Given gate 50 % at 1/8 and 120 BPM, then each note lasts 125 ms; at 100 % it ends when the next starts |
| AC-A1.3 | Given latch on, then released keys keep playing; a key pressed after all were released starts a new list; switching the arpeggiator off ends all its notes |
| AC-A2.1 | Given every entry of the division list at 120 BPM, then the step length is its quarter-note length × 500 ms within 1 sample; with the host transport running, steps start on the host grid |
| AC-A2.2 | Given no host tempo, then `p.tempo` sets the step length; given `p.arp.sync` off and `p.arp.rate` 8, then steps are 125 ms apart |

### 13.5 MIDI

| ID | Criterion |
| --- | --- |
| AC-C1.1 | Given learning is active, when controller 1, 64 or 123 arrives, then no entry is created and the status line shows the reserved message |
| AC-C2.1 | Given a new instance, then the CC map is the default of R-C2; controller 74 at 127 sets `a.flt.cutoff` to position 1; a controller on a `CHOICE` with 9 values maps 0…127 to the nine values in equal ranges; loading a preset leaves the map unchanged; a state round trip restores it |
| AC-C3.1 | Given soft takeover on and a parameter at 0.8, when a controller sends 20, 40, 100, 110, then the parameter stays at 0.8 until the third message (which passes 0.8) and follows from there |
| AC-C4.1 | Given pitch bend values 0, 8192, 16383, then bend is −1, 0, +1; given polyphonic pressure 127 on note 60 only, then only that voice's Pressure source is 1; given a note-off velocity of 100, Release velocity is 0.787 after key-up |
| AC-C5.1 | Given velocity 64, then vel is 0.710, 0.504 and 0.254 (± 0.002) for Soft, Linear and Hard |
| AC-C6.1 | Given the setting on, program change 3 loads the fourth preset of the list; a number beyond the list does nothing; with the setting off nothing loads |
| AC-C7.1 | Given any input, then the plugin's MIDI output buffer is empty |

### 13.6 Interface

| ID | Criterion |
| --- | --- |
| AC-U1.1 | Given the editor, when every view and tab (and both envelope and LFO selectors' positions) is visited, then every parameter ID has exactly one control, in the panel named in §5, fully inside the 1280 × 800 area, at least 24 × 24 px, with a label |
| AC-U2.1 | Given a knob at position 0.5: a 100 px upward drag gives 1.0; with Shift 0.55; a wheel notch +0.01; a double click the default; Page Up +0.1; "Enter value…" with "440 Hz" on `flt.cutoff` sets 440 Hz; an unreadable entry changes nothing; each gesture sends one begin and one end to the host |
| AC-U3.1 | Given the Sound view, when every style selector and `flt.mode` is stepped through all its values, then the number, IDs and bounds of all controls and the positions of all other parameters stay the same |
| AC-U3.2 | Given `hpf.mode` 6 dB, then `hpf.reso` is drawn dimmed and still changes when operated |
| AC-U4.1 | Given `env1.attack` at position 0.5, then the status line shows the time of the envelope's current style (77.5 ms for J8, 31.6 ms for CS) and changes when the style changes |
| AC-U5.1 | Given the open editor, when the host changes a parameter, then its control shows the new value within 50 ms; with Animations off no control pulses |
| AC-U6.1 | Given the source code, then no colour, font size or line width literal appears in interface code outside the theme table (checked by a script in CI) |
| AC-U7.1 | Given three control gestures, a preset load and a matrix assignment, then five Undo steps restore the starting state exactly and five Redo steps the end state; a host automation change creates no undo step; after 101 steps the first cannot be undone |
| AC-U8.1 | Given a loaded preset, when any parameter changes (by control, host or controller), then the header shows the modified mark; after Save it is gone |
| AC-U9.1 | Given the style chooser of each stage, then it shows nine cards with the labels, reference names and that stage's sentences of §5.5, and the All styles selector shows "Mixed" as soon as one stage differs |

### 13.7 Presets and state

| ID | Criterion |
| --- | --- |
| AC-P1.1 | Given a preset file with an unknown ID, a missing ID, a value out of range and an unknown choice label, then it loads with ignore, default, clamp and default; given invalid JSON, another `format`, `version` 2, 0 bytes or more than 1 MB, the message of §5.9 appears and the patch is unchanged |
| AC-P2.1 | Given a modified patch with chord, CC map and settings, when the state is saved and loaded into a new instance, then all positions and data are equal and a 5 s render is identical sample for sample |
| AC-P3.1 | Given the factory bank, then it holds the 16 presets of §4.5 with the values of Appendix A; saving as "Init" creates a user file and leaves the factory preset unchanged |
| AC-P4.1 | Given a changed setting, then `settings.json` holds it within 1 s; a new instance starts with it; a damaged file gives defaults without a message |
| AC-P5.1 | Given 2,001 user preset files, then the browser lists 2,000 plus the notice, and a search keystroke is answered within 100 ms |

### 13.8 Flows

| ID | Criterion |
| --- | --- |
| AC-F1.1 | Given no settings file and no preset folder, when the editor opens, then it shows Init, layer A, the Play view and the full list; nothing is written to disk; a note sounds |
| AC-F2.1 | Given a held chord, when a preset is selected, then the old sound ends within 10 ms, the name changes, no key sounds until pressed again, and Undo restores the previous patch |
| AC-F3.1 | Given the Save dialog: an empty name disables Save; an existing name asks to replace; Cancel keeps the old file; a write-protected folder shows the message and keeps the dialog open |
| AC-F4.1 | Given layer B selected, when the recipe P5 is chosen in "Start from…", then every `b.` parameter equals Appendix A.3, `a.` parameters are unchanged and the name is unchanged; the CS recipe sets both layers and Key mode Layer |
| AC-F5.1 | Given a held note, when a style card is clicked, then only that style parameter changes and the note keeps sounding |
| AC-F6.1 | Given assign mode for LFO 2, when the Cutoff knob is dragged up by 50 px, then the first free slot holds LFO 2, Cutoff, amount +0.25, Linear, the cutoff position is unchanged and the knob shows a ring and a dot; a drag back to 0 clears the slot; with 20 used slots the status line shows the message |
| AC-F7.1 | Given the Matrix view, when a row is edited and cleared, then the parameters follow and the cleared row is None, None, 0, Linear |
| AC-F8.1 | Given Learn on `a.amp.pan`, when controller 20 arrives, then the map holds (20, `a.amp.pan`) and the dialog lists it; Escape or 30 s without a message ends learning unchanged |
| AC-F9.1 | Given `osc.lfoDepth` at 0.5 with Cubic, when Quadratic is chosen in its context menu, then the position is still 0.5 and the status line changes from 150 to 300 cents |
| AC-F10.1 | Given Learn chord, when keys 60, 63, 67 are pressed and released, then the chord is 0, 3, 7 and `voice.chord` is on |
| AC-F11.1 | Given different layers, then Copy A to B makes all `b.` parameters equal `a.`, Swap exchanges them, Init loads Init, and each is one undo step |
| AC-F12.1 | Given a user preset, then Rename changes its file name and list entry, and Delete removes the file after the question; a factory row has neither command |
| AC-F13.1 | Given a `.polysub` file dropped on the editor, then it loads without being copied to the preset folder; Export writes a file that loads to the same patch |
| AC-F14.1 | Given only the keyboard, then Tab reaches every control of every view, the shortcuts of F-14 work, and a modulation can be assigned through "Add modulation…" |

### 13.9 Style combinations and pure combinations

| ID | Criterion |
| --- | --- |
| AC-X1.1 | Given every one of the 729 combinations of (style of all three oscillators, filter style, style of all five envelopes), with LFO styles equal to the oscillator style, when the chord 48-60-67 is held 0.5 s and released, then the output is finite, exceeds −40 dBFS RMS while held, never exceeds ±1.0 and all voices are free within 20 s |
| AC-X1.2 | Given 500 patches whose 14 style selectors per layer are drawn independently from a seeded generator, with random `flt.mode` and both effect slots random, then AC-X1.1's conditions hold |
| AC-X1.3 | Given each filter style with each of the 15 values of `flt.mode` at r = 0.9, then AC-X1.1's conditions hold |
| AC-X2.1 | Given each of the nine recipes, then every style selector of its layer has the recipe's style, its effect chain matches the table in R-E18, and its signature checks of Appendix A hold |
| AC-X2.2 | Given the recipe J8 and then All styles set to J6 with Oscillator 2's level at 0, then the filter self-oscillates at r = 1 (which it does not in J8), all voices have zero pitch spread, and `fx1.type` is J6 Chorus I |

### 13.10 Non-functional

| ID | Criterion |
| --- | --- |
| AC-N1.1 | Given the three benchmarks of §9.1 in CI, then the loads are at most 30 % (all nine runs), 8 % and 1 %; the numbers are printed in the CI log and in REPORT.md |
| AC-N1.2 | Given the Full load benchmark with an allocation and lock detector on the audio thread, then no allocation, lock or system call for files occurs during rendering |
| AC-N1.3 | Given a patch with unused envelopes, LFOs and silent oscillators, when it is rendered normally and with the test switch "compute everything", then the outputs are identical sample for sample |
| AC-N1.4 | Given the editor open and idle, then its process uses at most 2 % of one core over 10 s (measured in CI as a regression number, limit 5 % there) |
| AC-N2.1 | Given the built VST3 on each system and the AU on macOS, then `pluginval` at strictness 10 passes |
| AC-N3.1 | Given the build configuration, then company, codes and bundle ID are those of §9.3 and the template's placeholder check passes |
| AC-N4.1 | Given the source tree, then no file of `polysub_core` includes a JUCE header and the library builds and passes its tests without JUCE |
| AC-N5.1 | Given every control, then the accessibility interface reports its name and its value text |
| AC-N6.1 | Given any parameter driven to random values every block for 60 s with 32 voices, including styles, modes and effect types, then the output stays finite and within ±1.0 |

Traceability: R-E1–E21 → AC-E1–E21; R-M1–M3 → AC-M; R-A1, R-A2 → AC-A; R-C1–C7 → AC-C; R-U1–U8 → AC-U1–U8 (R-U3 also AC-X); R-P1–P4 → AC-P; F-1–F-14 → AC-F1–F14; §4 → AC-D; §9 → AC-N.

## 14. Implementer's latitude

Free to decide, as long as every acceptance criterion holds:

- **Internal design:** classes, files and data layout inside the limits of §9.4; how the parameter table is written; how patch data cross threads.
- **Filter solver:** any zero-delay-feedback method that meets AC-E9.x. Suggested: trapezoidal integrators with one or two Newton steps per sample on the feedback non-linearity, starting from the previous sample.
- **Band-limiting:** polyBLEP/polyBLAMP of any order, minBLEP or another method that meets AC-E4.2 and AC-E7.1.
- **Decimator, interpolation in delay lines, pink-noise filter:** any design that meets the stated numbers.
- **Math functions:** own approximations of `tanh`, `exp2`, `sin` and others, as long as the pitch and response tolerances hold.
- **SIMD beyond the minimum:** wider groups, run-time selection of AVX2, layout of voice data. Extra audio threads are not allowed.
- **Envelope and LFO stepping:** closed-form steps or per-sample integration, within the time tolerances.
- **Layout inside the areas of §5:** exact positions, sizes and spacing of controls within their panel, the drawing of knobs and selectors within §11, icons, pointer shapes, the look of pulses and fades.
- **Texts not given here:** tooltips of ordinary controls, hint lines, the wording of the two notices in the browser beyond the quoted ones.
- **Tests:** how each criterion is automated, test data and helper tools.
- **Order of work** and the content of PLAN.md.

Not latitude: parameters, laws, constants, rules, texts quoted in §5, file formats, the factory presets and everything in §9.4.

## 15. Delivery

- **Build and test** as in the template's README: `cmake --preset linux-release`, `cmake --build --preset linux-release`, `ctest --preset linux-release` (and the macOS and Windows presets). The README gets a PolySub section with these commands, the location of the built plugins and the standalone, and how to run `polysub_bench`.
- **Products:** VST3, AU (macOS), LV2 (Linux), Standalone, plus the formats the template adds, built by the template's CI on all three systems.
- **Repository content at the end:** the plugin in `plugins/PolySub/` (engine library, plugin, editor, tests, factory presets), the example plugins removed, `docs/PARAMETERS.md` (generated), `docs/LICENSES.md`, `DECISIONS.md`, `PLAN.md`, `REPORT.md`.
- **Seed data:** the 16 factory presets of Appendix A.
- **Checks that stay with the owner after the build:** (1) the three benchmarks on the Core i7-4770; (2) listening to the nine pure combinations and saying which stage misses its reference most (P); (3) loading the plugin in the owner's host.

## Appendix A. Pure recipes and factory presets

A recipe is written as differences from the Init patch (all defaults of §4). "Styles: X" means that All styles is set to X for the layer, which also sets the effect chain (R-E18). Values with a unit are parameter values; values written "x = …" are positions of controls whose value depends on the style. Each recipe uses layer A only and leaves layer B at Init, except CS. The settings aim at one typical sound of the reference and are D; the owner's listening decides whether they stay (P).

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

Styles: OB. `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +10 cents, `flt.mode` LP2, `flt.cutoff` 1.5 kHz, `flt.reso` 0.3, `flt.envAmt` +3 octaves, `flt.keyTrack` 100 %, `env1.attack` x = 0.05, `env1.decay` x = 0.55, `env1.sustain` 0.5, `env1.release` x = 0.5, `env2.attack` x = 0.02, `env2.decay` x = 0.55, `env2.release` x = 0.5, `amp.spread` 0.6, `lfo1.wave` Sine, `glide.curve` Linear, `voice.count` 8.

Signature: the filter runs on Core B (two poles); the eight voices sit at eight different pan positions; raising `flt.reso` from 0 to 0.8 raises the output level.

### A.5 `M12 Pure` — category Pad

Styles: M12. `osc1.level` 0.7, `osc2.saw` off, `osc2.pulse` on, `osc2.pw` 0.3, `osc2.fine` +4 cents, `osc2.level` 0.7, `flt.mode` LP4, `flt.cutoff` 900 Hz, `flt.reso` 0.2, `flt.envAmt` +3 octaves, `env1.attack` x = 0.35, `env1.decay` x = 0.6, `env1.release` x = 0.5, `env2.attack` x = 0.3, `env2.release` x = 0.5, `voice.count` 12, matrix: slot 01 Velocity → Cutoff +0.3 Linear; slot 02 Pressure → Cutoff +0.2 Linear; slot 03 LFO 2 → Osc 2 pulse width +0.3 Linear; slot 04 Mod wheel → LFO 1 Amp +1.0 Linear, with `lfo1.amp` 0, `osc.lfoDepth` x = 0.4.

Signature: twelve voices; the attack of Envelope 2 is a straight line; four matrix slots are in use.

### A.6 `CS Pure` — category Strings (both layers)

`p.keyMode` Layer. Both layers, Styles: CS, with: `osc1.pulse` on, `osc1.pw` 0.6, `osc1.pwmSrc` LFO 2, `osc1.pwmDepth` 0.3, `lfo2.rate` x = 0.1, `hpf.mode` 12 dB, `hpf.cutoff` 80 Hz, `hpf.reso` 0.2, `hpf.link` on, `flt.mode` LP2, `flt.cutoff` 2 kHz, `flt.reso` 0.3, `flt.envAmt` +2.5 octaves, `flt.velAmt` +1.5 octaves, `env1.init` 0.3, `env1.attack` x = 0.3, `env1.decay` x = 0.5, `env1.sustain` 0.23, `env1.release` x = 0.4, `env2.attack` x = 0.15, `env2.decay` x = 0.5, `env2.sustain` 0.8, `env2.release` x = 0.5, `amp.velAmt` 0.6, `press.cutoff` +1 octave, `press.level` 0.3, `vib.press` x = 0.3, `glide.curve` Linear, `voice.count` 8. Layer B in addition: `layer.detune` +8 cents. Effect on both layers: slot 1 CS Chorus.

Signature: one key sounds two voices (one per layer), 8 cents apart; both filters (high-pass 12 dB and low-pass 12 dB) move with Envelope 1; polyphonic pressure on one key brightens only that key; with `flt.reso` 1 there is no self-oscillation.

### A.7 `MM Pure` — category Bass

Styles: MM. `osc1.feet` 16′, `osc1.level` 0.8, `osc2.level` 0.8, `osc2.fine` +7 cents, `osc3.saw` off, `osc3.pulse` on, `osc3.level` 0.8, `osc3.fine` −7 cents, `flt.cutoff` 500 Hz, `flt.reso` 0.2, `flt.envAmt` +4 octaves, `flt.keyTrack` 67 %, `env1.decay` x = 0.5, `env1.sustain` 0.3, `env1.release` x = 0.4, `env2.decay` x = 0.5, `env2.sustain` 0.9, `env2.release` x = 0.4, `xmod.src` Osc 3, `glide.curve` Linear, `voice.count` 6.

Signature: three oscillators sound, six voices, and the signal at the filter input of a held note peaks above 2.0.

### A.8 `P6 Pure` — category Strings

Styles: P6. `sub.level` 0.4, `flt.cutoff` 1 kHz, `flt.reso` 0.2, `flt.envAmt` +3.5 octaves, `flt.keyTrack` 100 %, Envelopes 1 and 2 both: attack x = 0.05, decay x = 0.5, sustain 0.5, release x = 0.45 (the reference has one envelope), `lfo1.delay` x = 0.3, `voice.count` 6. Effect: slot 1 P6 Ensemble at speed 0.5, depth 0.6, mix 1.

Signature: one oscillator and the sub-oscillator sound; left/right correlation below 0.9; with `flt.reso` 1 and all levels 0 the filter oscillates.

### A.9 `PS Pure` — category Organ

Styles: PS. `osc1.level` 0.8, `osc2.feet` 4′, `osc2.level` 0.5, `flt.mode` LP2, `flt.cutoff` 1.2 kHz, `flt.reso` 0.4, `flt.keyTrack` 100 %, `flt.lfoDepth` x = 0.15, `env2.attack` x = 0.2, `env2.release` x = 0.35, `voice.count` 16, `voice.assign` Reset, `res.f1` 400 Hz, `res.f2` 1.2 kHz, `res.f3` 2.8 kHz, `res.mix` 0.5, `res.rate` 0.5 Hz, `res.depth` 0.3 octaves (the resonators are switched on by Styles: PS).

Signature: sixteen voices; notes an octave apart keep their phase relation (AC-E5.2); the resonators are on and no slot effect is on; with `flt.reso` 1 there is no self-oscillation.

### A.10 Hybrids

Each is a pure recipe plus changes.

| Name | Category | Base | Changes |
| --- | --- | --- | --- |
| `Juno into OB` | Pad | A.2 | `flt.style` OB, `flt.mode` LP2, `env1.style` CS, `env2.style` CS (the owner's example: J6 oscillator, OB filter, CS envelopes) |
| `Twin DCO` | Keys | A.1 | `osc1.style` J6, `osc2.style` J6 (the owner's example: two J6 oscillators in an otherwise J8 voice) |
| `Three makers` | Lead | A.7 | `osc1.style` J8, `osc2.style` J6, `osc3.style` OB, `env1.style` P5, `env2.style` P5 (the owner's example: three oscillators of three makers into the MM filter) |
| `Moog ensemble` | Strings | A.7 | `osc1.feet` 8′, `env1.style` CS, `env2.style` CS, `env2.attack` x = 0.3, `env2.release` x = 0.5, `fx1.type` P6 Ensemble |
| `Prophet sync delay` | Lead | A.3 | `osc.sync` on, `osc2.semi` +7, `xmod.envAmt` +0.4, `xmod.toOsc2` on, `dly.on` on, `dly.sync` on, `dly.note` 1/8, `dly.feel` Dotted, `dly.feedback` 40 %, `dly.decay` 0.5, `dly.mix` 0.3 |
| `PS resonator pad` | Pad | A.9 | `flt.style` M12, `flt.mode` BP2, `fx1.type` J6 Chorus II, `env2.attack` x = 0.4, `env2.release` x = 0.55 |

`Init` has the category Other. All sixteen have the author "PolySub" and an empty comment.

## Appendix B. Stage by synth

### B.1 The matrix

Each cell says what the reference has at that stage and where its values are defined. "—" means the reference does not have the stage; the note below the table says what PolySub does then.

| Stage | J8 | J6 | P5 | OB | M12 | CS | MM | P6 | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Oscillators on the reference | 2 VCO | 1 DCO | 2 VCO | 2 VCO | 2 VCO | 1 VCO per channel, 2 channels | 3 VCO | 1 VCO | dividers, 3 units |
| Oscillator character | R-E5 row J8 | R-E5 row J6 | R-E5 row P5 | R-E5 row OB | R-E5 row M12 | R-E5 row CS | R-E5 row MM | R-E5 row P6 | R-E5 row PS and the divider rule |
| Waveforms on the reference | tri, saw, pulse, square; sine and noise on VCO 2 | saw, pulse | saw, pulse; tri on B | saw, pulse | tri, saw, pulse | saw, pulse, sine after the filter | tri, saw, pulse | saw, pulse | six waveform modes |
| Sub-oscillator | — | square −1 octave | — | — | — | — | — | square −1 or −2 octaves | — |
| Noise | white (as VCO 2 waveform) | white | white | white | white | white | pink | — | white and pink (in MG-1) |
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
| Juno-6/60/106 | The four fixed high-pass positions and the bass boost at position 0; DCO range limited to 16′–4′ | Continuous `hpf.cutoff`; five ranges |
| Prophet-5 | A-440 tone; the release switch; wheel-mod source mix as one knob; sync direction (A slaved to B) | Release control; Mod wheel → LFO Amp in the matrix and LFO waveform Noise; here Oscillator 2 is the slave |
| OB-Xa | One shared pulse-width control; portamento offset; program split/double memories | Two pulse-width controls; presets store key mode and both layers |
| Matrix-12 | Zones 3–6 and multi patches; external trigger; the limit of six sources per destination | Two layers with their own MIDI channel; no limit |
| CS-80 | External input to the sub-oscillator; the ribbon as hardware; preset tabs and memory panels; sustain modes as such | Pitch bend; presets; `voice.damp` |
| Memorymoog | Arpeggiator modes beyond R-A1 and auto-trigger (the owner's decision); program sequences; the Plus sequencer (the owner's decision); footswitch assignments | Arpeggiator of R-A1; presets |
| Polysix | Arpeggiator range "full"; the amplifier attenuator in dB steps | Range 1–4; `amp.level` |
| PS-3300 | See B.2 | |

## Appendix C. Optional features for the owner to decide

None of these is built unless the owner moves it into scope before the build starts. C.1 lists features that exist only on other synths of the feature table (`/mnt/project-files/reference/classic-polysynths.xlsx`, 66 synths; many cells of that table are uncertain, so the synths named are examples, not a verified list). C.2 lists later additions that came up in the project.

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
| Dragging the envelope points in the envelope drawing, and cutoff and resonance in the filter display | Wanted by the owner, not necessarily in the first version. The drawings of §5.3 are read-only in this spec. Adding it later changes no parameter |
| Colour themes and alternative control looks | Later option; prepared by R-U6 |
| Web version | Later; prepared by the JUCE-free engine library (§9.4) |
| More arpeggiator modes (as played, first-to-last) | Left out by the owner |
| MPE | Not discussed; would fit the polyphonic pressure path |

## Appendix D. Sources

Project files, read for this spec. Page numbers are PDF pages unless marked "printed".

| Reference | Document | Pages used |
| --- | --- | --- |
| Jupiter-8 | Owner's manual; Service notes, 2nd edition | OM p.30–31 (specifications). SN p.12, 33–37, 46 (as analysed for the owner's VSX-8) |
| Juno-6/60/106 | Owner's manuals; Juno-60 service notes | Juno-60 OM p.34–35 (specifications); SN p.9 |
| Prophet-5 | Operation manual CM1000D (2/82); Service manual TM1000D.2 | OM printed p.17–20, 24–25, 38; SM p.2-8, 2-9, 3-17 |
| OB-Xa | Owner's manual, 3rd edition; Service manual, 3rd edition | OM p.15–19; SM p.44 |
| Matrix-12 | Owner's manual, 1st edition; Xpander service manual | OM printed p.10, 108–146; SM printed p.18–28 |
| CS-80 | Owner's manual; Service manual | OM p.53 (specifications); SM p.41–42 |
| Memorymoog | Owner's manual; Service information; Memorymoog Plus sequencer operation | OM specifications and panel chapters; SM p.18–24; sequencer manual p.2–6 |
| Polysix | Owner's manual; Service manual | OM whole; SM p.2, 6–9 |
| PS-3300 | Owner's manual (Japanese/English); PS-3200 service notes; schematics | OM p.13–28, 44 (specifications); schematics p.2, 8, 11–14 |

Further inputs: the owner's decisions in the project chat of 25 December 2026; the findings document "Service Manuals der sieben Referenzmodelle"; the clickable draft "PolySub – Oberfläche"; the feature table of 66 synths; the specs of the owner's VSX-8 and VJN6 for control laws that proved right there (no code was taken). Most service manuals are scans of schematics; where a value could not be read from them it is tagged D or LIT in the rules.
