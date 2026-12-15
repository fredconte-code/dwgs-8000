/* Copyright (c) 2026 Conte Audio Lab */
/* DWGS-8000 for the FM-1: fm1-base's contract (app.h) around the instrument (ui/dw_app.c), the engine
 * (engine/dw_synth.c) and the screens (ui/ui.c). Part of fm1-base's unity build, after the platform: plat.h, gfx.c
 * (cv_px, cv_begin, cv_blit), announce.c and lib/touch.h are in scope. The engine and the screens are separate
 * units (fm1.toml o2).
 *
 * Threads: app_render runs in the audio interrupt. It takes MIDI in itself (performance messages straight to the
 * engine) and the UI's commands through dw_app's queue; everything else is the main loop's.
 *
 * GLOBAL's ABLETON LINK turns the Wi-Fi on (MODE AUTO: the networks kept, a new one given over USB) and joins Ableton
 * Link. With a peer in the session the main loop schedules the session's clock (ui/link_clock.c), and the render gives
 * it to the arpeggiator and the sequencer as MIDI clock, dropping MIDI's own meanwhile; the session's start and stop
 * play and stop the sequencer, as MIDI's do. The networks kept are part of the settings (APP_WIFI_STORE). */
#include "beam.h"
#include "dw_app.h"
#include "dw_data.h"
#include "link_clock.h"
#include "romload.h"
#include "splash.h"
#include "ui.h"

static dw_synth_t synth;
static dw_app_t dw;
static int16_t delay_line[DW_DELAY_MAX] PLAT_POOL;
static float render_buf[APP_BLOCK], render_right[APP_BLOCK];
static int no_rom;                       /* no ROM to play: one loading (ui/romload.c) */
static volatile int32_t midi_program = -1;   /* a program change from MIDI in, for the main loop */
static volatile int32_t midi_bank = -1;      /* and a bank select (CC 0) */
static uint32_t beam_t0;                 /* the power-on beam's start (plat_ms) */
static uint32_t splash_until;            /* the boot screen stays up until then (plat_ms); 0 once it is gone */
static int beam_on;
typedef char beam_fits_the_panel[(BEAM_NB == NB && BEAM_NKEYS == NKEYS) ? 1 : -1];

#define BAND_ROWS 40                     /* the screen in six strips through gfx.c's canvas */
#define SPLASH_HOLD_MS 1500u             /* the boot screen kept this much longer at power-on (it plays meanwhile) */
#define FULL_SCALE 8388607.0f            /* the render's 24 bits */

/* ------------------------------------------------------------------ the player's ROMs --- */
/* the ROM loader's 148 KiB at the data area's start, below the store's objects (APP_STORE_MAP, from 0xBC000) */
#define RL_BASE 0x97000u
typedef char rl_fits_the_data_area[(RL_BASE >= PLAT_DATA_LO && RL_BASE + RL_SIZE <= 0xBC000u) ? 1 : -1];
static const uint8_t *rom_fl_read(uint32_t off) { return plat_data(RL_BASE + off); }
static int rom_fl_erase(uint32_t off) { return plat_data_erase(RL_BASE + off); }
static int rom_fl_write(uint32_t off, const void *src, uint32_t n) { return plat_data_write(RL_BASE + off, src, n); }
static const rl_flash_t FLASH = {rom_fl_read, rom_fl_erase, rom_fl_write};
static rl_t loader;
static dw_rom_t flash_rom;
static const dw_rom_t *rom_found;
static int rom_looked;
static uint32_t load_shown = ~0u;        /* the loading screen's last offset drawn */

/* the ROM to play: the player's in the flash, else the build's data (a developer's build), else none */
static const dw_rom_t *find_rom(void)
{
    if (!rom_looked) {
        rom_found = rl_rom(&FLASH, &flash_rom) ? &flash_rom : dw_rom_builtin();
        if (!rom_found)                      /* no ROMs of the player's own: DWGS-8000's (engine/dw_tables.c) */
            rom_found = &DW_OWN_ROM;
        rom_looked = 1;
    }
    return rom_found;
}

/* ------------------------------------------------------------------ store --- */
/* the instrument's objects (STORE_*) as the platform's (OBJ_*): A, B and the settings first, C .. H after BLE's */
static uint32_t store_obj(int obj)
{
    return obj < STORE_BANK_C0 ? OBJ_BANK_A0 + (uint32_t)obj : OBJ_BANK_C0 + (uint32_t)(obj - STORE_BANK_C0);
}
typedef char store_objs_match[(STORE_SETTINGS == OBJ_SETTINGS && OBJ_BANK_C0 + (NSTORE - STORE_BANK_C0) == OBJ_NOBJ)
                              ? 1 : -1];
static int store_load(int obj, void *dst, uint32_t max) { return plat_store_load(store_obj(obj), dst, max); }
static int store_save(int obj, const void *src, uint32_t len) { return plat_store_save(store_obj(obj), src, len); }
static const dw_store_t STORE = {store_load, store_save};

/* ------------------------------------------------------------------ Ableton Link --- */
static dwl_clock_t link_clock;
static uint8_t wifi_dirty;               /* the platform changed the networks kept: to the store from the main loop */
typedef char wifi_record_fits[(DW_WIFI_STORE == PLAT_WIFI_STORE_SIZE) ? 1 : -1];

uint8_t *app_wifi_store(void) { return (uint8_t *)dw.set.wifi; }   /* (loaded with the settings, in app_init) */
void app_wifi_store_dirty(void) { wifi_dirty = 1; }

#if FM1B_LINK
static const dwl_timeline_t LINK_TIMELINE = {plat_link_now, plat_link_beat_at, plat_link_time_at, plat_link_phase,
                                             plat_link_t24, plat_link_playing, plat_link_play_beat};
/* a clock taken this much before its time: the block it lands in is heard a block later, so a block and a half
 * centres it on the beat (as DCO-2's, measured on an FM-1 against Live: within -6..+4 ms of Link's sixteenths) */
#define LINK_LEAD_US (3u * APP_BLOCK * 1000000u / (2u * 44100u))
static int link_set = -1;                /* GLOBAL's LINK as last given to the platform */

static int link_state(int on, int peers)   /* DW_LINK_*, from the Wi-Fi's state */
{
    char ssid[33];
    switch (on ? plat_wifi_state() : WIFI_OFF) {
    case WIFI_OFF: return DW_LINK_OFF;
    case WIFI_CONNECTED: return peers ? DW_LINK_FOLLOW : DW_LINK_ALONE;
    case WIFI_FAILED: return DW_LINK_FAILED;
    case WIFI_ON: return plat_wifi_saved(0, ssid) ? DW_LINK_SEARCHING : DW_LINK_NO_NET;
    default: return DW_LINK_CONNECTING;           /* (starting, joining, asking for an address) */
    }
}

static void link_frame(void)             /* main loop */
{
    int on = dw.set.link, peers, state, bpm10;
    int32_t mpb;
    if (on != link_set) {
        link_set = on;
        plat_wifi_on(on);
        plat_link_enable(on);
    }
    if (wifi_dirty) {
        wifi_dirty = 0;
        dw_app_save_wifi(&dw);
    }
    peers = on && plat_link_on() ? (int)plat_link_peers() : 0;
    dwl_schedule(&link_clock, &LINK_TIMELINE, peers > 0);
    state = link_state(on, peers);
    mpb = on ? plat_link_mpb() : 0;
    bpm10 = mpb > 0 ? (int)(600000000 / mpb) : 0;
    if (state == DW_LINK_FAILED) {                 /* (the reason, cut to the field) */
        const char *why = plat_wifi_why();
        uint32_t i;
        for (i = 0; i + 1u < sizeof dw.link_why && why[i]; i++)
            dw.link_why[i] = why[i];
        dw.link_why[i] = 0;
    }
    if (state != dw.link_state || peers != dw.link_peers || bpm10 != dw.link_bpm10) {
        dw.link_state = state;
        dw.link_peers = peers;
        dw.link_bpm10 = bpm10;
        dw.dirty = 1;
    }
}

static void link_in(void)                /* audio interrupt: the session's clocks due */
{
    int f;
    uint32_t now = plat_ticks24();
    while ((f = dwl_due(&link_clock, now, LINK_LEAD_US * PLAT_TICKS_PER_US)) != 0) {
        if (f & DWL_ALIGN)
            dw_app_clock_align(&dw);
        if (f & DWL_STOP)
            dw_app_midi_audio(&dw, 0xFC, 0, 0);
        if (f & DWL_START)
            dw_app_midi_audio(&dw, 0xFA, 0, 0);
        dw_app_midi_audio(&dw, 0xF8, 0, 0);
    }
}
#else
/* no Link where the platform has none (the .rfm1 for host apps: fm1-base's host has no Wi-Fi of its own): GLOBAL's
 * LINK stays OFF */
static void link_frame(void) { wifi_dirty = 0; }
static void link_in(void) {}
#endif

/* ------------------------------------------------------------------ audio --- */
static void midi_in(void)                /* audio interrupt */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint8_t st = (uint8_t)(pkt >> 8), d1 = (uint8_t)(pkt >> 16 & 0x7F), d2 = (uint8_t)(pkt >> 24 & 0x7F);
        if (st == 0xF8 || st == 0xFA || st == 0xFB || st == 0xFC) {   /* clock and transport, unless Link leads */
            if (!link_clock.active)
                dw_app_midi_audio(&dw, st, 0, 0);
            continue;
        }
        if (st >= 0xF0 || st < 0x80)
            continue;
        if (dw.set.midi_ch && (st & 0x0F) != dw.set.midi_ch - 1u)
            continue;
        if ((st & 0xF0) == 0xC0)
            midi_program = d1;
        else if ((st & 0xF0) == 0xB0 && d1 == 0)   /* bank select: for the program change after */
            midi_bank = d2;
        else
            dw_app_midi_audio(&dw, st, d1, d2);   /* notes through the arpeggiator when it is on */
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, t0;
    float gain = (float)master_q12 * (FULL_SCALE / 4096.0f);
    if (no_rom || n > APP_BLOCK) {
        for (i = 0; i < 2 * n; i++)
            lr[i] = 0;
        return;
    }
    t0 = plat_ticks24();
    link_in();
    midi_in();
    dw_app_audio(&dw, render_buf, render_right, n);
    for (i = 0; i < n; i++) {
        lr[2 * i] = (int32_t)(render_buf[i] * gain);
        lr[2 * i + 1] = (int32_t)(render_right[i] * gain);
    }
    /* its time against the block's (n frames at 44.1 kHz), in per mille: us * 44100 / (n * 1000) */
    if (n)
        dw_app_load(&dw, (plat_ticks24() - t0) / PLAT_TICKS_PER_US * 441u / (n * 10u));
}

void app_overload(void) { dw_synth_shed(&synth); }

static void start(void);
static void screen_reset(void);

/* the loader's frames (ui/romload.c): the sound stops before the flash changes, and starts again on the new ROM */
static int loader_sysex(const uint8_t *p, uint32_t n)
{
    uint8_t reply[RL_REPLY + 2];
    int ev, r = rl_sysex(&loader, p, n, reply + 1, &ev);
    if (r < 0)
        return 0;
    if (ev == RL_EV_STOP || ev == RL_EV_REMOVED) {
        no_rom = 1;                          /* (the render reads no wave from here on) */
        dw_synth_panic(&synth);
        load_shown = ~0u;
    }
    reply[0] = 0xF0;
    reply[1 + r] = 0xF7;
    plat_sysex_send(reply, (uint32_t)r + 2u);
    if (ev == RL_EV_LOADED || (no_rom && !loader.receiving)) {   /* loaded, removed or failed: what the flash holds */
        rom_looked = 0;
        start();
        screen_reset();
    }
    return 1;
}

int app_sysex(const uint8_t *p, uint32_t n)      /* main loop */
{
    uint8_t reply[DW_SYSEX_DUMP];
    int r;
    if (loader_sysex(p, n))
        return 1;
    if (no_rom)
        return 0;
    r = dw_app_sysex(&dw, p, n, reply);
    if (r > 0)
        plat_sysex_send(reply, (uint32_t)r);
    return r >= 0;
}

void app_panic(void) { dw_synth_panic(&synth); }

/* The second core renders the odd voices (dw_synth_split): eight voices are about 90 % of one core's time, more
 * than its budget once the envelopes' ticks land in the same block */
static void (*core2_fn)(void *);
static void *core2_arg;
static void core2_job(uint32_t unused)
{
    (void)unused;
    core2_fn(core2_arg);
}
static int core2_start(void (*fn)(void *), void *arg)
{
    if (!plat_cpu2_on())
        return 0;
    core2_fn = fn;
    core2_arg = arg;
    return plat_cpu2_run(core2_job, 0);
}
static int core2_wait(void) { return plat_cpu2_wait(); }
static const dw_split_t CORE2 = {core2_start, core2_wait};

static void start(void)
{
    dw_synth_init(&synth, find_rom(), delay_line);
    dw_synth_split(&synth, &CORE2);
    dw_app_init(&dw, &synth, &STORE, FM1B_BUILD);
    no_rom = 0;
}

void app_init(void)
{
    dwl_init(&link_clock);
    rl_init(&loader, &FLASH);
    plat_cpu2_set(1);                        /* (or one core: the render does it all, core2_start answering 0) */
    start();
}

/* ------------------------------------------------------------------ UI --- */
void app_say(const char *a, const char *b)
{
    char t[48];
    uint32_t i = 0;
    dw_app_say(&dw, a, b);
    if (ann_on()) {                          /* and to a screen reader (announce.c) */
        while (a && *a && i < 22u)
            t[i++] = *a++;
        t[i++] = ' ';
        while (b && *b && i < 46u)
            t[i++] = *b++;
        t[i] = 0;
        ann_say(t, 0, ANN_NOW);
    }
}

/* the power-on beam across the LEDs (ui/beam.c) while it runs, then 0: the instrument's lights again */
static int beam_lights(uint32_t now)
{
    beam_t b;
    if (!beam_on)
        return 0;
    if (beam_at(now - beam_t0, &b)) {
        plat_lights(b.lit_b, b.lit_k, b.dim_b, b.dim_k, 2);
        plat_lights_mid(b.mid_b, b.mid_k);
        return 1;
    }
    beam_on = 0;
    plat_lights_mid(0, 0);
    plat_lights(0, 0, 0, 0, 0);
    return 0;
}

/* the panel's changes to the editor page (dw_app_tx): SysEx, and a program change, over USB while a computer reads */
static void tell_computer(void)
{
    uint8_t m[DW_SYSEX_DUMP];
    int i, r;
    for (i = 0; i < 8 && !no_rom && plat_sysex_room() >= DW_SYSEX_DUMP; i++) {
        if ((r = dw_app_tx(&dw, m)) <= 0)
            break;
        if (m[0] == 0xF0)
            plat_sysex_send(m, (uint32_t)r);
        else                                 /* a bank select or a program change: CIN = its status's top nibble */
            plat_midi_send((uint32_t)m[0] >> 4 | (uint32_t)m[0] << 8 | (uint32_t)m[1] << 16
                               | (r > 2 ? (uint32_t)m[2] << 24 : 0u), TO_USB);
    }
}

static uint32_t keys_held, btn_held;
static int8_t velocity_curve = 99;

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    if (velocity_curve != dw.set.velocity) {
        velocity_curve = dw.set.velocity;
        touch_curve(velocity_curve);
    }
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(keys_held & bit))
            dw_app_key(&dw, (int)k, 1, touch_vel(k));
        else if (!(keys & bit) && (keys_held & bit))
            dw_app_key(&dw, (int)k, 0, 0);
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if ((btn & bit) != (btn_held & bit))
            dw_app_button(&dw, (int)k, (btn & bit) != 0);
    }
    for (k = 0; k < NE; k++)
        if ((e = plat_enc((int)k)) != 0)
            dw_app_enc(&dw, (int)k, e);
    if (midi_bank >= 0) {                    /* before the program change it came with */
        int32_t b = midi_bank;
        midi_bank = -1;
        dw_app_midi(&dw, (uint8_t)(0xB0 | (dw.set.midi_ch ? dw.set.midi_ch - 1 : 0)), 0, (uint8_t)b);
    }
    if (midi_program >= 0) {                 /* (its channel checked in the render) */
        int32_t p = midi_program;
        midi_program = -1;
        dw_app_midi(&dw, (uint8_t)(0xC0 | (dw.set.midi_ch ? dw.set.midi_ch - 1 : 0)), (uint8_t)p, 0);
    }
    keys_held = keys;
    btn_held = btn;
    dw.load_avg = plat_cpu_pct();
    dw.xruns = plat_xruns();
    dw_app_time(&dw, plat_ms());
    link_frame();
    tell_computer();
    if (!beam_lights(plat_ms())) {
        plat_glow(1);
        plat_leds((uint32_t)dw_app_lit_buttons(&dw), keys);
    }
}

void app_input_only(void)
{
    if (!no_rom)
        input();
}

static void draw(void)
{
    uint32_t y, i;
    ui_prepare(&dw);
    for (y = 0; y < 240u; y += BAND_ROWS) {
        cv_begin(240, BAND_ROWS, C_BLACK);
        ui_draw(&dw, cv_px, (int)y, BAND_ROWS);
        for (i = 0; i < 240u * BAND_ROWS; i++)   /* the panel takes RGB565 high byte first */
            cv_px[i] = swap16(cv_px[i]);
        cv_blit(0, y);
    }
}

void app_splash(void)                    /* before app_init: the logotype over the ROM's waves */
{
    uint32_t y, i;
    for (y = 0; y < 240u; y += BAND_ROWS) {
        cv_begin(240, BAND_ROWS, C_BLACK);
        splash_draw(find_rom(), cv_px, (int)y, BAND_ROWS);
        for (i = 0; i < 240u * BAND_ROWS; i++)   /* the panel takes RGB565 high byte first */
            cv_px[i] = swap16(cv_px[i]);
        cv_blit(0, y);
    }
}

static void draw_loading(void)           /* the load's progress, a bar a sector at a time */
{
    uint32_t w = loader.next * 216u / RL_PAYLOAD;
    if (loader.next / RL_SECTOR == load_shown / RL_SECTOR)
        return;
    if (load_shown == ~0u)
        lcd_fill(0, 0, 240, 240, C_BLACK);
    load_shown = loader.next;
    cv_begin(240, 60, C_BLACK);
    cv_text(12, 4, &FONT_B, "LOADING ROMS", C_WHITE);
    cv_rect(12, 34, 216, 10, C_GRAY);
    cv_rect(12, 34, (int32_t)w, 10, C_WHITE);
    cv_blit(0, 90);
}

static void screen_reset(void)           /* after a load: the instrument's screens */
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    dw.dirty = 1;
}

void app_ui_init(void)                   /* at power-on, and again whenever the platform gives the screen back */
{
    static int booted;
    palette_set(2);
    if (!booted) {
        booted = 1;
        beam_t0 = plat_ms();
        beam_on = 1;
        splash_until = beam_t0 + SPLASH_HOLD_MS;
        if (!splash_until)
            splash_until = 1;
        return;
    }
    screen_reset();
}

void app_frame(void)
{
    static uint32_t last_live;
    uint32_t now = plat_ms();
    if (no_rom) {
        beam_lights(now);
        if (loader.receiving)
            draw_loading();
        return;
    }
    if (splash_until) {                  /* the boot screen a moment longer, the keys already playing */
        if ((int32_t)(now - splash_until) < 0) {
            input();
            return;
        }
        splash_until = 0;
        screen_reset();
    }
    input();
    if ((dw_synth_voices_on(&synth) || dw.seq_on) && now - last_live >= 33u)   /* live meters, playhead: 30/s */
        dw.dirty = 1;
    if (dw.dirty) {
        last_live = now;
        dw.dirty = 0;
        draw();
    }
    ann_tick(now);
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "program"))
        *got = dw_program_number(dw.prog);
    else if (!strcmp(what, "param"))
        *got = DW_PARAM[dw.param].panel;
    else if (!strcmp(what, "value"))
        *got = dw_app_value(&dw, dw.param);
    else if (!strcmp(what, "page"))
        *got = dw.page;
    else if (!strcmp(what, "voices"))
        *got = dw_synth_voices_on(&synth);
    else
        return 0;
    return 1;
}
#endif
