# PolySub

One polyphonic synthesizer that brings together the features of nine classics: Roland Jupiter-8 and
Juno-6/60, Sequential Prophet-5, Oberheim OB-Xa and Matrix-12, Yamaha CS-80, Moog Memorymoog, Korg Polysix
and PS-3300. Every stage (oscillators, filter, envelopes, LFOs, effects) can take the character of any of
them, and nine buttons set up a whole instrument.

Formats: **VST3** and **Standalone** everywhere, **AU** on macOS, **LV2** on Linux.

![The Sound view](docs/images/sound-view.png)

![The Play view](docs/images/play-view.png)

| Document | Content |
| --- | --- |
| [SPEC.md](SPEC.md) | what PolySub does, the source of truth |
| [REPORT.md](REPORT.md) | the build of version 1.0.0: test results, benchmarks, known gaps |
| [DECISIONS.md](DECISIONS.md) | decisions where the spec leaves room |
| [docs/PARAMETERS.md](docs/PARAMETERS.md) | all 832 parameters (generated) |
| [docs/LICENSES.md](docs/LICENSES.md) | licences of everything that is shipped |

## New in 1.2.1

- **Calmer pulse-width modulation on low notes:** with Jupiter-8, Juno and Polysix an LFO moved the pulse width twice as
  far as on the originals, which detuned low notes too much. It now only widens the pulse, from the set width upwards,
  and starts at once, whatever the delay of the LFO is.
- **Presets load into the selected layer:** in the key modes Layer and Split a preset replaces only layer A or B, whichever
  is selected in the header. The other layer, the split and the rest of the patch stay. The browser shows where a preset
  goes. A sound that plays both layers itself is still replaced as a whole while layer A is selected.
- **Less CPU for high notes:** the extra work that high notes cause is down by about two fifths.
- **Less aliasing** when more than four voices go through a filter with cross-modulation.
- **New factory preset *Grand tour*:** one held chord plays a wide pad and a ringing arpeggio with all nine characters, every
  section and all 32 voices at once. It needs a lot of CPU, so it also serves as a stress test. The numbers for MIDI
  program changes behind it have shifted by one.

All presets keep their settings, the factory presets as well as your own. Those with pulse-width modulation of these three
synths sound calmer now, for example *J6 Pure* and *Juno strings*. Presets can be exchanged with version 1.2.0 in both
directions.

## New in 1.2.0

**The nine characters are closer to the originals.** Levels, filters, envelopes, LFOs and effects were compared with the
service manuals and corrected:

- **Oscillators:** several waveforms of one oscillator add up at full level. The pulses of OB-Xa and Matrix-12 are
  quieter than their sawtooths, the triangle of the Matrix-12 is louder. The cross-modulation of the Jupiter-8 is
  deeper, the noise of the Juno as loud as its pulse.
- **Filters:** the Juno and Jupiter-8 filters saturate later, the ones of Prophet-5 and OB-Xa distort like the original
  chip and clip when driven hard. The Memorymoog clips in the mixer and overdrives its amplifier. The Polysix whistles
  from 78 % resonance. At full resonance the Jupiter-8 rings as long as the original, the two-pole filter of the OB-Xa
  right up to the edge of whistling. Eight modes of the Matrix-12 follow its switching.
- **Envelopes and LFOs** reach the times and rates of the originals, up to 90 s on the Matrix-12 and 200 Hz on CS-80 and
  PS-3300. Squares and sawtooths of the LFOs in Prophet-5, OB-Xa and Memorymoog only push upwards. The LFO delay of
  Jupiter-8, Juno and Polysix stays silent for its whole time.
- **Effects:** the choruses of Juno, Polysix and CS-80, the phaser and the ensemble of the Polysix, the tremolo and the
  ring modulator of the CS-80 and the resonators of the PS-3300 follow the original circuits.

**New controls:** the voice mode *Shared*, which deals all voices to the held keys like the Unison of the Jupiter-8; the
four-step high-pass of the Juno; *Constant sum* for the oscillator levels; *I+II sides* for the Juno chorus; the mono
output of the Polysix effects.

**Factory presets:** 48 new sounds. Each of the nine synths has four of its own beside its pure recipe: two typical
ones, one in the manner of a sound it is well known for, and one that only this synth can make. Twelve more fill every
category and show the arpeggiator, solo and shared voices, glide, split, cross-modulation, the ring modulator and the
phase filter of the Matrix-12. All presets are now equally loud, which changes only their volume; the numbers for MIDI
program changes have shifted.

**Less aliasing:** every sound of the aliasing check stays below −90 dB at 2× oversampling and 48 kHz, also with sync and
deep cross-modulation. In 1.1.0 it could be loud enough to hear. Extreme settings, such as a filter whistling above
12 kHz or a host at 44.1 kHz above 18 kHz, can still be louder than that.

**Faster on newer processors:** with AVX2 and FMA (Intel since 2013, AMD since 2015) the engine computes eight voices at a
time instead of four, which takes about a third off the full load. It chooses by itself; older processors work as before.

**Your sounds from 1.1.0** load, and their times and rates are converted where the ranges have changed. Many of them
sound different all the same, because the models have changed. Three things to know:

- An oscillator with several waveforms is 3 to 6 dB louder. Its level knob turns that back.
- Recorded automation of the voice mode and of some rates and times means other values now (SPEC.md, R-P1a).
- Version 1.1.0 cannot open presets that were saved with 1.2.0.

## New in 1.1.0

- **Filter section:** one list chooses the filter mode, with full names such as "Low-pass 24 dB/oct". The modes of the
  original synth stand on top. The high-pass has a block of its own, with 6 and 12 dB for every character. A chosen
  mode stays when the character changes; CS and PS, which have fewer modes, play the closest one.
- **No digital clipping:** a limiter at the output turns peaks down before they reach 0 dBFS. It adds 1 ms of latency,
  which the plugin reports to the host. The mark beside the level meter lights while it works.
- **Less aliasing** in the four-pole filters (every character except CS and PS; OB except where it plays its two-pole
  filter), clearest with high notes. A single bright note can peak up to 1.4 dB higher than before and is just as loud.
- **"PS resonator pad"** is 7 dB quieter, so that it stays below the limiter.

Presets and projects from 1.0.0 load unchanged.

## Build and test

| System | Command |
| --- | --- |
| Linux (Ubuntu 24.04) | `scripts/install-deps.sh` once, then `cmake --workflow --preset linux-release` |
| Linux with Docker | `scripts/docker-build.sh` |
| macOS | `cmake --workflow --preset macos-release` |
| Windows, in a Developer PowerShell | `cmake --workflow --preset windows-release` |

A workflow configures, builds and runs all tests. The single steps are `cmake --preset linux-release`,
`cmake --build --preset linux-release` and `ctest --preset linux-release`; for one criterion of the spec
`ctest --preset linux-release -R AC-U10.1`. AC-N1.5 fails when a change makes the aliasing worse; after an improvement
`PolySubCoreTests "[write-alias-baseline]"` stores the new values. AC-N1.1 is the benchmark; it fails when the processor
is slower than the limits allow, and `ctest --preset linux-release -LE benchmark` leaves it out. Requirements for each
system are in the [template section](#nativ-ubuntu-2404) below.

The results are in `build/<preset>/plugins/PolySub/PolySub_artefacts/Release/`:

| Folder | Copy to |
| --- | --- |
| `VST3/PolySub.vst3` | Linux `~/.vst3/`, macOS `~/Library/Audio/Plug-Ins/VST3/`, Windows `C:\Program Files\Common Files\VST3\` |
| `AU/PolySub.component` | macOS `~/Library/Audio/Plug-Ins/Components/` |
| `LV2/PolySub.lv2` | Linux `~/.lv2/` |
| `Standalone/PolySub` | runs from where it is |

Every "Full build" run on GitHub also offers the plugins of all three systems as a zip to download.

**Benchmarks** (SPEC.md §9.1). The limits are meant for a Core i7-4770: 33 % of one core for 32 voices with everything
switched on. The second line of the output says whether the engine uses AVX2. High notes need more than
the benchmark: on that machine the CPU display of version 1.2.0 went up to 40 % with this load, and 1.2.1 needs about a
seventh less for them on the build machine.

```bash
cmake --build --preset linux-release --target polysub_bench
build/linux-release/plugins/PolySub/polysub_bench           # about three minutes on that machine
build/linux-release/plugins/PolySub/polysub_bench --check   # exit code 1 when a limit is exceeded
```

`polysub_params` in the same folder writes `docs/PARAMETERS.md` anew from the parameter table.

**Presets and settings** are in `~/.config/Marco Funk/PolySub/` (Linux),
`~/Library/Audio/Presets/Marco Funk/PolySub/` (macOS) and `%APPDATA%\Marco Funk\PolySub\` (Windows).

**Size of the window:** it follows the display scaling of the system. "Interface scale" in the settings enlarges or
shrinks it from there. On Linux, `xrdb -query | grep Xft.dpi` shows what the desktop announces: 144 stands for 150 %.

## Branches and releases

| Branch | Purpose |
| --- | --- |
| `main` | releases only, one commit per release, linear history; releases are tagged here |
| `develop/<description>` | cut fresh from `main` for each release, e.g. `develop/filter-section-improvement`; everything for that release lands here |
| feature branches | short-lived, cut from the `develop/…` branch; their pull requests go there, never to `main` |

Pushes and pull requests to `develop/…` start no builds on GitHub. Test there with a local build, or start one for
all three systems by hand: *Actions → Full build → Run workflow*, and pick the branch.

A release:

1. On the `develop/…` branch, raise `VERSION` in [plugins/PolySub/CMakeLists.txt](plugins/PolySub/CMakeLists.txt) and
   in [CMakeLists.txt](CMakeLists.txt) (a test compares the two), and bring this file and [SPEC.md](SPEC.md) up to date.
2. Open a pull request from it to `main`. This runs all tests and builds the packages for Linux, macOS and Windows.
3. When it is green, merge it with **Squash and merge**, and delete the `develop/…` branch.
4. Tag the new commit on `main` and push the tag. The tag has to match `VERSION`. This publishes the packages of
   step 2 as a GitHub release; nothing is built again.

   ```bash
   git fetch origin
   git tag v1.2.1 origin/main
   git push origin v1.2.1
   ```

The next `develop/…` branch starts from the new `main`. Don't go on with the old one: it has the single commits,
`main` the squashed one, and the next release pull request would run into conflicts.

## Source code

```
plugins/PolySub/
  core/        engine library polysub_core: sound, parameters, presets; knows nothing of JUCE
  source/      plugin: host parameters, state, presets, settings, undo
  source/ui/   interface; colours, sizes and line widths stand in Theme.*
  bench/       benchmark
  tools/       generator of docs/PARAMETERS.md
  tests/       core (without JUCE), plugin (the real editor), realtime (allocation and lock detector)
```

---

# Das Template darunter

PolySub ist aus dem [AudioPluginsTemplate](https://github.com/wiz4rd-de/AudioPluginsTemplate) entstanden
(JUCE 9, CMake, C++20). Der Rest dieser Datei beschreibt dessen Build-System. Die beiden Beispiel-Plugins
`ExampleSynth` und `ExampleGain`, auf die `docs/ADDING_A_PLUGIN.md`, `docs/FIXED_DECISIONS.md`,
`docs/REALTIME_RULES.md` und `scripts/new-plugin.sh` verweisen, gibt es nur im Template selbst.

## Gepinnte Versionen

Dieses Repo pinnt nur die Version von [AudioPluginsCore](https://github.com/wiz4rd-de/AudioPluginsCore) in
[`cmake/Versions.cmake`](cmake/Versions.cmake) (aktuell **v2.0.0**). JUCE, Catch2, pluginval und
clap-juce-extensions pinnt der Core in `cmake/CoreVersions.cmake`; mit einem neueren Core-Tag
kommen sie mit.

| Abhängigkeit | Version | Hinweis |
|---|---|---|
| JUCE | **9.0.7** | neuester 9.0.x-Tag, ungepatcht |
| Catch2 | **v3.16.1** | Unit-Tests, über CTest eingebunden |
| pluginval | **v1.0.4** | vorgebaute Binaries, beim Konfigurieren geladen und per SHA-256 geprüft |
| clap-juce-extensions | **main @ `cacbc07`** (2026-12-14) | nur mit `TEMPLATE_ENABLE_CLAP=ON`; der letzte Tag 0.26.0 baut nicht mit JUCE ≥ 8.0.13 |
| CMake | ≥ 3.25 | Ubuntu 24.04 bringt 3.28 mit |
| Linux-Basis | Ubuntu 24.04 LTS | Docker-Image und CI |

## Schnellstart

### Linux oder macOS mit Docker

Voraussetzung ist nur Docker.

```bash
scripts/docker-build.sh                          # Release: bauen, Unit-Tests, pluginval
scripts/docker-build.sh linux-release linux-asan # zusätzlich Unit-Tests mit ASan + UBSan
```

Das Skript baut beim ersten Lauf das Image (`docker/Dockerfile`, Ubuntu 24.04), mountet das Repo
und läuft **als dein User**, sodass `build/` und `.cache/` dir gehören. Ergebnisse:

- Plugins: `build/linux-release/plugins/<Name>/<Name>_artefacts/Release/{VST3,LV2,Standalone}/`
- Testlogs: `build/linux-release/Testing/`, pluginval-Logs: `build/linux-release/pluginval-logs/`
- Quell-Caches (JUCE, Catch2, pluginval): `.cache/deps/`, wiederverwendet bei jedem Lauf

**Hinter einem Firmen-Proxy:** `HTTP(S)_PROXY`/`NO_PROXY` werden in den Container
durchgereicht. Bricht ein TLS-Proxy die Zertifikatsprüfung (git/CMake-Downloads), das Firmen-CA-Bundle
mounten, ggf. mit Host-Netzwerk, falls der Proxy auf `localhost` läuft:

```bash
DOCKER_RUN_ARGS="--network host -v /pfad/firmen-ca.pem:/etc/ssl/certs/ca-certificates.crt:ro" \
    scripts/docker-build.sh
```

**macOS mit Docker** baut arm64-**Linux**-Binaries. Das dient nur zum Kompilieren und Testen
der Linux-Version, nicht zum Anhören auf dem Mac. pluginval gibt es nur für Linux x86_64 vorgebaut,
deshalb wird es auf arm64 übersprungen (mit Warnung). Wer es trotzdem will:
`DOCKER_PLATFORM=linux/amd64 scripts/docker-build.sh` (emuliert, deutlich langsamer).

### Nativ: Ubuntu 24.04

```bash
scripts/install-deps.sh                  # einzige Liste der Build-Abhängigkeiten (nutzt sudo)
cmake --workflow --preset linux-release  # configure + build + ctest (inkl. pluginval)
```

Einzeln: `cmake --preset linux-debug`, `cmake --build --preset linux-debug`,
`ctest --preset linux-debug`. Nur Unit-Tests: `ctest --preset linux-debug -L unit`.

### Nativ: macOS

Voraussetzungen: Xcode (Command Line Tools), CMake ≥ 3.25, Ninja (`brew install cmake ninja`).

```bash
cmake --workflow --preset macos-release     # Universal Binary (arm64 + x86_64)
scripts/validate-au-macos.sh build/macos-release   # AU installieren, auval + pluginval
```

Xcode-Projekt zum Entwickeln: `cmake --preset macos-xcode`, dann
`build/macos-xcode/AudioPluginsTemplate.xcodeproj` öffnen.

### Nativ: Windows

Voraussetzungen: Visual Studio 2022 oder neuer mit „Desktop development with C++“
(bringt CMake und Ninja mit). In einer **Developer PowerShell / x64 Native Tools Prompt**:

```bat
cmake --workflow --preset windows-release
```

Visual Studio und VS Code (CMake Tools) können `CMakePresets.json` auch direkt öffnen.

### Presets

| Preset | Zweck |
|---|---|
| `linux-debug`, `linux-release` | Ninja, GCC |
| `linux-asan` | Debug mit AddressSanitizer + UBSan, baut und testet nur die Unit-Tests |
| `macos-debug`, `macos-release` | Ninja, Universal Binary, Deployment Target 11.0 |
| `macos-xcode` | Xcode-Projekt |
| `windows-debug`, `windows-release` | Ninja + MSVC, statische Runtime |

Alle Presets schreiben nach `build/<preset>/` und erzeugen `compile_commands.json` (Ninja).
Den Quell-Cache verlegt man mit `-DTEMPLATE_DEPS_CACHE_DIR=<pfad>` oder der gleichnamigen
Umgebungsvariable (Standard: `.cache/deps/` im Repo).

### CMake-Optionen

| Option | Standard | |
|---|---|---|
| `TEMPLATE_BUILD_TESTS` | `ON` (Top-Level) | Unit-Tests + CTest |
| `TEMPLATE_ENABLE_PLUGINVAL` | `ON` | pluginval laden und als CTest-Tests registrieren |
| `TEMPLATE_PLUGINVAL_EXECUTABLE` | leer | eigenes pluginval statt Download |
| `TEMPLATE_PLUGINVAL_STRICTNESS` | `10` | |
| `TEMPLATE_ENABLE_CLAP` | `OFF` | zusätzlich CLAP bauen |
| `TEMPLATE_ENABLE_SANITIZERS` | `OFF` | ASan + UBSan für alles (GCC/Clang) |
| `TEMPLATE_COPY_PLUGIN_AFTER_BUILD` | `OFF` | nach dem Build in die Plugin-Ordner des Users kopieren |
| `TEMPLATE_ALIASING_THRESHOLD_DB` | `-90` | Aliasing-Tests schlagen oberhalb dieses Pegels fehl (dB relativ zum Grundton) |

## Aufbau

```
CMakeLists.txt            Hersteller-Daten (eine Stelle), AudioPluginsCore einbinden, Plugins
CMakePresets.json         Presets für Linux, macOS, Windows (configure/build/test/workflow)
cmake/
  Versions.cmake          gepinnter AudioPluginsCore-Tag
  FetchCore.cmake         holt den Core in .cache/deps/ (oder nimmt TEMPLATE_CORE_SOURCE_DIR)
  PackagePlugins.cmake    Zips für CI/Releases
plugins/<Name>/           ein Verzeichnis pro Plugin: CMakeLists.txt, source/, tests/
.templatesyncignore       was die Template-Synchronisation in diesem Repo nie anfasst
docker/Dockerfile         Ubuntu 24.04, ruft scripts/install-deps.sh auf
scripts/                  install-deps.sh, docker-build.sh, new-plugin.sh, validate-au-macos.sh,
                          with-display.sh, check-theme-literals.sh
.github/workflows/        full.yml (PRs auf main, wöchentlich, manuell), release.yml (Tags),
                          template-sync.yml (Updates aus dem Template, nur in abgeleiteten Repos)
docs/                     Anleitungen und Regeln
```

Aus [AudioPluginsCore](https://github.com/wiz4rd-de/AudioPluginsCore) kommen: `add_template_plugin()`, `template_add_plugin_tests()`,
Optionen und Compiler-Einstellungen, Warnungen als Fehler, Catch2/CTest/pluginval, der JUCE-Patch,
die Header-Bibliothek `tmpl/` (State-Versionierung, Echtzeit-Helfer) und der Test-Harness
`tmpl_test/` (Offline-Renderer, Aliasing-Messung).

Jedes Plugin wird mit **einem** Aufruf konfiguriert:

```cmake
add_template_plugin(PolySub
    PRODUCT_NAME "PolySub"        # Name im Host
    VERSION      1.2.1
    PLUGIN_CODE  Psub             # 4 Zeichen, genau ein Großbuchstabe, eindeutig
    TYPE         instrument       # instrument | effect | midi_effect
    SOURCES      source/PluginProcessor.cpp source/PluginProcessor.h …)
```

Aus `TYPE` leitet die Funktion `IS_SYNTH`, `NEEDS_MIDI_INPUT`, `NEEDS_MIDI_OUTPUT`,
`IS_MIDI_EFFECT`, den AU-Typ (`aumu`/`aufx`/`aumi`), die VST3-Kategorien
(`Instrument|Synth` / `Fx` / `Fx|Tools`) und die CLAP-Features ab. LV2-URI, Bundle-ID und CLAP-ID
entstehen aus den Hersteller-Daten und dem Namen. Das Bus-Layout steht im Processor
(`createBusesProperties()`, `isBusesLayoutSupported()`).

## Tests

- **Unit-Tests** (Catch2 v3, CTest-Label `unit`): pro Plugin ein Executable `<Name>Tests`, das den
  kompilierten Plugin-Code direkt nutzt, Die Tests für Harness und `tmpl/` (`TemplateSharedTests`)
  laufen in der CI von AudioPluginsCore.
- **Offline-Render-Harness** (`tmpl_test/OfflineRenderer.h` im Core): setzt
  Bus-Layout, Samplerate und Blockgrößen, schickt Audio und MIDI durch, gibt alle Ausgänge zurück.
  Ausgangskanäle werden vorher mit Müll gefüllt, wie es echte Hosts tun.
- **pluginval** (CTest-Label `pluginval`), Strictness 10, gegen VST3 und LV2 (Linux), unter Linux
  in `xvfb-run`. AU prüft `scripts/validate-au-macos.sh` mit `auval` und pluginval.
- **ASan + UBSan**: Preset `linux-asan` (in CI bei jedem Lauf von `full.yml`).

## CI (GitHub Actions)

| Workflow | Wann | Linux (Docker-Image) | macOS + Windows (nativ) |
|---|---|---|---|
| `full.yml` | PRs auf `main`, wöchentlich, `workflow_dispatch` | Build, Unit-Tests, pluginval; ASan/UBSan-Tests | Build, Tests, pluginval; macOS zusätzlich `auval` und Universal-Binary-Prüfung |
| `release.yml` | Tags `v*` | baut nichts, veröffentlicht die Zips aus `full.yml` | — |

Das Docker-Image wird über den GitHub-Actions-Cache (buildx) gecacht, die Quellen der
Abhängigkeiten über `actions/cache`. Plugin-Binaries werden als Artefakt (Zip pro Plattform)
hochgeladen. Bei Tags `v*` legt `release.yml` ein GitHub-Release mit den drei Zips des Laufs an, der genau
diesen Stand getestet hat. Der Ablauf steht oben unter [Branches and releases](#branches-and-releases).

## Updates aus dem Template

GitHub verknüpft ein aus einem Template erzeugtes Repo nicht mit dem Template. Updates kommen auf
zwei Wegen:

1. **Gemeinsamer Code über AudioPluginsCore.** Build-Logik, Test-Harness, Aliasing-Messung,
   `tmpl/`-Header und die gepinnten Abhängigkeiten liegen in [AudioPluginsCore](https://github.com/wiz4rd-de/AudioPluginsCore). Ein Plugin-Repo
   holt eine neue Version, indem es `TEMPLATE_CORE_VERSION` in `cmake/Versions.cmake` auf den neuen
   Tag setzt. Am Core selbst arbeiten: `-DTEMPLATE_CORE_SOURCE_DIR=<checkout>` beim Konfigurieren
   (oder gleichnamige Umgebungsvariable; mit Docker muss der Checkout unter `.core/` im Repo liegen).
2. **Alles andere über die Template-Synchronisation.** `.github/workflows/template-sync.yml`
   ([actions-template-sync](https://github.com/AndreasAugustin/actions-template-sync)) prüft montags
   und auf Knopfdruck (*Actions → Template sync → Run workflow*), ob sich das Template geändert hat,
   und öffnet dann einen PR auf den neuesten `develop/…`-Branch mit den Änderungen (Doku, Skripte, Presets, Core-Version).
   Was in `.templatesyncignore` steht (Plugins, Produkt-Doku, Workflows, Top-Level-`CMakeLists.txt`), bleibt
   unberührt. Die Datei wird selbst nie synchronisiert und kann pro Repo angepasst werden.
   Im Template selbst läuft der Workflow nicht.

Einmalig pro abgeleitetem Repo:

- *Settings → Actions → General → Workflow permissions*: „Allow GitHub Actions to create and approve
  pull requests" einschalten.
- Secret `TEMPLATE_SYNC_TOKEN` anlegen: ein Fine-grained Token nur für dieses Repo mit
  *Contents*, *Pull requests* und *Workflows* (Read and write). Ohne ihn nimmt der Workflow den
  eingebauten Token; das klappt, bis eine Template-Änderung Dateien in `.github/workflows/` betrifft,
  denn die darf der eingebaute Token nicht ändern.

## Weiterführend

- [docs/ADDING_A_PLUGIN.md](docs/ADDING_A_PLUGIN.md): neues Plugin, Schritt für Schritt
- [docs/FIXED_DECISIONS.md](docs/FIXED_DECISIONS.md): was nach dem ersten Release fest ist
- [docs/REALTIME_RULES.md](docs/REALTIME_RULES.md): Regeln für den Audio-Thread
