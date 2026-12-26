# Licences

PolySub's own code is under the MIT licence of this repository, see [LICENSE](../LICENSE). This file lists
everything else that ends up in the plugins and the standalone program. Nothing under a copyleft licence is
linked or shipped, because JUCE is used under its commercial licence and not under the AGPLv3.

## Shipped components

| Component | Version | Licence | Use |
| --- | --- | --- | --- |
| [JUCE](https://juce.com) | 9.0.7 | [JUCE 9 licence](https://juce.com/legal/juce-9-licence/), free Starter tier | plugin formats, interface, files |
| VST3 SDK (Steinberg) | 3.8.0, inside JUCE | MIT | VST3 plugin |
| LV2 headers | 1.18.0, inside JUCE | ISC | LV2 plugin (Linux) |
| lilv, serd, sord, sratom | inside JUCE | ISC | LV2 plugin (Linux) |
| AudioUnitSDK (Apple) | 1.1.0, inside JUCE | Apache-2.0 | AU plugin (macOS) |
| [AudioPluginsCore](https://github.com/wiz4rd-de/AudioPluginsCore) | 2.0.0 | MIT | lock-free queue, build functions |
| [Barlow Semi Condensed](https://github.com/jpt/barlow) | Regular, Medium, SemiBold | SIL Open Font License 1.1, [text](../plugins/PolySub/resources/OFL.txt) | font of the interface, unmodified |

The JUCE modules that PolySub links contain these libraries:

| Library | Version | Licence |
| --- | --- | --- |
| zlib | 1.3.2 | Zlib |
| HarfBuzz | 15.0.0 | MIT |
| SheenBidi | 2.9.0 | Apache-2.0 |
| LunaSVG, PlutoVG | 3.5.0, 1.3.2 | MIT |
| libpng | 1.6.58 | libpng-2.0 |
| jpeglib | 10.0 | IJG. This software is based in part on the work of the Independent JPEG Group. |
| libwebp | 1.6.0 | BSD-3-Clause |
| FLAC, libogg, libvorbis | 1.5.0, 1.3.6, 1.3.7 | BSD-3-Clause |
| Opus, opusfile, libopusenc | 1.6.1, 0.12, 0.3 | BSD-3-Clause |

Versions and licences are those of the inventory `JUCE.spdx.json` in the JUCE source tree, which also names
the place of each licence text.

## The JUCE Starter licence

The Starter tier is free and allows closed and open products as long as revenue or funding stays below
20,000 US dollars in twelve months; above that, a paid tier is needed. It asks for no splash screen. The
[licence text](https://juce.com/legal/juce-9-licence/) decides, not this summary (read on 26 December 2026).

## Used only to build and test, not shipped

| Tool | Licence |
| --- | --- |
| Catch2 3.16.1 | BSL-1.0 |
| pluginval 1.0.4 | GPLv3, run as a separate program |
