# DWGS-8000: firmware for the FM-1

By Conte Audio Lab. Copyright (c) 2026 Conte Audio Lab.

An eight-voice DWGS synthesizer after the Korg DW-8000, for the M-VAVE FM-1. It plays out of the box on a ROM of its
own (sixteen waves and the tables, designed for it) with eight banks of 64 programs of its own, or on the ROMs of the
player's own DW-8000, loaded from a web page over USB (`web/`): no Korg data ships with it. This directory is an
[fm1-base](https://github.com/charlesvestal/fm1-base) app: fm1-base supplies the platform (audio, panel, screen,
store, USB and Bluetooth MIDI, updates), and the code here is the instrument.

The engine was ported from Python reference models and reverse-engineering notes on the DW-8000's OS ROM and service
manual, kept in the author's research repository and not published: comments that name `eg.py`, `dwgs.py`,
`njm2069.py`, `rea.md` or `ui-reference.md` refer to them. The ROM addresses given are OS v13's.

**Status:** released, 1.2.0 (2026-12-18), and played on an FM-1. 1.0.0 was installed from another firmware (InfeKt-FM1)
and from M-VAVE's V15, and left for V15 again; the ROMs loaded from the page, the factory banks written from their tape dumps, the own banks installed
from the page, the editor following the panel both ways. Installing another firmware erases the loaded ROMs and the
programs written: load them again after coming back. All tests pass in the host simulator.

## What is exact and what is modelled

| Part | Source |
|---|---|
| Programs | DWGS-8000's own eight banks (`tools/banks/`, 64 programs each), all built in: A NIGHT SCORE (the horror and science-fiction film scores and the synthesizer records of the 1980s), B RAIN CITY (polysynth brass and pads of science-fiction scores, the Berlin school, Italo and synthwave), C SYNTH POP, D AMBIENT, E TRANCE, F DARKWAVE, G HOUSE and H STUDIO (A and B give way to the factory banks when the build has them). A program written there replaces it until GLO's RESTORE BANK brings the bank back; the page's Banks tab installs any of the eight into any bank. A newly installed firmware starts on A11 |
| Without the user's ROMs | DWGS-8000's own ROM: sixteen band-limited waves in the DWGS format (`tools/gen_waves.py`) and tables of its own design in the OS's formats (`tools/gen_tables.py`: equal temperament, envelope, MG, autobend and portamento times) |
| Waves | The user's four wave ROMs (or the own waves), played as the DWGS chip plays them: 50 kHz, 18-bit phase, the octave table from the frequency word's top bit, 8-bit samples, zero-order hold |
| Pitch, octaves, interval, detune, bend, master tune | The OS v13 routines (`0xED64`, `0xE063`) and tables (`0xF950`, `0xFF9C`, `0xFFA6`) |
| Envelopes | The OS's 7-stage machine and tables, tick for tick (`eg.py`; checked against it in `tests/test_engine.c`) |
| Velocity, aftertouch, keyboard tracking, cutoff sum | The OS's codes and formulas (`0xC9F1`, `0xDA50`, `0xE390`) |
| MG (rates, delay, the four waves) and the delay's modulation LFO | The OS's slot-16 code and tables (`0xDFBD`, `0xEF5E`, `0xEFA6`) |
| Delay feedback and level | The OS's TC9154AP attenuator words (`0xF011`, `0xF023`, table `0xFFAD`), decoded as 10 dB and 2 dB steps (inferred) |
| Voice assignment (POLY 1 rotation, POLY 2 lowest free voice, stealing), portamento, autobend, unison (detune, envelope restart) | The OS's pitch chain and tables (`0xDCAE`, `0xEE1D`, `0xD212`; `0xFF5C`, `0xFDE6`, `0xFE06`); autobend checked against the A83 recording |
| VCF and VCA | A model: NJM2069 4-pole OTA cascade with a saturating resonance loop (`njm2069.py`), the CV law from the service manual schematics |
| Vibrato depth (1.2 semitones for the MG CV's full swing, fitted to the factory recordings), the delay's time law (doubling per TIME step; FACTOR over the octave the manual's clock points give), the feedback loop's gain at 0 dB, the converters | Modelled or fitted, marked `MODEL` in `engine/dw_synth.c` |

The engine runs every voice at the DWGS clock (50 kHz) and resamples the mix once to the FM-1's 44.1 kHz. The
envelopes, MG and CVs update on the OS's tick (6.96 ms), as on the original.

## Controls

| Control | Does |
|---|---|
| Keys | Play (velocity from the keys' sensing); OCT- / OCT+ shift by octaves |
| PRESET | Program 11..88 in the current bank |
| SEL | The bank: eight of 64 programs, A..H (the own banks, with the factory banks in A and B when built with them). A tap, the next bank (H then A); held, PRESET chooses it. The program number is kept. Only the bank playing is in RAM: a change reads it from the flash |
| SELECT | Parameter, by the DW-8000's numbers (11..83) |
| ALGO | The selected parameter's value |
| K1 K2 K3 K4 | Cutoff, resonance, VCF EG intensity, delay level |
| HOME | The start screen from anywhere: the main page with CUTOFF selected, its PROGRAM / PARAMETER / VALUE readouts and a live view of the parameter's group |
| EDIT | The parameter grid, as the DW-8000's printed chart. Held half a second: COMPARE, the stored program against the edit (EDIT blinks while it plays the stored one) |
| ENV | Both envelopes; ENV again switches between the VCF and the VCA envelope |
| LFO, FX | Step through the MG and the delay parameters |
| SAVE | WRITE: press twice within 3 s to store the edit and its extras (below) in the current slot, from any page but GLOBAL, where it saves the settings |
| SEQ | The Euclidean sequencer's page (SEQ again closes it; PLAY starts and stops the sequencer from any page). Four tracks (A-D), each PULSES notes spread evenly over STEPS (1-32), turned by ROTATE, on a note of its own; each loops its own length. SELECT picks a track or the clock row; K1-K4 set the track's steps, pulses, rotation and note (ALGO: pulses), or on the clock row the tempo (shared with the arpeggiator, which then plays in time with it), division and gate. While it runs (the arpeggiator off) a key sets the pattern's key, C as written, the key's own octave left out, and does not sound; OCT- / OCT+ set the pattern's octave (up to 4 either way); the clock row shows them. SAVE keeps the pattern in the program. Follows MIDI clock, start and stop (`ui/seq.c`) |
| REC | Chord mode (`ui/chord.c`): one key, a whole chord. REC turns it on with its page (REC lit); REC on its page turns it off. Held, a key sets the KEY. K1-K4 (or SELECT and ALGO): KEY; SCALE (major, minor, dorian, phrygian, lydian, mixolydian, harmonic and melodic minor: each key plays its degree's chord, a key outside the scale the degree under it; PARALLEL MAJ / MIN: every key the same major or minor shape on its own root); CHORD (triad, seventh, ninth, eleventh, add 9, sixth, sus 2, sus 4, power, fourths); VOICING (close, first and second inversion, open, a bass an octave under, AUTO: the inversion nearest the last chord). MIDI notes too; with ARP on, the arpeggiator plays the chords. SAVE keeps them in the program |
| ARP | The arpeggiator: on, with its page (mode UP, DOWN, UP-DOWN, ORDER, RANDOM; range 1-4 octaves; tempo 40-240 BPM, or MIDI clock when it comes; division 1/4 to 1/32 with triplets; gate; latch). ARP again on its page turns it off; SAVE keeps them in the program. Keys and MIDI notes play it (`ui/arp.c`) |
| PLAY | Starts and stops the Euclidean sequencer (lit while it runs) |
| GLO | Global settings: master tune, MIDI channel, velocity curve, key assign (POLY 1, POLY 2, UNISON 1, UNISON 2), hold (ALGO up on, down off; a sustain pedal, CC 64, holds too), stereo (on by default: the dry sound in the middle, the delay's echoes spread, the right channel's tap modulated the other way and up to 10 ms later; off: the DW-8000's mono, the same on both sides), restore bank (ALGO chooses A..H, SAVE twice: the programs written to that bank erased, the build's bank back), Ableton Link and PRESET EXTRAS (below) |
| MIDI | As the DW-8000's MIDI implementation (service manual): notes (folded into 24..108), pitch bend, CC 1 (OSC MG) and CC 2 (VCF MG) at 5 bits, CC 7 volume, CC 64 hold, CC 65 portamento, aftertouch at 6 bits (poly pressure taken as the highest), bank select (CC 0, 0..7: A..H; kept for the program changes after it) and program change (0..63 in that bank, 64..127 the next: with no bank select, A and B as before; the DW-8000 folds 64..127 onto 0..63) |
| SysEx (USB) | The DW-8000's: device ID request, data save request (the edit buffer as 51 bytes), data load, parameter change, write request (to the current bank) with write completed/error; DWGS-8000's NAME (`F0 7D 44 47 06`, up to 15 characters, upper case: the edit buffer's name, kept by a data load and written with it) and load (`F0 7D 44 47 09`: answered with the longest render since the last ask, per mille of its block, the platform's load in % and the xruns); the extras' (below: `F0 7D 44 47 0A PP` asks for program PP's extras in the current bank (`7F`: the ones in use) and `F0 7D 44 47 0A 7F 01 ..` puts extras in use; `F0 7D 44 47 0B PP` writes the edit with the extras in use, as SAVE does, `0B PP 00` with none, `0B PP 01 ..` with the ones given (answered `0B PP 00` done, `01` failed)); `0C`, the edit buffer's name, answered as a NAME; and the ROM loader's (`ui/romload.h`, commands 01..05). Out, as the panel changes (`dw_app_tx`), so the page follows it: a parameter change for a value turned, a data dump when several change at once (COMPARE), a bank select and a program change when another program plays; never what the computer itself sent |
| Power-on | A beam of light crosses the LEDs left to right (`ui/beam.c`); the boot screen stays 1.5 s longer, the keys already playing |

## The presets' extras

Each program keeps the arpeggiator, the sequencer, the chords and the tempo beside its sound (`ui/extras.c`: 27 bytes a
program, after the sounds in the bank's own object). Choosing the program brings them back: the arpeggiator and the chords
on if they were, the sequencer's pattern waiting for PLAY, or taken over if the sequencer runs; nothing starts by itself.
The tempo counts unless Link or a MIDI clock leads. A program without extras plays with the player's own settings again,
as they were before a program's came; those are what SAVE on GLOBAL keeps. GLO's PRESET EXTRAS off leaves every program's
aside. The DW-8000's own write request (an editor's) writes the sound alone: the program's extras stay only while the
sound is the same.

**1.1.1's banks and settings** are read as they are. A bank is two objects, 32 programs in each, and each is stored in
1.1.1's format for as long as none of its programs has extras; so are the settings while PRESET EXTRAS is on. An object
with extras is not recognised by 1.1.1 or older: going back to one of them, the build's programs show in its place. Back
the banks up on the page first.

**The files.** `.calpreset` (a provisional name) is for all of Conte Audio Lab's synths: SysEx messages in a row, the first
with the synth's name, then each preset's sound as the synth itself sends it and a record with its extras
(`web/calpreset.mjs`). `.syx` has the sounds alone. The page reads both and refuses another synth's.

**On an FM-1** (2026-12-18): installed over 1.1.1, with four programs written by it, every program of the eight banks read back the
same; extras saved over SysEx and on ARP's page came back on changing programs and after a restart; a bank went through the
page to a `.calpreset` and back, the same. The flash is erased in windows of 1 ms (`FM1B_ERASE_SLICED`), so a SAVE is not
heard: no late block in saves with the sequencer running, with eight voices held and under the arpeggiator.

## Ableton Link

GLO's ABLETON LINK (ALGO up on, down off; SAVE keeps it) turns on the Wi-Fi (fm1-base's own stack: 2.4 GHz, WPA2) and
joins Link sessions on the network (fm1-base's `link/`). The arpeggiator and the sequencer then run on the session's
clock: `ui/link_clock.c` turns its timeline into MIDI clocks, 24 a beat, scheduled from the main loop ahead of time and
taken in the render a block and a half before each one's time (the block is heard a block later, so the notes centre on
the beat). The first clock lines up with the session's next bar; a session that starts plays the sequencer from the bar
line it starts on, where Live starts its clips (pressed mid-bar, the next one), one that stops stops it; a timeline that
jumps by more than a beat lines up again. While a session leads, MIDI clock in is ignored. The row says OFF, NO NETWORK
(none kept), SEARCHING, CONNECTING, FAILED, ON (no peers) or how many peers it follows, and the notes under the rows the
session's tempo or why the Wi-Fi failed; with peers, ARP's and SEQ's tempo say LINK.

The network is joined from the page's Link tab (`web/wifi.mjs`: fm1-base's Wi-Fi frames, `F0 7D 4C 57`, the ones
`tools/fm1_remote.py wifi` sends), once: fm1-base keeps up to four, the WPA2 key and not the password. The data area
has no two sectors left for an object of their own, so the record (336 bytes) is part of the settings
(`APP_WIFI_STORE`, `dw_settings_t.wifi`), written into the stored settings when it changes without storing the other
settings (SAVE does that); settings saved by 1.0.x load with no network kept and LINK off. On an FM-1 against Live at
120 BPM, the arpeggiator's notes on the USB recording landed within -9..0 ms of Link's sixteenths, as DCO-2's do;
after a power-off it joined the network kept and the session again on its own. The render's load (own frame 09,
`7D 44 47 09`: the longest block since the last ask, the platform's average, the xruns), eight voices: with LINK off,
43 % at the most held (A11, A25) and 46 % under program changes; on and joined, 44 to 47 %; following Live with the
arpeggiator and the sequencer on its clock, 44 to 46 %; 14 % idle; no xruns while playing. Turning the Wi-Fi on (at
power-on, or LINK on) costs one: the radio's start holds the sound for its first second.

## Layout

| Path | What |
|---|---|
| `engine/` | The voice engine (C99, no platform calls, no libm): `dw_core.c` (envelopes, CV laws, pitch, VCF), `dw_synth.c` (voices, MG, delay, resampler), `dw_params.c`, `dw_math.h`; the own ROM, generated: `dw_waves.c`, `dw_tables.c` |
| `ui/` | The instrument (`dw_app.c`: banks, WRITE, COMPARE, controls, the queue to the audio thread) the screens (`ui.c`, drawn band by band by `gfx.c`), the boot screen (`splash.c`: the logotype drawn from straight-line vectors over the sixteen DWGS waves), the power-on beam (`beam.c`), the arpeggiator (`arp.c`), the Euclidean sequencer (`seq.c`), chord mode (`chord.c`), the programs' extras (`extras.c`), the ROM loader (`romload.c`: the player's ROMs into the flash) and Ableton Link's clock (`link_clock.c`) |
| `app.c`, `app.h`, `fm1.toml`, `words.tsv` | The fm1-base app around them |
| `host/` | Host tools: the simulator (`sim.c`) and a renderer (`render.c`) |
| `tests/` | Engine tests (`test_engine.c`, `test_beam.c`, `test_arp.c`, `test_seq.c`, `test_chord.c`, `test_extras.c`, `test_link.c`), the page's Wi-Fi frames (`wifi.mjs`) and its Link tab against a stand-in FM-1 (`linktab.mjs`), the extras from the panel and over SysEx, 1.1.1's banks and settings and the files (`extras.mjs`), the simulator scripts (`basic.txt`, `sysex.txt`, `arp.txt`, `seq.txt`, `chord.txt`, `tell.txt`, `romload.txt`, `presets.txt`, `banks.txt`; `romload_real.txt` with the player's ROMs), the FM-1's freestanding compile (`check_device.sh`: no libm, only felucca-bsp's memset/memcpy/memcmp), a syntax check of `app.c` against fm1-base's headers |
| `tools/gen_waves.py`, `tools/gen_tables.py` | Write the own ROM's waves and tables as C (`engine/dw_waves.c`, `engine/dw_tables.c`) |
| `tools/banks/`, `tools/preset_kit.py` | The own banks, `bank_a.py`..`bank_h.py`: each program as the init program with its changes (the shorthand in `preset_kit.py`), and what the sound is after |
| `tools/gen_presets.py` | Checks the banks and writes them as C (`engine/dw_presets.c`) and as JSON for the page (`web/banks/`): `cd tools && python3 gen_presets.py ../engine/dw_presets.c ../web/banks` |
| `tools/gen_data.py` | Writes the ROM and factory-bank data as C from the user's own files, into `build/gen/` |
| `tools/tape_bank.py` | Decodes a DW-8000 tape dump (WAV) into its 64 programs, as JSON (`web/tape.mjs` is its port) |
| `tools/logo_svg.py` | Draws `web/logo.svg` from the splash's polygons |
| `web/` | The player's page over Web MIDI (published as the site): the editor, the ROM loader (its frames in `romsysex.mjs`, shared with the tests), presets, banks and tape dumps in and out (`calpreset.mjs`, `tape.mjs`), the own banks to install (`banks/`), the Wi-Fi network for Ableton Link (`wifi.mjs`) |

Korg data (wave ROMs, OS tables, factory programs) never enters the repository. The firmware plays the ROMs the
player loads into the flash (`ui/romload.c`: the OS ROM and the four wave ROMs, 148 KiB at 0x97000, checked by CRC-32
and by the OS ROM's tables), and without them it plays its own (`engine/dw_waves.c`, `engine/dw_tables.c`); the page can remove them again. For
development, `tools/gen_data.py` can
also build a developer's own ROMs and factory banks in (`build/gen/dw_data_gen.c`, which git ignores); a loaded ROM
takes precedence.

## Host simulator

`DW8000_DATA` names a folder of the developer's own files: `roms/raw/` (the OS ROM `Korg-DW8000-V0713.bin` and
the four wave ROMs as `HN613256P-T70.bin`, `-T71`, `-CB4`, `-CB5`), and optionally `factory-bank/` (`bank-A.json`,
`bank-B.json` from `tools/tape_bank.py`, and the tapes in `factory-bank/tape/`). Leave it unset for none.

```sh
export DW8000_DATA=/path/to/your/dw8000-files     # optional
./run_tests.sh                     # builds build/sim, build/render, build/test_engine and runs the tests
./build/sim tests/basic.txt OUT    # a script: keys, encoders, buttons, MIDI, SysEx, screenshots, WAVs (see host/sim.c)
./build/render 0 15 48,52,55 4 3 OUT.wav   # bank A program 15, a chord held 3 s of 4
./build/sim tests/demo.txt OUT       # with the factory bank: six programs played, every screen captured
./build/sim tests/demo-perf.txt OUT  # with the factory bank: autobend, portamento, unison 1 and 2
```

## Build for the FM-1

In the repository, fm1-base is the submodule `base/` (with felucca-bsp in `base/bsp/`), and `../build.sh` runs its
`tools/build.py` on this directory. The build runs the JieLi toolchain in a container (on macOS, Docker), which
mounts the repository: keep the checkout where Docker can read it (on macOS, not under `~/Documents`).
`base/tools/setup_toolchain.sh --only jieli,ac79-sdk,python` fetches the pinned JieLi toolchain, the SDK's three
files and its Python.

```sh
./build.sh                                  # app/build/dwgs8000.fwsc, identity FM-1_266800
./build.sh --release 1.0.1                  # app/build/dwgs8000-1.0.1.fwsc, identity FM-1_2668010001
base/.venv/bin/python base/tools/fm1_install.py app/build/dwgs8000.fwsc
```

The build's image is 503 KB with Ableton Link and the Wi-Fi (1.0.1's was 329 KB), 128 KiB of it the own waves and
34 KiB the eight banks: 4 KiB of the 32 KiB of RAM code, 77 KiB of the 96 KiB of RAM (70 KiB without Link), and 116
KiB of the 336 KiB pool (the delay line and the voices). Bluetooth MIDI is fm1-base's own stack
(`ble_stack = "own"`), so no whole AC79 SDK checkout is needed.

The render runs on both cores (`cpu2 = true`): the second renders the odd voices. Measured on the FM-1 at 360 MHz,
eight voices of A25 under the sequencer take at most 41 % of the block's time (A11 with STEREO on, 43 %) (one core: 103 %, with voices shed and
blocks lost); the filter is about 400 cycles a voice a sample. A unit whose second core misreads falls back to one core
(`cpu2_fallback = true`), where eight voices exceed the budget and the oldest is shed.

A public build must not carry Korg data: build it in a tree without `build/gen/dw_data_gen.c` (written only by
`build_host.sh` with `DW8000_DATA` set); the build then plays only loaded ROMs. The identity is `FM-1_2668` ("CONT" on a phone's keys) plus the version: ten digits at most after `FM-1_`, the longest
the Firmware Hub reads (1.0.0's `FM-1_26683010000` was one too many).

## Open items

- The delay's time law needs the µPD65010's behaviour or a recording with known settings; the vibrato depth needs
  the clock circuit's CV-to-frequency curve.
- Calibrate the VCF against the factory recordings.
- SysEx over the TRS MIDI input: fm1-base hands the app SysEx from USB only.
