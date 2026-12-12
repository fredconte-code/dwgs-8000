# DWGS-8000

An eight-voice DWGS synthesizer for the M-VAVE FM-1, after the Korg DW-8000. By Conte Audio Lab.

![DWGS-8000 on the FM-1's screen](docs/card.png)

It plays the waves and tables of a real DW-8000 the way the original does: the DWGS oscillators at 50 kHz with
their 8-bit samples, the OS's envelopes tick for tick, its pitch maths, velocity and aftertouch, the MG, unison,
portamento and autobend, a model of the NJM2069 filter, the digital delay, and the panel's parameter numbers (11 to
83) on the FM-1's screen.

**No Korg data comes with it.** You load the ROMs of your own DW-8000 (the OS ROM and the four wave ROMs) from its
page, once; they stay in the FM-1's flash. Until then it shows where to load them.

## Play it

1. **Install** the latest `dwgs8000-X.Y.fwsc` from the [releases](https://github.com/fredconte-code/dwgs-8000/releases/latest),
   with the [FM-1 Firmware Hub](https://thefirmwarehub.com/) or any FM-1 installer. To go back, install M-VAVE's
   firmware (V15) or another one the same way: the package carries the update loader.
2. **Load your ROMs** on the page, <https://fredconte-code.github.io/dwgs-8000/#roms>, in Chrome, Edge or another
   browser with Web MIDI, the FM-1 on USB: drop the five ROM images and press Load (about half a minute).
3. **Play.** The page is also an editor (every parameter, by the panel's numbers), and it sends presets: a `.syx` of
   DW-8000 programs, or a WAV recording of a DW-8000 tape dump, into the edit buffer or a whole bank. It backs a bank
   up as `.syx`.

DWGS-8000 reads DW-8000 programs (SysEx and tape dumps), not other FM-1 firmwares' projects or samples.

Installing another firmware erases the loaded ROMs and programs: after coming back, load them again (back a bank up
first). Tested on an FM-1, installed from another firmware and from M-VAVE's V15, and left for V15 again.

### On the FM-1

| Control | Does |
|---|---|
| Keys | Play; OCT- / OCT+ shift by octaves |
| PRESET | Program 11..88 in the bank; SEL picks bank A or B |
| SELECT / ALGO | The parameter by the DW-8000's numbers, and its value |
| K1 K2 K3 K4 | Cutoff, resonance, VCF EG intensity, delay level |
| HOME / EDIT / ENV | The readouts, the parameter chart, the envelopes |
| SAVE / SEQ / ARP | WRITE (twice within 3 s), COMPARE, key assign |
| GLO | Master tune, MIDI channel, velocity curve |

MIDI follows the DW-8000's implementation (notes, bend, mod wheels, volume, hold, portamento, aftertouch, program
change, its SysEx), over USB and Bluetooth. The full list is in [app/README.md](app/README.md).

## Build it

```sh
git clone --recursive https://github.com/fredconte-code/dwgs-8000
cd dwgs-8000
sh tests/run_tests.sh                       # the engine, the simulator, the page's modules (cc, node, python3)
base/tools/setup_toolchain.sh --only jieli,ac79-sdk,python   # once: fm1-base's pinned toolchain
./build.sh                                  # app/build/dwgs8000.fwsc
./build.sh --release 0.1                    # app/build/dwgs8000-0.1.fwsc
```

The toolchain is JieLi's (Linux x86-64; on macOS it runs in Docker). [app/README.md](app/README.md) has the engine,
what is exact and what is modelled, the simulator and the layout. Releases are built and signed on GitHub from a tag
(`.github/workflows/release.yml`, the shared FM-1 builder); the page deploys from `app/web` (`pages.yml`).

| Path | What |
|---|---|
| `app/` | The firmware, an [fm1-base](https://github.com/charlesvestal/fm1-base) app, and its page (`app/web/`) |
| `base/` | fm1-base, a git submodule (with felucca-bsp in `base/bsp/`) |
| `build.sh` | Runs `base/tools/build.py app` |
| `tests/run_tests.sh` | The tests, as the release builder runs them |
| `fmhub.json` | The Firmware Hub's card |

## Licence

GPL-3.0-only ([LICENSE](LICENSE)), by Conte Audio Lab. Built on fm1-base (MPL-2.0); [LICENSING.md](LICENSING.md)
says where each part comes from.

DWGS-8000 is not affiliated with Korg or M-VAVE. Korg and DW-8000 are Korg Inc.'s trademarks, named here only to say
what this firmware plays.
