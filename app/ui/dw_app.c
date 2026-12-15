/* Copyright (c) 2026 Conte Audio Lab */
/* The instrument around the engine (dw_app.h): banks, editing, WRITE / COMPARE, controls and settings. */
#include "dw_app.h"
#include "dw_presets.h"

#include "dw_libc.h"

#include "dw_data.h"

#define SETTINGS_MAGIC 0x44575333u     /* "DWS3": with the arpeggiator's and the sequencer's settings */
#define BANK_MAGIC 0x44574231u         /* "DWB1" */
#define HALF (DW_PROGRAMS / 2)
#define WRITE_WINDOW_MS 3000u
#define EDIT_COMPARE_MS 500u           /* EDIT held this long: COMPARE */
#define SAY_MS 1400u
#define TX_DUMP_AT 4                   /* this many values changed at once: a dump, not parameter changes */
#define HOME_PARAM P_CUTOFF            /* the start screen's: the VCF's group */

static const int KNOB_PARAM[4] = {P_CUTOFF, P_RESO, P_EG_INT, P_DL_LEVEL};

int dw_program_number(int index) { return (index / 8 + 1) * 10 + index % 8 + 1; }

/* ------------------------------------------------------------------ queue --- */
static void push(dw_app_t *a, int type, int x, int y, int z)
{
    uint32_t h = a->q_head, next = (h + 1) % DW_CMDQ;
    if (next == a->q_tail)
        return;                                    /* full: dropped (the UI never sends this many in 6 ms) */
    a->q[h].type = (uint8_t)type;
    a->q[h].a = (uint8_t)x;
    a->q[h].b = (uint8_t)y;
    a->q[h].c = (uint8_t)z;
    a->q_head = next;
}

static void push_program(dw_app_t *a, const dw_program_t *p)
{
    int i;
    for (i = 0; i < DW_NPARAM; i++)
        push(a, CMD_PARAM, i, p->p[i], 0);
}

/* ------------------------------------------------------------------ audio thread --- */
static void arp_emit(void *ctx, int note, int velocity)
{
    dw_synth_t *s = ctx;
    if (velocity)
        dw_synth_note_on(s, note, velocity);
    else
        dw_synth_note_off(s, note);
}

static void seq_emit(void *ctx, int note, int velocity) { arp_emit(((dw_app_t *)ctx)->synth, note, velocity); }

/* what chord mode plays (a chord, or the note itself): to the arpeggiator when it is on, else to the synth */
static void chord_out(void *ctx, int note, int velocity)
{
    dw_app_t *a = ctx;
    if (a->arp.on)
        arp_note(&a->arp, note, velocity);
    else
        arp_emit(a->synth, note, velocity);
}

static void seq_tick(void *ctx) { arp_clock(&((dw_app_t *)ctx)->arp); }   /* the arpeggiator in time with it */

static void seq_cfg(seq_t *s, int field, int v)   /* field: track x NSEQF + SEQF_*, or the clock row's */
{
    if (field < SEQ_TRACKS * NSEQF) {
        seq_track_t *t = &s->cfg.t[field / NSEQF];
        switch (field % NSEQF) {
        case SEQF_STEPS: t->steps = (uint8_t)v; break;
        case SEQF_PULSES: t->pulses = (uint8_t)v; break;
        case SEQF_ROTATE: t->rotate = (uint8_t)v; break;
        default: t->note = (uint8_t)v; break;
        }
    } else if (field == SEQ_TRACKS * NSEQF + SEQC_DIV) {
        s->cfg.div = (uint8_t)v;
    } else {
        s->cfg.gate = (uint8_t)v;
    }
}

/* a note from the keys or MIDI: while the sequencer runs (the arpeggiator off), a key that transposes it (its release
 * still goes on: a note held from before ends); else through chord mode (a chord, or the note) to the arpeggiator
 * when it is on, else to the synth */
static void note_route(dw_app_t *a, int note, int velocity)   /* velocity 0: off */
{
    if (!a->arp.on && a->seq.running && velocity)
        seq_key(&a->seq, note);
    else
        chord_note(&a->chord, note, velocity);
}

static void chord_cfg(chord_cfg_t *c, int field, int v)
{
    switch (field) {
    case CHORDF_KEY: c->key = (uint8_t)v; break;
    case CHORDF_SCALE: c->scale = (uint8_t)v; break;
    case CHORDF_TYPE: c->type = (uint8_t)v; break;
    default: c->voicing = (uint8_t)v; break;
    }
}

static void arp_cfg(arp_t *r, int field, int v)
{
    switch (field) {
    case ARPF_MODE: r->cfg.mode = (uint8_t)v; break;
    case ARPF_RANGE: r->cfg.range = (uint8_t)v; break;
    case ARPF_TEMPO: r->cfg.bpm = (uint8_t)v; break;
    case ARPF_DIV: r->cfg.div = (uint8_t)v; break;
    case ARPF_GATE: r->cfg.gate = (uint8_t)v; break;
    default: arp_set_latch(r, v); break;
    }
}

void dw_app_clock_align(dw_app_t *a)
{
    arp_start(&a->arp);
    seq_start(&a->seq);
}

static void transport(dw_app_t *a, int on)       /* audio thread: an external start or stop, the sequencer's PLAY */
{
    seq_set_running(&a->seq, on);
    a->transport_on = on;
    a->transport_n = a->transport_n + 1u;
}

void dw_app_midi_audio(dw_app_t *a, uint8_t st, uint8_t d1, uint8_t d2)
{
    switch (st >= 0xF0 ? st : st & 0xF0) {
    case 0xF8: arp_clock(&a->arp); seq_clock(&a->seq); return;
    case 0xFA:
    case 0xFB:
        arp_start(&a->arp);
        transport(a, 1);
        return;
    case 0xFC:
        arp_stop(&a->arp);
        transport(a, 0);
        return;
    case 0x90: note_route(a, d1, d2); return;
    case 0x80: note_route(a, d1, 0); return;
    case 0xB0:
        if (d1 == 120 || d1 == 123)                /* all sound off, all notes off */
            arp_clear(&a->arp);
        break;
    default:
        if (st >= 0xF0)
            return;
        break;
    }
    dw_synth_midi(a->synth, st, d1, d2);
}

void dw_app_audio(dw_app_t *a, float *out, float *right, uint32_t n)
{
    dw_synth_t *s = a->synth;
    while (a->q_tail != a->q_head) {
        dw_cmd_t c = a->q[a->q_tail];
        a->q_tail = (a->q_tail + 1) % DW_CMDQ;
        switch (c.type) {
        case CMD_NOTE_ON: note_route(a, c.a, c.b); break;
        case CMD_NOTE_OFF: note_route(a, c.a, 0); break;
        case CMD_PARAM: dw_synth_param(s, c.a, c.b); break;
        case CMD_MIDI: dw_app_midi_audio(a, c.a, c.b, c.c); break;
        case CMD_TUNE: s->tune = c.a; break;
        case CMD_ALL_OFF: chord_clear(&a->chord); arp_clear(&a->arp); dw_synth_all_off(s); break;
        case CMD_PANIC: chord_clear(&a->chord); arp_clear(&a->arp); seq_stop(&a->seq); dw_synth_panic(s); break;
        case CMD_HOLD: dw_synth_midi(s, 0xB0, 64, c.a ? 127 : 0); break;
        case CMD_ARP_ON: arp_set_on(&a->arp, c.a); break;
        case CMD_ARP_CFG: arp_cfg(&a->arp, c.a, c.b); break;
        case CMD_SEQ_ON:
            seq_set_running(&a->seq, c.a);
            if (!c.a && !a->seq.ext && a->arp.ext)   /* the arpeggiator followed the sequencer: its own tempo */
                arp_free(&a->arp);
            break;
        case CMD_SEQ_CFG: seq_cfg(&a->seq, c.a, c.b); break;
        case CMD_SEQ_OCTAVE: seq_octave(&a->seq, c.a - 1); break;
        case CMD_MONO: a->mono_audio = c.a; break;
        case CMD_CHORD_ON: a->chord.on = c.a; break;
        case CMD_CHORD_CFG: chord_cfg(&a->chord.cfg, c.a, c.b); break;
        default: break;
        }
    }
    seq_run(&a->seq, n, a->arp.cfg.bpm);
    arp_run(&a->arp, n);
    dw_synth_render_lr(s, out, a->mono_audio ? 0 : right, n);
    if (right && a->mono_audio)
        memcpy(right, out, n * sizeof *out);
}

/* ------------------------------------------------------------------ store --- */
static void bank_defaults(dw_app_t *a, int b)
{
    int i;
    for (i = 0; i < DW_PROGRAMS; i++) {
        const dw_program_t *f = dw_factory(b, i);
        if (!f && (b >= 2 || !dw_factory_banks()))
            f = &DW_OWN_BANKS[b][i];               /* our own: C..H, and A and B when there is no factory bank */
        if (f)
            a->bank[i] = *f;
        else
            dw_program_init(&a->bank[i]);
    }
}

typedef char own_banks_match[DW_OWN_NBANKS == DW_BANKS ? 1 : -1];   /* a default for every bank */

static int bank_obj(int b, int h) { return b < 2 ? STORE_BANK_A0 + 2 * b + h : STORE_BANK_C0 + 2 * (b - 2) + h; }

static struct {
    uint32_t magic;
    dw_program_t p[HALF];
} half_buf;

static int bank_half_load(dw_app_t *a, int b, int h)
{
    int i;
    if (!a->store.load || a->store.load(bank_obj(b, h), &half_buf, sizeof half_buf) != (int)sizeof half_buf
        || half_buf.magic != BANK_MAGIC)
        return -1;
    for (i = 0; i < HALF; i++)
        if (!dw_program_valid(&half_buf.p[i]))
            return -1;
    memcpy(&a->bank[h * HALF], half_buf.p, sizeof half_buf.p);
    return 0;
}

/* bank b into RAM: what the build gives, then the halves written in the store over it */
static void bank_load(dw_app_t *a, int b)
{
    bank_defaults(a, b);
    bank_half_load(a, b, 0);
    bank_half_load(a, b, 1);
    a->bank_loaded = b;
}

static int bank_half_save(dw_app_t *a, int h)  /* of the bank in RAM */
{
    half_buf.magic = BANK_MAGIC;
    memcpy(half_buf.p, &a->bank[h * HALF], sizeof half_buf.p);
    return a->store.save ? a->store.save(bank_obj(a->bank_loaded, h), &half_buf, sizeof half_buf) : -1;
}

/* a bank back to what the build gives (the factory bank, the own bank, or the init program): its halves in the store
 * emptied, so the programs written there are gone and a later build's bank shows */
static void bank_restore(dw_app_t *a, int b)
{
    static const uint8_t none = 0;
    int ok = a->store.save && a->store.save(bank_obj(b, 0), &none, 0) == 0 && a->store.save(bank_obj(b, 1), &none, 0) == 0;
    char t[8];
    a->write_armed = 0;
    if (ok && a->bank_loaded == b) {
        bank_load(a, b);
        dw_app_load_program(a, b, a->prog);
    }
    dw_strcpy(t, "BANK A", sizeof t);
    t[5] = (char)('A' + b);
    dw_app_say(a, t, ok ? "RESTORED" : "NOT RESTORED");
}

static void settings_defaults(dw_settings_t *s)
{
    memset(s, 0, sizeof *s);
    s->magic = SETTINGS_MAGIC;
    arp_defaults(&s->arp);
    seq_defaults(&s->seq);
    chord_defaults(&s->chord);
}

/* the settings; those saved before `wifi` was added are taken too, no network kept, and those before `build`, their
 * build 0 */
static int settings_load(dw_app_t *a)          /* 1 loaded, 0 the defaults */
{
    dw_settings_t *s = &a->set;
    int n;
    memset(s, 0, sizeof *s);
    n = a->store.load ? a->store.load(STORE_SETTINGS, s, sizeof *s) : -1;
    if ((n != (int)sizeof *s && n != (int)__builtin_offsetof(dw_settings_t, wifi)
         && n != (int)__builtin_offsetof(dw_settings_t, build)) || s->magic != SETTINGS_MAGIC || s->link > 1
        || s->tune < -31 || s->tune > 31 || s->midi_ch > 16 || s->velocity < -5 || s->velocity > 5 || s->bank >= DW_BANKS
        || s->prog >= DW_PROGRAMS || s->octave < -2 || s->octave > 2 || !arp_cfg_valid(&s->arp)
        || !seq_cfg_valid(&s->seq)) {
        settings_defaults(s);
        return 0;
    }
    if (!chord_cfg_valid(&s->chord))
        chord_defaults(&s->chord);
    return 1;
}

static int settings_save(dw_app_t *a) { return a->store.save ? a->store.save(STORE_SETTINGS, &a->set, sizeof a->set) : -1; }
/* the Wi-Fi record into the settings as they were saved (the rest unchanged until SAVE stores it); none saved yet, or
 * from before `wifi`: the settings as they are */
void dw_app_load(dw_app_t *a, uint32_t permille)
{
    if (permille > a->load_peak)
        a->load_peak = permille;
}

int dw_app_save_wifi(dw_app_t *a)
{
    static dw_settings_t saved;
    int n = a->store.load ? a->store.load(STORE_SETTINGS, &saved, sizeof saved) : -1;
    if (n != (int)sizeof saved || saved.magic != SETTINGS_MAGIC)
        return settings_save(a);
    memcpy(saved.wifi, a->set.wifi, sizeof saved.wifi);
    return a->store.save ? a->store.save(STORE_SETTINGS, &saved, sizeof saved) : -1;
}

/* ------------------------------------------------------------------ program --- */
void dw_app_say(dw_app_t *a, const char *l1, const char *l2)
{
    dw_strcpy(a->msg[0], l1 ? l1 : "", sizeof a->msg[0]);
    dw_strcpy(a->msg[1], l2 ? l2 : "", sizeof a->msg[1]);
    a->msg_until = a->now + SAY_MS;
    a->dirty = 1;
}

void dw_app_load_program(dw_app_t *a, int bank, int prog)
{
    a->bank_sel = bank < 0 ? 0 : bank >= DW_BANKS ? DW_BANKS - 1 : bank;
    a->prog = prog < 0 ? 0 : prog >= DW_PROGRAMS ? DW_PROGRAMS - 1 : prog;
    if (a->bank_loaded != a->bank_sel)
        bank_load(a, a->bank_sel);
    a->edit = a->stored = a->bank[a->prog];
    a->edited = a->comparing = 0;
    a->write_armed = 0;
    a->set.bank = (uint8_t)a->bank_sel;
    a->set.prog = (uint8_t)a->prog;
    push_program(a, &a->edit);
    a->prog_shown_until = a->now + 1500u;
    a->dirty = 1;
}

int dw_app_value(const dw_app_t *a, int param) { return (a->comparing ? a->stored : a->edit).p[param]; }

/* the computer knows what plays now (dw_app_tx tells it only what changes after) */
static void told_all(dw_app_t *a)
{
    int i;
    a->told_prog = a->bank_sel * DW_PROGRAMS + a->prog;
    a->told_bank_sent = 0;
    for (i = 0; i < DW_NPARAM; i++)
        a->told[i] = (uint8_t)dw_app_value(a, i);
}

void dw_app_select_param(dw_app_t *a, int param)
{
    if (param >= 0 && param < DW_NPARAM) {
        a->param = param;
        a->prog_shown_until = 0;
        a->dirty = 1;
    }
}

static void compare_off(dw_app_t *a)
{
    if (a->comparing) {
        a->comparing = 0;
        push_program(a, &a->edit);
    }
}

void dw_app_set_param(dw_app_t *a, int param, int value)
{
    int max = DW_PARAM[param].max;
    compare_off(a);
    value = value < 0 ? 0 : value > max ? max : value;
    if (a->edit.p[param] == value)
        return;
    a->edit.p[param] = (uint8_t)value;
    a->edited = memcmp(a->edit.p, a->stored.p, DW_NPARAM) != 0;
    a->write_armed = 0;
    push(a, CMD_PARAM, param, value, 0);
    a->dirty = 1;
}

static int write_program(dw_app_t *a)          /* 0 written */
{
    char t[24] = "WRITTEN ";
    int n = dw_program_number(a->prog);
    a->bank[a->prog] = a->edit;
    a->stored = a->edit;
    a->edited = 0;
    a->write_armed = 0;
    t[8] = (char)('A' + a->bank_sel);
    t[9] = (char)('0' + n / 10);
    t[10] = (char)('0' + n % 10);
    t[11] = 0;
    if (bank_half_save(a, a->prog / HALF) == 0 && settings_save(a) == 0) {
        dw_app_say(a, t, "");
        return 0;
    }
    dw_app_say(a, "WRITE", "FAILED");
    return -1;
}

/* ------------------------------------------------------------------ controls --- */
static void release_keys(dw_app_t *a)
{
    int k;
    for (k = 0; k < NKEY; k++)
        if (a->keys >> k & 1u)
            push(a, CMD_NOTE_OFF, a->key_note[k], 0, 0);
    a->keys = 0;
}

static void global_change(dw_app_t *a, int delta)
{
    switch (a->global_sel) {
    case GLOBAL_TUNE: {
        int t = a->set.tune + delta;
        a->set.tune = (int8_t)(t < -31 ? -31 : t > 31 ? 31 : t);
        push(a, CMD_TUNE, a->set.tune + 31, 0, 0);
    push(a, CMD_MONO, a->set.mono, 0, 0);
        break;
    }
    case GLOBAL_MIDI_CH: {
        int c = a->set.midi_ch + delta;
        a->set.midi_ch = (uint8_t)(c < 0 ? 0 : c > 16 ? 16 : c);
        break;
    }
    case GLOBAL_VELOCITY: {
        int v = a->set.velocity + delta;
        a->set.velocity = (int8_t)(v < -5 ? -5 : v > 5 ? 5 : v);
        break;
    }
    case GLOBAL_ASSIGN:
        dw_app_set_param(a, P_ASSIGN, a->edit.p[P_ASSIGN] + delta);
        break;
    case GLOBAL_STEREO:                            /* ALGO up on, down off */
        a->set.mono = delta < 0;
        push(a, CMD_MONO, a->set.mono, 0, 0);
        break;
    case GLOBAL_LINK: a->set.link = delta > 0; break;   /* ALGO up on, down off (app.c starts the Wi-Fi) */
    case GLOBAL_RESTORE:                           /* ALGO: the bank, A .. H */
        a->restore_bank += delta;
        a->restore_bank = a->restore_bank < 0 ? 0 : a->restore_bank >= DW_BANKS ? DW_BANKS - 1 : a->restore_bank;
        a->write_armed = 0;
        break;
    case GLOBAL_HOLD:                              /* ALGO up on, down off */
    default:
        if ((delta > 0) != a->hold) {
            a->hold = delta > 0;
            push(a, CMD_HOLD, a->hold, 0, 0);
        }
        break;
    }
    a->dirty = 1;
}

/* the arpeggiator: on with the ARP page; the UI's settings, and the audio thread's copy through the queue */
static void arp_switch(dw_app_t *a, int on)
{
    release_keys(a);                               /* what sounds now ends first: no note left on either side */
    push(a, CMD_ALL_OFF, 0, 0, 0);
    a->arp_on = on;
    push(a, CMD_ARP_ON, on, 0, 0);
    dw_app_say(a, "ARP", on ? "ON" : "OFF");
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void arp_change(dw_app_t *a, int delta)
{
    arp_cfg_t *c = &a->set.arp;
    int v;
    switch (a->arp_sel) {
    case ARPF_MODE: v = c->mode = (uint8_t)clampi(c->mode + delta, 0, ARP_NMODE - 1); break;
    case ARPF_RANGE: v = c->range = (uint8_t)clampi(c->range + delta, 1, ARP_RANGE_MAX); break;
    case ARPF_TEMPO: v = c->bpm = (uint8_t)clampi(c->bpm + delta, ARP_BPM_MIN, ARP_BPM_MAX); break;
    case ARPF_DIV: v = c->div = (uint8_t)clampi(c->div + delta, 0, ARP_NDIV - 1); break;
    case ARPF_GATE: v = c->gate = (uint8_t)clampi(c->gate + 5 * delta, ARP_GATE_MIN, ARP_GATE_MAX); break;
    default: v = c->latch = delta > 0; break;
    }
    push(a, CMD_ARP_CFG, a->arp_sel, v, 0);
}

/* the sequencer: running with the SEQ page; its pattern edited by row (a track, or the clock) and knob */
static void seq_switch(dw_app_t *a, int on)
{
    a->seq_on = on;
    push(a, CMD_SEQ_ON, on, 0, 0);
    dw_app_say(a, "SEQ", on ? "PLAY" : "STOP");
}

/* chord mode: on with the CHORD page (REC), as the arpeggiator with its own */
static void chord_switch(dw_app_t *a, int on)
{
    release_keys(a);                               /* what sounds now ends first, as a note or as a chord */
    push(a, CMD_ALL_OFF, 0, 0, 0);
    a->chord_on = on;
    push(a, CMD_CHORD_ON, on, 0, 0);
    dw_app_say(a, "CHORDS", on ? "ON" : "OFF");
}

static void rec_tap(dw_app_t *a)                   /* on, with its page; on its page, off; elsewhere, its page */
{
    if (!a->chord_on) {
        chord_switch(a, 1);
        a->page = PAGE_CHORD;
    } else if (a->page == PAGE_CHORD) {
        chord_switch(a, 0);
        a->page = PAGE_MAIN;
    } else {
        a->page = PAGE_CHORD;
    }
}

static void chord_change(dw_app_t *a, int field, int delta)
{
    static const int N[NCHORDF] = {12, CHORD_NSCALE, CHORD_NTYPE, CHORD_NVOICING};
    chord_cfg_t *c = &a->set.chord;
    uint8_t *f = field == CHORDF_KEY ? &c->key : field == CHORDF_SCALE ? &c->scale : field == CHORDF_TYPE ? &c->type
                                                                                                       : &c->voicing;
    int v = field == CHORDF_KEY ? ((*f + delta) % 12 + 12) % 12 : clampi(*f + delta, 0, N[field] - 1);
    *f = (uint8_t)v;
    a->chord_sel = field;
    push(a, CMD_CHORD_CFG, field, v, 0);
}

/* REC held, a key: the chords' key (chord mode on, its page shown); the key does not sound */
static void chord_key(dw_app_t *a, int note)
{
    static const char *const NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    a->set.chord.key = (uint8_t)(note % 12);
    push(a, CMD_CHORD_CFG, CHORDF_KEY, a->set.chord.key, 0);
    a->rec_keyed = 1;
    if (!a->chord_on)
        chord_switch(a, 1);
    a->page = PAGE_CHORD;
    a->chord_sel = CHORDF_KEY;
    dw_app_say(a, "KEY", NAME[a->set.chord.key]);
}

static void compare_toggle(dw_app_t *a)
{
    if (!a->edited && !a->comparing) {
        dw_app_say(a, "COMPARE", "NOT EDITED");
    } else {
        a->comparing = !a->comparing;
        push_program(a, a->comparing ? &a->stored : &a->edit);
        dw_app_say(a, "COMPARE", a->comparing ? "STORED" : "EDITED");
    }
}

static void seq_push_track(dw_app_t *a, int track)
{
    const seq_track_t *t = &a->set.seq.t[track];
    push(a, CMD_SEQ_CFG, track * NSEQF + SEQF_STEPS, t->steps, 0);
    push(a, CMD_SEQ_CFG, track * NSEQF + SEQF_PULSES, t->pulses, 0);
    push(a, CMD_SEQ_CFG, track * NSEQF + SEQF_ROTATE, t->rotate, 0);
    push(a, CMD_SEQ_CFG, track * NSEQF + SEQF_NOTE, t->note, 0);
}

static void seq_change(dw_app_t *a, int field, int delta)   /* field: SEQF_* on a track's row, SEQC_* on the clock's */
{
    seq_cfg_t *c = &a->set.seq;
    if (a->seq_sel < SEQ_TRACKS) {
        seq_track_t *t = &c->t[a->seq_sel];
        switch (field) {
        case SEQF_STEPS:
            t->steps = (uint8_t)clampi(t->steps + delta, 1, SEQ_STEPS_MAX);
            t->pulses = (uint8_t)clampi(t->pulses, 0, t->steps);
            t->rotate = (uint8_t)clampi(t->rotate, 0, t->steps - 1);
            break;
        case SEQF_PULSES: t->pulses = (uint8_t)clampi(t->pulses + delta, 0, t->steps); break;
        case SEQF_ROTATE: t->rotate = (uint8_t)((t->rotate + delta % t->steps + t->steps) % t->steps); break;
        default: t->note = (uint8_t)clampi(t->note + delta, 0, 127); break;
        }
        seq_push_track(a, a->seq_sel);
        return;
    }
    switch (field) {
    case SEQC_TEMPO:
        a->set.arp.bpm = (uint8_t)clampi(a->set.arp.bpm + delta, ARP_BPM_MIN, ARP_BPM_MAX);
        push(a, CMD_ARP_CFG, ARPF_TEMPO, a->set.arp.bpm, 0);
        break;
    case SEQC_DIV:
        c->div = (uint8_t)clampi(c->div + delta, 0, ARP_NDIV - 1);
        push(a, CMD_SEQ_CFG, SEQ_TRACKS * NSEQF + SEQC_DIV, c->div, 0);
        break;
    case SEQC_GATE:
        c->gate = (uint8_t)clampi(c->gate + 5 * delta, ARP_GATE_MIN, ARP_GATE_MAX);
        push(a, CMD_SEQ_CFG, SEQ_TRACKS * NSEQF + SEQC_GATE, c->gate, 0);
        break;
    default: break;
    }
}

void dw_app_enc(dw_app_t *a, int enc, int delta)
{
    if (!delta)
        return;
    a->dirty = 1;
    switch (enc) {
    case ENC_PRESET: {
        int p = a->prog + delta;
        if (a->sel_down) {                         /* SEL held: the bank, the same program number in it */
            a->sel_turned = 1;
            dw_app_load_program(a, clampi(a->bank_sel + delta, 0, DW_BANKS - 1), a->prog);
            break;
        }
        dw_app_load_program(a, a->bank_sel, p < 0 ? 0 : p >= DW_PROGRAMS ? DW_PROGRAMS - 1 : p);
        break;
    }
    case ENC_SELECT:
        if (a->page == PAGE_GLOBAL) {
            int g = a->global_sel + delta;
            a->global_sel = g < 0 ? 0 : g >= NGLOBAL ? NGLOBAL - 1 : g;
        } else if (a->page == PAGE_ARP) {
            a->arp_sel = clampi(a->arp_sel + delta, 0, NARPF - 1);
        } else if (a->page == PAGE_SEQ) {
            a->seq_sel = clampi(a->seq_sel + delta, 0, SEQ_ROWS - 1);
        } else if (a->page == PAGE_CHORD) {
            a->chord_sel = clampi(a->chord_sel + delta, 0, NCHORDF - 1);
        } else {
            int panel = DW_PARAM[a->param].panel ? DW_PARAM[a->param].panel : 11, i;
            for (i = 0; i < (delta > 0 ? delta : -delta); i++)
                panel = dw_panel_next(panel, delta);
            dw_app_select_param(a, dw_param_by_panel(panel));
        }
        break;
    case ENC_ALGO:
        if (a->page == PAGE_GLOBAL)
            global_change(a, delta);
        else if (a->page == PAGE_ARP)
            arp_change(a, delta);
        else if (a->page == PAGE_SEQ)
            seq_change(a, a->seq_sel < SEQ_TRACKS ? SEQF_PULSES : SEQC_TEMPO, delta);
        else if (a->page == PAGE_CHORD)
            chord_change(a, a->chord_sel, delta);
        else
            dw_app_set_param(a, a->param, a->edit.p[a->param] + delta);
        break;
    default:
        if (enc >= ENC_K1 && enc <= ENC_K4 && a->page == PAGE_SEQ) {
            seq_change(a, enc - ENC_K1, delta);
        } else if (enc >= ENC_K1 && enc <= ENC_K4 && a->page == PAGE_CHORD) {
            chord_change(a, enc - ENC_K1, delta);
        } else if (enc >= ENC_K1 && enc <= ENC_K4) {
            int p = KNOB_PARAM[enc - ENC_K1];
            dw_app_select_param(a, p);
            dw_app_set_param(a, p, a->edit.p[p] + delta);
        }
        break;
    }
}

static void page_toggle(dw_app_t *a, int page) { a->page = a->page == page ? PAGE_MAIN : page; }

void dw_app_button(dw_app_t *a, int btn, int down)
{
    char t[24];
    a->dirty = 1;
    /* REC: a tap, chord mode (as ARP); held, a key sets the chords' key (dw_app_key). EDIT: a tap, the grid; held
     * 0.5 s, COMPARE (dw_app_time). Both act on release unless their hold did */
    if (btn == BTN_SEL) {                          /* a tap, the next bank; held, PRESET chooses one (dw_app_enc) */
        if (down) {
            a->sel_down = a->now | 1u;
            a->sel_turned = 0;
        } else if (a->sel_down) {
            a->sel_down = 0;
            if (!a->sel_turned)
                dw_app_load_program(a, (a->bank_sel + 1) % DW_BANKS, a->prog);
        }
        return;
    }
    if (btn == BTN_REC || btn == BTN_EDIT) {
        uint32_t *at = btn == BTN_REC ? &a->rec_down : &a->edit_down;
        if (down) {
            *at = a->now | 1u;
            if (btn == BTN_REC)
                a->rec_keyed = 0;
            else
                a->edit_held = 0;
        } else if (*at) {
            *at = 0;
            if (btn == BTN_REC && !a->rec_keyed)
                rec_tap(a);
            else if (btn == BTN_EDIT && !a->edit_held)
                page_toggle(a, PAGE_GRID);
        }
        return;
    }
    if (!down)
        return;
    switch (btn) {
    case BTN_HOME:                                 /* the start screen: LFO and FX leave their group on MAIN */
        a->page = PAGE_MAIN;
        dw_app_select_param(a, HOME_PARAM);
        break;
    case BTN_GLO: page_toggle(a, PAGE_GLOBAL); break;
    case BTN_ENV:
        if (a->page == PAGE_ENV)                   /* again: the other envelope */
            dw_app_select_param(a, a->param >= P_F_ATTACK && a->param <= P_F_VEL ? a->param - P_F_ATTACK + P_A_ATTACK
                                   : a->param >= P_A_ATTACK && a->param <= P_A_VEL ? a->param - P_A_ATTACK + P_F_ATTACK
                                   : P_F_ATTACK);
        else if (!(a->param >= P_F_ATTACK && a->param <= P_A_VEL))
            dw_app_select_param(a, P_F_ATTACK);
        a->page = PAGE_ENV;
        break;
    case BTN_LFO:
        a->page = PAGE_MAIN;
        dw_app_select_param(a, a->param >= P_MG_WAVE && a->param < P_MG_VCF ? a->param + 1 : P_MG_WAVE);
        break;
    case BTN_FX:
        a->page = PAGE_MAIN;
        dw_app_select_param(a, a->param >= P_DL_TIME && a->param < P_DL_LEVEL ? a->param + 1 : P_DL_TIME);
        break;
    case BTN_SAVE:
        if (a->page == PAGE_GLOBAL && a->global_sel == GLOBAL_RESTORE) {   /* twice: the bank restored */
            if (a->write_armed && a->now - a->write_armed < WRITE_WINDOW_MS) {
                bank_restore(a, a->restore_bank);
            } else {
                a->write_armed = a->now ? a->now : 1;
                dw_strcpy(t, "RESTORE BANK A?", sizeof t);
                t[13] = (char)('A' + a->restore_bank);
                dw_app_say(a, t, "SAVE AGAIN");
                a->msg_until = a->now + WRITE_WINDOW_MS;
            }
        } else if (a->page == PAGE_GLOBAL || a->page == PAGE_ARP || a->page == PAGE_SEQ || a->page == PAGE_CHORD) {
            int ok = settings_save(a) == 0;
            dw_app_say(a, ok ? "SETTINGS" : "SAVE", ok ? "SAVED" : "FAILED");
        } else if (a->write_armed && a->now - a->write_armed < WRITE_WINDOW_MS) {
            write_program(a);
        } else {
            int n = dw_program_number(a->prog);
            a->write_armed = a->now ? a->now : 1;
            dw_strcpy(t, "WRITE TO ", sizeof t);
            t[9] = (char)('A' + a->bank_sel);
            t[10] = (char)('0' + n / 10);
            t[11] = (char)('0' + n % 10);
            t[12] = '?';
            t[13] = 0;
            dw_app_say(a, t, "SAVE AGAIN");
            a->msg_until = a->now + WRITE_WINDOW_MS;
        }
        break;
    case BTN_ARP:                                  /* on, with its page; on its page, off; elsewhere, its page */
        if (!a->arp_on) {
            arp_switch(a, 1);
            a->page = PAGE_ARP;
        } else if (a->page == PAGE_ARP) {
            arp_switch(a, 0);
            a->page = PAGE_MAIN;
        } else {
            a->page = PAGE_ARP;
        }
        break;
    case BTN_SEQ: page_toggle(a, PAGE_SEQ); break;   /* the sequencer's page; PLAY starts and stops it */
    case BTN_PLAY: seq_switch(a, !a->seq_on); break;   /* the sequencer, from any page (HOLD: on GLOBAL) */
    case BTN_OCTDN:
    case BTN_OCTUP: {
        int dir = btn == BTN_OCTUP ? 1 : -1, o = a->set.octave + dir;
        if (a->seq_on && !a->arp_on) {             /* the sequencer transposing: its octave, not the keys' */
            push(a, CMD_SEQ_OCTAVE, dir + 1, 0, 0);
            break;
        }
        if (o < -2 || o > 2)
            break;
        release_keys(a);
        a->set.octave = (int8_t)o;
        t[0] = o < 0 ? '-' : '+';
        t[1] = (char)('0' + (o < 0 ? -o : o));
        t[2] = 0;
        dw_app_say(a, "OCTAVE", t);
        break;
    }
    default:
        break;
    }
}

void dw_app_key(dw_app_t *a, int key, int down, int velocity)
{
    uint32_t bit;
    if (key < 0 || key >= NKEY)
        return;
    bit = 1u << key;
    if (down && a->rec_down) {                     /* REC held: the chords' key, not a note (nor its release) */
        chord_key(a, KEY_BASE_NOTE + key);
    } else if (down && !(a->keys & bit)) {
        int note = KEY_BASE_NOTE + key + 12 * a->set.octave;
        a->keys |= bit;
        a->key_note[key] = (int8_t)note;
        push(a, CMD_NOTE_ON, note, velocity < 1 ? 1 : velocity > 127 ? 127 : velocity, 0);
    } else if (!down && (a->keys & bit)) {
        a->keys &= ~bit;
        push(a, CMD_NOTE_OFF, a->key_note[key], 0, 0);
    }
    a->dirty = 1;
}

void dw_app_midi(dw_app_t *a, uint8_t st, uint8_t d1, uint8_t d2)
{
    if (st == 0xF8 || st == 0xFA || st == 0xFB || st == 0xFC) {   /* MIDI clock and transport: the arpeggiator's */
        push(a, CMD_MIDI, st, 0, 0);
        return;
    }
    if (st >= 0xF0)
        return;
    if (a->set.midi_ch && (st & 0x0F) != a->set.midi_ch - 1)
        return;
    if ((st & 0xF0) == 0xB0 && d1 == 0) {          /* bank select: A .. H (0 .. 7) for the program changes after */
        if (d2 < DW_BANKS)
            a->midi_bank = d2;
        return;
    }
    if ((st & 0xF0) == 0xC0) {                     /* program change: 0..63 in the bank selected, 64..127 the next */
        dw_app_load_program(a, a->midi_bank + (d1 >> 6), d1 & 63);
        told_all(a);                               /* the sender knows (and asks for the dump it wants) */
        return;
    }
    push(a, CMD_MIDI, st, d1, d2);
}

/* ------------------------------------------------------------------ SysEx (service manual, MIDI implementation) --- */
static int sysex_short(uint8_t *out, int ch, int code)
{
    out[0] = 0xF0;
    out[1] = 0x42;
    out[2] = (uint8_t)(0x30 | ch);
    out[3] = 0x03;
    if (code < 0) {                                /* DEVICE ID */
        out[4] = 0xF7;
        return 5;
    }
    out[4] = (uint8_t)code;
    out[5] = 0xF7;
    return 6;
}

int dw_app_sysex(dw_app_t *a, const uint8_t *p, uint32_t n, uint8_t *out)
{
    int ch, i;
    dw_program_t prog;
    if (n >= 4 && p[0] == 0x7D && p[1] == 0x44 && p[2] == 0x47 && p[3] == 0x06) {   /* our own: NAME */
        if (n > 4 + 15)
            return -1;
        for (i = 4; i < (int)n; i++)
            if (p[i] < 32 || p[i] > 95)
                return -1;
        memset(a->edit.name, 0, sizeof a->edit.name);
        memcpy(a->edit.name, p + 4, n - 4);
        a->dirty = 1;
        return 0;
    }
    if (n == 4 && p[0] == 0x7D && p[1] == 0x44 && p[2] == 0x47 && p[3] == 0x09) {   /* our own: the render's load */
        uint32_t peak = a->load_peak;
        a->load_peak = 0;
        peak = peak > 0x3FFFu ? 0x3FFFu : peak;
        out[0] = 0xF0;
        out[1] = 0x7D;
        out[2] = 0x44;
        out[3] = 0x47;
        out[4] = 0x09;
        out[5] = (uint8_t)(peak & 0x7F);
        out[6] = (uint8_t)(peak >> 7);
        out[7] = (uint8_t)(a->load_avg > 127u ? 127u : a->load_avg);
        out[8] = (uint8_t)(a->xruns & 0x7F);
        out[9] = (uint8_t)(a->xruns >> 7 & 0x7F);
        out[10] = 0xF7;
        return 11;
    }
    if (n < 2 || p[0] != 0x42)
        return -1;
    ch = p[1] & 0x0F;
    if (a->set.midi_ch && ch != a->set.midi_ch - 1)   /* omni (0) answers on any channel */
        return -1;
    if ((p[1] & 0xF0) == 0x40 && n == 2)           /* DEVICE ID REQUEST */
        return sysex_short(out, ch, -1);
    if ((p[1] & 0xF0) != 0x30 || n < 4 || p[2] != 0x03)
        return -1;
    switch (p[3]) {
    case 0x10:                                     /* DATA SAVE REQUEST: the edit buffer out */
        if (n != 4)
            return -1;
        sysex_short(out, ch, 0x40);
        for (i = 0; i < DW_NPARAM; i++)
            out[5 + i] = a->told[i] = a->edit.p[i];
        out[5 + DW_NPARAM] = 0xF7;
        return 6 + DW_NPARAM;
    case 0x40:                                     /* DATA LOAD: into the edit buffer, the name kept */
        if (n != 4 + DW_NPARAM)
            return -1;
        prog = a->edit;
        for (i = 0; i < DW_NPARAM; i++)
            prog.p[i] = p[4 + i];
        if (!dw_program_valid(&prog)) {
            dw_app_say(a, "SYSEX", "BAD DATA");
            return 0;
        }
        compare_off(a);
        a->edit = prog;
        a->edited = memcmp(a->edit.p, a->stored.p, DW_NPARAM) != 0;
        a->write_armed = 0;
        push_program(a, &a->edit);
        memcpy(a->told, a->edit.p, DW_NPARAM);
        dw_app_say(a, "SYSEX", "LOADED");
        return 0;
    case 0x41:                                     /* PARAMETER CHANGE: offset, value */
        if (n != 6 || p[4] >= DW_NPARAM)
            return -1;
        dw_app_set_param(a, p[4], p[5]);
        a->told[p[4]] = p[5];                      /* (clamped here: told back its value) */
        return 0;
    case 0x11:                                     /* WRITE REQUEST: the edit buffer to a program of this bank */
        if (n != 5 || p[4] >= DW_PROGRAMS)
            return -1;
        compare_off(a);
        a->prog = p[4];
        a->set.prog = (uint8_t)a->prog;
        return sysex_short(out, ch, write_program(a) == 0 ? 0x21 : 0x22);
    default:
        return -1;
    }
}

int dw_app_tx(dw_app_t *a, uint8_t *out)
{
    int ch = a->set.midi_ch ? a->set.midi_ch - 1 : 0, prog = a->bank_sel * DW_PROGRAMS + a->prog, i, n = 0, first = -1;
    if (prog != a->told_prog) {                    /* another program: its bank select, then its program change */
        if (!a->told_bank_sent) {
            a->told_bank_sent = 1;
            out[0] = (uint8_t)(0xB0 | ch);
            out[1] = 0;
            out[2] = (uint8_t)a->bank_sel;
            return 3;
        }
        told_all(a);
        out[0] = (uint8_t)(0xC0 | ch);
        out[1] = (uint8_t)a->prog;
        return 2;
    }
    for (i = 0; i < DW_NPARAM; i++)
        if (a->told[i] != dw_app_value(a, i)) {
            if (first < 0)
                first = i;
            n++;
        }
    if (!n)
        return 0;
    if (n >= TX_DUMP_AT) {
        sysex_short(out, ch, 0x40);
        for (i = 0; i < DW_NPARAM; i++)
            out[5 + i] = a->told[i] = (uint8_t)dw_app_value(a, i);
        out[5 + DW_NPARAM] = 0xF7;
        return 6 + DW_NPARAM;
    }
    a->told[first] = (uint8_t)dw_app_value(a, first);
    sysex_short(out, ch, 0x41);
    out[5] = (uint8_t)first;
    out[6] = a->told[first];
    out[7] = 0xF7;
    return 8;
}

void dw_app_time(dw_app_t *a, uint32_t ms)
{
    a->now = ms;
    if (a->transport_n != a->transport_seen) {     /* the sequencer started or stopped from outside */
        a->transport_seen = a->transport_n;
        if (a->seq_on != a->transport_on) {
            a->seq_on = a->transport_on;
            a->dirty = 1;
        }
    }
    if (a->msg_until && ms >= a->msg_until) {
        a->msg_until = 0;
        a->dirty = 1;
    }
    if (a->prog_shown_until && ms >= a->prog_shown_until) {
        a->prog_shown_until = 0;
        a->dirty = 1;
    }
    if (a->write_armed && ms - a->write_armed >= WRITE_WINDOW_MS)
        a->write_armed = 0;
    if (a->edit_down && !a->edit_held && ms - a->edit_down >= EDIT_COMPARE_MS) {
        a->edit_held = 1;
        compare_toggle(a);
        a->dirty = 1;
    }
}

int dw_app_lit_buttons(const dw_app_t *a)
{
    int b = 0, p = a->param;
    if (a->page == PAGE_MAIN)
        b |= 1 << BTN_HOME;
    if (a->page == PAGE_GRID || (a->comparing && (a->now / 250u) & 1u))
        b |= 1 << BTN_EDIT;
    if (a->page == PAGE_ENV)
        b |= 1 << BTN_ENV;
    if (a->page == PAGE_GLOBAL)
        b |= 1 << BTN_GLO;
    if (a->arp_on)
        b |= 1 << BTN_ARP;
    if (p >= P_MG_WAVE && p <= P_BEND_VCF)
        b |= 1 << BTN_LFO;
    if (p >= P_DL_TIME && p <= P_DL_LEVEL)
        b |= 1 << BTN_FX;
    if (a->bank_sel)
        b |= 1 << BTN_SEL;
    if (a->edited && (!a->write_armed || (a->now / 150u) & 1u))
        b |= 1 << BTN_SAVE;
    if (a->chord_on)
        b |= 1 << BTN_REC;
    if (a->page == PAGE_SEQ)
        b |= 1 << BTN_SEQ;
    if (a->seq_on)
        b |= 1 << BTN_PLAY;
    if (a->set.octave < 0)
        b |= 1 << BTN_OCTDN;
    if (a->set.octave > 0)
        b |= 1 << BTN_OCTUP;
    return b;
}

void dw_app_init(dw_app_t *a, dw_synth_t *synth, const dw_store_t *store, uint32_t build)
{
    int loaded;
    memset(a, 0, sizeof *a);
    a->synth = synth;
    if (store)
        a->store = *store;
    a->factory_banks = dw_factory_banks();
    loaded = settings_load(a);
    arp_init(&a->arp, arp_emit, synth);
    chord_init(&a->chord, chord_out, a);
    a->chord.cfg = a->set.chord;
    a->arp.cfg = a->set.arp;
    seq_init(&a->seq, seq_emit, seq_tick, a);
    a->seq.cfg = a->set.seq;
    a->bank_loaded = -1;                           /* (dw_app_load_program loads it) */
    if (a->set.build != build) {                   /* a new firmware: A11, and the build kept for the next start */
        a->set.build = build;
        a->set.bank = a->set.prog = 0;
        if (loaded)                                /* (none saved yet: A11 anyway, nothing to write) */
            settings_save(a);
    }
    a->param = HOME_PARAM;
    push(a, CMD_TUNE, a->set.tune + 31, 0, 0);
    dw_app_load_program(a, a->set.bank, a->set.prog);
    told_all(a);
    a->prog_shown_until = 0;
    a->dirty = 1;
}
