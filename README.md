# FlowCE for the TI-84 Evo

A full computer algebra system on the TI-84 Evo: type math the way it looks, get exact answers, and press `enter` to see every step.

This is a port of [FlowCE Speed](https://github.com/azurite-btw/FlowCE), build 91, made for the TI-84 Plus CE. It runs as an app of
[rEVOluTIon](https://github.com/Adamkadaban/rEVOluTIon), a third-party jailbreak. The TI-84 Plus CE version is on the `speed` branch; both are built from the same source.

## Builds

| Build | Date | |
|--:|---|---|
| 1 | 2026-12-29 | The first one. Menus, answers, steps, Analyze, graphs and sessions as in build 90 for the CE. |
| 2 | 2026-12-29 | Up, down and del repeat while held, as on the CE: in menus, lists, the history and on the line. A held digit, letter, x, point or parenthesis repeats where text is typed. |
| 3 | 2026-12-29 | `draw_polygon` with a polygon that is not closed ended the app. |
| 4 | 2026-12-29 | Not released on its own, part of 5. Fractions are stacked everywhere, in exponents and bounds of integrals too. A very wide fraction keeps its "+ C". |
| 5 | 2026-12-29 | `2nd` functions are on the keys they are printed on: π, *e*, `[`, `]`, the root and matrices were on the TI-84 Plus CE's keys. `n/d` and the root work in forms. `alpha` `3` types θ. |

## Install

**Back up first.** Neither FlowCE nor rEVOluTIon is made or approved by Texas Instruments: use them at your own risk. FlowCE is a computer algebra
system, so follow your class and test rules (some tests, like the ACT, don't allow one).

You need:
- a TI-84 Evo with firmware that [rEVOluTIon supports](https://github.com/Adamkadaban/rEVOluTIon#readme)
- **2.5 MB free** in the archive. The installer checks. Doom fills most of it: remove it first (in EVOKER, select it and press `del`)
- a USB-C data cable, and Python 3 on the computer
- [this branch's files](https://github.com/azurite-btw/FlowCE/archive/refs/heads/ti-84-evo.zip), extracted, and `flowce.evapp` from the newest Evo build on the [releases page](https://github.com/azurite-btw/FlowCE/releases) (keep that file name), or [build it](evo/app/README.md)

1. **Install rEVOluTIon 2.2.1 or newer** with the steps on [its page](https://github.com/Adamkadaban/rEVOluTIon#install). Keep its extracted folder on the computer.
2. **Plug the calculator in** and leave it on the home screen, with the app icons.
3. **Send FlowCE**, from this branch's folder (on Windows `py` instead of `python3`):

       python3 evo/sizetest/install.py <rEVOluTIon folder> <path to flowce.evapp>

   Use this script, not rEVOluTIon's own: that one refuses apps over 2 MB.
4. **Start it:** open EVOKER on the home screen, then **FLOWCE**.

**Update:** the same command. It replaces the old build; your session stays.

**Remove:** in EVOKER, select FLOWCE and press `del`. Your saved sessions stay in the archive.

**If something goes wrong**
- *EVOKER is gone after a restart:* open the Python app and run EVOSETUP.
- *FlowCE closes at every start:* hold `del` while it starts, until the start screen is over. It starts without the saved session.
- *The calculator is stuck:* restart it. If that fails, follow [Recovery](https://github.com/Adamkadaban/rEVOluTIon#recovery) on rEVOluTIon's page.

## Different from the TI-84 Plus CE

- **Quit** with `2nd` `mode` or `2nd` `on`. Both save the session. FlowCE also saves after 100 seconds without a key.
- **Stop a calculation** with `clear`; `on` alone does nothing.
- **The exact/decimal key** shows an answer's other forms, as F4 does. The `n/d` key types a fraction. `2nd` with the exact/decimal key is x⁻¹, `2nd` `n/d` the settings (degrees).
- **Session names** have 1 to 8 letters or digits.
- **Not there:** the battery's level, turning off by itself, and the calculator's own Y= and matrices.

What is left to do: [the list for both calculators](https://github.com/azurite-btw/FlowCE/blob/speed/docs/remaining.md#ti-84-evo). How it is built and tested: [evo/app/README.md](evo/app/README.md).

## Credits and license

FlowCE Speed is a fork of [FlowCE](https://github.com/tommyb3ll/FlowCE) by Tommy Bell, itself a fork of [KhiCAS](https://www-fourier.univ-grenoble-alpes.fr/~parisse/)
by Bernard Parisse. GNU General Public License, version 3 or later ([LICENSE](LICENSE)).

- **Math engine:** Giac, by Bernard Parisse and contributors (Institut Fourier, Université Grenoble Alpes).
- **Console interface:** adapted from Eigenmath for the Casio Prizm by G. Maia, Mike Smith, Nemhardy and LePhenixNoir.
- **Jailbreak, launcher and SDK for the Evo:** [rEVOluTIon](https://github.com/Adamkadaban/rEVOluTIon).
- **Fonts:** Atkinson Hyperlegible (Braille Institute) and STIX Two, under the SIL Open Font License (`tools/fonts/src`).
