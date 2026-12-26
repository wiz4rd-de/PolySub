# PolySub 1.0.0: report of the build

PolySub is built as [SPEC.md](SPEC.md) describes it. All 146 acceptance criteria have a passing automated
test, and the plugin builds and passes validation on Linux, macOS and Windows. Nobody has listened to it yet,
and it has not been measured on the Core i7-4770. Both are yours to check, see the
[last section](#three-checks-that-stay-with-you).

![The Sound view](docs/images/sound-view.png)

## What was built

- **Sound engine:** 32 voices (16 for each of two layers), three oscillators, high-pass and multimode filter,
  five envelopes, five LFOs, 20 matrix slots, ring modulator, resonators, two effect slots, delay and
  arpeggiator. All 14 stages of a layer can take the character of any of the nine reference synths.
- **Plugin:** 820 parameters for the host, 16 factory presets (nine of them the pure combinations), user
  presets, saved state, undo, MIDI learn and settings. VST3 and standalone on all systems, AU on macOS, LV2
  on Linux.
- **Interface:** the views Play, Sound and Matrix and the dialogs, as in the approved mockup. The points of
  the envelope, filter and tracking drawings can be dragged. Everything also works from the keyboard.
- **Code:** written for this project on the AudioPluginsTemplate. No source code comes from another project.

## How to run it

[README.md](README.md#build-and-test) has the build commands for each system and the plugin folders. Without
building: the CI runs of the pull request offer the plugins under "Artifacts", "Full build" those for macOS and
Windows, "CI" those for Linux.

The quickest start on Linux after a build:

```bash
build/linux-release/plugins/PolySub/PolySub_artefacts/Release/Standalone/PolySub
```

Choose the audio and MIDI device under "Options", then press one of the nine buttons under "Start from one
synth" on the Play view.

## Tests

| System | Tests | Passed |
| --- | --- | --- |
| Linux, release build, with `pluginval` for VST3 and LV2 and the benchmark | 182 | 100 % |
| Linux, debug build with AddressSanitizer and UndefinedBehaviorSanitizer | 177 | 100 % |
| macOS, universal build, with `pluginval` for VST3 | 179 | 100 % |
| Windows, with `pluginval` for VST3 | 179 | 100 % |

These are the runs on GitHub for this pull request; the [known gaps](#known-gaps) name an occasional crash of
`pluginval` itself on Linux. On macOS, `auval` and `pluginval` for the AU pass as well.

Every criterion of SPEC.md §13 has its ID in the name of its test, except AC-N2.1, which is the `pluginval`
tests. The interface tests operate the real editor with mouse and key events. [PLAN.md](PLAN.md) says which
file covers which criteria.

## Benchmarks

Load of one core at 48 kHz, 2× oversampling and blocks of 256 samples, over 20 s, best of three runs.

| Benchmark | Limit | GitHub runners, Ubuntu 24.04 | Build machine, Intel Xeon |
| --- | --- | --- | --- |
| Full load, highest of the nine characters | 30 % | 16.1 to 26.2 % | 17.9 % (P6) |
| Full load, lowest of the nine characters | | 11.6 to 19.8 % (CS) | 13.2 % (CS) |
| Eight voices | 8 % | 2.7 to 4.5 % | 3.2 % |
| Idle | 1 % | 0.03 to 0.05 % | 0.04 % |

The runs on GitHub differ because each run gets another machine; the engine was the same. None of these machines
is the Core i7-4770 from 2013 that the limits are meant for. If it is slower per core than the slowest of them,
the full load can exceed 30 % there. The other two benchmarks have a wide margin.

Other limits of §9.1, measured on the build machine with a virtual screen:

| What | Measured | Limit |
| --- | --- | --- |
| Editor open and idle | 1.5 to 1.8 % of one core | 2 % (5 % in CI) |
| Opening the editor | 37 ms | 500 ms |
| Loading a preset | under 1 ms, plus up to 10 ms of fade | 50 ms |
| Memory of one instance with its editor | 24 MB | 200 MB |
| Allocations, locks and file access while rendering | none | none |

The idle editor is close to its limit, and a slower processor may exceed it.

## Decisions

Where the spec left room, the simplest behaviour that fits it was chosen. This is the content of
[DECISIONS.md](DECISIONS.md).

### Engine

1. **Order of the parameters inside a layer** (§4.2). The tables list rows such as `osc{n}.style` once per n. They are ordered instance by instance: everything of Oscillator 1, then 2, then 3; the same for envelopes, LFOs, ramps, tracking generators, slots and effect slots. `osc2/3.kbd` and `.low` stand at the end of their oscillator. Reason: hosts then show the controls of one stage together.
2. **Latency** (R-E1): 16 samples at 2×, 19 at 4×. The decimators are half-band filters with 63 taps (and 27 taps for the first stage at 4×), attenuation 96 dB.
3. **Band-limiting** (R-E4): polynomial corrections (polyBLEP and polyBLAMP with four points) with two oversampled samples of delay inside the voice.
4. **A key press in Single trigger while the envelope is releasing** (R-E11): it starts the envelope although the voice is not free, because the note would otherwise be silent.
5. **"Held" includes keys whose key-up is deferred** by the pedal or Hold (R-E15, R-A1), for the Single condition, Damp, Legato and Latch.
6. **Keys are identified by their note number.** The MIDI channel decides only which layer takes a note (R-E17). The same key on two channels is one key.
7. **Phase reset values** (R-E12): a retriggered LFO shows its start phase plus one control step of movement at the end of the control step in which the note starts.
8. **First value of Random, Noise and Sample** (R-E12): one draw is taken at `prepare`, so the waveform has a value before its first wrap.
9. **Voice count lowered, Damp** (§8, R-E15): the 20 ms release applies to Envelope 2 whatever its mode; a voice of an amplifier in Gate mode ends with its 2 ms ramp.
10. **Controllers 120, 121 and 123** act on both layers whatever their channel setting is. Controller 120 also clears the effect lines, so that nothing goes on sounding (R-C1).
11. **Switching latch off** releases the notes that only latch holds; keys that are still pressed stay in the list (R-A1). Switching the arpeggiator off ends everything; keys still held sound again after a new press.
12. **A key-mode change with the arpeggiator on** also clears its list, because held keys must not sound until pressed again (§8).
13. **Change to Single** (R-E17): layer B fades with its effect tail for 10 ms and is then no longer computed.
14. **Notes that arrive while a preset fades out** (F-2) wait for the new sound, at most 8 ms.
15. **Loading when nothing sounds** (F-2): the new values apply at once, without the fade.
16. **Effects idle** (§8): the chain of a layer is skipped when input and output have stayed below −120 dBFS for the length of its longest delay line.
17. **Smoothing of positions** (R-E1): parameters whose stored value is a position (depths with a curve) are smoothed on the position. The delay time is not smoothed; it has its own 50 ms crossfade (R-E18).
18. **Pan and level of a free voice**: a new note starts from silence; its gain rises within the first control step.

### Presets, state and settings

19. **Grid of the positions** (R-P2): continuous parameters are kept as multiples of 2⁻²⁰, switches and choices as exact steps. Every host stores 32-bit numbers and some convert them; on this grid nothing is lost, so that a restored state renders the same samples.
20. **Digits in preset files** (§4.5): numbers are written with nine significant digits, and with more only where nine do not lead back to the same position.
21. **Missing or empty name in a preset file** (R-P1): "Init". A file name that has no permitted character left becomes "_".
22. **Files that cannot be read count towards the first 2,000** of the preset folder, and program changes count them as well (§4.5, R-C). Program change numbers follow the sorted list without search filters.
23. **State loaded by the host** (R-U7) clears the undo history. The new values are reported to the host as values, without gestures.
24. **Renaming the loaded preset** (F-12) also renames the patch and does not set the modified mark.
25. **Undoing a parameter change after a preset load** leaves the modified mark on (R-U8), because the mark follows changes and is not a comparison.
26. **Tail length** reported to the host: 30 s, the longest release and delay tail that matter in practice.

### Learning and assigning

27. **Learning a chord** (F-10): keys that are pressed while learning do not sound. Their key-ups still reach the engine.
28. **Assign mode** (F-6): a click on a control that is no matrix destination does nothing.
29. **Status messages** such as "All 20 slots are in use." stay for 4 s (§5.1). They stand at the right of the status line, where the hints stand.

### Interface

30. **Names of the keys** (§5.2): the spec calls the keyboard "C1 to C6 (notes 36 to 96)" and also says that C4 is note 60. Both cannot hold. The notes 36 to 96 count, so the keys are labelled C2 to C7. The computer keyboard stays within the notes 12 to 96.
31. **Mode buttons of the arpeggiator** (§5.2) are too narrow for the full names. They read "Up", "Down", "Up/Dn ex", "Up/Dn in" and "Random"; the tooltip and the accessible name are complete.
32. **"—" in the matrix lists** stands for None (§5.4).
33. **Height of the drawn waveform** (§5.3): the sum of several waveforms is divided by their number, so that it always fits. The engine is not affected.
34. **Sustain plateau in the envelope drawing** (R-U10): 90 px at the full width of 588 px.
35. **Depths of vibrato and LFO in "Set on the panel"** (§5.4) carry "±", because the modulation goes both ways.
36. **Drawings of Random, Noise and Sample** (§5.3) use a fixed series of values, so that the picture stands still.
37. **Entries of a chip's context menu** (§5.3) read "Remove → destination, amount"; one entry does both.

### Project

38. **Documents and scripts of the template** (§15): `docs/ADDING_A_PLUGIN.md`, `docs/FIXED_DECISIONS.md`, `docs/REALTIME_RULES.md` and `scripts/new-plugin.sh` are kept in step with the template by its weekly synchronisation. They still name the example plugins, which are only in the template now. The README says so.
39. **Interface tests in CTest** run on a virtual screen (`scripts/with-display.sh`) when there is no display.
40. **The detector of AC-N1.2** sees memory from the heap on all systems, and locks, waiting and file access on Linux only.
41. **The benchmark limits** (AC-N1.1) are checked on Linux only, as §9.1 defines them for that runner.
42. **Limits for time and processor load in debug builds** (§9.1, AC-N1.4, AC-P5.1, AC-U5.1, AC-U11.2): the release builds test the limits as the spec states them. The build with AddressSanitizer runs the same tests with five times the limit, because its code is several times slower and is not what users get. Tests that measure run alone, and short times are the lowest of three measurements, so that another program on the machine does not decide the result.
43. **Time until a change shows, on macOS** (R-U5, AC-U5.1, AC-U11.2): the virtual Macs of GitHub deliver a timer of 17 ms after 35 to 140 ms and a pause of 2 ms after 10 to 17 ms, so a clock measures the machine there. On macOS the two tests count timer ticks of 17 ms instead. Linux and Windows measure with the clock.

## Known gaps

No feature of the spec is missing. These things could not be tested or measured, or need your attention:

- **The sound has not been judged by ear.** The tests check frequencies, levels, times, filter curves and the
  signature of each pure combination. Whether a J6 sounds like a Juno-6 only listening can tell.
- **Estimated values:** the speeds of the CS-80 chorus and tremolo and the other values marked "D" in the spec
  are estimates, because the manuals give no numbers.
- **No host was tried.** The plugins pass `pluginval` at the highest level, and `auval` on macOS. They have not
  been loaded in a real host such as Reaper, Bitwig or Logic.
- **The standalone was tried without an audio device**, because the build machine has none. Loading, editing,
  assigning, saving, searching and undoing with mouse and keyboard worked; audio output and a real MIDI
  keyboard are untested.
- **`pluginval` sometimes crashes on Linux after its last test**, while it removes the plugin: in 2 of the last 16
  runs on GitHub, and in about one of 200 short runs on the build machine. Three crashes caught in the debugger on
  the build machine all ended in the JUCE version inside `pluginval` 1.0.4 (`RunLoop::Impl`), without any code of
  PolySub; the JUCE version of this project has a guard against exactly this case. The two crashes on GitHub look
  the same but were not traced. The test is unchanged. If the Linux job fails with "Segmentation fault" after
  "Fuzz parameters", run it again; a `pluginval` built with a newer JUCE should end this.
- **The 50 ms until a change by the host shows** are measured with a clock on Linux and Windows only, because the
  timers of GitHub's virtual Macs run late (decision 43).
- **Screen readers:** each control reports its name and value, but no screen reader was tried.
- **The detector for locks and file access** works on Linux only. On macOS and Windows it sees allocations only.
- **The programs are not signed.** macOS and Windows warn before they open a downloaded copy.

## Three checks that stay with you

1. **Benchmarks on the Core i7-4770:** run `polysub_bench` as described in the
   [README](README.md#build-and-test), about three minutes.
2. **Listening:** play the nine pure combinations and say which stage misses its reference most.
3. **Your host:** load the plugin, automate a knob, save the project and open it again.
