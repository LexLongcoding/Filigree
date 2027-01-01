# Filigree

A cascading delay: your sound splits into three resonant bands, and every echo climbs or falls through them.
VST3 and Standalone for Windows, Linux and macOS. Free and open source.

**[Download](https://github.com/LexLongcoding/Filigree/releases/latest)** · **[User manual (PDF)](docs/Filigree-User-Manual.pdf)** · **[More plugins](https://lexlongcoding.github.io)**

![Filigree](docs/images/descending.png)

| Control | What it does |
|---|---|
| **Time** | Length of the whole low-mid-high pattern, 30 ms to 4 s, or a note value with **Sync** on |
| **Feedback** | How many times the pattern repeats |
| **Ascending / Descending** | Which way the echoes travel through the bands |
| **Freeze** | Holds the current echoes in a loop to play over |
| **Center, Width** | Where the three filters sit, and how far apart |
| **Resonance** | From smooth to ringing. Near the top, the filters sing by themselves |
| **Filter** | Band 4 (separate bands), Band 2 (softer) or Low 4 (dark and full) |
| **Sweep, Rate** | Slow movement of the filters, slightly out of step |
| **Spread** | From mono to low on the left, high on the right. Both sides stay about equally loud |
| **Low, Mid, High** | Level of each band |
| **Mix, Output** | Dry/wet balance and overall level |
| **The jewel** | Switches the effect off. The echoes ring out |

**Presets:** 12 are built in, and **Save** keeps your own. Loading one changes every setting at the same moment, and leaves
Freeze and the on/off jewel alone. Your presets are small files in the `Filigree/Presets` folder of your user application
data, so you can back them up or share them. The current settings are also stored in your DAW project.

Drag a knob, hold Shift for fine steps, double-click to reset, or click the value to type one.

## How it works

    in -+- low filter  -- delay --+-- (1/3 of Time) --+
        |                 ^-- repeat filter --+       |
        +- mid filter  -- delay --+-- (2/3 of Time) --+-- mix -- out
        |                 ^-- repeat filter --+       |
        +- high filter -- delay --+-- (all of Time) --+
                          ^-- repeat filter --+

Each band feeds back after the full Time, through a second filter, so repeats narrow towards their own band.
`Source/dsp/RipplesFilter.h` solves four one-pole cells and the saturating amplifier around them together, without a unit
delay in the loop. `Source/dsp/Engine.h` is the delay. Neither needs JUCE.

The wet signal is made from the sum of left and right. The dry signal stays stereo.

All the artwork is drawn in code: `Source/ui/Ornament.cpp` grows the scrollwork into the free space around the controls and
makes the marble.

## Building
CMake 3.22 or later and a C++17 compiler. JUCE 8.0.9 is downloaded for you.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel 4

Add `-DFG_BUILD_TESTS=ON` for `FiligreeEngineTest` (measures the sound engine), `FiligreeTests` (checks and screenshots) and
`FiligreeHostTest` (opens and closes the VST3 like a DAW).

**Releasing:** change `VERSION` and `docs/RELEASE-NOTES.md`, then push to `main`. If the build passes its tests and a Microsoft Defender scan, GitHub publishes that version by itself.

## License
Copyright (C) 2026 LexLongcoding. [GNU AGPL v3.0 or later](LICENSE). The filter is modelled on open hardware by Émilie Gillet:
see [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
