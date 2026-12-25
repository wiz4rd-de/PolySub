Build the plugin specified in SPEC.md. Work fully autonomously from start to finish. Do not ask questions or wait for confirmation at any point.

## Source of truth
- SPEC.md defines the product. Build exactly what it specifies: no extra features, screens, parameters or settings.
- SPEC.md §5 describes the interface that the owner approved as a clickable mockup, in words and with measurements. The mockup itself is an illustration; the build needs only the spec, and where the two differ the spec holds.
- Section 14 (Implementer's latitude) lists what is yours to decide. Everything else is decided, including every item marked D.
- This repository is the AudioPluginsTemplate. Read README.md, docs/ADDING_A_PLUGIN.md, docs/REALTIME_RULES.md and docs/FIXED_DECISIONS.md before you start, and follow them. Take no source code from any other project.

## When something is unclear
If the spec does not cover a situation, choose the simplest behaviour consistent with the spec's overview, glossary and existing rules. Record it in DECISIONS.md (what, why, the spec section it relates to) and continue. Never stop to ask.

## External services
None. The plugin needs no credentials and no network. The build fetches AudioPluginsCore, JUCE, Catch2 and pluginval through the template, and the font once from GitHub (SPEC.md §11). Tests use the template's offline renderer and pluginval.

## How to work
Work on a branch and open a pull request to `main` early: the template's full build for macOS and Windows runs only on pull requests to `main`. Do not merge it; the owner does. The source tags in the spec (OM, SM, page numbers) are references for the owner; you do not need those manuals.
1. Read SPEC.md fully. Write PLAN.md: a task list ordered into vertical slices, each mapped to the rule and AC IDs it satisfies. Suggested order: parameter table and state (AC-D, AC-P) → one voice without modulation (AC-E2 to E4, E6, E8 to E11 for style J8) → all style tables (AC-E5, E9, E11, E12, AC-X1) → modulators and matrix (AC-E12 to E14, AC-M) → voices, glide, layers (AC-E15 to E17) → effects and output (AC-E18, E19) → arpeggiator and MIDI (AC-A, AC-C) → performance work (AC-N1) → editor (AC-U, AC-F) → factory presets (Appendix A, AC-X2) → validation on all platforms (AC-N2 to N6).
2. Set the plugin identity of SPEC.md §9.3, create the plugin with scripts/new-plugin.sh, then remove the two example plugins, replace the copied example tests (SPEC.md §9.4), and make sure the project builds, runs and tests from a clean checkout with the template's presets.
3. Implement slice by slice. After each slice, run the tests of that slice, fix failures and commit. Run the whole suite at the end of each major step of the plan.
4. Implement every acceptance criterion in SPEC.md §13 as an automated test with the AC ID in the test name. Interface criteria drive the real editor.
5. Measure the benchmarks of §9.1 early and after every engine slice. Do not leave performance to the end.
6. When all slices are done, run the full suite, pluginval and the benchmarks, open the standalone and exercise every flow of §6 yourself. Fix anything broken.

## Definition of done
- Every AC in SPEC.md §13 has a passing automated test.
- The plugin builds and runs from a clean checkout with the commands documented in README.md, in all formats of §9.2, and the CI is green on all three systems.
- No TODOs, placeholder screens or stubbed features remain.
- docs/PARAMETERS.md and docs/LICENSES.md exist and match the build.

## Final report
When done, write REPORT.md: what was built, how to run it, test results (count and pass rate), the three benchmark results, every entry of DECISIONS.md, and any known gaps. List the three checks that SPEC.md §15 leaves to the owner.
