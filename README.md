# DWGS-8000

An eight-voice DWGS synthesizer for the M-VAVE FM-1, after the Korg DW-8000. Open source (GPL-3.0), by Conte Audio
Lab.

<p align="center">
  <a href="https://youtu.be/E49xPP-Jk4Y"><img src="https://img.youtube.com/vi/E49xPP-Jk4Y/maxresdefault.jpg" width="640" alt="Watch the DWGS-8000 film on YouTube"></a>
</p>

<p align="center">
  <img src="docs/card.png" height="300" alt="DWGS-8000 on the FM-1's screen, playing A11">
  <img src="docs/editor.png" height="300" alt="DWGS-8000's editor page: every parameter by the panel's numbers, the envelopes, the banks and programs">
</p>

- **The DW-8000's engine**: two DWGS oscillators a voice at 50 kHz, the OS's 7-stage envelopes tick for tick, its
  pitch maths, MG, unison, portamento and autobend, a model of the NJM2069 filter, and the panel's parameter numbers
  (11 to 83) on the FM-1's screen.
- **Plays out of the box** on sixteen waves of its own, or on the waves of your own DW-8000, its ROMs loaded once from
  the page. **No Korg data comes with it.**
- **512 programs of its own**: eight banks of 64, A NIGHT SCORE, B RAIN CITY, C SYNTH POP, D AMBIENT, E TRANCE,
  F DARKWAVE, G HOUSE and H STUDIO.
- **Made to play**: an arpeggiator, a four-track Euclidean sequencer, chord mode (one key, a whole chord in the key
  you set), a stereo delay, velocity and aftertouch, MIDI over USB and Bluetooth.
- **Each program keeps its performance**: the arpeggiator, the sequencer, the chords and the tempo are saved with the
  sound and come back with it.
- **Ableton Link over Wi-Fi**: the arpeggiator and the sequencer on the session's tempo and beat, started and stopped
  with it, next to Live or any Link app on the same network.
- **A page for it**, <https://fredconte-code.github.io/dwgs-8000/>: an editor that follows the panel as you play,
  the banks to install, presets in and out (`.calpreset` with their extras, `.syx`, DW-8000 tape dumps), the ROM loader
  and the Wi-Fi network for Link.

## Install

1. Download the latest `dwgs8000-X.Y.Z.fwsc` from the
   [releases](https://github.com/fredconte-code/dwgs-8000/releases/latest).
2. Install it with the [FM-1 Firmware Hub](https://thefirmwarehub.com/) or any FM-1 installer. The package carries the
   update loader: to go back, install M-VAVE's firmware (V15) or another one the same way.
3. Play. It starts on A11. For a DW-8000's own waves, open the page in Chrome or Edge with the FM-1 on USB, drop the
   five ROM images (the OS ROM and the four wave ROMs) on the ROMs tab and press Load.

Installing another firmware erases the loaded ROMs and the programs you wrote: back your banks up on the page first.
Updating from an older DWGS-8000 keeps your banks and settings. Going back does not keep every one: 1.1.1 and older do not
recognise a bank saved with extras (below) and show the built-in programs in its place.

## On the FM-1

| Control | Does |
|---|---|
| Keys, OCT- / OCT+ | Play; shift by octaves |
| PRESET | Program 11..88 in the bank |
| SEL | Bank A..H: a tap, the next; held, PRESET chooses |
| SELECT / ALGO | The parameter by the DW-8000's numbers, and its value |
| K1 K2 K3 K4 | Cutoff, resonance, VCF EG intensity, delay level |
| HOME / EDIT / ENV | The readouts, the parameter chart, the envelopes; EDIT held: COMPARE |
| LFO / FX | The MG and the delay parameters |
| SAVE | WRITE: twice within 3 s, the sound and its extras (below). On GLO, the settings |
| ARP / SEQ / PLAY | The arpeggiator; the sequencer's page; start and stop the sequencer |
| REC | Chord mode; held, a key sets the key |
| GLO | Tune, MIDI channel, velocity curve, key assign, hold, stereo, restore bank, Ableton Link, preset extras |

MIDI follows the DW-8000's implementation (notes, bend, mod wheels, volume, hold, portamento, aftertouch, bank select
and program change, its SysEx) and the arpeggiator and sequencer follow MIDI clock. Every control, parameter and
message is in [app/README.md](app/README.md).

## The presets' extras

SAVE keeps the arpeggiator, the sequencer, the chords and the tempo with the program, from any page but GLO. Choose the
program again and they are back: the arpeggiator and the chords on if they were, the sequence waiting for PLAY, or taking
over from the one that plays. A program saved without them plays with your own settings, the ones SAVE on GLO keeps. Under
Link or a MIDI clock the tempo is theirs. GLO: PRESET EXTRAS off leaves them all aside.

On the page, Presets saves the program playing or a whole bank to your computer: `.calpreset` with the extras, or `.syx`
with the sounds alone, for a DW-8000 or another editor.

## Ableton Link

1. On the page's Link tab, with the FM-1 on USB, pick your network and type its password, once. The FM-1 joins 2.4 GHz
   WPA2 networks (not 5 GHz, open or WPA3-only ones) and keeps up to four.
2. On the FM-1, GLO: ABLETON LINK on (ALGO up; SAVE keeps it). It says SEARCHING, CONNECTING, then ON, or how many
   peers it follows; if it fails, why (a wrong password, the network not found).
3. Turn Link on in Live, or any Link app on the same network. ARP and SEQ play on the session's beat (their tempo says
   LINK); with Start Stop Sync on in Live, its transport starts the sequencer on the bar line, with its clips, and
   stops it.

On a Mac, the firewall must let Live take incoming connections, or Live never sees the FM-1. DWGS-8000 times its notes
for its own output, as Link asks of every app; a computer whose speakers lag more than they report (a MacBook's own,
by about 10 ms) sounds a little late against it.

## Build

```sh
git clone --recursive https://github.com/fredconte-code/dwgs-8000
cd dwgs-8000
sh tests/run_tests.sh                       # the engine, the simulator, the page (cc, node, python3)
base/tools/setup_toolchain.sh --only jieli,ac79-sdk,python   # once: fm1-base's pinned toolchain
./build.sh                                  # app/build/dwgs8000.fwsc
./build.sh --release 1.0.0                  # app/build/dwgs8000-1.0.0.fwsc
```

The toolchain is JieLi's (Linux x86-64; on macOS it runs in Docker). Releases are built and signed on GitHub from a
`vX.Y.Z` tag by the shared FM-1 builder (`.github/workflows/release.yml`); the page deploys from `app/web` on every
push to `main` (`pages.yml`). [app/README.md](app/README.md) covers the engine, what is exact and what is modelled,
the host simulator and the layout.

| Path | What |
|---|---|
| `app/` | The firmware, an [fm1-base](https://github.com/charlesvestal/fm1-base) app, and its page (`app/web/`) |
| `base/` | fm1-base, a git submodule (with felucca-bsp in `base/bsp/`) |
| `build.sh` | Runs `base/tools/build.py app` |
| `tests/run_tests.sh` | The tests, as CI and the release builder run them |
| `fmhub.json`, `firmware.json` | The firmware described for the Firmware Hub |

## Thanks

To Olaf Bussmann, who found why the editor's Link tab did nothing, and why it found no networks with ABLETON LINK off:
both fixed in the online editor.

## Licence

GPL-3.0-only ([LICENSE](LICENSE)), by Conte Audio Lab. Built on fm1-base (MPL-2.0); [LICENSING.md](LICENSING.md)
says where each part comes from.

DWGS-8000 is not affiliated with Korg or M-VAVE. Korg and DW-8000 are Korg Inc.'s trademarks, named here only to say
what this firmware plays.
