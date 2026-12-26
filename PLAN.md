# PolySub build plan

Source of truth: [SPEC.md](SPEC.md), way of working: [KICKOFF.md](KICKOFF.md). Decisions taken on the way
are in [DECISIONS.md](DECISIONS.md). A slice is done when its acceptance criteria (AC) have passing tests.

| # | Slice | Rules | Tests | State |
| --- | --- | --- | --- | --- |
| 1 | Identity, project files, engine library target | §9.3, §9.4 | AC-N3.1, AC-N4.1 | library done, checks open |
| 2 | Parameter table | §4 | AC-D1.1, D1.2 | table done, D1.1 open |
| 3 | One voice: oscillators, mixer, high-pass, filter, amplifier | R-E1 to R-E10 | AC-E1 to E10 | done |
| 4 | Envelopes, LFOs, ramps, tracking, lag, matrix | R-E11 to R-E14, R-M | AC-E11 to E14, AC-M | done |
| 5 | Voices, glide, key modes | R-E15 to R-E17 | AC-E15 to E17 | done |
| 6 | Effects, output, variation, macros | R-E18 to R-E21 | AC-E18 to E21 | done |
| 7 | Arpeggiator, MIDI | R-A, R-C | AC-A, AC-C | engine side done; C1.1, C6.1, C7.1 need the plugin |
| 8 | Style combinations, robustness | §9 | AC-X1, AC-N1.3, N6.1 | done |
| 9 | Benchmark tool | §9.1 | AC-N1.1, N1.2 | tool done, CI step and N1.2 open |
| 10 | Factory presets, preset files, state, settings | §4.4 to 4.7, R-P, App. A | AC-P, AC-X2, AC-D1.3 | open |
| 11 | Plugin processor, host side | §9.4 | AC-D1.1, AC-P2.1, AC-C | open |
| 12 | Interface: frame, Play, Sound, Matrix, dialogs | §5, §6, R-U, §11 | AC-U, AC-F | open |
| 13 | Documents: PARAMETERS.md, LICENSES.md, README, REPORT.md | §9.6, §15 | AC-D1.1 | open |
| 14 | pluginval, CI on three systems, final run | §9.2 | AC-N1.1, N2.1 | open |
