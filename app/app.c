/* Copyright (c) 2026 Conte Audio Lab */
/* DWGS-8000 for the FM-1: fm1-base's contract (app.h) around the instrument (ui/dw_app.c), the engine
 * (engine/dw_synth.c) and the screens (ui/ui.c). Part of fm1-base's unity build, after the platform: plat.h, gfx.c
 * (cv_px, cv_begin, cv_blit), announce.c and lib/touch.h are in scope. The engine and the screens are separate
 * units (fm1.toml o2).
 *
 * Threads: app_render runs in the audio interrupt. It takes MIDI in itself (performance messages straight to the
 * engine) and the UI's commands through dw_app's queue; everything else is the main loop's. */
#include "beam.h"
#include "dw_app.h"
#include "dw_data.h"
#include "romload.h"
#include "splash.h"
#include "ui.h"

static dw_synth_t synth;
static dw_app_t dw;
static int16_t delay_line[DW_DELAY_MAX] PLAT_POOL;
static float render_buf[APP_BLOCK];
static int no_rom;                       /* no ROM to play: none loaded yet (ui/romload.c), or one loading */
static volatile int32_t midi_program = -1;   /* a program change from MIDI in, for the main loop */
static uint32_t beam_t0;                 /* the power-on beam's start (plat_ms) */
static int beam_on;
typedef char beam_fits_the_panel[(BEAM_NB == NB && BEAM_NKEYS == NKEYS) ? 1 : -1];

#define BAND_ROWS 40                     /* the screen in six strips through gfx.c's canvas */
#define FULL_SCALE 8388607.0f            /* the render's 24 bits */

/* ------------------------------------------------------------------ the player's ROMs --- */
/* the ROM loader's 148 KiB at the data area's start, below the store's objects (APP_STORE_MAP, from 0xD4000) */
#define RL_BASE 0x97000u
typedef char rl_fits_the_data_area[(RL_BASE >= PLAT_DATA_LO && RL_BASE + RL_SIZE <= 0xD4000u) ? 1 : -1];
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
        rom_looked = 1;
    }
    return rom_found;
}

/* ------------------------------------------------------------------ store --- */
static int store_load(int obj, void *dst, uint32_t max) { return plat_store_load(OBJ_BANK_A0 + (uint32_t)obj, dst, max); }
static int store_save(int obj, const void *src, uint32_t len)
{
    return plat_store_save(OBJ_BANK_A0 + (uint32_t)obj, src, len);
}
static const dw_store_t STORE = {store_load, store_save};

/* ------------------------------------------------------------------ audio --- */
static void midi_in(void)                /* audio interrupt */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint8_t st = (uint8_t)(pkt >> 8), d1 = (uint8_t)(pkt >> 16 & 0x7F), d2 = (uint8_t)(pkt >> 24 & 0x7F);
        if (st >= 0xF0 || st < 0x80)
            continue;
        if (dw.set.midi_ch && (st & 0x0F) != dw.set.midi_ch - 1u)
            continue;
        if ((st & 0xF0) == 0xC0)
            midi_program = d1;
        else
            dw_synth_midi(&synth, st, d1, d2);
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i;
    float gain = (float)master_q12 * (FULL_SCALE / 4096.0f);
    if (no_rom || n > APP_BLOCK) {
        for (i = 0; i < 2 * n; i++)
            lr[i] = 0;
        return;
    }
    midi_in();
    dw_app_audio(&dw, render_buf, n);
    for (i = 0; i < n; i++) {
        int32_t s = (int32_t)(render_buf[i] * gain);
        lr[2 * i] = s;
        lr[2 * i + 1] = s;
    }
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
    if (ev == RL_EV_STOP) {
        no_rom = 1;                          /* (the render reads no wave from here on) */
        dw_synth_panic(&synth);
        load_shown = ~0u;
    }
    reply[0] = 0xF0;
    reply[1 + r] = 0xF7;
    plat_sysex_send(reply, (uint32_t)r + 2u);
    if (ev == RL_EV_LOADED || (no_rom && !loader.receiving)) {   /* loaded, or failed: what the flash holds now */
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

static void start(void)
{
    const dw_rom_t *rom = find_rom();
    if (!rom) {
        no_rom = 1;
        return;
    }
    dw_synth_init(&synth, rom, delay_line);
    dw_app_init(&dw, &synth, &STORE);
    no_rom = 0;
}

void app_init(void)
{
    rl_init(&loader, &FLASH);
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
    if (midi_program >= 0) {
        int32_t p = midi_program;
        midi_program = -1;
        dw_app_load_program(&dw, p >> 6, p & 63);
    }
    keys_held = keys;
    btn_held = btn;
    dw_app_time(&dw, plat_ms());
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

void app_splash(void)                    /* before app_init: the waves if there is a ROM */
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

static void draw_no_rom(void)            /* what to do: load the ROMs of one's own DW-8000 from the page */
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    cv_begin(240, 100, C_BLACK);
    cv_text(12, 4, &FONT_B, APP_NAME, C_WHITE);
    cv_text(12, 30, &FONT_XS, "NO ROMS YET. LOAD THE ROMS OF", C_GRAY);
    cv_text(12, 46, &FONT_XS, "YOUR OWN DW-8000 FROM THE PAGE:", C_GRAY);
    cv_text(12, 70, &FONT_XS, LOADER_URL, C_WHITE);
    cv_blit(0, 70);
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

static void screen_reset(void)           /* after a load: the instrument's screens, or the way to load */
{
    if (no_rom) {
        draw_no_rom();
        return;
    }
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    dw.dirty = 1;
}

void app_ui_init(void)
{
    palette_set(2);
    beam_t0 = plat_ms();
    beam_on = 1;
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
    input();
    if (dw_synth_voices_on(&synth) && now - last_live >= 33u)   /* the live meters, 30 times a second */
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
