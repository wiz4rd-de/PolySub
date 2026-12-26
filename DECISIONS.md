# Decisions taken while building

Each entry: what was decided, why, and the section of [SPEC.md](SPEC.md) it belongs to. Everything here is
the simplest behaviour that fits the spec where the spec leaves room.

## Engine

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
