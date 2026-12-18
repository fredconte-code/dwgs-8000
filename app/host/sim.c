/* Copyright (c) 2026 Conte Audio Lab */
/* The host simulator: the whole instrument (engine, app, screens) on this machine, driven by a script.
 *
 *   sim SCRIPT OUT_DIR
 *
 * Script lines (# comments):
 *   wait MS               run MS milliseconds: audio in 256-frame blocks, a screen frame every 16 ms
 *   key K VEL             key K (0 = F3 .. 26 = G5) down with VEL, or up with VEL 0
 *   turn ENC N            SELECT ALGO PRESET K1 K2 K3 K4, N detents (negative: back)
 *   press BTN             FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+
 *   hold BTN MS           a button held MS milliseconds
 *   down BTN | up BTN     a button pressed, and let go (between them, other commands)
 *   midi S D1 D2          a MIDI message (hex bytes)
 *   link STATE PEERS      Ableton Link as app.c would find it (DW_LINK_*: its state, peers; 120 BPM)
 *   shot FILE.png [SCALE] the screen
 *   splash FILE.png [SCALE]  the boot screen
 *   wav FILE.wav          start recording the output; wavstop ends it
 *   reboot                start again with what the store and the flash hold
 *   install               the same, as a new firmware build (as after an install)
 *   sysexfile FILE.syx    every SysEx frame in the file, in order (the ROM loader's, the DW-8000's)
 *   log FILE              from here on, every message for the computer (the replies, what the panel tells) into the file
 *   objload OBJ FILE      a store object (STORE_*) with the file's bytes; objsave OBJ FILE: its bytes into one
 *   flashpoke OFF HEX     a byte of the ROM loader's flash region set (a torn or damaged ROM)
 *   expectname TEXT       the program's name (the edit buffer's)
 *   expect WHAT N         program (11..88), bank (0..7: A..H), param (panel number), value, page, edited, comparing,
 *                         voices (sounding), peak_db_min (since the last wav), store_writes, rl_code (the ROM
 *                         loader's last answer), rom_flash (1: playing the ROM in the flash), rom_korg,
 *                         rom_same_as_build (the flash's ROM and the build's data the same), arp_on, arp_note
 *                         (the note the arpeggiator plays, -1 none), arp_ext (following a clock), seq_on,
 *                         extras (the program's: 0 none, 1 others than those in use, 2 those), bpm, latch,
 *                         seq_pulses (the first track's; the three, the audio thread's),
 *                         seq_steps (steps played since it started), seq_key (0..11), seq_octave, chord_on,
 *                         chord_key (0 C .. 11 B), chord_type (the audio thread's), mono (STEREO off, as the audio
 *                         thread has it), link (GLOBAL's ABLETON LINK), bank_own (the programs of the bank, as loaded, that are its own
 *                         bank's, dw_presets.c),
 *                         tx_params, tx_dumps, tx_programs (what dw_app_tx told the computer, counted since the start),
 *                         tx_param, tx_value (the last parameter change's offset and value), tx_program (the last
 *                         program told, bank x 64 + program, from its bank select and program change)
 */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dw_app.h"
#include "dw_data.h"
#include "dw_presets.h"
#include "hostio.h"
#include "romload.h"
#include "splash.h"
#include "gfx.h"
#include "ui.h"

#define BLOCK 256
#define FRAME_MS 16

static dw_synth_t synth;
static dw_app_t app;
static int16_t delay_line[DW_DELAY_MAX];
static uint16_t fb[GFX_H * 240];
static const dw_rom_t *rom;

/* ------------------------------------------------------------------ the ROM loader's flash --- */
static uint8_t flash[RL_SIZE];             /* NOR: erased to FF, a write ANDs (plat_data_write's rule) */
static rl_t loader;
static dw_rom_t flash_rom;
static int rl_code = -1;

static const uint8_t *fl_read(uint32_t off) { return off < RL_SIZE ? flash + off : 0; }
static int fl_erase(uint32_t off)
{
    if (off % RL_SECTOR || off >= RL_SIZE)
        return -1;
    memset(flash + off, 0xFF, RL_SECTOR);
    return 0;
}
static int fl_write(uint32_t off, const void *src, uint32_t n)
{
    uint32_t i;
    if (off > RL_SIZE || n > RL_SIZE - off)
        return -1;
    for (i = 0; i < n; i++)
        flash[off + i] &= ((const uint8_t *)src)[i];
    return 0;
}
static const rl_flash_t FLASH = {fl_read, fl_erase, fl_write};

/* the ROM to play: the flash's (the player's, loaded over SysEx), else the build's, else DWGS-8000's own */
static void choose_rom(void)
{
    rom = rl_rom(&FLASH, &flash_rom) ? &flash_rom : dw_rom_builtin();
    if (!rom)
        rom = &DW_OWN_ROM;
}

/* ------------------------------------------------------------------ store --- */
static struct {
    uint8_t data[4096];
    int len;
} store_obj[NSTORE];
static int store_writes;
static uint8_t sysex_reply[DW_SYSEX_MAX];
static int sysex_reply_len;
static FILE *sent;                         /* the messages for the computer ("log") */

static void log_message(const uint8_t *m, int n)
{
    if (sent && n > 0)
        fwrite(m, 1, (size_t)n, sent);
}

static int store_load(int obj, void *dst, uint32_t max)
{
    if (obj < 0 || obj >= NSTORE || store_obj[obj].len <= 0 || (uint32_t)store_obj[obj].len > max)
        return -1;
    memcpy(dst, store_obj[obj].data, (size_t)store_obj[obj].len);
    return store_obj[obj].len;
}

static int store_save(int obj, const void *src, uint32_t len)
{
    if (obj < 0 || obj >= NSTORE || len > 3840u)
        return -1;
    memcpy(store_obj[obj].data, src, len);
    store_obj[obj].len = (int)len;
    store_writes++;
    return 0;
}

static const dw_store_t STORE = {store_load, store_save};

/* ------------------------------------------------------------------ running --- */
static uint32_t now_ms, next_frame;
static double audio_ms;
static float *rec;
static uint32_t rec_n, rec_cap;
static int recording;
static float rec_peak;
static char out_dir[512], wav_path[700];

static void frame(void)
{
    int y;
    ui_prepare(&app);
    for (y = 0; y < GFX_H; y += 40)
        ui_draw(&app, fb + y * 240, y, 40);
    app.dirty = 0;
}

/* what the app tells the computer (dw_app_tx), as app.c sends it from the main loop */
static int tx_params, tx_dumps, tx_programs, tx_param = -1, tx_value = -1, tx_program = -1, tx_bank;
static void tell_computer(void)
{
    uint8_t m[DW_SYSEX_DUMP];
    int r;
    while ((r = dw_app_tx(&app, m)) > 0) {
        log_message(m, r);
        if (r == 8 && m[4] == 0x41) {
            tx_params++;
            tx_param = m[5];
            tx_value = m[6];
        } else if (r == (int)DW_SYSEX_DUMP && m[4] == 0x40) {
            tx_dumps++;
        } else if (r == 2 && (m[0] & 0xF0) == 0xC0) {
            tx_programs++;
            tx_program = tx_bank * 64 + m[1];       /* (as bank x 64 + program) */
        } else if (r == 3 && (m[0] & 0xF0) == 0xB0 && m[1] == 0) {
            tx_bank = m[2];
        }
    }
}

static void run_ms(uint32_t ms)
{
    uint32_t end = now_ms + ms;
    static float buf[BLOCK];
    while (now_ms < end) {
        dw_app_audio(&app, buf, 0, BLOCK);
        if (recording) {
            uint32_t i;
            if (rec_n + BLOCK > rec_cap) {
                rec_cap = rec_cap ? rec_cap * 2 : 1u << 20;
                rec = realloc(rec, rec_cap * sizeof *rec);
            }
            for (i = 0; i < BLOCK; i++) {
                rec[rec_n++] = buf[i];
                if (fabsf(buf[i]) > rec_peak)
                    rec_peak = fabsf(buf[i]);
            }
        }
        audio_ms += BLOCK * 1000.0 / DW_OUT_RATE;
        now_ms = (uint32_t)audio_ms;
        dw_app_time(&app, now_ms);
        if (now_ms >= next_frame) {
            next_frame = now_ms + FRAME_MS;
            frame();
            tell_computer();
        }
    }
}

static uint32_t sim_build = 1;          /* the firmware's build: "install" makes a new one */

static void boot(void)
{
    dw_synth_init(&synth, rom, delay_line);
    dw_app_init(&app, &synth, &STORE, sim_build);
    dw_app_time(&app, now_ms);
    frame();
}

static int lookup(const char *s, const char *const *names, int n)
{
    int i;
    for (i = 0; i < n; i++)
        if (!strcmp(s, names[i]))
            return i;
    return -1;
}

static const char *const BTN_NAMES[NBTN] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                            "PLAY", "REC", "OCT-", "OCT+"};
static const char *const ENC_NAMES[NENC] = {"SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"};

static int expect(const char *what, int want, int line)
{
    int got;
    if (!strcmp(what, "program"))
        got = dw_program_number(app.prog);
    else if (!strcmp(what, "bank"))
        got = app.bank_sel;
    else if (!strcmp(what, "param"))
        got = DW_PARAM[app.param].panel;
    else if (!strcmp(what, "value"))
        got = dw_app_value(&app, app.param);
    else if (!strcmp(what, "page"))
        got = app.page;
    else if (!strcmp(what, "edited"))
        got = app.edited;
    else if (!strcmp(what, "comparing"))
        got = app.comparing;
    else if (!strcmp(what, "voices"))
        got = dw_synth_voices_on(&synth);
    else if (!strcmp(what, "arp_on"))
        got = app.arp_on;
    else if (!strcmp(what, "arp_note"))
        got = app.arp.sounding;
    else if (!strcmp(what, "arp_ext"))
        got = app.arp.ext;
    else if (!strcmp(what, "seq_on"))
        got = app.seq_on;
    else if (!strcmp(what, "extras"))
        got = dw_app_extras(&app);
    else if (!strcmp(what, "bpm"))
        got = app.arp.cfg.bpm;
    else if (!strcmp(what, "latch"))
        got = app.arp.cfg.latch;
    else if (!strcmp(what, "seq_pulses"))
        got = app.seq.cfg.t[0].pulses;
    else if (!strcmp(what, "seq_key"))
        got = app.seq.key;
    else if (!strcmp(what, "seq_octave"))
        got = app.seq.octave;
    else if (!strcmp(what, "tx_params"))
        got = tx_params;
    else if (!strcmp(what, "tx_param"))
        got = tx_param;
    else if (!strcmp(what, "tx_value"))
        got = tx_value;
    else if (!strcmp(what, "tx_dumps"))
        got = tx_dumps;
    else if (!strcmp(what, "tx_programs"))
        got = tx_programs;
    else if (!strcmp(what, "tx_program"))
        got = tx_program;
    else if (!strcmp(what, "chord_on"))
        got = app.chord.on;
    else if (!strcmp(what, "chord_key"))
        got = app.chord.cfg.key;
    else if (!strcmp(what, "chord_type"))
        got = app.chord.cfg.type;
    else if (!strcmp(what, "link"))
        got = app.set.link;
    else if (!strcmp(what, "mono"))
        got = app.mono_audio;
    else if (!strcmp(what, "bank_own")) {
        int i;
        for (i = got = 0; i < DW_PROGRAMS; i++)
            got += app.bank_loaded >= 0 && !memcmp(&app.bank[i], &DW_OWN_BANKS[app.bank_loaded][i], sizeof app.bank[i]);
    }
    else if (!strcmp(what, "seq_steps"))
        got = (int)app.seq.count;
    else if (!strcmp(what, "store_writes"))
        got = store_writes;
    else if (!strcmp(what, "reply_len"))           /* the last SysEx reply: its length, then byte K as reply_K */
        got = sysex_reply_len;
    else if (!strncmp(what, "reply_", 6) && atoi(what + 6) < sysex_reply_len)
        got = sysex_reply[atoi(what + 6)];
    else if (!strcmp(what, "rl_code"))
        got = rl_code;
    else if (!strcmp(what, "rom_flash"))
        got = rom == &flash_rom;
    else if (!strcmp(what, "rom_korg"))
        got = rom->korg;
    else if (!strcmp(what, "rom_same_as_build"))   /* the flash's ROM gives the engine what the build's data does */
        got = dw_rom_builtin() && !memcmp(dw_rom_builtin()->waves, rom->waves, RL_WAVES_LEN) &&
              !memcmp(dw_rom_builtin()->pitch, rom->pitch, offsetof(dw_rom_t, korg) - offsetof(dw_rom_t, pitch));
    else if (!strcmp(what, "peak_db_min")) {
        got = rec_peak > 0.0f ? (int)floorf(20.0f * log10f(rec_peak)) : -999;
        if (got >= want)
            return 0;
        fprintf(stderr, "line %d: peak %d dB, want at least %d\n", line, got, want);
        return 1;
    } else {
        fprintf(stderr, "line %d: expect what? %s\n", line, what);
        return 1;
    }
    if (got == want)
        return 0;
    fprintf(stderr, "line %d: expect %s %d, got %d\n", line, what, want, got);
    return 1;
}

static void path_in(char *dst, size_t n, const char *name) { snprintf(dst, n, "%s/%s", out_dir, name); }

/* a frame as the FM-1 gets it: the ROM loader's first, else the DW-8000's */
static void sysex_frame(const uint8_t *p, uint32_t n)
{
    uint8_t out[RL_REPLY];
    int ev, r = rl_sysex(&loader, p, n, out, &ev);
    if (r < 0) {
        sysex_reply_len = dw_app_sysex(&app, p, n, sysex_reply);
        log_message(sysex_reply, sysex_reply_len);
        return;
    }
    rl_code = out[4];
    if (ev == RL_EV_LOADED || ev == RL_EV_REMOVED) {
        choose_rom();
        boot();
    }
}

static int sysex_file(const char *path, int line)
{
    static uint8_t buf[RL_SIZE * 2];
    FILE *f = fopen(path, "rb");
    size_t n, i, start = 0;
    int in = 0;
    if (!f) {
        fprintf(stderr, "line %d: cannot read %s\n", line, path);
        return 1;
    }
    n = fread(buf, 1, sizeof buf, f);
    fclose(f);
    for (i = 0; i < n; i++) {
        if (buf[i] == 0xF0) {
            in = 1;
            start = i + 1;
        } else if (buf[i] == 0xF7 && in) {
            sysex_frame(buf + start, (uint32_t)(i - start));
            in = 0;
        }
    }
    return 0;
}

/* a store object's bytes from a file (in OUT_DIR), or into one; 0 done */
static int object_file(int obj, const char *name, int save)
{
    char path[700];
    FILE *f;
    size_t n;
    if (obj < 0 || obj >= NSTORE)
        return 1;
    snprintf(path, sizeof path, "%s/%s", out_dir, name);
    if (!(f = fopen(path, save ? "wb" : "rb")))
        return 1;
    n = save ? fwrite(store_obj[obj].data, 1, (size_t)store_obj[obj].len, f) : fread(store_obj[obj].data, 1, 3840, f);
    if (!save)
        store_obj[obj].len = (int)n;
    fclose(f);
    return 0;
}

int main(int argc, char **argv)
{
    FILE *f;
    char line[256];
    int ln = 0, fails = 0;
    if (argc != 3) {
        fprintf(stderr, "usage: sim SCRIPT OUT_DIR\n");
        return 2;
    }
    snprintf(out_dir, sizeof out_dir, "%s", argv[2]);
    memset(flash, 0xFF, sizeof flash);
    rl_init(&loader, &FLASH);
    choose_rom();
    f = fopen(argv[1], "r");
    if (!f) {
        perror(argv[1]);
        return 2;
    }
    boot();
    while (fgets(line, sizeof line, f)) {
        char cmd[32] = "", a[128] = "", b[64] = "", c[64] = "", path[700];
        ln++;
        if (sscanf(line, "%31s %127s %63s %63s", cmd, a, b, c) < 1 || cmd[0] == '#')
            continue;
        if (!strcmp(cmd, "wait")) {
            run_ms((uint32_t)atoi(a));
        } else if (!strcmp(cmd, "key")) {
            dw_app_key(&app, atoi(a), atoi(b) > 0, atoi(b));
        } else if (!strcmp(cmd, "turn")) {
            int e = lookup(a, ENC_NAMES, NENC);
            if (e < 0) {
                fprintf(stderr, "line %d: no encoder %s\n", ln, a);
                fails++;
            } else {
                dw_app_enc(&app, e, atoi(b));
            }
        } else if (!strcmp(cmd, "press")) {
            int k = lookup(a, BTN_NAMES, NBTN);
            if (k < 0) {
                fprintf(stderr, "line %d: no button %s\n", ln, a);
                fails++;
            } else {
                dw_app_button(&app, k, 1);
                dw_app_button(&app, k, 0);
            }
        } else if (!strcmp(cmd, "down") || !strcmp(cmd, "up")) {
            int k = lookup(a, BTN_NAMES, NBTN);
            if (k < 0) {
                fprintf(stderr, "line %d: no button %s\n", ln, a);
                fails++;
            } else {
                dw_app_button(&app, k, cmd[0] == 'd');
            }
        } else if (!strcmp(cmd, "hold")) {      /* hold BTN MS: down, MS milliseconds, up */
            int k = lookup(a, BTN_NAMES, NBTN);
            if (k < 0) {
                fprintf(stderr, "line %d: no button %s\n", ln, a);
                fails++;
            } else {
                dw_app_button(&app, k, 1);
                run_ms((uint32_t)atoi(b));
                dw_app_button(&app, k, 0);
            }
        } else if (!strcmp(cmd, "midi")) {
            dw_app_midi(&app, (uint8_t)strtol(a, 0, 16), (uint8_t)strtol(b, 0, 16), (uint8_t)strtol(c, 0, 16));
        } else if (!strcmp(cmd, "link")) {       /* link STATE PEERS: Link as app.c would find it (DW_LINK_*) */
            app.link_state = atoi(a);
            app.link_peers = atoi(b);
            app.link_bpm10 = 1200;
            snprintf(app.link_why, sizeof app.link_why, "wrong password?");
            app.dirty = 1;
        } else if (!strcmp(cmd, "sysex")) {      /* the bytes between F0 and F7, as one hex string */
            uint8_t frame[64];
            uint32_t k = 0;
            while (a[2 * k] && a[2 * k + 1] && k < sizeof frame) {
                char hx[3] = {a[2 * k], a[2 * k + 1], 0};
                frame[k++] = (uint8_t)strtol(hx, 0, 16);
            }
            sysex_frame(frame, k);
        } else if (!strcmp(cmd, "shot")) {
            frame();
            path_in(path, sizeof path, a);
            if (png_write_rgb565(path, fb, 240, GFX_H, b[0] ? atoi(b) : 1)) {
                fprintf(stderr, "line %d: cannot write %s\n", ln, path);
                fails++;
            }
        } else if (!strcmp(cmd, "splash")) {
            int y;
            for (y = 0; y < GFX_H; y += 40)
                splash_draw(rom, fb + y * 240, y, 40);
            app.dirty = 1;                           /* the next frame draws the screens again */
            path_in(path, sizeof path, a);
            if (png_write_rgb565(path, fb, 240, GFX_H, b[0] ? atoi(b) : 1)) {
                fprintf(stderr, "line %d: cannot write %s\n", ln, path);
                fails++;
            }
        } else if (!strcmp(cmd, "wav")) {
            path_in(wav_path, sizeof wav_path, a);
            recording = 1;
            rec_n = 0;
            rec_peak = 0.0f;
        } else if (!strcmp(cmd, "wavstop")) {
            recording = 0;
            if (!wav_path[0] || wav_write(wav_path, rec, rec_n, DW_OUT_RATE)) {
                fprintf(stderr, "line %d: no WAV written\n", ln);
                fails++;
            }
        } else if (!strcmp(cmd, "reboot") || !strcmp(cmd, "install")) {
            sim_build += cmd[0] == 'i';
            choose_rom();
            boot();
        } else if (!strcmp(cmd, "sysexfile")) {
            fails += sysex_file(a, ln);
        } else if (!strcmp(cmd, "log")) {
            path_in(path, sizeof path, a);
            if (sent)
                fclose(sent);
            sent = fopen(path, "wb");
        } else if (!strcmp(cmd, "objload") || !strcmp(cmd, "objsave")) {
            if (object_file(atoi(a), b, cmd[3] == 's')) {
                fprintf(stderr, "line %d: %s %s %s\n", ln, cmd, a, b);
                fails++;
            }
        } else if (!strcmp(cmd, "flashpoke")) {
            uint32_t off = (uint32_t)strtoul(a, 0, 0);
            if (off < RL_SIZE)
                flash[off] = (uint8_t)strtol(b, 0, 16);
        } else if (!strcmp(cmd, "expectname")) {     /* the program's name as it plays, the rest of the line */
            char *want = line + strlen("expectname"), *end;
            while (*want == ' ')
                want++;
            end = want + strlen(want);
            while (end > want && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' '))
                *--end = 0;
            if (strcmp(app.edit.name, want)) {
                fprintf(stderr, "line %d: expectname %s, got %s\n", ln, want, app.edit.name);
                fails++;
            }
        } else if (!strcmp(cmd, "expect")) {
            fails += expect(a, atoi(b), ln);
        } else {
            fprintf(stderr, "line %d: unknown command %s\n", ln, cmd);
            fails++;
        }
    }
    fclose(f);
    if (sent)
        fclose(sent);
    printf("%s: %d line(s), %d failure(s)\n", argv[1], ln, fails);
    return fails ? 1 : 0;
}
