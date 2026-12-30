# Decisions taken while building

Each entry: what was decided, why, and the section of [SPEC.md](SPEC.md) it belongs to. Everything here is
the simplest behaviour that fits the spec where the spec leaves room.

## Engine

1. **Order of the parameters inside a layer** (§4.2). The tables list rows such as `osc{n}.style` once per n. They are ordered instance by instance: everything of Oscillator 1, then 2, then 3; the same for envelopes, LFOs, ramps, tracking generators, slots and effect slots. `osc2/3.kbd` and `.low` stand at the end of their oscillator. Reason: hosts then show the controls of one stage together.
2. **Latency** (R-E1): 16 samples at 2×, 19 at 4×, plus 1 ms for the limiter (48 samples at 48 kHz). The decimators are half-band filters with 63 taps (and 27 taps for the first stage at 4×), attenuation 96 dB.
3. **Band-limiting** (R-E4): polynomial corrections (polyBLEP and polyBLAMP) with a delay inside the voice; eight points since item 174.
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

## Presets, state and settings

19. **Grid of the positions** (R-P2): continuous parameters are kept as multiples of 2⁻²⁰, switches and choices as exact steps. Every host stores 32-bit numbers and some convert them; on this grid nothing is lost, so that a restored state renders the same samples.
20. **Digits in preset files** (§4.5): numbers are written with nine significant digits, and with more only where nine do not lead back to the same position.
21. **Missing or empty name in a preset file** (R-P1): "Init". A file name that has no permitted character left becomes "_".
22. **Files that cannot be read count towards the first 2,000** of the preset folder, and program changes count them as well (§4.5, R-C). Program change numbers follow the sorted list without search filters.
23. **State loaded by the host** (R-U7) clears the undo history. The new values are reported to the host as values, without gestures.
24. **Renaming the loaded preset** (F-12) also renames the patch and does not set the modified mark.
25. **Undoing a parameter change after a preset load** leaves the modified mark on (R-U8), because the mark follows changes and is not a comparison.
26. **Tail length** reported to the host: 30 s, the longest release and delay tail that matter in practice.

## Learning and assigning

27. **Learning a chord** (F-10): keys that are pressed while learning do not sound. Their key-ups still reach the engine.
28. **Assign mode** (F-6): a click on a control that is no matrix destination does nothing.
29. **Status messages** such as "All 20 slots are in use." stay for 4 s (§5.1). They stand at the right of the status line, where the hints stand.

## Interface

30. **Names of the keys** (§5.2): the first version of the spec called the keyboard "C1 to C6 (notes 36 to 96)" and also said that C4 is note 60. Both cannot hold. The notes 36 to 96 count, so the keys are labelled C2 to C7. The computer keyboard stays within the notes 12 to 96.
31. **Mode buttons of the arpeggiator** (§5.2) are too narrow for the full names. They read "Up", "Down", "Up/Dn ex", "Up/Dn in" and "Random"; the tooltip and the accessible name are complete.
32. **"—" in the matrix lists** stands for None (§5.4).
33. **Height of the drawn waveform** (§5.3): the sum of several waveforms is divided by their number, so that it always fits. The engine is not affected.
34. **Sustain plateau in the envelope drawing** (R-U10): 90 px at the full width of 588 px.
35. **Depths of vibrato and LFO in "Set on the panel"** (§5.4) carry "±", because the modulation goes both ways.
36. **Drawings of Random, Noise and Sample** (§5.3) use a fixed series of values, so that the picture stands still.
37. **Entries of a chip's context menu** (§5.3) read "Remove → destination, amount"; one entry does both.

## Project

38. **Documents and scripts of the template** (§15): `docs/ADDING_A_PLUGIN.md`, `docs/FIXED_DECISIONS.md`, `docs/REALTIME_RULES.md` and `scripts/new-plugin.sh` are kept in step with the template by its weekly synchronisation. They still name the example plugins, which are only in the template now. The README says so.
39. **Interface tests in CTest** run on a virtual screen (`scripts/with-display.sh`) when there is no display.
40. **The detector of AC-N1.2** sees memory from the heap on all systems, and locks, waiting and file access on Linux only.
41. **The benchmark limits** (AC-N1.1) are checked on Linux only, as §9.1 defines them for that runner.
42. **Limits for time and processor load in debug builds** (§9.1, AC-N1.4, AC-P5.1, AC-U5.1, AC-U11.2): the release builds test the limits as the spec states them. The build with AddressSanitizer runs the same tests with five times the limit, because its code is several times slower and is not what users get. Tests that measure run alone, and short times are the lowest of three measurements, so that another program on the machine does not decide the result.
43. **Time until a change shows, on macOS** (R-U5, AC-U5.1, AC-U11.2): the virtual Macs of GitHub deliver a timer of 17 ms after 35 to 140 ms and a pause of 2 ms after 10 to 17 ms, so a clock measures the machine there. On macOS the two tests count timer ticks of 17 ms instead. Linux and Windows measure with the clock.

## Size of the window

44. **Zoom of the desktop** (§5): JUCE follows macOS, Windows and the whole factors of GNOME. The rest on Linux is read from the resource `Xft.dpi`, or else from the XSETTINGS entry `Xft/DPI`, once per second while an editor is open. The setting for large text in GNOME is part of that number and enlarges the editor as well. A host that reports the scale 1 does not count as having decided, because many report it whatever the desktop is set to.

## Filter section

45. **Names and labels of the filter modes** (R-E9, §4.5): preset files and `docs/PARAMETERS.md` keep the short labels ("LP4"), so that existing presets load unchanged. The interface and the host show the spelled-out names. "Enter value…" and text typed in the host accept both.
46. **Keys and mouse wheel on the mode list** (§5.3) step through the modes in the order of the list. While a character plays the closest mode, they start from the mode that is heard, because that is the one shown.
47. **"Envelope from"** (§5.3): the switch Env 1, Env 2 of the filter has a caption now, because it stands beside the high-pass block and would otherwise be read as part of it.
48. **Height of the filter display** (§5.3): 110 px instead of 138 px, which makes the room for the high-pass block.

## Output level

49. **Limiter instead of a clamp** (R-E19): the output used to be cut off at ±1.0, which is digital clipping. The limiter looks 1 ms ahead, so that the gain is down before the peak comes. Without that delay the first peak would have to be cut off after all.
50. **Mark beside the meter** (§5.1): it used to show clipping, which no longer exists. It now shows that the limiter works.
51. **Level of "PS resonator pad"** (Appendix A.10): `amp.level` has the gain 0.28 instead of 0.64, 7 dB less. It was the only factory preset that went well above 0 dBFS with eight notes.

## Aliasing

52. **Band limit in front of the four-pole filters** (R-E9): most of their aliasing came from the part of the oscillator signal between 20 kHz and half the internal rate, which the saturation mixes down into the hearing range. Removing it first brings more than doubling the internal rate again (typically 28 dB instead of 7 dB for notes 84 and 96), for about one percentage point of load at 32 voices. The two-pole filters of CS, PS and OB alias far less and stay without it.
53. **Peak of a bright sawtooth** (R-E2): without the part above 20 kHz the corner of the waveform overshoots, so that a single note with an open filter peaks up to 1.4 dB higher than before. RMS and the peaks of the factory presets stay the same. AC-E2.1 therefore checks the RMS as well, and its peak moved from −18.9 to −18.2 dBFS.
54. **Not covered by the band limit:** the aliasing of a self-oscillating filter comes from its own loop. Below 4 kHz it is at least 64 dB down; higher it can be stronger at 2×.

## LFO

55. **Fade-in after the LFO delay** (R-E12): the manuals give the silent part only, so the fade-ins of J8 (as long as the silence), J6 (half of it) and P6 (0.15 s) are estimates from the delay circuits. For the Juno-60 the schematic notes the ramp behind it: 2 s to the threshold, 3 s to the end. In P6 the fade-in is never longer than the silence, so that turning the delay up from 0 does not jump.
56. **Meaning of the delay time in the value text** (R-U4): "silent" or "to full" behind the time, because the same number stands for different things in different styles.

## Ranges after the manuals

57. **"Until silent" is five time constants** (R-E11): the Xpander manual gives about 90 s until the release reaches zero. The time of a decay or release has always been five time constants here, 43 dB down, so the M12 shows 90 s at the top and has fallen by that much then. The voice stays busy until its contour is below 0.0005, 137 s after a key-up at full level.
58. **Limit of modulated envelope times** (R-E11): twice the longest time of the style, but at least 60 s, instead of 60 s for all. The matrix can ask for 16 times the time, which would be 24 minutes for the M12. Styles whose ranges end at 30 s or less keep the limit of 60 s, so that no existing sound with one of them changes.
59. **`M12 Pure` names its LFO rates** (Appendix A.5): it used the default position before, which gives another rate in the new range.

## Effect filters

60. **Filters of the Juno chorus at 44.1 and 48 kHz** (R-E18): a plain digital filter falls far too fast below half the sample rate (at 44.1 kHz about 27 dB too much at 15 kHz). These filters keep the analog poles and place their zeros so that the curve stays within 2 dB up to 15 kHz.
61. **Left out on the chorus board** (R-E18): the RC behind the delay chip (1.65 kΩ, 2.2 nF: 44 kHz, 0.5 dB at 15 kHz) and the hold of its clocked output, because the interpolation of the line loses about as much at 44.1 and 48 kHz.

## Several waveforms of one oscillator

62. **Output factor stays at 0.25** (R-E2, R-E4): waveforms add up at full level now, so an oscillator with several of them is 3 dB (two), 5 dB (three) or 6 dB (four) louder than in 1.1.0 as long as the filter does not saturate. Lowering the output factor instead would have made every other sound quieter. The limiter takes the peaks of large chords; the table in R-E2 says how much that is.
63. **Factory presets with sawtooth and pulse** ("J6 Pure", "CS Pure", "Juno into OB") keep their recipes and are 1 to 3 dB louder, as the owner decided for existing presets. With four notes at velocity 127 they stay below the limiter. With more notes it takes up to about 1 dB in the first two and up to about 3 dB in "Juno into OB".
64. **Drawing of the oscillator** (§5.3) stays divided by the number of waveforms: it shows the shape, and four waveforms at full level would not fit.

## Polysix ensemble

65. **Speed of the ensemble** (R-E18): the original has no speed control here, its LFOs are fixed. The Speed knob has the original's rates at its centre and reaches up to the 1.2 Hz of 1.1.0, so that every stored slow rate stays. The fast rate follows with the ratio of the original (20.7 instead of 10), so a stored sound keeps its slow sweep and gets about twice the rate in the fast one. The fast one is half as deep as in 1.1.0 (1/12 of the slow one instead of 1/6, from R218–R223 on the effects board, service manual PDF p. 9), so its vibrato in cents stays about the same. The rates follow from R and C alone. A simple simulation in which the inverters run into their limits gives about 0.25 and 5.4 Hz, with nearly the same ratio; both lie in the range, and only a measurement of an instrument could settle it.
66. **"P6 Pure" and "Moog ensemble" run at the original's speed** (Appendix A): 0.183 Hz instead of 0.6 Hz. They are recipes of the original, so they follow it rather than the old value.
67. **Loudness without the dry signal** (R-E18): the factor 1.14 gives each side the power that it had with the dry signal, for sounds whose parts do not cancel. Left and right have less in common now, so a mono sum is about 2 dB quieter than before.
68. **Six-point interpolation for the ensemble only** (R-E18): the lines had to become 4 dB louder and the dry signal no longer covers their images. Six points instead of four make up for that up to 17 kHz at the original's speed, at low cost. The other effects keep their four points and their sound.
69. **Low-passes of the ensemble stay as they are** (R-E18): on the board four two-pole sections (12 kΩ, 1.2 nF/680 pF: 14.7 kHz, Q 0.66; two in front of each delay chip, two behind) give −5 dB at 10 kHz. The present 9 kHz low-pass gives −4 dB there and is within 2 dB of them up to 12 kHz.

## Resonators of the PS-3300

70. **High-pass at every intensity** (R-E18): on the original's board (PS-3100/3300 Schematics, PDF p.2) both ends of the INTENSITY pot are taken behind the high-pass, so with the resonators on the sound loses its low bass even at `res.mix` 0. PolySub does the same. That board shows no bypass; `res.on` off takes the high-pass out too.
71. **Left out on the resonator board** (R-E18): the load of the band-passes on the divider in front of them (27 Ω against 82 nF or less, noticeable only above some kHz) and the output coupling capacitors.

## Direction of J6 Chorus I+II

72. **Switched while it sounds** (R-E18): the right delay line glides to its new course within 50 ms, because a jump of up to 0.8 ms would click.
73. **"Opposite" and "Together" change nothing with the other effects** (R-U3): the switch stays visible and dimmed there, and All styles (F-5) leaves it as it is, like the knobs of the slot.

## LFO waveforms that only push upwards

74. **Sizes** (R-E12): Memorymoog 0 to +2 with the triangle at ±1 (written in the schematic). Prophet-5 0 to +2 as well: the sawtooth follows from the drawing, the square would come out up to 10 % higher, which is left out because it depends on the output voltage of the chip. OB-Xa 0 to +1: the square is higher than the triangle in volts, but the amplifier behind both limits them to about the same height.
75. **Sawtooth of the OB style** (R-E12): the program LFO of the OB-Xa has none, but the LFO of the modulation lever has one that starts at zero, so it follows that.
76. **Tremolo stays as it was** (R-E10): the three synths have no LFO on the amplifier, so there is nothing to copy. A square of 0 to +2 would have raised the level by up to 3.5 dB above the set one. The tremolo therefore uses the whole shape between the set level and the depth in every style.
77. **Values above 1** (R-E12, R-M1): kept for pitch, cutoff, pulse width, matrix and lag, because that is what makes the interval as large as on the original. Tracking generators and the Sample waveform have a fixed range and get the shape scaled into it; cutting it off at 1 would flatten half of a sawtooth.
78. **Drawing** (§5.3): waveforms that reach +2 are drawn from −1 to +2 with a lower zero line. The others keep their scale.

## Matrix-12 filter with three sections

79. **Only the M12 style uses the three-section loop** (R-E9): in the other styles LP1, LP3, HP1, HP2, HP3, Notch and Phase are extensions their references do not have, so there is nothing to follow, and existing sounds stay as they are.
80. **The first section is taken out completely** (R-E9): in the original 100 pF remain, a low-pass at 330 × cutoff. It would only darken the high-pass modes at cutoffs below about 60 Hz (at 20 Hz from 6.6 kHz), and it does not move the resonance.
81. **Resonance law and bass compensation of the M12 stay** (R-E9): the feedback path is the same for all modes, so k is not raised to bring the seven modes to self-oscillation. At full resonance their peaks are 5 dB (LP1) and 8 dB (HP1) above the input gain.

## Levels of the waveforms

82. **Matrix-12 levels read again** (R-E5): the resistors give 36 mV for the sawtooth, 19 mV for the pulse and 56 mV for the triangle, not 37, 21 and 57 mV: the 47 kΩ to ground behind the sawtooth's switch and the diode of the pulse had been left out. The voltage of the pulse is an estimate. With both waveforms on, triangle and sawtooth load each other a little (0.3 dB); one fixed level per waveform is close enough.
83. **The sawtooth is the reference** (R-E5): a sound with sawtooths only is as loud as before in every style. The sine, which the original does not have, keeps the level 1, so existing sounds with it do not change.
84. **Cross-modulation without the levels** (R-E7): the FM of the original takes the triangle in front of the level resistors, so the full scales and the FM depth of existing sounds stay as they are. The source is computed twice only while its style has a level other than 1 for a waveform that is on.
85. **Drawing of the oscillator** (§5.3): also divided by the loudest level of the style, so the triangle of the M12 fits, and switching between waveforms shows how loud they are.
86. **`M12 Pure`** (Appendix A.5) keeps its recipe: the pulse of Oscillator 2 is 5.7 dB lower beside the sawtooth, as in the original, and the preset is about 3 to 4 dB quieter.

## Envelope times of the OB-Xa

87. **Calculated times, rounded** (R-E11): the parts give 1.13 ms to 16.6 s for the time constant, so an attack of 1.65 ms to 24.3 s and a release of 5.6 to 83 s. The table uses 1.7 ms to 25 s and 6 ms to 85 s, the values of the issue; the difference is far below the part tolerances. The spacing in between is even in octaves, as in the chip, if the knob moves the control voltage evenly.
88. **Attack target stays 1.3** (R-E11): the data sheet of the AS3310 names 7.0 V behind a peak of 5 V, which would be 1.4 and an attack of 1.4 ms to 21 s. The times of the issue are calculated with 1.3, and changing the target would change the shape of every existing attack with this style.
89. **Shortest times are longer than in 1.1.0** (R-E11): attack 1.7 instead of 1 ms, decay and release 6 instead of 2 ms. Stored shorter times go to the new shortest one. `OB Pure` (Appendix A.4) had attacks of 1.6 and 1.2 ms and starts at 1.7 ms now; its other times are the same.

## Polyphonic unison of the Jupiter-8

90. **The mode is called Shared** (R-E15): one short word that fits the switch beside Poly, Solo and Unison and says what happens: the held keys share the voices. "Split" would be mixed up with the key mode. The existing Unison keeps its name and its sound.
91. **Same level for every voice** (R-E15): `1/√voices` as in Unison, not a level per key. All voices always sound, so the sum is constant without any correction while playing, and releasing voices are part of it, because a new key takes them. After a release the other keys do not get louder; the total returns to full at the next key press.
92. **A key that waits sounds as soon as a voice is free** (R-E15): with all voices taken, the manual says that no new note sounds "until one of the original eight is released". The waiting key therefore takes the voices of the released one, which then do not fade. This is the only sharing out at a release.
93. **PS oscillators start with free phases in Shared** (R-E5): with the divider's phases, eight voices on one key would add up to 9 dB more than on eight keys. The existing Unison stays as it was.
94. **"Damp old notes" has no effect in Shared** (R-E15): a new key takes all voices anyway, so there is no old note left to shorten.
95. **Repeated and overlapping notes** (R-E15): a key pressed again under the pedal keeps its turn, otherwise it could fall silent when more keys are held than there are voices. Of the arpeggiator's notes only the latest counts, otherwise a gate of 100 % would give each step half of the voices, or none with one voice.
96. **Automation of the voice mode** (R-P1a): a fourth choice moves the positions of Solo and Unison. Presets and states keep the mode; host automation written with 1.1.0 has to be drawn again.

## High-pass of the Juno

97. **Four steps, the first one is off** (R-E18): on the chorus board of the Juno-60 (service notes p. 11) position 0 connects the voices to the next amplifier without a capacitor. What remains, two coupling capacitors of 10 µF, lies at 1 Hz. A fifth position "off" beside a flat 0 would sound the same, so 0 is both, and it is the default.
98. **Cutoffs from the parts** (R-E18): 22, 10 and 4.7 nF into 470 kΩ parallel to 33 kΩ, taking the input of the amplifier IC6 behind R69 as ground. That is a calculation, not a measurement.
99. **Also in the filter display** (§5.3): the sum high-pass is linear and follows the voices, so its curve can be added to the drawing. The handles still belong to the high-pass per voice.
100. **Steps are switched softly** (R-E18): the original switches from one capacitor to the next at once. PolySub fades or glides for up to 20 ms, long enough for loud basses.
101. **Not set by All styles, recipes and presets** (F-5, Appendix A): every existing sound stays as it is. `J6 Pure` and the button J6 leave it at 0.
102. **Peaks** (R-E18): a high-pass turns the edges of low saw and pulse waves into spikes. A single low note peaks up to 4 dB higher with step 1 although its level falls by 6 to 8 dB. The original does the same, the calculation has no limit there, and the limiter follows behind it.

## Polysix chorus and phaser

103. **Depth 1 is the original's sweep** (R-E18): the original has only a speed control for chorus and phaser and always sweeps the whole range. Of the ranges that the service manual allows, the chorus takes the outer limits (2 to 5.6 ms), as the issue asks; the clocks noted in the schematic (120 to 60 kHz) would give 2.1 to 4.3 ms. A stored depth keeps its position, so its chorus sweeps about a third as far as before and sounds calmer.
104. **Loudness of the chorus** (R-E18): the dry signal stays at 1 and the delayed one falls to 0.5, so each side is about 2 dB quieter than in 1.1.0. The board sets this: the dry signal has the same level in chorus and phaser (R100, R99), and the service manual notes at fig. 8 that the chorus is "not as full" as the other two. A mono sum is as loud as before.
105. **Left out on the effects board** (R-E18): the high-passes in front of the chorus mixer (C62 with R100: 48 Hz, C60 with R91: 32 Hz); that all effects are about 1.7 dB quieter there than Off (R121 12 kΩ against R122 10 kΩ); and that the sweep gets narrower and rounder as the speed goes up (C69 with R134: a low-pass at 3.4 Hz behind the LFO), for which the player has the depth.

## Phase modes of the Matrix-12

106. **Whole numbers as weights** (R-E9): the resistors give 1, −3.01, 6.06, −4.02. As in the other modes the weights are the numbers they stand for, 1, −3, 6, −4. The difference is within the 1 % of the parts and would only leave the lowest bass at −30 dB instead of silencing it.
107. **Only the M12 style mixes in the dry signal** (R-E9): in the other styles Phase and Phase+LP1 are extensions without an original to follow, so they stay pure all-passes and existing sounds with them stay as they are.
108. **The name "Phaser (all-pass)" stays for all styles** (§4.5): the service manual calls the mode "3P AP" too, although its mix is not a pure all-pass.

## Filter of the Jupiter-8 and the Juno

109. **Bass compensation changed too** (R-E9): the check asked for in the issue confirms 0.31 for the Juno and 0.13 for the Jupiter-8 from the resistors, so both replace the common 0.23. At full resonance the Juno's bass is 1.4 dB louder and the Jupiter-8's 2 dB quieter than before. Not taken over: in the original the compensation goes through the saturating amplifier together with the feedback; here it stays linear, as in all styles.
110. **Tuning of the self-oscillation stays** (R-E9): it depends on k and on Vs/Vf, not on the size of the two. That ratio moves from 1.81 to 1.88 for the Juno, and the tone stays in tune.
111. **No make-up gain** (R-E2): peaks before the limiter move by −5.7 to +3.2 dB with three sawtooths at full level. The Juno with high resonance gets louder, because its peak is no longer flattened; the Jupiter-8 gets quieter, because the feedback and the smaller compensation now really take the bass away. The loudest case with a sawtooth, eight notes at full resonance, reaches +1.6 dBFS, no more than without resonance.

## Wider ranges

112. **Jumps of the LFO between control steps** (R-E12): with a rate of 200 Hz a cycle has only 15 control steps, and a jump that waits for the next one makes sawtooth and square audibly uneven. Spreading jumps and corners over the neighbouring steps lowers these errors by 9 to 14 dB in the LFO itself and by 40 dB in the pitch, at every rate and in every style, without a faster control rate. An edge takes at most 0.7 instead of 0.4 ms.
113. **Low-frequency switch of the styles without one** (R-E3): the 7 octaves of the Jupiter-8 stay for J6, OB, M12, CS, P6 and PS.
114. **Low-frequency switch of the Memorymoog** (R-E3): 5 octaves, as the service manual says. Its two capacitors give a factor of 34, which would be 5.09 octaves; their tolerance is larger than the difference.
115. **Frequency knob of the Prophet-5 with the switch on** (R-E3): on the original it then covers twice its range. Left out, because range and semitones already reach further than the knob.
116. **Fastest arpeggio stays at 50 steps per second** (§4.3): the Polysix ends at 40; stored sounds may use more.

## Pulse and noise of the OB-Xa

117. **Pulse of the OB style** (R-E5): 0.77 (−2.3 dB) is the divider with 13.7 V from the chip and the load of the mixer resistors, which takes 0.2 dB. The 13.7 V are an estimate from the usual output of the CEM3340 (its supply less one diode drop); with 13.4 V it would be 0.2 dB less.
118. **Sawtooth and pulse together with the OB style** (R-E5): the original switches between the two. PolySub adds them as in every style, with the pulse at its lower level.
119. **Noise colour stays a setting of its own** (R-E6): neither the OB style nor All styles switches it to pink, so stored sounds keep their colour and choosing a character does not change a control the player has set. `OB Pure` has no noise, so its recipe stays as it is.
120. **`Three makers`** (Appendix A) keeps its recipe: its third oscillator is an OB pulse, so the preset is about 1 dB quieter. `OB Pure` has sawtooths only and `Juno into OB` takes just the filter of the OB, so both sound the same as before.

## Resonance of the Polysix

121. **8 V is 80 % of the knob** (R-E9): the schematic of KLM-366 gives the resonance control 0 to 10 V and notes "8 V → OSC", so the 8.000 V of the adjustment are r = 0.8.
122. **Only the factor of k changes** (R-E9): 5.4 instead of 4.6, with the exponent and both saturation levels as before. The feedback is 17 % stronger at every position, stored presets keep their position, and at full resonance the tone reaches 0.79 times the sawtooth instead of 0.56.
123. **Tuning fitted again** (R-E9): the old constants were made for k up to 4.6 and would leave the tone 37 cents flat at full resonance, where the original is tuned (item 4 of the adjustment). Now it stays within 11 cents at low cutoffs. Towards the top of the range it goes sharp with 2× oversampling, 15 cents at 4 kHz and 40 cents at 8 kHz.
124. **First section averaged over each sample** (R-E9): the stronger feedback alone would have raised the inharmonic tones of a whistle at 8 kHz from −51 to −29 dB at 2× oversampling; averaged they are at −61 dB. Running the filter at a higher rate would cost far more; this adds about 7 % to a voice with the P6 filter. Raising the saturation level of the sections would have worked too, but would change the sound of every driven P6 filter. Whistles above 12 kHz at full resonance remain rough at 2× (−29 dB at 14 kHz, −33 dB before), because the filter is driven harder there than it could be before.
125. **Cutoff of the P6 ends at 0.34·fo** (R-E9): near half the sample rate the solver overshoots. With the filter fully open and full resonance a single sawtooth came out ten times too loud before, and thirty times with the stronger feedback. The limit is above the hearing range and only counts together with high resonance.
126. **Voice variation still counts** (R-E20): it moves k by a few percent per voice, and the oscillation starts only just below 80 %. At exactly 80 % some voices whistle louder than others, and a few not at all. The adjustment stands for variation 0.
127. **`P6 Pure`** (Appendix A.8) keeps its recipe: with resonance 0.2 it is far from oscillating (k 0.78 instead of 0.67) and about 0.4 dB quieter. No other recipe uses the filter of the P6.

## Overdrive of the Memorymoog

128. **Overdrive in front of the envelope** (R-E10): in the schematic of the Memorymoog the envelope is the current of the 3080 and the filter signal its input voltage. So the voice saturates first and is turned down afterwards, and a quiet note is as distorted as a loud one.
129. **Mixer clipping and overdrive belong to the filter style** (R-E6, R-E10): there is no style for the mixer or the amplifier, and in the original all three stages sit around the ladder. Oscillators of other styles into the MM filter get the whole Memorymoog path, MM oscillators into another filter get none of it. The added sine of the CS-80 bypasses the overdrive as it bypasses the filter.
130. **Noise does not clip** (R-E6): the text of the service manual lets U12A sum the noise too, the schematic feeds it in behind U12A. The schematic was followed.
131. **A knee for the clipping of the mixer** (R-E6): the original operational amplifier clips harder. The knee of ±20 % around the limit is there for the aliasing; a knee half as wide aliases 3 to 6 dB more with three pulse waves.
132. **Make-up gain 0.63** (R-E10): chosen for the three factory presets with this filter. A single quiet oscillator is up to 3.7 dB louder than in 1.1.0, three at full level with the filter open are 5 dB quieter, because the amplifier compresses.
133. **Filter display without the overdrive** (§5.3): it shows the response of the filter alone, as before.

## Filter distortion of the Prophet-5 and the OB-Xa

134. **Clipping level 3** (R-E9): an estimate, because the schematics do not tell the level at the filter (the oscillators pass OTA mixers whose control current is not given). Three oscillators at full level with one waveform each reach exactly ±3, so one or two oscillators, `P5 Pure` and `OB Pure` stay in the straight part (only the overshoot at the edges of `OB Pure` touches the bend, in less than 0.1 % of the samples), while stacked waveforms, three loud oscillators and the resonance of the two-pole filter clip. With 2.5 two oscillators at the default level would already bend at their edges.
135. **One output stage instead of a clip in every section** (R-E9): in the chip each of the four buffers clips. For a low-pass the output shows nearly the same, and a clip inside the loop would need more iterations for every voice. Left out with it: the first section clipping early in a loud self-oscillation, which the data sheet excludes too.
136. **Softest bend that keeps the data sheet's 0.1 %** (R-E9): it starts at 72 % of the level, 2.9 dB below it. The curve is a polynomial with continuous curvature, bounded, and runs at the oversampled rate. With three oscillators at ±9 the aliasing stays below −70 dB at 2× and −93 dB at 4×.
137. **Sections nearly linear, Vs = 6 instead of 1** (R-E9): with Vs = 1 the third harmonic exceeded 1 % for loud signals near the cutoff, and the tone lost up to 12 dB there. P5 and OB (four-pole) therefore sound brighter around the cutoff and resonance stands out more. The new Vf keeps the self-oscillation as loud as it was (0.78 and 0.42), and it now needs almost no pitch correction.
138. **Asymmetry of the cells with opposite signs** (R-E9): +3 % in the sections and −3 % in the feedback, because with equal signs the second harmonics of the two cancel in part and the third would lead in the self-oscillation.
139. **High-pass at 5 Hz behind the output stage** (R-E9): the asymmetry turns a signal into a little DC that changes with level, cutoff and resonance. The original has a coupling capacitor behind the filter as well (Prophet-5: C4164 with R4460, 1 Hz).
140. **The two-pole filter of the OB** (R-E9) gets the same output stage. Its core and its resonance stay as they are, so near its cutoff the third harmonic still leads.
141. **Whistle of the P5 above 8 kHz at 2×** (R-E9): at full resonance some aliasing remains, −40 to −65 dB in most places and up to −25 dB where the pitch comes near a whole fraction of the oversampled rate (12 and 13.7 kHz at 48 kHz). At 4× it stays below −88 dB, near those pitches below −64 dB. In 1.1.0 the same whistle was up to 270 cents sharp and snapped to such fractions, where the aliasing hides, and reached −32 to −43 dB in between, from 5 kHz on. A softer curve in the feedback brought only about 5 dB, so the tanh stays.

## Chorus and tremolo of the CS-80

142. **Later board** (R-E18): the owner decided to follow the later state of the boards OE1 and OE2. It also puts 10 nF instead of 1 µF behind the mixer of the taps, a high-pass at 1.8 kHz that the issue did not list. PolySub takes it over, because the filters belong together: 499 Hz and 1.8 kHz leave the taps only the middle of the sound.
143. **Taps against the dry signal** (R-E18): estimated at 1.4 for tap 1. The procedures give 0.65 V behind the VCA for a sine at B4 and 0.27 V behind the output amplifier; with the later board's gain of 3.2 and an unknown loss of about 1 to 4 behind it, 0.09 to 0.34 V arrive in front, so tap 1 at 1 kHz is 0.7 to 2.9 times as loud as the dry signal. 1.4 is the middle of that. It also makes the tremolo clearly audible (a chord swings by 5 dB on one side); at 0.5 that would drown in the beating of the chord itself.
144. **Loudness** (R-E18): 0.8 and 0.37 give the loudness of 1.1.0 at depth 0.5. On the original both effects are equally loud; the lower level of the tremolo is that of 1.1.0.
145. **Swing of the VCAs in the tremolo** (R-E18): 0.54 is 0.7 through 150 kΩ into the 500 kΩ of the Depth knob. The 1 MΩ behind the knob would lower it to 0.48; that is within what the estimated voltage of the LFO chip leaves open.
146. **Ratio of the two LFOs** (R-E18): 500 : 56 = 8.93 from the procedures instead of a rounded 9, so that both top speeds are exact.
147. **High-passes in front of the line** (R-E18): the original has them behind the MN3001. In front they run once instead of twice and sound the same, because the delay moves slowly against their cutoffs. The 499 Hz low-pass stays behind, where it also takes away images of the interpolation; four points are enough then.
148. **`CS Pure` keeps its recipe** (Appendix A): its chorus swings at 0.45 and 0.05 Hz now. It is as loud as before within 1 dB, but much narrower, because both taps go to both sides (correlation of left and right 0.97 instead of 0.25 to 0.5).

## Mono output of the Polysix effects

149. **Mono holds for the whole slot** (R-E18): the dry part of Mix is the mono sum too, so left and right are the same at every setting of Mix, also when the voices are spread in stereo. With Mix at 0 the slot is then still a mono sum; a player who wants the input unchanged sets the slot to Off or the output to Stereo.
150. **No make-up gain for the ensemble** (R-E18): in mono each side is about 2 dB quieter than in stereo, because there one line stands out on each side. The sum of both sides stays as it was, and so does everything that is played on a mono system.
151. **All styles leaves the switch alone** (R-E18): P6 still starts in stereo, and the switch keeps what the player has set, like the direction of J6 Chorus I+II.

## Ring modulator, LFO and sine of the CS-80

152. **CS LFO from 0.2 Hz** (R-E12): the range is taken as decided, which puts 6.32 Hz at the centre. The original's 6.67 Hz (one cycle in 150 ms ± 5 %) would need 0.22 Hz as the lower end.
153. **The sine after the filter is 1.9 dB louder in every style** (R-E10): only the CS-80 has it, and no style belongs to it, so its level is a constant and not part of a style. The sine button of the oscillators stays at the level of the sawtooth.
154. **Reading 1.00 V against 0.80 V** (R-E10): the adjustment procedures give peak-to-peak values, and PolySub compares the same way. The effective level of the sine is then 1.1 dB below that of the square.
155. **LFO 1 and 3 to 5 of `CS Pure`** (Appendix A) drive nothing and stay at their default position, which now gives 36 instead of 20 Hz. LFO 2 moves the pulse width and keeps its 1.09 Hz.

## Resonance of the Jupiter-8

156. **k = 3.6 at full resonance** (R-E9): the calibration drawing allows 3.53 to 3.63 (7 to 9 cycles down to a quarter). It shows 9 cycles between the first and the last peak, and the pulse of the calibration is loud enough to shorten the ringing a little (7.9 instead of 8.3 cycles), so the value lies in the upper half.
157. **The law stays linear and stored resonance positions stay** (R-E9): the same position gives 5 % less k. That is hardly heard at low and middle settings; only the top of the range changes, as intended.
158. **The limit for the voice variation stays at 3.95** (R-E9): with k = 3.6 the largest deviation would reach 3.97, just below oscillation, and the limit keeps some distance from it. The spread of ±3 % per unit of deviation is the same as in the other styles.

## Sources and calibration values

159. **Calibration values that PolySub misses are listed, not tested** (Appendix D.2): the 22 Hz of the Juno-60's LFO differ from the service manual. A test with a wider tolerance would hide that, and a change of the sound needs a decision of the owner. The owner decided on 28 December 2026 to fix two more, the cross-modulation of the Jupiter-8 and the noise level of the Juno-60 (below).
160. **6.9 V of the Memorymoog are not turned into a level** (Appendix D.2): the manual gives no oscillator at the same point, so any factor would be a guess.
161. **"Rings for about five cycles"** (R-E9): the drawings of the PS-3200 show four to five cycles until the line is flat. "Flat" is read as a tenth of the first swing, about the thickness of the line.
162. **The tag LIT is gone** (source tags): its last use, the widest pulse of the Juno, is confirmed by the service notes (p. 24). Instead the tags now name what the text already used: data sheet, derived, estimate, and the owner's earlier plugins.

## Resonance of the two-pole filter of the OB-Xa

163. **Q = 48 at full resonance** (R-E9): an estimate. The service manual only says that the trimmer goes back "just to the point at which the oscillation stops" (printed p. 18). A damping of one hundredth of the full one is about what a trimmer set by ear leaves over. It rings four times as long as before and is as safe from oscillation as before, because the damping stays positive for every voice. More would mainly add aliasing at high cutoffs, and loud signals would not show it.
164. **Only the top of the knob changes** (R-E9): below r = 0.5 the filter is within 0.2 dB of before, so `OB Pure` (r = 0.3) and `Juno into OB` (r = 0.15) sound the same. A plain 0.5·96^r would have raised the peak by 6 dB in the middle.
165. **The band-pass is no longer turned down above Q = 12** (R-E9): it is an addition of PolySub, scaled to a peak of 0 dB. With loud signals the damping holds the resonance, so the scaling alone would have made it 11 dB quieter at full resonance. Now it stays as loud as before there.
166. **Limiting stays at Vs = 2** (R-E9): it gives 0.44 % distortion 6 dB below clipping at full resonance, against 0.5 % typical for the oscillating chip in the data sheet, so there is no reason to move it.
167. **More aliasing at the top of cutoff and resonance is accepted** (R-E9): with one sawtooth at 2× and fc = 16 kHz it rises by 3 to 13 dB at full resonance (to −58 dB for note 60, −53 dB for note 96), because the resonance lifts the aliasing of the oscillator like everything else at the cutoff. A filter without any saturation shows the same. With full filter FM the ringing of one cycle now reaches into the next, and its phase depends on where the samples fall. At full resonance and full depth that gives −27 instead of −52 dB for note 60 and −18 instead of −21 dB for note 84 at 2×. A lower Q would be the only cheap remedy.

## Cross-modulation of the Jupiter-8 and noise of the Juno-60

168. **The style of the modulated oscillator sets the depth** (R-E7): the calibration adjusts the shift of VCO-1. Only the exponential modulation of the pitch changes. The Jupiter-8 has no linear FM, and its cross-modulation reaches neither the pulse width nor the filter.
169. **6 octaves at the top** (R-E7): the manual names only the centre. A linear slider and an amplifier whose gain is proportional to its control current give twice as much at the top. Up to the centre of the knob the depth is below the 4 octaves that every other style reaches at its top.
170. **Cross-modulation integrates the pitch exactly** (R-E7): the greater depth of J8 first brought much more aliasing, −36 dB for two sawtooths at note 60 and the centre of the knob at 2×. Nearly all of it came from taking the frequency once per sample. With the mean over the sample it is −73 dB, and −96 instead of −48 dB at 4×. The other styles gain in the same way. What is left comes from the edges of the modulated oscillator itself and grows with pitch and depth: at note 84 and the top of the knob −25 dB at 2× and −54 dB at 4×.
171. **The noise follows Oscillator 1** (R-E6): noise has no style of its own, and the sub-oscillator follows Oscillator 1 too. Pink noise gets the same gain, so that the colour switch does not change the level.

## Constant oscillator sum

172. **A switch instead of a mix knob** (R-E6): the owner keeps the levels that add up and gets the steady drive of the Jupiter-8 as an option for all three oscillators. The three level knobs and their modulation stay as they are.
173. **Divided by the sum, not by its power** (R-E6): the drive of the filter follows the peak, and the sum of the Jupiter-8 stays about the same too. Two detuned oscillators are then about 3 dB quieter than one.

## Aliasing below −90 dB

174. **2× oversampling with the causes removed, not 4×** (R-E1): the owner asked for less than −90 dB. Of the 122 sounds of AC-N1.5, 34 reached it at 2× and 98 at 4×, because modulation at audio rate and the ring modulator aliased at any rate, while 4× costs 1.6 times the load. Now all reach it at both rates.
175. **Kernel of eight points** (R-E4): the best kernel of four points is 56 dB down where the overtones fold, that of six 75 dB, that of eight 87 dB. The load hardly changes, because the corrections are only computed at edges.
176. **Cutoff modulation as a waveform** (R-E7): smoothing the modulation signal would not have been enough, because the exponential and the tangent make new overtones out of it. The kernel of the sixth-order B-spline is 6 dB down at 24 kHz for `fo` = 96 kHz; that dulls only the steps of the cutoff, not the sound.
177. **Only the filter at 4×, with half the Newton steps** (R-E9): so it takes about as many steps per second as before. Starting on the line through the last two samples removes the error that one step leaves: a whistle at 10 kHz was 10 cents flat without it, and is 1 cent flat with it. Whistles gain the most, for example P5 at 12 kHz from −25 to −84 dB. Above 15 kHz two steps stay, or a J8 filter near the edge of oscillation would whistle at 30 kHz.
178. **Juno high-pass and ring modulator in front of the decimator** (R-E18): the decimator lets the band around `fs`/2 through, and the ring modulator would shift what has folded there into the audible range. The high-pass has to stay in front of the ring modulator, so it moved as well.
179. **Left as it is:** at 44.1 kHz the decimator ends its stop band at 18 kHz, so above 18 kHz aliases up to about −50 dB remain. A steeper decimator would need about twice the latency.
180. **Full load up to 33 %** (§9.1, the owner's decision of 28 December 2026): 30 % plus a tenth of that is fine, because most users have a faster processor than the reference machine. The new engine needs 19 to 30 % on the build machine, 2 points more than before. Compiling the kernel a second time for AVX2 and FMA saved another 3 points in a test; it is left out, because it would need a choice at run time on every system.
181. **A stress test among the factory presets, only while 1.2.0 was developed** (§4.5, the owner's decision of 28 December 2026): "CPU stress test" was the benchmark in its heaviest character, for comparing the CPU display with the 33 % of the specification. It is no sound, so the release does not have it.
182. **A second kernel for AVX2 and FMA after all** (§9.1, replaces the last sentence of 180): on the owner's i7-4770 the full load was 29 to 42 % and eight voices 8.5 %, above the limits. The kernel now computes eight voices at a time where the processor can, which takes about a third off the full load and nearly half off eight voices on the build machine. Both kernels are one source, `VoiceKernelCode.h`, compiled twice; everything they share lies in an inline namespace per instruction set, so that no AVX2 code reaches a processor without it (AC-N1.7).
183. **Division by estimate in the AVX2 kernel** (R-E9): the divider of the i7-4770 takes twice as long for eight numbers as for four, so eight voices would have gained nothing in the filters. An estimate with one correction step is exact to 2·10⁻⁷ and three times as fast there. With exact division and without FMA both kernels give the same samples bit for bit for a single voice.

## Factory presets of 1.2.0

184. **Loudness set with the patch volume** (Appendix A.13): `p.volume` stands behind filter, amplifier and effects, so the sounds stay as they are. The nine buttons take only the layer from a recipe, so they are as loud as before. The factory presets were between −22.0 and −13.9 LUFS and are within 0.5 dB of −18 LUFS now.
185. **Loudest 0.4 s instead of the mean** (Appendix A.13): it treats a pluck and a pad alike, whatever the length of the note.
186. **`Init` is not matched** (Appendix A.13): it is all defaults, the starting point for own sounds.
187. **More voices than the original** in `Juno pluck`, `Juno strings`, `Juno organ` and `Prophet clav` (Appendix A.11): these are sounds of PolySub, not recipes, so long releases do not cut notes off.
188. **Tuning of `Cross-mod bell`** (Appendix A.11): exponential modulation raises the mean pitch by the same ratio on every key, so a fixed offset of Oscillator 1 puts the bell in tune. A turn of the Amount knob changes the pitch too, as on the Jupiter-8.
189. **Four sounds per original** (Appendix A.12): the well-known sounds follow published descriptions of the settings where there are any. Name and comment give only loose hints until the owner has clarified whether the source may be named.
190. **A file of its own for the bank**: with 64 presets the bank moved from `core/Patch.cpp` to `core/FactoryBank.cpp`.
191. **`Tokyo sparks` stays 4 dB quieter** (Appendix A.13): with eight notes at full velocity its first milliseconds would reach the limiter.
192. **Up to 40 % with high notes** (§9.1): on the i7-4770 the owner measured 28 % with low and 38 % with high notes held, and 40 % while sliding over the keys, all with the full load. The limit of 33 % stays: it is for the notes of the benchmark. Making high notes cheaper was issue #83, see 200 to 203.

## Changes of 1.2.1

193. **The LFO only widens the pulse in J8, J6 and P6** (R-E4, issue #90): in the originals the PWM knob sets how far the LFO moves the width away from the square. PolySub moved it to both sides, twice as far, which is heard as a detuning that doubles with every octave downwards: ±50 cents instead of ±25 on C2 with the Juno at full depth. The other six styles are right as they are.
194. **The delay of the LFO does not hold up the pulse width** (R-E4): the Jupiter-8, Juno-6 and Juno-60 take the pulse width in front of the delay, and the Polysix has an oscillator of its own for it.
195. **A corrected sound is not compensated in the patches** (R-P1a, the owner's decision of 30 December 2026): when something made the sound wrong and is corrected, factory presets and stored sounds keep their settings and are played the corrected way. Adjusting them would only keep the wrong sound. All presets with this modulation become calmer, among them `J6 Pure`, `Juno strings`, `After hours pad` and `P6 phaser keys`.
196. **The format version stays 2** (§4.5): nothing is converted, so presets go both ways between 1.2.0 and 1.2.1. During the work on 1.2.1 there was a conversion with a version 3; it was taken out before the release.
197. **A preset goes into the selected layer while two layers play** (F-2, issue #87): no extra switch or menu entry, because the layer selector already says which layer the player works on. The exception for a preset with two layers of its own keeps browsing through such presets possible.
198. **Layer A of a preset, always** (F-2): a layer has room for one, and layer A is the main sound of all factory presets with two layers.
199. **Loudness by the layer level** (F-2): without it a preset loaded into a layer would be up to 12 dB too loud or too quiet, because the loudness of the presets is set with the patch volume.
200. **Work per edge cut down** (§9.1, issue #83): pitch and cutoff at both ends of a piece come from one SIMD operation instead of six calls of the C library, are computed once per sample instead of twice, everything that happens at the same instant goes into the pending samples together, and a sawtooth that falls where the pulse rises needs no correction at all. The formulas are the same, so the sound is too.
201. **One Newton step above 15 kHz as well, if the feedback is low** (§9.1): with half of the feedback that oscillates, the second step changes the overtones by less than 0.5 dB and the aliasing not at all. Up to three quarters a correction with the slopes of the first step does the same as a second full step for about half of its work.
202. **No change of the solver at audio rate** (§9.1): version 1.2.0 chose between one and two steps by the cutoff it had in each control step. With cross-modulation of the filter and more than four voices this changed all the time and was heard as aliasing, up to −58 dB with OB at 80 % resonance. AC-N1.5 did not see it, because the empty lanes behind a single voice asked for two steps all the time. It has cases with eight voices now.
203. **Tried and left out** (issue #83): sorting the voices by cutoff (no gain), and choosing the solver every four samples (aliasing, see 202).
204. **`Grand tour` in the factory bank** (Appendix A.14, the owner's decision of 30 December 2026): unlike the stress test of 181 it is a sound to play. It stands last in the bank; the browser sorts by name, so MIDI program numbers behind it move by one.
