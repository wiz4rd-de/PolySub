# PolySub build plan

Source of truth: [SPEC.md](SPEC.md), way of working: [KICKOFF.md](KICKOFF.md). Decisions taken on the way
are in [DECISIONS.md](DECISIONS.md). A slice is done when its acceptance criteria (AC) have passing tests.

| # | Slice | Rules | Tests | State |
| --- | --- | --- | --- | --- |
| 1 | Identity, project files, engine library target | §9.3, §9.4 | AC-N3.1, AC-N4.1 | done |
| 2 | Parameter table | §4 | AC-D1.1, D1.2 | done |
| 3 | One voice: oscillators, mixer, high-pass, filter, amplifier | R-E1 to R-E10 | AC-E1 to E10 | done |
| 4 | Envelopes, LFOs, ramps, tracking, lag, matrix | R-E11 to R-E14, R-M | AC-E11 to E14, AC-M | done |
| 5 | Voices, glide, key modes | R-E15 to R-E17 | AC-E15 to E17 | done |
| 6 | Effects, output, variation, macros | R-E18 to R-E21 | AC-E18 to E21 | done |
| 7 | Arpeggiator, MIDI | R-A, R-C | AC-A, AC-C | done |
| 8 | Style combinations, robustness | §9 | AC-X1, AC-N1.3, N6.1 | done |
| 9 | Benchmark tool | §9.1 | AC-N1.1, N1.2 | done |
| 10 | Factory presets, preset files, state, settings | §4.4 to 4.7, R-P, App. A | AC-P, AC-X2, AC-D1.3 | done |
| 11 | Plugin processor, host side | §9.4 | AC-D1.1, AC-P2.1, AC-C | done |
| 12 | Interface: frame, Play, Sound, Matrix, dialogs | §5, §6, R-U, §11 | AC-U, AC-F | done |
| 13 | Documents: PARAMETERS.md, LICENSES.md, README, REPORT.md | §9.6, §15 | AC-D1.1 | REPORT.md open |
| 14 | pluginval, CI on three systems, final run | §9.2 | AC-N1.1, N2.1 | pluginval passes on Linux; CI on macOS and Windows open |

## Where the tests are

| Tests | Program | Criteria |
| --- | --- | --- |
| `tests/core` | `PolySubCoreTests`, without JUCE | AC-E, AC-M, AC-A, AC-C (engine), AC-X, AC-D1.2, AC-P3.1, AC-N1.3, AC-N4.1, AC-N6.1 |
| `tests/plugin/ProcessorTests.cpp`, `SessionTests.cpp` | `PolySubTests` | AC-D1.1, D1.3, AC-C, AC-P, AC-U7, U8, U11.1, AC-F without the editor, AC-N3.1, N4.1 |
| `tests/plugin/ControlTests.cpp`, `DrawingTests.cpp`, `FlowTests.cpp` | `PolySubTests`, in the real editor | AC-U, AC-F, AC-N1.4, AC-N5.1 |
| `tests/realtime` | `PolySubRealtimeTests` | AC-N1.2 |
| CTest entries of their own | `polysub_bench`, `scripts/check-theme-literals.sh`, `pluginval`, `scripts/validate-au-macos.sh` | AC-N1.1, AC-U6.1, AC-N2.1 |
