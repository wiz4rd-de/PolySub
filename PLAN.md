# PolySub: Build plan

Dec 25, 2026 · v0.1, **draft for approval**

[SPEC.md](SPEC.md) says what must be reached. This plan says in which order, and where we stop and check. If the two disagree, the spec wins. IDs such as R-S2 or AC-E1 refer to the spec.

Nothing in this plan starts before Marco has approved the spec **[M-12]**.

## At a glance

| Stage | Result you can play | Question it answers | Passed when |
| --- | --- | --- | --- |
| **0 Foundation** | An empty PolySub that loads in a DAW | Does the structure build everywhere? | Plugin, standalone and WebAssembly tests build in CI |
| **1 Proof** | Jupiter-8 and Juno-60 from one core | Does one core really match two known synths, and fast enough? | **AC-S1** |
| **2 Curtis and Oberheim** | Prophet-5 and OB-Xa, Free, two layers | Do modules combine well? | **AC-S2** |
| **3 Modulation** | Matrix-12, full matrix, MIDI CC, complete interface | Does full load stay within 30 %? | **AC-S3**, then the first public release if [Q-1] is confirmed |
| **4 Character** | CS-80, Memorymoog, Polysix with effects | Do very different circuits fit in? | **AC-S4** |
| **5 PS mode** | PS-3300 with 48 keys | Are 144 filter paths feasible? | **AC-S5** |
| **6 Breadth** | Everything on the list, factory presets | Is anything missing? | **AC-S6**, then version 1.0 |

The web version follows after stage 3 as its own project step **[M-10]**. It does not hold up stages 4 to 6.

**Two points can change the plan.** If stage 1 does not match VSX-8 and VJN6, we stop and decide about the approach. If stage 3 misses the 30 % after all measures of R-N6, Marco decides between fewer voices and a higher budget.

## Rules for every stage

1. **Model sheet first.** Before a model is coded, its sheet is written from the manual and approved by Marco (R-S9). The tests take their expected values from the sheet and not from the code, and the sheet's values are never bent to pass a test (R-S10).
2. **Reference version first.** Each kernel starts as the exact version for one voice. The versions for four and eight voices follow in the same step and are tested against it (R-T6, AC-E5).
3. **Benchmark with the kernel.** A kernel without a CI limit is not finished (R-N5).
4. **Small steps.** Each numbered step below is one pull request with its tests. It names the IDs it fulfils.
5. **Decisions in the open.** Every choice the spec leaves open goes into `DECISIONS.md` as the next `D-0NN`, as in VSX-8.
6. **The stage gate.** All criteria up to this stage pass, the budget is measured on the i7-4770, and Marco has played the build. Then the next stage starts.

**Branches.** As in VSX-8: `develop` collects the work, `main` receives only finished stages, and pull requests are squash-merged.

## Stage 0: Foundation

| Step | Contents | IDs |
| --- | --- | --- |
| 0.1 | Create `plugins/PolySub` with `scripts/new-plugin.sh PolySub Plsb instrument`, remove the two example plugins, set the manufacturer data of [Q-6], replace the template README | §10.4, R-T2, R-D9 |
| 0.2 | `core/` as a library without JUCE, embedded as in VTX-3; `ui/` with an empty Svelte page in the WebView; both added to `.templatesyncignore` | R-T1, R-T3, R-T4 |
| 0.3 | Group types for one, four and eight voices, choice of AVX2 at start, own math functions with accuracy tests | R-T6, R-T7, R-T14 to R-T16, R-N8, R-N10 |
| 0.4 | Test tools: WebAssembly run of the core tests, benchmark with calibration kernel, check for allocations and locks | R-T5, R-T18, R-N5, AC-E11, AC-F7 |
| 0.5 | `DECISIONS.md`, `CLAUDE.md` with the working rules, `docs/LICENSES.md`, export of the reference table to `docs/reference/` | R-N11 to R-N13 |

**Done when** an empty instrument passes pluginval on Windows, macOS and Linux, and the core tests run natively and as WebAssembly.

## Stage 1: Proof

**Before coding:** model sheets for Jupiter-8 and Juno-60. They mainly convert the values of VSX-8 and VJN6 to the common unit. Tolerances are checked as in T-1.

| Step | Contents | IDs |
| --- | --- | --- |
| 1.1 | Comparison renders: fixed test signals and patches rendered with VSX-8 and VJN6 at the pinned commits | AC-E1 to AC-E3, T-1 |
| 1.2 | Four-stage filter with the parameter sets of both models; 2× and 4× oversampling with reported latency | R-S1, R-S2, R-S6, R-T19, AC-E1, AC-E5 |
| 1.3 | VCO with sync and cross-mod; DCO with suboscillator; noise; band-limiting | R-S3, R-N7, AC-E2, AC-E9, T-3 |
| 1.4 | Analog envelope, LFO, high-pass, VCA, spread | R-S4, R-S7, AC-E2 |
| 1.5 | Voice management: dense packing, silence detection, up to 16 voices, control step, MIDI notes and controllers | R-T8 to R-T13, R-F12, R-F28, AC-E10 |
| 1.6 | Whole voices of both models against VSX-8 and VJN6 | AC-E3 |
| 1.7 | Measure 8 voices on the i7-4770, optimise until R-N1 holds | R-N1, AC-N1 |
| 1.8 | First interface: *Sound* view with the blocks that exist so far, notes and common controls | R-U1, R-U6, R-U18, R-U20 to R-U23, AC-U4, AC-U5 |

**In parallel, by hand:** AC-U1 with the clickable draft and three to five people. The results go into the interface before stage 2.

**Stage gate AC-S1.** This is the most important check in the project.

## Stage 2: Curtis and Oberheim

**Before coding:** model sheets for Prophet-5 and OB-Xa. The Prophet-5 comes first, because its manual holds schematic, parts and calibration in one document.

| Step | Contents | IDs |
| --- | --- | --- |
| 2.1 | Prophet-5: CEM3320 set, CEM3310 envelope, Poly-Mod with filter FM | R-S11, R-F2, AC-E4 |
| 2.2 | State-variable filter | R-S2, AC-E5 |
| 2.3 | OB-Xa with two filter circuits | R-S11, AC-E4 |
| 2.4 | Free: module chooser, uniform scales, levels, crossfade when swapping | R-F4 to R-F8, R-F21, R-U7, R-U8, R-U11, R-N9, AC-E6 to AC-E8, AC-U2 |
| 2.5 | Layers A and B, split, layer, unison, solo, portamento, voice limit | R-F10 to R-F13, AC-F2 |
| 2.6 | Juno chorus, taken over from VJN6 | R-S5 |
| 2.7 | Presets, state, undo, compare, *Play* view | R-D1, R-D3, R-D4, R-D7, R-D8, R-U2 to R-U4, R-U15, AC-F5, AC-F8 |
| 2.8 | Draft of the parameter list for **all** stages. For this, the model sheets of Matrix-12, CS-80, Memorymoog, Polysix and PS-3300 exist at least as an inventory of controls and ranges. | R-D5, R-D6, R-F20, AC-F6 |

**Stage gate AC-S2.**

## Stage 3: Modulation

**Before coding:** model sheet for the Matrix-12. First search for published firmware analyses and measurements of its envelopes.

| Step | Contents | IDs |
| --- | --- | --- |
| 3.1 | Mixing of the filter stages, 15 filter modes, linear FM | R-S2, AC-E4 |
| 3.2 | Digital envelope kernel, five envelopes, four ramps, five LFOs plus vibrato, tracking, lag | R-S4, R-F17 |
| 3.3 | Matrix with 32 routes, all sources that exist so far, aftertouch and release velocity | R-F18, R-F19, AC-F3 |
| 3.4 | Modulation bar, rings, assigning on the control, *Matrix* view, search for controls | R-U9, R-U10, R-U12 to R-U14 |
| 3.5 | MIDI CC: learn, list, ranges, sets, defaults | R-F29 to R-F35, AC-F4 |
| 3.6 | Keyboard operation, focus, names, contrast | R-U16, R-U17, AC-U3 |
| 3.7 | Full load with 32 voices: find the most expensive pair, optimise until R-N2 holds | R-N2, R-N3, R-N6, T-2, AC-N1 to AC-N3 |
| 3.8 | AC-U1 again, now with the real interface | AC-U1 |

**Stage gate AC-S3.**

**First public release (0.x), if [Q-1] is confirmed.** Before it: freeze the parameter list, factory presets for the models built so far, name check, licence, signing. From here on [FIXED_DECISIONS.md](docs/FIXED_DECISIONS.md) applies.

## Stage 4: Character

**Before coding:** model sheets for Polysix, Memorymoog and CS-80. The Polysix comes first because it uses the existing four-stage filter and its manual is complete in one document. The CS-80 comes last because it adds the most new things.

| Step | Contents | IDs |
| --- | --- | --- |
| 4.1 | Polysix: SSM2044 and SSM2056 sets, ensemble, phaser | R-S5, AC-E4 |
| 4.2 | Arpeggiator, hold and chord memory with the performance strip | R-F14, R-F16, R-U5, AC-F2 |
| 4.3 | Memorymoog: transistor ladder, three VCOs | R-S2, R-S3, AC-E4 |
| 4.4 | CS-80: two filters in series, sine, ring modulator, start level, LFO noise, two layers per key | R-F1, R-F9, AC-E4 |
| 4.5 | Polyphonic aftertouch and ribbon | R-F17 |
| 4.6 | Measure full load again. The Memorymoog is probably the most expensive voice. | R-N2, AC-N1 |

**Stage gate AC-S4.**

## Stage 5: PS mode

**Before coding:** model sheet for the PS-3300, and a prototype with 144 filter paths that settles the budget (T-6, R-N4, R-F26).

| Step | Contents | IDs |
| --- | --- | --- |
| 5.1 | Divider oscillator, using the method from VTX-3 | R-S3 |
| 5.2 | Korg-35 filter | R-S2, AC-E4 |
| 5.3 | 48 keys in three sets, tuning per note | R-F22 to R-F25 |
| 5.4 | Resonators and patch panel | R-S5, R-F24 |
| 5.5 | Interface for PS mode | R-U19 |
| 5.6 | Divider and Korg 35 as modules in normal layers | R-F27, AC-E6 |
| 5.7 | Multi-core switch, if it is needed or wanted | R-T17 |

**Stage gate AC-S5.**

## Stage 6: Breadth

| Step | Contents | IDs |
| --- | --- | --- |
| 6.1 | Remaining filters: high-pass 24 dB, band-pass 6 dB | Appendix A |
| 6.2 | Remaining envelopes: multi-stage, ADR, DADR | R-S4 |
| 6.3 | Remaining effects: flanger, tremolo, equalizer | R-S5 |
| 6.4 | Glissando, sequencer as decided in [Q-4], external input | R-F3, R-F13, R-F15 |
| 6.5 | Derived variants of further synths, where the circuit is known | R-S8, Appendix C |
| 6.6 | Factory presets, at least 192 | R-D2 |
| 6.7 | Go through Appendix A row by row, full test run on all platforms, user guide | AC-S6, AC-F1 |

**Stage gate AC-S6, then version 1.0.**

## After that

- Web version, from stage 3 on
- Colour schemes and control styles, if the budget allows **[M-8]**

## What Marco does

| When | What |
| --- | --- |
| Now | Approve or change the spec, answer [Q-1] to [Q-6] |
| Per model | Approve the model sheet |
| Per stage | Run the benchmark on the i7-4770, play the build, give the go-ahead |
| Stage 1 | Listen to the comparison with VSX-8 and VJN6 |
| Stages 1 and 3 | Find three to five people for the interface test |
| Before the first public release | Name check, licence, signing certificates |

## What each step depends on

```
Spec approved
   └─ 0 Foundation
        └─ 1 Proof ◄── model sheets Jupiter-8, Juno-60
             └─ 2 Curtis and Oberheim ◄── Prophet-5, OB-Xa
                  └─ 3 Modulation ◄── Matrix-12, inventories of all other models
                       ├─ first public release ─► web version
                       └─ 4 Character ◄── Polysix, Memorymoog, CS-80
                            └─ 5 PS mode ◄── PS-3300
                                 └─ 6 Breadth ─► 1.0
```

Model sheets can be written ahead of time while a stage is being built.
