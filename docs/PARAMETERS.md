# Parameters

Generated from the parameter table in `plugins/PolySub/core/Params.cpp` by the tool `polysub_params`.
Do not edit. The laws are explained in SPEC.md §4.1. Continuous parameters are positions from 0 to 1
for the host; the default is shown as the interface shows it.

| No. | ID | Name | Law | Default | Default position | Discrete | Panel |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | `a.osc.sync` | Sync 2 to 1 | SW | Off | 0.000000 | yes | Oscillators |
| 1 | `a.osc.lfoDepth` | LFO 1 to pitch | depth, full scale 1200, curve a.osc.lfoCurve | 0.00 cents | 0.000000 | no | Oscillators |
| 2 | `a.osc.lfoCurve` | LFO 1 to pitch curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Cubic | 1.000000 | yes | Oscillators |
| 3 | `a.osc.envDepth` | Env 1 to pitch | BIP(2.00; 36.0) | 0.00 st | 0.500000 | no | Oscillators |
| 4 | `a.osc1.style` | Osc 1 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Oscillators |
| 5 | `a.osc1.feet` | Osc 1 range | CHOICE(32′, 16′, 8′, 4′, 2′) | 8′ | 0.500000 | yes | Oscillators |
| 6 | `a.osc1.semi` | Osc 1 semitones | INT(-12, 12) | 0 st | 0.500000 | yes | Oscillators |
| 7 | `a.osc1.fine` | Osc 1 fine tune | BIP(2.00; 100) | 0.00 cents | 0.500000 | no | Oscillators |
| 8 | `a.osc1.saw` | Osc 1 sawtooth | SW | On | 1.000000 | yes | Oscillators |
| 9 | `a.osc1.pulse` | Osc 1 pulse | SW | Off | 0.000000 | yes | Oscillators |
| 10 | `a.osc1.tri` | Osc 1 triangle | SW | Off | 0.000000 | yes | Oscillators |
| 11 | `a.osc1.sine` | Osc 1 sine | SW | Off | 0.000000 | yes | Oscillators |
| 12 | `a.osc1.pw` | Osc 1 pulse width | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 13 | `a.osc1.pwmSrc` | Osc 1 PWM from | CHOICE(Off, LFO 1, LFO 2, Env 1) | Off | 0.000000 | yes | Oscillators |
| 14 | `a.osc1.pwmDepth` | Osc 1 PWM depth | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 15 | `a.osc1.level` | Osc 1 level | GAIN | 100 % | 1.000000 | no | Oscillators |
| 16 | `a.osc1.lfoSw` | Osc 1 follows LFO | SW | On | 1.000000 | yes | Oscillators |
| 17 | `a.osc1.envSw` | Osc 1 follows envelope | SW | On | 1.000000 | yes | Oscillators |
| 18 | `a.osc1.bendSw` | Osc 1 follows bend | SW | On | 1.000000 | yes | Oscillators |
| 19 | `a.osc2.style` | Osc 2 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Oscillators |
| 20 | `a.osc2.feet` | Osc 2 range | CHOICE(32′, 16′, 8′, 4′, 2′) | 8′ | 0.500000 | yes | Oscillators |
| 21 | `a.osc2.semi` | Osc 2 semitones | INT(-12, 12) | 0 st | 0.500000 | yes | Oscillators |
| 22 | `a.osc2.fine` | Osc 2 fine tune | BIP(2.00; 100) | 0.00 cents | 0.500000 | no | Oscillators |
| 23 | `a.osc2.saw` | Osc 2 sawtooth | SW | On | 1.000000 | yes | Oscillators |
| 24 | `a.osc2.pulse` | Osc 2 pulse | SW | Off | 0.000000 | yes | Oscillators |
| 25 | `a.osc2.tri` | Osc 2 triangle | SW | Off | 0.000000 | yes | Oscillators |
| 26 | `a.osc2.sine` | Osc 2 sine | SW | Off | 0.000000 | yes | Oscillators |
| 27 | `a.osc2.pw` | Osc 2 pulse width | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 28 | `a.osc2.pwmSrc` | Osc 2 PWM from | CHOICE(Off, LFO 1, LFO 2, Env 1) | Off | 0.000000 | yes | Oscillators |
| 29 | `a.osc2.pwmDepth` | Osc 2 PWM depth | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 30 | `a.osc2.level` | Osc 2 level | GAIN | 0.00 % | 0.000000 | no | Oscillators |
| 31 | `a.osc2.lfoSw` | Osc 2 follows LFO | SW | On | 1.000000 | yes | Oscillators |
| 32 | `a.osc2.envSw` | Osc 2 follows envelope | SW | On | 1.000000 | yes | Oscillators |
| 33 | `a.osc2.bendSw` | Osc 2 follows bend | SW | On | 1.000000 | yes | Oscillators |
| 34 | `a.osc2.kbd` | Osc 2 follows keys | SW | On | 1.000000 | yes | Oscillators |
| 35 | `a.osc2.low` | Osc 2 low range | SW | Off | 0.000000 | yes | Oscillators |
| 36 | `a.osc3.style` | Osc 3 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Oscillators |
| 37 | `a.osc3.feet` | Osc 3 range | CHOICE(32′, 16′, 8′, 4′, 2′) | 8′ | 0.500000 | yes | Oscillators |
| 38 | `a.osc3.semi` | Osc 3 semitones | INT(-12, 12) | 0 st | 0.500000 | yes | Oscillators |
| 39 | `a.osc3.fine` | Osc 3 fine tune | BIP(2.00; 100) | 0.00 cents | 0.500000 | no | Oscillators |
| 40 | `a.osc3.saw` | Osc 3 sawtooth | SW | On | 1.000000 | yes | Oscillators |
| 41 | `a.osc3.pulse` | Osc 3 pulse | SW | Off | 0.000000 | yes | Oscillators |
| 42 | `a.osc3.tri` | Osc 3 triangle | SW | Off | 0.000000 | yes | Oscillators |
| 43 | `a.osc3.sine` | Osc 3 sine | SW | Off | 0.000000 | yes | Oscillators |
| 44 | `a.osc3.pw` | Osc 3 pulse width | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 45 | `a.osc3.pwmSrc` | Osc 3 PWM from | CHOICE(Off, LFO 1, LFO 2, Env 1) | Off | 0.000000 | yes | Oscillators |
| 46 | `a.osc3.pwmDepth` | Osc 3 PWM depth | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 47 | `a.osc3.level` | Osc 3 level | GAIN | 0.00 % | 0.000000 | no | Oscillators |
| 48 | `a.osc3.lfoSw` | Osc 3 follows LFO | SW | On | 1.000000 | yes | Oscillators |
| 49 | `a.osc3.envSw` | Osc 3 follows envelope | SW | On | 1.000000 | yes | Oscillators |
| 50 | `a.osc3.bendSw` | Osc 3 follows bend | SW | On | 1.000000 | yes | Oscillators |
| 51 | `a.osc3.kbd` | Osc 3 follows keys | SW | On | 1.000000 | yes | Oscillators |
| 52 | `a.osc3.low` | Osc 3 low range | SW | Off | 0.000000 | yes | Oscillators |
| 53 | `a.sub.level` | Sub level | GAIN | 0.00 % | 0.000000 | no | Oscillators |
| 54 | `a.sub.oct` | Sub octave | CHOICE(−1, −2) | −1 | 0.000000 | yes | Oscillators |
| 55 | `a.noise.level` | Noise level | GAIN | 0.00 % | 0.000000 | no | Oscillators |
| 56 | `a.noise.color` | Noise colour | CHOICE(White, Pink) | White | 0.000000 | yes | Oscillators |
| 57 | `a.xmod.src` | Cross-mod source | CHOICE(Osc 2, Osc 3) | Osc 2 | 0.000000 | yes | Cross-mod |
| 58 | `a.xmod.oscAmt` | Cross-mod oscillator amount | POW(2.00; 0.00, 1.00) | 0.00 % | 0.000000 | no | Cross-mod |
| 59 | `a.xmod.envAmt` | Cross-mod Env 1 amount | BIP(2.00; 1.00) | 0.00 % | 0.500000 | no | Cross-mod |
| 60 | `a.xmod.contour` | Cross-mod shaped by Env 1 | SW | Off | 0.000000 | yes | Cross-mod |
| 61 | `a.xmod.invert` | Cross-mod invert | SW | Off | 0.000000 | yes | Cross-mod |
| 62 | `a.xmod.lin` | Cross-mod linear FM | SW | Off | 0.000000 | yes | Cross-mod |
| 63 | `a.xmod.toOsc1` | Cross-mod to Osc 1 pitch | SW | Off | 0.000000 | yes | Cross-mod |
| 64 | `a.xmod.toOsc2` | Cross-mod to Osc 2 pitch | SW | Off | 0.000000 | yes | Cross-mod |
| 65 | `a.xmod.toPw1` | Cross-mod to Osc 1 pulse width | SW | Off | 0.000000 | yes | Cross-mod |
| 66 | `a.xmod.toPw2` | Cross-mod to Osc 2 pulse width | SW | Off | 0.000000 | yes | Cross-mod |
| 67 | `a.xmod.toFlt` | Cross-mod to filter cutoff | SW | Off | 0.000000 | yes | Cross-mod |
| 68 | `a.hpf.mode` | High-pass slope | CHOICE(6 dB, 12 dB) | 6 dB | 0.000000 | yes | Filter |
| 69 | `a.hpf.cutoff` | High-pass cutoff | EXP(10.0, 10000) | 10.0 Hz | 0.000000 | no | Filter |
| 70 | `a.hpf.reso` | High-pass resonance | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Filter |
| 71 | `a.hpf.link` | High-pass moves with filter | SW | Off | 0.000000 | yes | Filter |
| 72 | `a.flt.style` | Filter character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Filter |
| 73 | `a.flt.mode` | Filter mode | CHOICE(LP1, LP2, LP3, LP4, HP1, HP2, HP3, BP2, BP4, Notch, Phase, HP2+LP1, HP3+LP1, Notch+LP1, Phase+LP1) | Low-pass 24 dB/oct | 0.214286 | yes | Filter |
| 74 | `a.flt.cutoff` | Cutoff | EXP(20.0, 20000) | 20.0 kHz | 1.000000 | no | Filter |
| 75 | `a.flt.reso` | Resonance | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Filter |
| 76 | `a.flt.envAmt` | Envelope to cutoff | BIP(2.00; 10.0) | 0.00 oct | 0.500000 | no | Filter |
| 77 | `a.flt.envSrc` | Filter envelope | CHOICE(Env 1, Env 2) | Env 1 | 0.000000 | yes | Filter |
| 78 | `a.flt.lfoDepth` | LFO 1 to cutoff | depth, full scale 5.00, curve a.flt.lfoCurve | 0.00 oct | 0.000000 | no | Filter |
| 79 | `a.flt.lfoCurve` | LFO 1 to cutoff curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Quadratic | 0.666667 | yes | Filter |
| 80 | `a.flt.keyTrack` | Key tracking | LIN(0.00, 150) | 50.0 % | 0.333333 | no | Filter |
| 81 | `a.flt.velAmt` | Velocity to cutoff | BIP(1.00; 5.00) | 0.00 oct | 0.500000 | no | Filter |
| 82 | `a.amp.level` | Voice level | GAIN | 64.0 % | 0.800000 | no | Amp |
| 83 | `a.amp.envMode` | Amplifier contour | CHOICE(Env 2, Gate) | Env 2 | 0.000000 | yes | Amp |
| 84 | `a.amp.lfoDepth` | LFO 1 to level | depth, full scale 1.00, curve a.amp.lfoCurve | 0.00 % | 0.000000 | no | Amp |
| 85 | `a.amp.lfoCurve` | LFO 1 to level curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Quadratic | 0.666667 | yes | Amp |
| 86 | `a.amp.velAmt` | Velocity to level | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Amp |
| 87 | `a.amp.pan` | Pan | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Amp |
| 88 | `a.amp.spread` | Stereo spread | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Amp |
| 89 | `a.amp.sine` | Post-filter sine | GAIN | 0.00 % | 0.000000 | no | Amp |
| 90 | `a.env1.style` | Env 1 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 91 | `a.env1.delay` | Env 1 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 92 | `a.env1.attack` | Env 1 attack | position, law from a.env1.style | 1.00 ms | 0.000000 | no | Envelopes |
| 93 | `a.env1.decay` | Env 1 decay | position, law from a.env1.style | 42.8 ms | 0.400000 | no | Envelopes |
| 94 | `a.env1.sustain` | Env 1 sustain | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Envelopes |
| 95 | `a.env1.release` | Env 1 release | position, law from a.env1.style | 16.7 ms | 0.300000 | no | Envelopes |
| 96 | `a.env1.amp` | Env 1 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 97 | `a.env1.init` | Env 1 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 98 | `a.env1.mode` | Env 1 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 99 | `a.env1.reset` | Env 1 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 100 | `a.env1.trig` | Env 1 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 101 | `a.env1.gated` | Env 1 held only | SW | On | 1.000000 | yes | Envelopes |
| 102 | `a.env1.keyFollow` | Env 1 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 103 | `a.env2.style` | Env 2 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 104 | `a.env2.delay` | Env 2 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 105 | `a.env2.attack` | Env 2 attack | position, law from a.env2.style | 1.00 ms | 0.000000 | no | Envelopes |
| 106 | `a.env2.decay` | Env 2 decay | position, law from a.env2.style | 42.8 ms | 0.400000 | no | Envelopes |
| 107 | `a.env2.sustain` | Env 2 sustain | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 108 | `a.env2.release` | Env 2 release | position, law from a.env2.style | 16.7 ms | 0.300000 | no | Envelopes |
| 109 | `a.env2.amp` | Env 2 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 110 | `a.env2.init` | Env 2 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 111 | `a.env2.mode` | Env 2 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 112 | `a.env2.reset` | Env 2 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 113 | `a.env2.trig` | Env 2 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 114 | `a.env2.gated` | Env 2 held only | SW | On | 1.000000 | yes | Envelopes |
| 115 | `a.env2.keyFollow` | Env 2 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 116 | `a.env3.style` | Env 3 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 117 | `a.env3.delay` | Env 3 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 118 | `a.env3.attack` | Env 3 attack | position, law from a.env3.style | 1.00 ms | 0.000000 | no | Envelopes |
| 119 | `a.env3.decay` | Env 3 decay | position, law from a.env3.style | 42.8 ms | 0.400000 | no | Envelopes |
| 120 | `a.env3.sustain` | Env 3 sustain | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Envelopes |
| 121 | `a.env3.release` | Env 3 release | position, law from a.env3.style | 16.7 ms | 0.300000 | no | Envelopes |
| 122 | `a.env3.amp` | Env 3 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 123 | `a.env3.init` | Env 3 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 124 | `a.env3.mode` | Env 3 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 125 | `a.env3.reset` | Env 3 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 126 | `a.env3.trig` | Env 3 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 127 | `a.env3.gated` | Env 3 held only | SW | On | 1.000000 | yes | Envelopes |
| 128 | `a.env3.keyFollow` | Env 3 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 129 | `a.env4.style` | Env 4 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 130 | `a.env4.delay` | Env 4 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 131 | `a.env4.attack` | Env 4 attack | position, law from a.env4.style | 1.00 ms | 0.000000 | no | Envelopes |
| 132 | `a.env4.decay` | Env 4 decay | position, law from a.env4.style | 42.8 ms | 0.400000 | no | Envelopes |
| 133 | `a.env4.sustain` | Env 4 sustain | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Envelopes |
| 134 | `a.env4.release` | Env 4 release | position, law from a.env4.style | 16.7 ms | 0.300000 | no | Envelopes |
| 135 | `a.env4.amp` | Env 4 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 136 | `a.env4.init` | Env 4 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 137 | `a.env4.mode` | Env 4 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 138 | `a.env4.reset` | Env 4 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 139 | `a.env4.trig` | Env 4 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 140 | `a.env4.gated` | Env 4 held only | SW | On | 1.000000 | yes | Envelopes |
| 141 | `a.env4.keyFollow` | Env 4 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 142 | `a.env5.style` | Env 5 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 143 | `a.env5.delay` | Env 5 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 144 | `a.env5.attack` | Env 5 attack | position, law from a.env5.style | 1.00 ms | 0.000000 | no | Envelopes |
| 145 | `a.env5.decay` | Env 5 decay | position, law from a.env5.style | 42.8 ms | 0.400000 | no | Envelopes |
| 146 | `a.env5.sustain` | Env 5 sustain | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Envelopes |
| 147 | `a.env5.release` | Env 5 release | position, law from a.env5.style | 16.7 ms | 0.300000 | no | Envelopes |
| 148 | `a.env5.amp` | Env 5 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 149 | `a.env5.init` | Env 5 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 150 | `a.env5.mode` | Env 5 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 151 | `a.env5.reset` | Env 5 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 152 | `a.env5.trig` | Env 5 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 153 | `a.env5.gated` | Env 5 held only | SW | On | 1.000000 | yes | Envelopes |
| 154 | `a.env5.keyFollow` | Env 5 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 155 | `a.lfo1.style` | LFO 1 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 156 | `a.lfo1.rate` | LFO 1 rate | position, law from a.lfo1.style | 5.49 Hz | 0.750000 | no | LFOs |
| 157 | `a.lfo1.sync` | LFO 1 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 158 | `a.lfo1.div` | LFO 1 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 159 | `a.lfo1.wave` | LFO 1 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 160 | `a.lfo1.sampleSrc` | LFO 1 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 161 | `a.lfo1.delay` | LFO 1 delay | position, law from a.lfo1.style | 0.00 ms | 0.000000 | no | LFOs |
| 162 | `a.lfo1.retrig` | LFO 1 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 163 | `a.lfo1.scope` | LFO 1 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 164 | `a.lfo1.phase` | LFO 1 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 165 | `a.lfo1.amp` | LFO 1 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 166 | `a.lfo1.lag` | LFO 1 smooth | SW | Off | 0.000000 | yes | LFOs |
| 167 | `a.lfo2.style` | LFO 2 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 168 | `a.lfo2.rate` | LFO 2 rate | position, law from a.lfo2.style | 5.49 Hz | 0.750000 | no | LFOs |
| 169 | `a.lfo2.sync` | LFO 2 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 170 | `a.lfo2.div` | LFO 2 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 171 | `a.lfo2.wave` | LFO 2 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 172 | `a.lfo2.sampleSrc` | LFO 2 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 173 | `a.lfo2.delay` | LFO 2 delay | position, law from a.lfo2.style | 0.00 ms | 0.000000 | no | LFOs |
| 174 | `a.lfo2.retrig` | LFO 2 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 175 | `a.lfo2.scope` | LFO 2 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 176 | `a.lfo2.phase` | LFO 2 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 177 | `a.lfo2.amp` | LFO 2 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 178 | `a.lfo2.lag` | LFO 2 smooth | SW | Off | 0.000000 | yes | LFOs |
| 179 | `a.lfo3.style` | LFO 3 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 180 | `a.lfo3.rate` | LFO 3 rate | position, law from a.lfo3.style | 5.49 Hz | 0.750000 | no | LFOs |
| 181 | `a.lfo3.sync` | LFO 3 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 182 | `a.lfo3.div` | LFO 3 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 183 | `a.lfo3.wave` | LFO 3 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 184 | `a.lfo3.sampleSrc` | LFO 3 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 185 | `a.lfo3.delay` | LFO 3 delay | position, law from a.lfo3.style | 0.00 ms | 0.000000 | no | LFOs |
| 186 | `a.lfo3.retrig` | LFO 3 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 187 | `a.lfo3.scope` | LFO 3 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 188 | `a.lfo3.phase` | LFO 3 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 189 | `a.lfo3.amp` | LFO 3 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 190 | `a.lfo3.lag` | LFO 3 smooth | SW | Off | 0.000000 | yes | LFOs |
| 191 | `a.lfo4.style` | LFO 4 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 192 | `a.lfo4.rate` | LFO 4 rate | position, law from a.lfo4.style | 5.49 Hz | 0.750000 | no | LFOs |
| 193 | `a.lfo4.sync` | LFO 4 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 194 | `a.lfo4.div` | LFO 4 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 195 | `a.lfo4.wave` | LFO 4 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 196 | `a.lfo4.sampleSrc` | LFO 4 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 197 | `a.lfo4.delay` | LFO 4 delay | position, law from a.lfo4.style | 0.00 ms | 0.000000 | no | LFOs |
| 198 | `a.lfo4.retrig` | LFO 4 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 199 | `a.lfo4.scope` | LFO 4 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 200 | `a.lfo4.phase` | LFO 4 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 201 | `a.lfo4.amp` | LFO 4 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 202 | `a.lfo4.lag` | LFO 4 smooth | SW | Off | 0.000000 | yes | LFOs |
| 203 | `a.lfo5.style` | LFO 5 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 204 | `a.lfo5.rate` | LFO 5 rate | position, law from a.lfo5.style | 5.49 Hz | 0.750000 | no | LFOs |
| 205 | `a.lfo5.sync` | LFO 5 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 206 | `a.lfo5.div` | LFO 5 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 207 | `a.lfo5.wave` | LFO 5 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 208 | `a.lfo5.sampleSrc` | LFO 5 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 209 | `a.lfo5.delay` | LFO 5 delay | position, law from a.lfo5.style | 0.00 ms | 0.000000 | no | LFOs |
| 210 | `a.lfo5.retrig` | LFO 5 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 211 | `a.lfo5.scope` | LFO 5 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 212 | `a.lfo5.phase` | LFO 5 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 213 | `a.lfo5.amp` | LFO 5 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 214 | `a.lfo5.lag` | LFO 5 smooth | SW | Off | 0.000000 | yes | LFOs |
| 215 | `a.vib.rate` | Vibrato rate | EXP(0.10, 20.0) | 5.50 Hz | 0.756341 | no | Perform |
| 216 | `a.vib.wave` | Vibrato waveform | CHOICE(Sine, Triangle, Square, Random) | Sine | 0.000000 | yes | Perform |
| 217 | `a.vib.depth` | Vibrato always on | depth, full scale 1200, curve a.vib.curve | 0.00 cents | 0.000000 | no | Perform |
| 218 | `a.vib.wheel` | Vibrato from wheel | depth, full scale 1200, curve a.vib.curve | 51.4 cents | 0.350000 | no | Perform |
| 219 | `a.vib.press` | Vibrato from pressure | depth, full scale 1200, curve a.vib.curve | 0.00 cents | 0.000000 | no | Perform |
| 220 | `a.vib.rise` | Vibrato rise time | POW(2.00; 0.00, 3.00) | 0.00 ms | 0.000000 | no | Perform |
| 221 | `a.vib.curve` | Vibrato depth curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Cubic | 1.000000 | yes | Perform |
| 222 | `a.bend.up` | Bend up | INT(0, 24) | 2 st | 0.083333 | yes | Perform |
| 223 | `a.bend.down` | Bend down | INT(0, 24) | 2 st | 0.083333 | yes | Perform |
| 224 | `a.bend.flt` | Bend to cutoff | BIP(1.00; 4.00) | 0.00 oct | 0.500000 | no | Perform |
| 225 | `a.press.cutoff` | Pressure to cutoff | BIP(1.00; 5.00) | 0.00 oct | 0.500000 | no | Perform |
| 226 | `a.press.level` | Pressure to level | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Perform |
| 227 | `a.kbd.brillLow` | Cutoff low keys | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Perform |
| 228 | `a.kbd.brillHigh` | Cutoff high keys | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Perform |
| 229 | `a.kbd.levelLow` | Level low keys | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Perform |
| 230 | `a.kbd.levelHigh` | Level high keys | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Perform |
| 231 | `a.voice.count` | Voices | INT(1, 16) | 8 | 0.466667 | yes | Voice |
| 232 | `a.voice.assign` | Assignment | CHOICE(Rotate, Reassign, Reset) | Rotate | 0.000000 | yes | Voice |
| 233 | `a.voice.damp` | Damp old notes | SW | Off | 0.000000 | yes | Voice |
| 234 | `a.voice.mono` | Voice mode | CHOICE(Poly, Solo, Unison, Shared) | Poly | 0.000000 | yes | Voice |
| 235 | `a.voice.priority` | Note priority | CHOICE(Last, Low, High) | Last | 0.000000 | yes | Voice |
| 236 | `a.voice.legato` | Legato | SW | Off | 0.000000 | yes | Voice |
| 237 | `a.voice.uniVoices` | Unison voices | INT(2, 16) | 4 | 0.142857 | yes | Voice |
| 238 | `a.voice.uniDetune` | Unison detune | POW(2.00; 0.00, 50.0) | 10.0 cents | 0.447214 | no | Voice |
| 239 | `a.voice.variation` | Voice variation | LIN(0.00, 100) | 50.0 % | 0.500000 | no | Voice |
| 240 | `a.voice.chord` | Chord memory | SW | Off | 0.000000 | yes | Voice |
| 241 | `a.glide.mode` | Glide | CHOICE(Off, On, Legato) | Off | 0.000000 | yes | Voice |
| 242 | `a.glide.time` | Glide time | POW(2.00; 0.00, 5.00) | 200 ms | 0.200000 | no | Voice |
| 243 | `a.glide.curve` | Glide curve | CHOICE(Linear, Exponential, Equal time) | Exponential | 0.500000 | yes | Voice |
| 244 | `a.glide.gliss` | Glide in semitone steps | SW | Off | 0.000000 | yes | Voice |
| 245 | `a.ramp1.time` | Ramp 1 time | POW(3.00; 0.00, 30.0) | 1.00 s | 0.321726 | no | Modifiers |
| 246 | `a.ramp1.trig` | Ramp 1 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Modifiers |
| 247 | `a.ramp1.gated` | Ramp 1 held only | SW | On | 1.000000 | yes | Modifiers |
| 248 | `a.ramp2.time` | Ramp 2 time | POW(3.00; 0.00, 30.0) | 1.00 s | 0.321726 | no | Modifiers |
| 249 | `a.ramp2.trig` | Ramp 2 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Modifiers |
| 250 | `a.ramp2.gated` | Ramp 2 held only | SW | On | 1.000000 | yes | Modifiers |
| 251 | `a.ramp3.time` | Ramp 3 time | POW(3.00; 0.00, 30.0) | 1.00 s | 0.321726 | no | Modifiers |
| 252 | `a.ramp3.trig` | Ramp 3 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Modifiers |
| 253 | `a.ramp3.gated` | Ramp 3 held only | SW | On | 1.000000 | yes | Modifiers |
| 254 | `a.ramp4.time` | Ramp 4 time | POW(3.00; 0.00, 30.0) | 1.00 s | 0.321726 | no | Modifiers |
| 255 | `a.ramp4.trig` | Ramp 4 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Modifiers |
| 256 | `a.ramp4.gated` | Ramp 4 held only | SW | On | 1.000000 | yes | Modifiers |
| 257 | `a.trk1.src` | Track 1 input | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | Key | 0.037037 | yes | Modifiers |
| 258 | `a.trk1.p1` | Track 1 point 1 | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Modifiers |
| 259 | `a.trk1.p2` | Track 1 point 2 | LIN(0.00, 1.00) | 25.0 % | 0.250000 | no | Modifiers |
| 260 | `a.trk1.p3` | Track 1 point 3 | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Modifiers |
| 261 | `a.trk1.p4` | Track 1 point 4 | LIN(0.00, 1.00) | 75.0 % | 0.750000 | no | Modifiers |
| 262 | `a.trk1.p5` | Track 1 point 5 | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Modifiers |
| 263 | `a.trk2.src` | Track 2 input | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | Key | 0.037037 | yes | Modifiers |
| 264 | `a.trk2.p1` | Track 2 point 1 | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Modifiers |
| 265 | `a.trk2.p2` | Track 2 point 2 | LIN(0.00, 1.00) | 25.0 % | 0.250000 | no | Modifiers |
| 266 | `a.trk2.p3` | Track 2 point 3 | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Modifiers |
| 267 | `a.trk2.p4` | Track 2 point 4 | LIN(0.00, 1.00) | 75.0 % | 0.750000 | no | Modifiers |
| 268 | `a.trk2.p5` | Track 2 point 5 | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Modifiers |
| 269 | `a.trk3.src` | Track 3 input | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | Key | 0.037037 | yes | Modifiers |
| 270 | `a.trk3.p1` | Track 3 point 1 | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Modifiers |
| 271 | `a.trk3.p2` | Track 3 point 2 | LIN(0.00, 1.00) | 25.0 % | 0.250000 | no | Modifiers |
| 272 | `a.trk3.p3` | Track 3 point 3 | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Modifiers |
| 273 | `a.trk3.p4` | Track 3 point 4 | LIN(0.00, 1.00) | 75.0 % | 0.750000 | no | Modifiers |
| 274 | `a.trk3.p5` | Track 3 point 5 | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Modifiers |
| 275 | `a.lag.src` | Lag input | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | Key | 0.037037 | yes | Modifiers |
| 276 | `a.lag.rate` | Lag time | LIN(0.00, 1.00) | 30.0 % | 0.300000 | no | Modifiers |
| 277 | `a.lag.mode` | Lag mode | CHOICE(Linear, Exponential, Equal time) | Linear | 0.000000 | yes | Modifiers |
| 278 | `a.lag.legato` | Lag tied notes only | SW | Off | 0.000000 | yes | Modifiers |
| 279 | `a.mx01.src` | Slot 1 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 280 | `a.mx01.dst` | Slot 1 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 281 | `a.mx01.amt` | Slot 1 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 282 | `a.mx01.curve` | Slot 1 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 283 | `a.mx02.src` | Slot 2 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 284 | `a.mx02.dst` | Slot 2 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 285 | `a.mx02.amt` | Slot 2 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 286 | `a.mx02.curve` | Slot 2 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 287 | `a.mx03.src` | Slot 3 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 288 | `a.mx03.dst` | Slot 3 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 289 | `a.mx03.amt` | Slot 3 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 290 | `a.mx03.curve` | Slot 3 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 291 | `a.mx04.src` | Slot 4 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 292 | `a.mx04.dst` | Slot 4 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 293 | `a.mx04.amt` | Slot 4 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 294 | `a.mx04.curve` | Slot 4 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 295 | `a.mx05.src` | Slot 5 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 296 | `a.mx05.dst` | Slot 5 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 297 | `a.mx05.amt` | Slot 5 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 298 | `a.mx05.curve` | Slot 5 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 299 | `a.mx06.src` | Slot 6 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 300 | `a.mx06.dst` | Slot 6 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 301 | `a.mx06.amt` | Slot 6 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 302 | `a.mx06.curve` | Slot 6 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 303 | `a.mx07.src` | Slot 7 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 304 | `a.mx07.dst` | Slot 7 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 305 | `a.mx07.amt` | Slot 7 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 306 | `a.mx07.curve` | Slot 7 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 307 | `a.mx08.src` | Slot 8 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 308 | `a.mx08.dst` | Slot 8 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 309 | `a.mx08.amt` | Slot 8 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 310 | `a.mx08.curve` | Slot 8 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 311 | `a.mx09.src` | Slot 9 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 312 | `a.mx09.dst` | Slot 9 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 313 | `a.mx09.amt` | Slot 9 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 314 | `a.mx09.curve` | Slot 9 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 315 | `a.mx10.src` | Slot 10 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 316 | `a.mx10.dst` | Slot 10 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 317 | `a.mx10.amt` | Slot 10 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 318 | `a.mx10.curve` | Slot 10 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 319 | `a.mx11.src` | Slot 11 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 320 | `a.mx11.dst` | Slot 11 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 321 | `a.mx11.amt` | Slot 11 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 322 | `a.mx11.curve` | Slot 11 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 323 | `a.mx12.src` | Slot 12 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 324 | `a.mx12.dst` | Slot 12 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 325 | `a.mx12.amt` | Slot 12 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 326 | `a.mx12.curve` | Slot 12 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 327 | `a.mx13.src` | Slot 13 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 328 | `a.mx13.dst` | Slot 13 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 329 | `a.mx13.amt` | Slot 13 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 330 | `a.mx13.curve` | Slot 13 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 331 | `a.mx14.src` | Slot 14 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 332 | `a.mx14.dst` | Slot 14 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 333 | `a.mx14.amt` | Slot 14 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 334 | `a.mx14.curve` | Slot 14 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 335 | `a.mx15.src` | Slot 15 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 336 | `a.mx15.dst` | Slot 15 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 337 | `a.mx15.amt` | Slot 15 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 338 | `a.mx15.curve` | Slot 15 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 339 | `a.mx16.src` | Slot 16 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 340 | `a.mx16.dst` | Slot 16 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 341 | `a.mx16.amt` | Slot 16 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 342 | `a.mx16.curve` | Slot 16 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 343 | `a.mx17.src` | Slot 17 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 344 | `a.mx17.dst` | Slot 17 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 345 | `a.mx17.amt` | Slot 17 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 346 | `a.mx17.curve` | Slot 17 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 347 | `a.mx18.src` | Slot 18 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 348 | `a.mx18.dst` | Slot 18 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 349 | `a.mx18.amt` | Slot 18 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 350 | `a.mx18.curve` | Slot 18 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 351 | `a.mx19.src` | Slot 19 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 352 | `a.mx19.dst` | Slot 19 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 353 | `a.mx19.amt` | Slot 19 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 354 | `a.mx19.curve` | Slot 19 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 355 | `a.mx20.src` | Slot 20 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 356 | `a.mx20.dst` | Slot 20 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 357 | `a.mx20.amt` | Slot 20 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 358 | `a.mx20.curve` | Slot 20 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 359 | `a.ring.on` | Ring modulator | SW | Off | 0.000000 | yes | Effects |
| 360 | `a.ring.depth` | Ring modulator depth | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 361 | `a.ring.speed` | Ring modulator speed | EXP(0.20, 3000) | 100 Hz | 0.646291 | no | Effects |
| 362 | `a.ring.envDepth` | Ring modulator envelope | LIN(0.00, 4.00) | 0.00 oct | 0.000000 | no | Effects |
| 363 | `a.ring.attack` | Ring modulator attack | POW(2.00; 0.00, 2.00) | 1.00 ms | 0.000000 | no | Effects |
| 364 | `a.ring.decay` | Ring modulator decay | POW(2.00; 0.01, 5.00) | 500 ms | 0.313363 | no | Effects |
| 365 | `a.res.on` | Resonators | SW | Off | 0.000000 | yes | Effects |
| 366 | `a.res.mix` | Resonator intensity | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 367 | `a.res.f1` | Resonator peak 1 | EXP(60.0, 12000) | 300 Hz | 0.303764 | no | Effects |
| 368 | `a.res.f2` | Resonator peak 2 | EXP(60.0, 12000) | 1.00 kHz | 0.531001 | no | Effects |
| 369 | `a.res.f3` | Resonator peak 3 | EXP(60.0, 12000) | 3.00 kHz | 0.738352 | no | Effects |
| 370 | `a.res.rate` | Resonator rate | EXP(0.10, 10.0) | 1.00 Hz | 0.500000 | no | Effects |
| 371 | `a.res.depth` | Resonator depth | LIN(0.00, 1.00) | 0.00 oct | 0.000000 | no | Effects |
| 372 | `a.fx1.type` | Effect 1 type | CHOICE(Off, J6 Chorus I, J6 Chorus II, J6 Chorus I+II, P6 Chorus, P6 Phase, P6 Ensemble, CS Chorus, CS Tremolo) | Off | 0.000000 | yes | Effects |
| 373 | `a.fx1.speed` | Effect 1 speed | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 374 | `a.fx1.depth` | Effect 1 depth | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 375 | `a.fx1.mix` | Effect 1 mix | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Effects |
| 376 | `a.fx2.type` | Effect 2 type | CHOICE(Off, J6 Chorus I, J6 Chorus II, J6 Chorus I+II, P6 Chorus, P6 Phase, P6 Ensemble, CS Chorus, CS Tremolo) | Off | 0.000000 | yes | Effects |
| 377 | `a.fx2.speed` | Effect 2 speed | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 378 | `a.fx2.depth` | Effect 2 depth | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 379 | `a.fx2.mix` | Effect 2 mix | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Effects |
| 380 | `a.dly.on` | Delay | SW | Off | 0.000000 | yes | Effects |
| 381 | `a.dly.sync` | Delay sync | SW | Off | 0.000000 | yes | Effects |
| 382 | `a.dly.time` | Delay time | EXP(1.00, 2000) | 350 ms | 0.770689 | no | Effects |
| 383 | `a.dly.note` | Delay note value | CHOICE(1/4, 1/8, 1/16) | 1/8 | 0.500000 | yes | Effects |
| 384 | `a.dly.feel` | Delay note feel | CHOICE(Straight, Triplet, Dotted) | Straight | 0.000000 | yes | Effects |
| 385 | `a.dly.feedback` | Delay feedback | LIN(0.00, 95.0) | 35.0 % | 0.368421 | no | Effects |
| 386 | `a.dly.decay` | Delay decay | LIN(0.00, 1.00) | 30.0 % | 0.300000 | no | Effects |
| 387 | `a.dly.mix` | Delay mix | LIN(0.00, 1.00) | 30.0 % | 0.300000 | no | Effects |
| 388 | `a.layer.level` | Layer level | GAIN | 100 % | 1.000000 | no | Voice |
| 389 | `a.layer.pan` | Layer pan | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Voice |
| 390 | `a.layer.transpose` | Layer transpose | INT(-24, 24) | 0 st | 0.500000 | yes | Voice |
| 391 | `a.layer.detune` | Layer detune | BIP(2.00; 100) | 0.00 cents | 0.500000 | no | Voice |
| 392 | `a.layer.channel` | Layer MIDI channel | CHOICE(All, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16) | All | 0.000000 | yes | Voice |
| 393 | `b.osc.sync` | Sync 2 to 1 | SW | Off | 0.000000 | yes | Oscillators |
| 394 | `b.osc.lfoDepth` | LFO 1 to pitch | depth, full scale 1200, curve b.osc.lfoCurve | 0.00 cents | 0.000000 | no | Oscillators |
| 395 | `b.osc.lfoCurve` | LFO 1 to pitch curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Cubic | 1.000000 | yes | Oscillators |
| 396 | `b.osc.envDepth` | Env 1 to pitch | BIP(2.00; 36.0) | 0.00 st | 0.500000 | no | Oscillators |
| 397 | `b.osc1.style` | Osc 1 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Oscillators |
| 398 | `b.osc1.feet` | Osc 1 range | CHOICE(32′, 16′, 8′, 4′, 2′) | 8′ | 0.500000 | yes | Oscillators |
| 399 | `b.osc1.semi` | Osc 1 semitones | INT(-12, 12) | 0 st | 0.500000 | yes | Oscillators |
| 400 | `b.osc1.fine` | Osc 1 fine tune | BIP(2.00; 100) | 0.00 cents | 0.500000 | no | Oscillators |
| 401 | `b.osc1.saw` | Osc 1 sawtooth | SW | On | 1.000000 | yes | Oscillators |
| 402 | `b.osc1.pulse` | Osc 1 pulse | SW | Off | 0.000000 | yes | Oscillators |
| 403 | `b.osc1.tri` | Osc 1 triangle | SW | Off | 0.000000 | yes | Oscillators |
| 404 | `b.osc1.sine` | Osc 1 sine | SW | Off | 0.000000 | yes | Oscillators |
| 405 | `b.osc1.pw` | Osc 1 pulse width | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 406 | `b.osc1.pwmSrc` | Osc 1 PWM from | CHOICE(Off, LFO 1, LFO 2, Env 1) | Off | 0.000000 | yes | Oscillators |
| 407 | `b.osc1.pwmDepth` | Osc 1 PWM depth | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 408 | `b.osc1.level` | Osc 1 level | GAIN | 100 % | 1.000000 | no | Oscillators |
| 409 | `b.osc1.lfoSw` | Osc 1 follows LFO | SW | On | 1.000000 | yes | Oscillators |
| 410 | `b.osc1.envSw` | Osc 1 follows envelope | SW | On | 1.000000 | yes | Oscillators |
| 411 | `b.osc1.bendSw` | Osc 1 follows bend | SW | On | 1.000000 | yes | Oscillators |
| 412 | `b.osc2.style` | Osc 2 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Oscillators |
| 413 | `b.osc2.feet` | Osc 2 range | CHOICE(32′, 16′, 8′, 4′, 2′) | 8′ | 0.500000 | yes | Oscillators |
| 414 | `b.osc2.semi` | Osc 2 semitones | INT(-12, 12) | 0 st | 0.500000 | yes | Oscillators |
| 415 | `b.osc2.fine` | Osc 2 fine tune | BIP(2.00; 100) | 0.00 cents | 0.500000 | no | Oscillators |
| 416 | `b.osc2.saw` | Osc 2 sawtooth | SW | On | 1.000000 | yes | Oscillators |
| 417 | `b.osc2.pulse` | Osc 2 pulse | SW | Off | 0.000000 | yes | Oscillators |
| 418 | `b.osc2.tri` | Osc 2 triangle | SW | Off | 0.000000 | yes | Oscillators |
| 419 | `b.osc2.sine` | Osc 2 sine | SW | Off | 0.000000 | yes | Oscillators |
| 420 | `b.osc2.pw` | Osc 2 pulse width | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 421 | `b.osc2.pwmSrc` | Osc 2 PWM from | CHOICE(Off, LFO 1, LFO 2, Env 1) | Off | 0.000000 | yes | Oscillators |
| 422 | `b.osc2.pwmDepth` | Osc 2 PWM depth | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 423 | `b.osc2.level` | Osc 2 level | GAIN | 0.00 % | 0.000000 | no | Oscillators |
| 424 | `b.osc2.lfoSw` | Osc 2 follows LFO | SW | On | 1.000000 | yes | Oscillators |
| 425 | `b.osc2.envSw` | Osc 2 follows envelope | SW | On | 1.000000 | yes | Oscillators |
| 426 | `b.osc2.bendSw` | Osc 2 follows bend | SW | On | 1.000000 | yes | Oscillators |
| 427 | `b.osc2.kbd` | Osc 2 follows keys | SW | On | 1.000000 | yes | Oscillators |
| 428 | `b.osc2.low` | Osc 2 low range | SW | Off | 0.000000 | yes | Oscillators |
| 429 | `b.osc3.style` | Osc 3 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Oscillators |
| 430 | `b.osc3.feet` | Osc 3 range | CHOICE(32′, 16′, 8′, 4′, 2′) | 8′ | 0.500000 | yes | Oscillators |
| 431 | `b.osc3.semi` | Osc 3 semitones | INT(-12, 12) | 0 st | 0.500000 | yes | Oscillators |
| 432 | `b.osc3.fine` | Osc 3 fine tune | BIP(2.00; 100) | 0.00 cents | 0.500000 | no | Oscillators |
| 433 | `b.osc3.saw` | Osc 3 sawtooth | SW | On | 1.000000 | yes | Oscillators |
| 434 | `b.osc3.pulse` | Osc 3 pulse | SW | Off | 0.000000 | yes | Oscillators |
| 435 | `b.osc3.tri` | Osc 3 triangle | SW | Off | 0.000000 | yes | Oscillators |
| 436 | `b.osc3.sine` | Osc 3 sine | SW | Off | 0.000000 | yes | Oscillators |
| 437 | `b.osc3.pw` | Osc 3 pulse width | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 438 | `b.osc3.pwmSrc` | Osc 3 PWM from | CHOICE(Off, LFO 1, LFO 2, Env 1) | Off | 0.000000 | yes | Oscillators |
| 439 | `b.osc3.pwmDepth` | Osc 3 PWM depth | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Oscillators |
| 440 | `b.osc3.level` | Osc 3 level | GAIN | 0.00 % | 0.000000 | no | Oscillators |
| 441 | `b.osc3.lfoSw` | Osc 3 follows LFO | SW | On | 1.000000 | yes | Oscillators |
| 442 | `b.osc3.envSw` | Osc 3 follows envelope | SW | On | 1.000000 | yes | Oscillators |
| 443 | `b.osc3.bendSw` | Osc 3 follows bend | SW | On | 1.000000 | yes | Oscillators |
| 444 | `b.osc3.kbd` | Osc 3 follows keys | SW | On | 1.000000 | yes | Oscillators |
| 445 | `b.osc3.low` | Osc 3 low range | SW | Off | 0.000000 | yes | Oscillators |
| 446 | `b.sub.level` | Sub level | GAIN | 0.00 % | 0.000000 | no | Oscillators |
| 447 | `b.sub.oct` | Sub octave | CHOICE(−1, −2) | −1 | 0.000000 | yes | Oscillators |
| 448 | `b.noise.level` | Noise level | GAIN | 0.00 % | 0.000000 | no | Oscillators |
| 449 | `b.noise.color` | Noise colour | CHOICE(White, Pink) | White | 0.000000 | yes | Oscillators |
| 450 | `b.xmod.src` | Cross-mod source | CHOICE(Osc 2, Osc 3) | Osc 2 | 0.000000 | yes | Cross-mod |
| 451 | `b.xmod.oscAmt` | Cross-mod oscillator amount | POW(2.00; 0.00, 1.00) | 0.00 % | 0.000000 | no | Cross-mod |
| 452 | `b.xmod.envAmt` | Cross-mod Env 1 amount | BIP(2.00; 1.00) | 0.00 % | 0.500000 | no | Cross-mod |
| 453 | `b.xmod.contour` | Cross-mod shaped by Env 1 | SW | Off | 0.000000 | yes | Cross-mod |
| 454 | `b.xmod.invert` | Cross-mod invert | SW | Off | 0.000000 | yes | Cross-mod |
| 455 | `b.xmod.lin` | Cross-mod linear FM | SW | Off | 0.000000 | yes | Cross-mod |
| 456 | `b.xmod.toOsc1` | Cross-mod to Osc 1 pitch | SW | Off | 0.000000 | yes | Cross-mod |
| 457 | `b.xmod.toOsc2` | Cross-mod to Osc 2 pitch | SW | Off | 0.000000 | yes | Cross-mod |
| 458 | `b.xmod.toPw1` | Cross-mod to Osc 1 pulse width | SW | Off | 0.000000 | yes | Cross-mod |
| 459 | `b.xmod.toPw2` | Cross-mod to Osc 2 pulse width | SW | Off | 0.000000 | yes | Cross-mod |
| 460 | `b.xmod.toFlt` | Cross-mod to filter cutoff | SW | Off | 0.000000 | yes | Cross-mod |
| 461 | `b.hpf.mode` | High-pass slope | CHOICE(6 dB, 12 dB) | 6 dB | 0.000000 | yes | Filter |
| 462 | `b.hpf.cutoff` | High-pass cutoff | EXP(10.0, 10000) | 10.0 Hz | 0.000000 | no | Filter |
| 463 | `b.hpf.reso` | High-pass resonance | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Filter |
| 464 | `b.hpf.link` | High-pass moves with filter | SW | Off | 0.000000 | yes | Filter |
| 465 | `b.flt.style` | Filter character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Filter |
| 466 | `b.flt.mode` | Filter mode | CHOICE(LP1, LP2, LP3, LP4, HP1, HP2, HP3, BP2, BP4, Notch, Phase, HP2+LP1, HP3+LP1, Notch+LP1, Phase+LP1) | Low-pass 24 dB/oct | 0.214286 | yes | Filter |
| 467 | `b.flt.cutoff` | Cutoff | EXP(20.0, 20000) | 20.0 kHz | 1.000000 | no | Filter |
| 468 | `b.flt.reso` | Resonance | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Filter |
| 469 | `b.flt.envAmt` | Envelope to cutoff | BIP(2.00; 10.0) | 0.00 oct | 0.500000 | no | Filter |
| 470 | `b.flt.envSrc` | Filter envelope | CHOICE(Env 1, Env 2) | Env 1 | 0.000000 | yes | Filter |
| 471 | `b.flt.lfoDepth` | LFO 1 to cutoff | depth, full scale 5.00, curve b.flt.lfoCurve | 0.00 oct | 0.000000 | no | Filter |
| 472 | `b.flt.lfoCurve` | LFO 1 to cutoff curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Quadratic | 0.666667 | yes | Filter |
| 473 | `b.flt.keyTrack` | Key tracking | LIN(0.00, 150) | 50.0 % | 0.333333 | no | Filter |
| 474 | `b.flt.velAmt` | Velocity to cutoff | BIP(1.00; 5.00) | 0.00 oct | 0.500000 | no | Filter |
| 475 | `b.amp.level` | Voice level | GAIN | 64.0 % | 0.800000 | no | Amp |
| 476 | `b.amp.envMode` | Amplifier contour | CHOICE(Env 2, Gate) | Env 2 | 0.000000 | yes | Amp |
| 477 | `b.amp.lfoDepth` | LFO 1 to level | depth, full scale 1.00, curve b.amp.lfoCurve | 0.00 % | 0.000000 | no | Amp |
| 478 | `b.amp.lfoCurve` | LFO 1 to level curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Quadratic | 0.666667 | yes | Amp |
| 479 | `b.amp.velAmt` | Velocity to level | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Amp |
| 480 | `b.amp.pan` | Pan | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Amp |
| 481 | `b.amp.spread` | Stereo spread | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Amp |
| 482 | `b.amp.sine` | Post-filter sine | GAIN | 0.00 % | 0.000000 | no | Amp |
| 483 | `b.env1.style` | Env 1 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 484 | `b.env1.delay` | Env 1 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 485 | `b.env1.attack` | Env 1 attack | position, law from b.env1.style | 1.00 ms | 0.000000 | no | Envelopes |
| 486 | `b.env1.decay` | Env 1 decay | position, law from b.env1.style | 42.8 ms | 0.400000 | no | Envelopes |
| 487 | `b.env1.sustain` | Env 1 sustain | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Envelopes |
| 488 | `b.env1.release` | Env 1 release | position, law from b.env1.style | 16.7 ms | 0.300000 | no | Envelopes |
| 489 | `b.env1.amp` | Env 1 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 490 | `b.env1.init` | Env 1 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 491 | `b.env1.mode` | Env 1 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 492 | `b.env1.reset` | Env 1 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 493 | `b.env1.trig` | Env 1 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 494 | `b.env1.gated` | Env 1 held only | SW | On | 1.000000 | yes | Envelopes |
| 495 | `b.env1.keyFollow` | Env 1 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 496 | `b.env2.style` | Env 2 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 497 | `b.env2.delay` | Env 2 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 498 | `b.env2.attack` | Env 2 attack | position, law from b.env2.style | 1.00 ms | 0.000000 | no | Envelopes |
| 499 | `b.env2.decay` | Env 2 decay | position, law from b.env2.style | 42.8 ms | 0.400000 | no | Envelopes |
| 500 | `b.env2.sustain` | Env 2 sustain | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 501 | `b.env2.release` | Env 2 release | position, law from b.env2.style | 16.7 ms | 0.300000 | no | Envelopes |
| 502 | `b.env2.amp` | Env 2 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 503 | `b.env2.init` | Env 2 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 504 | `b.env2.mode` | Env 2 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 505 | `b.env2.reset` | Env 2 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 506 | `b.env2.trig` | Env 2 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 507 | `b.env2.gated` | Env 2 held only | SW | On | 1.000000 | yes | Envelopes |
| 508 | `b.env2.keyFollow` | Env 2 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 509 | `b.env3.style` | Env 3 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 510 | `b.env3.delay` | Env 3 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 511 | `b.env3.attack` | Env 3 attack | position, law from b.env3.style | 1.00 ms | 0.000000 | no | Envelopes |
| 512 | `b.env3.decay` | Env 3 decay | position, law from b.env3.style | 42.8 ms | 0.400000 | no | Envelopes |
| 513 | `b.env3.sustain` | Env 3 sustain | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Envelopes |
| 514 | `b.env3.release` | Env 3 release | position, law from b.env3.style | 16.7 ms | 0.300000 | no | Envelopes |
| 515 | `b.env3.amp` | Env 3 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 516 | `b.env3.init` | Env 3 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 517 | `b.env3.mode` | Env 3 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 518 | `b.env3.reset` | Env 3 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 519 | `b.env3.trig` | Env 3 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 520 | `b.env3.gated` | Env 3 held only | SW | On | 1.000000 | yes | Envelopes |
| 521 | `b.env3.keyFollow` | Env 3 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 522 | `b.env4.style` | Env 4 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 523 | `b.env4.delay` | Env 4 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 524 | `b.env4.attack` | Env 4 attack | position, law from b.env4.style | 1.00 ms | 0.000000 | no | Envelopes |
| 525 | `b.env4.decay` | Env 4 decay | position, law from b.env4.style | 42.8 ms | 0.400000 | no | Envelopes |
| 526 | `b.env4.sustain` | Env 4 sustain | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Envelopes |
| 527 | `b.env4.release` | Env 4 release | position, law from b.env4.style | 16.7 ms | 0.300000 | no | Envelopes |
| 528 | `b.env4.amp` | Env 4 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 529 | `b.env4.init` | Env 4 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 530 | `b.env4.mode` | Env 4 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 531 | `b.env4.reset` | Env 4 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 532 | `b.env4.trig` | Env 4 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 533 | `b.env4.gated` | Env 4 held only | SW | On | 1.000000 | yes | Envelopes |
| 534 | `b.env4.keyFollow` | Env 4 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 535 | `b.env5.style` | Env 5 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | Envelopes |
| 536 | `b.env5.delay` | Env 5 delay | POW(3.00; 0.00, 10.0) | 0.00 ms | 0.000000 | no | Envelopes |
| 537 | `b.env5.attack` | Env 5 attack | position, law from b.env5.style | 1.00 ms | 0.000000 | no | Envelopes |
| 538 | `b.env5.decay` | Env 5 decay | position, law from b.env5.style | 42.8 ms | 0.400000 | no | Envelopes |
| 539 | `b.env5.sustain` | Env 5 sustain | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Envelopes |
| 540 | `b.env5.release` | Env 5 release | position, law from b.env5.style | 16.7 ms | 0.300000 | no | Envelopes |
| 541 | `b.env5.amp` | Env 5 peak | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Envelopes |
| 542 | `b.env5.init` | Env 5 start | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 543 | `b.env5.mode` | Env 5 mode | CHOICE(Normal, Freerun, DADR) | Normal | 0.000000 | yes | Envelopes |
| 544 | `b.env5.reset` | Env 5 from zero | SW | Off | 0.000000 | yes | Envelopes |
| 545 | `b.env5.trig` | Env 5 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Envelopes |
| 546 | `b.env5.gated` | Env 5 held only | SW | On | 1.000000 | yes | Envelopes |
| 547 | `b.env5.keyFollow` | Env 5 key follow | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Envelopes |
| 548 | `b.lfo1.style` | LFO 1 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 549 | `b.lfo1.rate` | LFO 1 rate | position, law from b.lfo1.style | 5.49 Hz | 0.750000 | no | LFOs |
| 550 | `b.lfo1.sync` | LFO 1 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 551 | `b.lfo1.div` | LFO 1 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 552 | `b.lfo1.wave` | LFO 1 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 553 | `b.lfo1.sampleSrc` | LFO 1 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 554 | `b.lfo1.delay` | LFO 1 delay | position, law from b.lfo1.style | 0.00 ms | 0.000000 | no | LFOs |
| 555 | `b.lfo1.retrig` | LFO 1 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 556 | `b.lfo1.scope` | LFO 1 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 557 | `b.lfo1.phase` | LFO 1 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 558 | `b.lfo1.amp` | LFO 1 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 559 | `b.lfo1.lag` | LFO 1 smooth | SW | Off | 0.000000 | yes | LFOs |
| 560 | `b.lfo2.style` | LFO 2 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 561 | `b.lfo2.rate` | LFO 2 rate | position, law from b.lfo2.style | 5.49 Hz | 0.750000 | no | LFOs |
| 562 | `b.lfo2.sync` | LFO 2 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 563 | `b.lfo2.div` | LFO 2 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 564 | `b.lfo2.wave` | LFO 2 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 565 | `b.lfo2.sampleSrc` | LFO 2 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 566 | `b.lfo2.delay` | LFO 2 delay | position, law from b.lfo2.style | 0.00 ms | 0.000000 | no | LFOs |
| 567 | `b.lfo2.retrig` | LFO 2 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 568 | `b.lfo2.scope` | LFO 2 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 569 | `b.lfo2.phase` | LFO 2 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 570 | `b.lfo2.amp` | LFO 2 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 571 | `b.lfo2.lag` | LFO 2 smooth | SW | Off | 0.000000 | yes | LFOs |
| 572 | `b.lfo3.style` | LFO 3 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 573 | `b.lfo3.rate` | LFO 3 rate | position, law from b.lfo3.style | 5.49 Hz | 0.750000 | no | LFOs |
| 574 | `b.lfo3.sync` | LFO 3 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 575 | `b.lfo3.div` | LFO 3 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 576 | `b.lfo3.wave` | LFO 3 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 577 | `b.lfo3.sampleSrc` | LFO 3 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 578 | `b.lfo3.delay` | LFO 3 delay | position, law from b.lfo3.style | 0.00 ms | 0.000000 | no | LFOs |
| 579 | `b.lfo3.retrig` | LFO 3 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 580 | `b.lfo3.scope` | LFO 3 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 581 | `b.lfo3.phase` | LFO 3 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 582 | `b.lfo3.amp` | LFO 3 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 583 | `b.lfo3.lag` | LFO 3 smooth | SW | Off | 0.000000 | yes | LFOs |
| 584 | `b.lfo4.style` | LFO 4 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 585 | `b.lfo4.rate` | LFO 4 rate | position, law from b.lfo4.style | 5.49 Hz | 0.750000 | no | LFOs |
| 586 | `b.lfo4.sync` | LFO 4 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 587 | `b.lfo4.div` | LFO 4 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 588 | `b.lfo4.wave` | LFO 4 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 589 | `b.lfo4.sampleSrc` | LFO 4 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 590 | `b.lfo4.delay` | LFO 4 delay | position, law from b.lfo4.style | 0.00 ms | 0.000000 | no | LFOs |
| 591 | `b.lfo4.retrig` | LFO 4 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 592 | `b.lfo4.scope` | LFO 4 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 593 | `b.lfo4.phase` | LFO 4 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 594 | `b.lfo4.amp` | LFO 4 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 595 | `b.lfo4.lag` | LFO 4 smooth | SW | Off | 0.000000 | yes | LFOs |
| 596 | `b.lfo5.style` | LFO 5 character | CHOICE(J8, J6, P5, OB, M12, CS, MM, P6, PS) | J8 | 0.000000 | yes | LFOs |
| 597 | `b.lfo5.rate` | LFO 5 rate | position, law from b.lfo5.style | 5.49 Hz | 0.750000 | no | LFOs |
| 598 | `b.lfo5.sync` | LFO 5 sync to tempo | SW | Off | 0.000000 | yes | LFOs |
| 599 | `b.lfo5.div` | LFO 5 note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/4 | 0.500000 | yes | LFOs |
| 600 | `b.lfo5.wave` | LFO 5 waveform | CHOICE(Triangle, Sine, Saw up, Saw down, Square, Random, Noise, Sample) | Triangle | 0.000000 | yes | LFOs |
| 601 | `b.lfo5.sampleSrc` | LFO 5 sample source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | LFOs |
| 602 | `b.lfo5.delay` | LFO 5 delay | position, law from b.lfo5.style | 0.00 ms | 0.000000 | no | LFOs |
| 603 | `b.lfo5.retrig` | LFO 5 retrigger | CHOICE(Off, Single, Multi) | Off | 0.000000 | yes | LFOs |
| 604 | `b.lfo5.scope` | LFO 5 scope | CHOICE(Voice, Layer) | Layer | 1.000000 | yes | LFOs |
| 605 | `b.lfo5.phase` | LFO 5 start phase | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | LFOs |
| 606 | `b.lfo5.amp` | LFO 5 level | LIN(0.00, 1.00) | 100 % | 1.000000 | no | LFOs |
| 607 | `b.lfo5.lag` | LFO 5 smooth | SW | Off | 0.000000 | yes | LFOs |
| 608 | `b.vib.rate` | Vibrato rate | EXP(0.10, 20.0) | 5.50 Hz | 0.756341 | no | Perform |
| 609 | `b.vib.wave` | Vibrato waveform | CHOICE(Sine, Triangle, Square, Random) | Sine | 0.000000 | yes | Perform |
| 610 | `b.vib.depth` | Vibrato always on | depth, full scale 1200, curve b.vib.curve | 0.00 cents | 0.000000 | no | Perform |
| 611 | `b.vib.wheel` | Vibrato from wheel | depth, full scale 1200, curve b.vib.curve | 51.4 cents | 0.350000 | no | Perform |
| 612 | `b.vib.press` | Vibrato from pressure | depth, full scale 1200, curve b.vib.curve | 0.00 cents | 0.000000 | no | Perform |
| 613 | `b.vib.rise` | Vibrato rise time | POW(2.00; 0.00, 3.00) | 0.00 ms | 0.000000 | no | Perform |
| 614 | `b.vib.curve` | Vibrato depth curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Cubic | 1.000000 | yes | Perform |
| 615 | `b.bend.up` | Bend up | INT(0, 24) | 2 st | 0.083333 | yes | Perform |
| 616 | `b.bend.down` | Bend down | INT(0, 24) | 2 st | 0.083333 | yes | Perform |
| 617 | `b.bend.flt` | Bend to cutoff | BIP(1.00; 4.00) | 0.00 oct | 0.500000 | no | Perform |
| 618 | `b.press.cutoff` | Pressure to cutoff | BIP(1.00; 5.00) | 0.00 oct | 0.500000 | no | Perform |
| 619 | `b.press.level` | Pressure to level | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Perform |
| 620 | `b.kbd.brillLow` | Cutoff low keys | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Perform |
| 621 | `b.kbd.brillHigh` | Cutoff high keys | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Perform |
| 622 | `b.kbd.levelLow` | Level low keys | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Perform |
| 623 | `b.kbd.levelHigh` | Level high keys | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Perform |
| 624 | `b.voice.count` | Voices | INT(1, 16) | 8 | 0.466667 | yes | Voice |
| 625 | `b.voice.assign` | Assignment | CHOICE(Rotate, Reassign, Reset) | Rotate | 0.000000 | yes | Voice |
| 626 | `b.voice.damp` | Damp old notes | SW | Off | 0.000000 | yes | Voice |
| 627 | `b.voice.mono` | Voice mode | CHOICE(Poly, Solo, Unison, Shared) | Poly | 0.000000 | yes | Voice |
| 628 | `b.voice.priority` | Note priority | CHOICE(Last, Low, High) | Last | 0.000000 | yes | Voice |
| 629 | `b.voice.legato` | Legato | SW | Off | 0.000000 | yes | Voice |
| 630 | `b.voice.uniVoices` | Unison voices | INT(2, 16) | 4 | 0.142857 | yes | Voice |
| 631 | `b.voice.uniDetune` | Unison detune | POW(2.00; 0.00, 50.0) | 10.0 cents | 0.447214 | no | Voice |
| 632 | `b.voice.variation` | Voice variation | LIN(0.00, 100) | 50.0 % | 0.500000 | no | Voice |
| 633 | `b.voice.chord` | Chord memory | SW | Off | 0.000000 | yes | Voice |
| 634 | `b.glide.mode` | Glide | CHOICE(Off, On, Legato) | Off | 0.000000 | yes | Voice |
| 635 | `b.glide.time` | Glide time | POW(2.00; 0.00, 5.00) | 200 ms | 0.200000 | no | Voice |
| 636 | `b.glide.curve` | Glide curve | CHOICE(Linear, Exponential, Equal time) | Exponential | 0.500000 | yes | Voice |
| 637 | `b.glide.gliss` | Glide in semitone steps | SW | Off | 0.000000 | yes | Voice |
| 638 | `b.ramp1.time` | Ramp 1 time | POW(3.00; 0.00, 30.0) | 1.00 s | 0.321726 | no | Modifiers |
| 639 | `b.ramp1.trig` | Ramp 1 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Modifiers |
| 640 | `b.ramp1.gated` | Ramp 1 held only | SW | On | 1.000000 | yes | Modifiers |
| 641 | `b.ramp2.time` | Ramp 2 time | POW(3.00; 0.00, 30.0) | 1.00 s | 0.321726 | no | Modifiers |
| 642 | `b.ramp2.trig` | Ramp 2 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Modifiers |
| 643 | `b.ramp2.gated` | Ramp 2 held only | SW | On | 1.000000 | yes | Modifiers |
| 644 | `b.ramp3.time` | Ramp 3 time | POW(3.00; 0.00, 30.0) | 1.00 s | 0.321726 | no | Modifiers |
| 645 | `b.ramp3.trig` | Ramp 3 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Modifiers |
| 646 | `b.ramp3.gated` | Ramp 3 held only | SW | On | 1.000000 | yes | Modifiers |
| 647 | `b.ramp4.time` | Ramp 4 time | POW(3.00; 0.00, 30.0) | 1.00 s | 0.321726 | no | Modifiers |
| 648 | `b.ramp4.trig` | Ramp 4 trigger | CHOICE(Single, Multi, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5) | Multi | 0.166667 | yes | Modifiers |
| 649 | `b.ramp4.gated` | Ramp 4 held only | SW | On | 1.000000 | yes | Modifiers |
| 650 | `b.trk1.src` | Track 1 input | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | Key | 0.037037 | yes | Modifiers |
| 651 | `b.trk1.p1` | Track 1 point 1 | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Modifiers |
| 652 | `b.trk1.p2` | Track 1 point 2 | LIN(0.00, 1.00) | 25.0 % | 0.250000 | no | Modifiers |
| 653 | `b.trk1.p3` | Track 1 point 3 | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Modifiers |
| 654 | `b.trk1.p4` | Track 1 point 4 | LIN(0.00, 1.00) | 75.0 % | 0.750000 | no | Modifiers |
| 655 | `b.trk1.p5` | Track 1 point 5 | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Modifiers |
| 656 | `b.trk2.src` | Track 2 input | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | Key | 0.037037 | yes | Modifiers |
| 657 | `b.trk2.p1` | Track 2 point 1 | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Modifiers |
| 658 | `b.trk2.p2` | Track 2 point 2 | LIN(0.00, 1.00) | 25.0 % | 0.250000 | no | Modifiers |
| 659 | `b.trk2.p3` | Track 2 point 3 | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Modifiers |
| 660 | `b.trk2.p4` | Track 2 point 4 | LIN(0.00, 1.00) | 75.0 % | 0.750000 | no | Modifiers |
| 661 | `b.trk2.p5` | Track 2 point 5 | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Modifiers |
| 662 | `b.trk3.src` | Track 3 input | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | Key | 0.037037 | yes | Modifiers |
| 663 | `b.trk3.p1` | Track 3 point 1 | LIN(0.00, 1.00) | 0.00 % | 0.000000 | no | Modifiers |
| 664 | `b.trk3.p2` | Track 3 point 2 | LIN(0.00, 1.00) | 25.0 % | 0.250000 | no | Modifiers |
| 665 | `b.trk3.p3` | Track 3 point 3 | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Modifiers |
| 666 | `b.trk3.p4` | Track 3 point 4 | LIN(0.00, 1.00) | 75.0 % | 0.750000 | no | Modifiers |
| 667 | `b.trk3.p5` | Track 3 point 5 | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Modifiers |
| 668 | `b.lag.src` | Lag input | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | Key | 0.037037 | yes | Modifiers |
| 669 | `b.lag.rate` | Lag time | LIN(0.00, 1.00) | 30.0 % | 0.300000 | no | Modifiers |
| 670 | `b.lag.mode` | Lag mode | CHOICE(Linear, Exponential, Equal time) | Linear | 0.000000 | yes | Modifiers |
| 671 | `b.lag.legato` | Lag tied notes only | SW | Off | 0.000000 | yes | Modifiers |
| 672 | `b.mx01.src` | Slot 1 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 673 | `b.mx01.dst` | Slot 1 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 674 | `b.mx01.amt` | Slot 1 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 675 | `b.mx01.curve` | Slot 1 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 676 | `b.mx02.src` | Slot 2 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 677 | `b.mx02.dst` | Slot 2 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 678 | `b.mx02.amt` | Slot 2 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 679 | `b.mx02.curve` | Slot 2 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 680 | `b.mx03.src` | Slot 3 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 681 | `b.mx03.dst` | Slot 3 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 682 | `b.mx03.amt` | Slot 3 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 683 | `b.mx03.curve` | Slot 3 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 684 | `b.mx04.src` | Slot 4 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 685 | `b.mx04.dst` | Slot 4 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 686 | `b.mx04.amt` | Slot 4 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 687 | `b.mx04.curve` | Slot 4 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 688 | `b.mx05.src` | Slot 5 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 689 | `b.mx05.dst` | Slot 5 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 690 | `b.mx05.amt` | Slot 5 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 691 | `b.mx05.curve` | Slot 5 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 692 | `b.mx06.src` | Slot 6 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 693 | `b.mx06.dst` | Slot 6 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 694 | `b.mx06.amt` | Slot 6 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 695 | `b.mx06.curve` | Slot 6 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 696 | `b.mx07.src` | Slot 7 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 697 | `b.mx07.dst` | Slot 7 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 698 | `b.mx07.amt` | Slot 7 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 699 | `b.mx07.curve` | Slot 7 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 700 | `b.mx08.src` | Slot 8 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 701 | `b.mx08.dst` | Slot 8 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 702 | `b.mx08.amt` | Slot 8 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 703 | `b.mx08.curve` | Slot 8 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 704 | `b.mx09.src` | Slot 9 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 705 | `b.mx09.dst` | Slot 9 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 706 | `b.mx09.amt` | Slot 9 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 707 | `b.mx09.curve` | Slot 9 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 708 | `b.mx10.src` | Slot 10 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 709 | `b.mx10.dst` | Slot 10 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 710 | `b.mx10.amt` | Slot 10 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 711 | `b.mx10.curve` | Slot 10 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 712 | `b.mx11.src` | Slot 11 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 713 | `b.mx11.dst` | Slot 11 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 714 | `b.mx11.amt` | Slot 11 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 715 | `b.mx11.curve` | Slot 11 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 716 | `b.mx12.src` | Slot 12 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 717 | `b.mx12.dst` | Slot 12 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 718 | `b.mx12.amt` | Slot 12 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 719 | `b.mx12.curve` | Slot 12 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 720 | `b.mx13.src` | Slot 13 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 721 | `b.mx13.dst` | Slot 13 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 722 | `b.mx13.amt` | Slot 13 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 723 | `b.mx13.curve` | Slot 13 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 724 | `b.mx14.src` | Slot 14 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 725 | `b.mx14.dst` | Slot 14 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 726 | `b.mx14.amt` | Slot 14 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 727 | `b.mx14.curve` | Slot 14 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 728 | `b.mx15.src` | Slot 15 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 729 | `b.mx15.dst` | Slot 15 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 730 | `b.mx15.amt` | Slot 15 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 731 | `b.mx15.curve` | Slot 15 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 732 | `b.mx16.src` | Slot 16 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 733 | `b.mx16.dst` | Slot 16 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 734 | `b.mx16.amt` | Slot 16 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 735 | `b.mx16.curve` | Slot 16 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 736 | `b.mx17.src` | Slot 17 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 737 | `b.mx17.dst` | Slot 17 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 738 | `b.mx17.amt` | Slot 17 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 739 | `b.mx17.curve` | Slot 17 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 740 | `b.mx18.src` | Slot 18 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 741 | `b.mx18.dst` | Slot 18 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 742 | `b.mx18.amt` | Slot 18 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 743 | `b.mx18.curve` | Slot 18 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 744 | `b.mx19.src` | Slot 19 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 745 | `b.mx19.dst` | Slot 19 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 746 | `b.mx19.amt` | Slot 19 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 747 | `b.mx19.curve` | Slot 19 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 748 | `b.mx20.src` | Slot 20 source | CHOICE(None, Key, Lag, Velocity, Release velocity, Pressure, Track 1, Track 2, Track 3, Ramp 1, Ramp 2, Ramp 3, Ramp 4, Env 1, Env 2, Env 3, Env 4, Env 5, LFO 1, LFO 2, LFO 3, LFO 4, LFO 5, Vibrato, Bend, Mod wheel, Pedal 1, Pedal 2) | None | 0.000000 | yes | Matrix |
| 749 | `b.mx20.dst` | Slot 20 destination | CHOICE(None, Pitch, Osc 1 pitch, Osc 2 pitch, Osc 3 pitch, Osc 1 pulse width, Osc 2 pulse width, Osc 3 pulse width, Osc 1 level, Osc 2 level, Osc 3 level, Sub level, Noise level, Cross-mod amount, HPF cutoff, Cutoff, Resonance, Amp level, Pan, Lag rate, Env 1 Delay, Env 1 Attack, Env 1 Decay, Env 1 Release, Env 1 Amp, Env 2 Delay, Env 2 Attack, Env 2 Decay, Env 2 Release, Env 2 Amp, Env 3 Delay, Env 3 Attack, Env 3 Decay, Env 3 Release, Env 3 Amp, Env 4 Delay, Env 4 Attack, Env 4 Decay, Env 4 Release, Env 4 Amp, Env 5 Delay, Env 5 Attack, Env 5 Decay, Env 5 Release, Env 5 Amp, LFO 1 Rate, LFO 1 Amp, LFO 2 Rate, LFO 2 Amp, LFO 3 Rate, LFO 3 Amp, LFO 4 Rate, LFO 4 Amp, LFO 5 Rate, LFO 5 Amp) | None | 0.000000 | yes | Matrix |
| 750 | `b.mx20.amt` | Slot 20 amount | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Matrix |
| 751 | `b.mx20.curve` | Slot 20 curve | CHOICE(Linear, Soft, Quadratic, Cubic) | Linear | 0.000000 | yes | Matrix |
| 752 | `b.ring.on` | Ring modulator | SW | Off | 0.000000 | yes | Effects |
| 753 | `b.ring.depth` | Ring modulator depth | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 754 | `b.ring.speed` | Ring modulator speed | EXP(0.20, 3000) | 100 Hz | 0.646291 | no | Effects |
| 755 | `b.ring.envDepth` | Ring modulator envelope | LIN(0.00, 4.00) | 0.00 oct | 0.000000 | no | Effects |
| 756 | `b.ring.attack` | Ring modulator attack | POW(2.00; 0.00, 2.00) | 1.00 ms | 0.000000 | no | Effects |
| 757 | `b.ring.decay` | Ring modulator decay | POW(2.00; 0.01, 5.00) | 500 ms | 0.313363 | no | Effects |
| 758 | `b.res.on` | Resonators | SW | Off | 0.000000 | yes | Effects |
| 759 | `b.res.mix` | Resonator intensity | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 760 | `b.res.f1` | Resonator peak 1 | EXP(60.0, 12000) | 300 Hz | 0.303764 | no | Effects |
| 761 | `b.res.f2` | Resonator peak 2 | EXP(60.0, 12000) | 1.00 kHz | 0.531001 | no | Effects |
| 762 | `b.res.f3` | Resonator peak 3 | EXP(60.0, 12000) | 3.00 kHz | 0.738352 | no | Effects |
| 763 | `b.res.rate` | Resonator rate | EXP(0.10, 10.0) | 1.00 Hz | 0.500000 | no | Effects |
| 764 | `b.res.depth` | Resonator depth | LIN(0.00, 1.00) | 0.00 oct | 0.000000 | no | Effects |
| 765 | `b.fx1.type` | Effect 1 type | CHOICE(Off, J6 Chorus I, J6 Chorus II, J6 Chorus I+II, P6 Chorus, P6 Phase, P6 Ensemble, CS Chorus, CS Tremolo) | Off | 0.000000 | yes | Effects |
| 766 | `b.fx1.speed` | Effect 1 speed | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 767 | `b.fx1.depth` | Effect 1 depth | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 768 | `b.fx1.mix` | Effect 1 mix | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Effects |
| 769 | `b.fx2.type` | Effect 2 type | CHOICE(Off, J6 Chorus I, J6 Chorus II, J6 Chorus I+II, P6 Chorus, P6 Phase, P6 Ensemble, CS Chorus, CS Tremolo) | Off | 0.000000 | yes | Effects |
| 770 | `b.fx2.speed` | Effect 2 speed | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 771 | `b.fx2.depth` | Effect 2 depth | LIN(0.00, 1.00) | 50.0 % | 0.500000 | no | Effects |
| 772 | `b.fx2.mix` | Effect 2 mix | LIN(0.00, 1.00) | 100 % | 1.000000 | no | Effects |
| 773 | `b.dly.on` | Delay | SW | Off | 0.000000 | yes | Effects |
| 774 | `b.dly.sync` | Delay sync | SW | Off | 0.000000 | yes | Effects |
| 775 | `b.dly.time` | Delay time | EXP(1.00, 2000) | 350 ms | 0.770689 | no | Effects |
| 776 | `b.dly.note` | Delay note value | CHOICE(1/4, 1/8, 1/16) | 1/8 | 0.500000 | yes | Effects |
| 777 | `b.dly.feel` | Delay note feel | CHOICE(Straight, Triplet, Dotted) | Straight | 0.000000 | yes | Effects |
| 778 | `b.dly.feedback` | Delay feedback | LIN(0.00, 95.0) | 35.0 % | 0.368421 | no | Effects |
| 779 | `b.dly.decay` | Delay decay | LIN(0.00, 1.00) | 30.0 % | 0.300000 | no | Effects |
| 780 | `b.dly.mix` | Delay mix | LIN(0.00, 1.00) | 30.0 % | 0.300000 | no | Effects |
| 781 | `b.layer.level` | Layer level | GAIN | 100 % | 1.000000 | no | Voice |
| 782 | `b.layer.pan` | Layer pan | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Voice |
| 783 | `b.layer.transpose` | Layer transpose | INT(-24, 24) | 0 st | 0.500000 | yes | Voice |
| 784 | `b.layer.detune` | Layer detune | BIP(2.00; 100) | 0.00 cents | 0.500000 | no | Voice |
| 785 | `b.layer.channel` | Layer MIDI channel | CHOICE(All, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16) | All | 0.000000 | yes | Voice |
| 786 | `p.keyMode` | Key mode | CHOICE(Single, Layer, Split) | Single | 0.000000 | yes | Header |
| 787 | `p.split` | Split point | INT(0, 127) | C4 | 0.472441 | yes | Header |
| 788 | `p.balance` | Balance A/B | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Header |
| 789 | `p.volume` | Volume | LIN(−24.0, 6.00) | 0.00 dB | 0.800000 | no | Header |
| 790 | `p.tempo` | Tempo | LIN(30.0, 300) | 120 BPM | 0.333333 | no | Play |
| 791 | `p.scale0` | Tuning C | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 792 | `p.scale1` | Tuning C# | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 793 | `p.scale2` | Tuning D | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 794 | `p.scale3` | Tuning D# | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 795 | `p.scale4` | Tuning E | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 796 | `p.scale5` | Tuning F | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 797 | `p.scale6` | Tuning F# | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 798 | `p.scale7` | Tuning G | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 799 | `p.scale8` | Tuning G# | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 800 | `p.scale9` | Tuning A | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 801 | `p.scale10` | Tuning A# | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 802 | `p.scale11` | Tuning B | BIP(1.00; 100) | 0.00 cents | 0.500000 | no | Tuning |
| 803 | `p.macro1` | Brightness | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Play |
| 804 | `p.macro2` | Bite | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Play |
| 805 | `p.macro3` | Rise | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Play |
| 806 | `p.macro4` | Tail | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Play |
| 807 | `p.macro5` | Filter push | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Play |
| 808 | `p.macro6` | Beating | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Play |
| 809 | `p.macro7` | Drift | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Play |
| 810 | `p.macro8` | Effect | BIP(1.00; 1.00) | 0.00 % | 0.500000 | no | Play |
| 811 | `p.arp.on` | Arpeggiator | SW | Off | 0.000000 | yes | Play |
| 812 | `p.arp.mode` | Arpeggiator mode | CHOICE(Up, Down, Up/Down exclusive, Up/Down inclusive, Random) | Up | 0.000000 | yes | Play |
| 813 | `p.arp.range` | Arpeggiator octaves | INT(1, 4) | 1 | 0.000000 | yes | Play |
| 814 | `p.arp.sync` | Arpeggiator sync | SW | On | 1.000000 | yes | Play |
| 815 | `p.arp.div` | Arpeggiator note value | CHOICE(8/1, 4/1, 2/1, 1/1, 1/2., 1/2, 1/2T, 1/4., 1/4, 1/4T, 1/8., 1/8, 1/8T, 1/16., 1/16, 1/16T, 1/32) | 1/16 | 0.875000 | yes | Play |
| 816 | `p.arp.rate` | Arpeggiator speed | EXP(0.40, 50.0) | 8.00 steps/s | 0.620451 | no | Play |
| 817 | `p.arp.gate` | Arpeggiator gate | LIN(5.00, 100) | 50.0 % | 0.473684 | no | Play |
| 818 | `p.arp.latch` | Arpeggiator latch | SW | Off | 0.000000 | yes | Play |
| 819 | `p.arp.target` | Arpeggiator plays layer | CHOICE(A, B, Both) | Both | 1.000000 | yes | Play |
| 820 | `a.fx1.j6Motion` | Effect 1 chorus I+II motion | CHOICE(Opposite, Together) | Opposite | 0.000000 | yes | Effects |
| 821 | `a.fx2.j6Motion` | Effect 2 chorus I+II motion | CHOICE(Opposite, Together) | Opposite | 0.000000 | yes | Effects |
| 822 | `a.hpf.j6Step` | Juno high-pass | CHOICE(0, 1, 2, 3) | 0 | 0.000000 | yes | Filter |
| 823 | `a.fx1.p6Output` | Effect 1 Polysix output | CHOICE(Stereo, Mono) | Stereo | 0.000000 | yes | Effects |
| 824 | `a.fx2.p6Output` | Effect 2 Polysix output | CHOICE(Stereo, Mono) | Stereo | 0.000000 | yes | Effects |
| 825 | `a.osc.constantSum` | Constant oscillator sum | SW | Off | 0.000000 | yes | Oscillators |
| 826 | `b.fx1.j6Motion` | Effect 1 chorus I+II motion | CHOICE(Opposite, Together) | Opposite | 0.000000 | yes | Effects |
| 827 | `b.fx2.j6Motion` | Effect 2 chorus I+II motion | CHOICE(Opposite, Together) | Opposite | 0.000000 | yes | Effects |
| 828 | `b.hpf.j6Step` | Juno high-pass | CHOICE(0, 1, 2, 3) | 0 | 0.000000 | yes | Filter |
| 829 | `b.fx1.p6Output` | Effect 1 Polysix output | CHOICE(Stereo, Mono) | Stereo | 0.000000 | yes | Effects |
| 830 | `b.fx2.p6Output` | Effect 2 Polysix output | CHOICE(Stereo, Mono) | Stereo | 0.000000 | yes | Effects |
| 831 | `b.osc.constantSum` | Constant oscillator sum | SW | Off | 0.000000 | yes | Oscillators |
