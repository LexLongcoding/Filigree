# Third-party notices

Filigree is Copyright (C) 2026 LexLongcoding, licensed under the GNU Affero General Public License v3.0 or later (see
`LICENSE`). It is built on, and its binaries include:

| Component | Used for | License |
|---|---|---|
| [JUCE](https://juce.com) 8.0.9 (fetched at build time) | Plugin and app framework | AGPLv3. JUCE's own bundled libraries are listed in its `LICENSE.md` |
| [VST 3 SDK](https://github.com/steinbergmedia/vst3sdk) (bundled with JUCE) | VST3 format | GPLv3 option |
| [Cinzel Decorative](https://github.com/NDISCOVER/Cinzel) | Lettering | SIL Open Font License 1.1 (`Resources/Fonts/OFL-CinzelDecorative.txt`) |
| [Marcellus](https://fonts.google.com/specimen/Marcellus) | Labels | SIL Open Font License 1.1 (`Resources/Fonts/OFL-Marcellus.txt`) |

## The filter

The filter is modelled on the core of the Mutable Instruments Ripples v4.0 Eurorack module, designed by Émilie Gillet and
published as open hardware under [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/) at
<https://github.com/pichenettes/eurorack>. The code is Filigree's own, written from the component values, and the 4-pole
band-pass output is Filigree's own addition. Tyler Coy's Ripples emulation for VCV Rack (GPL-3.0-or-later) was consulted
to confirm the wiring; none of its code is used.

Filigree is not made, endorsed or supported by Mutable Instruments, whose name is a registered trademark.
VST is a trademark of Steinberg Media Technologies GmbH.
