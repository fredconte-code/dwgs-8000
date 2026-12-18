/* Copyright (c) 2026 Conte Audio Lab */
#include "extras.h"

#include "dw_libc.h"

enum { R_LATCH = 2, R_RANGE = 3, R_HAS = 0x80, R_FLAGS = R_HAS | 3 << R_RANGE | PX_CHORD | R_LATCH | PX_ARP };
typedef char range_fits_two_bits[ARP_RANGE_MAX <= 4 ? 1 : -1];
typedef char record_bytes[PX_NFIELD - 1 == PX_BYTES ? 1 : -1];   /* the range and the latch in the flags' byte */

void px_defaults(px_set_t *s)
{
    memset(s, 0, sizeof *s);
    arp_defaults(&s->arp);
    seq_defaults(&s->seq);
    chord_defaults(&s->chord);
}

static uint8_t *field_at(px_set_t *s, int field)
{
    if (field >= PX_TRACK && field < PX_SEQ_DIV) {
        seq_track_t *t = &s->seq.t[(field - PX_TRACK) / 4];
        uint8_t *const AT[4] = {&t->steps, &t->pulses, &t->rotate, &t->note};
        return AT[(field - PX_TRACK) % 4];
    }
    switch (field) {
    case PX_ARP_MODE: return &s->arp.mode;
    case PX_ARP_RANGE: return &s->arp.range;
    case PX_TEMPO: return &s->arp.bpm;
    case PX_ARP_DIV: return &s->arp.div;
    case PX_ARP_GATE: return &s->arp.gate;
    case PX_ARP_LATCH: return &s->arp.latch;
    case PX_SEQ_DIV: return &s->seq.div;
    case PX_SEQ_GATE: return &s->seq.gate;
    case PX_KEY: return &s->chord.key;
    case PX_SCALE: return &s->chord.scale;
    case PX_TYPE: return &s->chord.type;
    case PX_VOICING: return &s->chord.voicing;
    default: return 0;
    }
}

static int valid(const px_set_t *s)
{
    return arp_cfg_valid(&s->arp) && seq_cfg_valid(&s->seq) && chord_cfg_valid(&s->chord);
}

int px_get(const px_set_t *s, int field)
{
    px_set_t copy = *s;
    const uint8_t *at = field_at(&copy, field);
    return at ? *at : 0;
}

int px_set(px_set_t *s, int field, int value)
{
    px_set_t to = *s;
    uint8_t *at = field_at(&to, field);
    if (!at || value < 0 || value > 255)
        return 0;
    *at = (uint8_t)value;
    if (field >= PX_TRACK && field < PX_SEQ_DIV && (field - PX_TRACK) % 4 == 0 && value) {   /* a shorter track */
        seq_track_t *t = &to.seq.t[(field - PX_TRACK) / 4];
        t->pulses = t->pulses > t->steps ? t->steps : t->pulses;
        t->rotate = t->rotate >= t->steps ? (uint8_t)(t->steps - 1u) : t->rotate;
    }
    if (!valid(&to))
        return 0;
    *s = to;
    return 1;
}

int px_same(const px_set_t *a, const px_set_t *b)
{
    int f;
    for (f = 0; f < PX_NFIELD; f++)
        if (px_get(a, f) != px_get(b, f))
            return 0;
    return a->on == b->on;
}

void px_pack(uint8_t *r, const px_set_t *s)
{
    int f;
    *r++ = (uint8_t)(R_HAS | (s->on & (PX_ARP | PX_CHORD)) | (s->arp.latch ? R_LATCH : 0) | (s->arp.range - 1) << R_RANGE);
    for (f = 0; f < PX_NFIELD; f++)
        if (f != PX_ARP_RANGE && f != PX_ARP_LATCH)
            *r++ = (uint8_t)px_get(s, f);
}

int px_unpack(const uint8_t *r, px_set_t *s)
{
    const uint8_t flags = *r++;
    px_set_t got;
    int f;
    if (!(flags & R_HAS) || (flags & ~R_FLAGS))
        return 0;
    px_defaults(&got);
    for (f = 0; f < PX_NFIELD; f++)                  /* (a track's steps come before what must fit them) */
        if (!px_set(&got, f, f == PX_ARP_RANGE ? (flags >> R_RANGE & 3) + 1 : f == PX_ARP_LATCH ? (flags & R_LATCH) != 0 : *r++))
            return 0;
    got.on = flags & (PX_ARP | PX_CHORD);
    *s = got;
    return 1;
}

void px_use_init(px_use_t *u, const px_set_t *own)
{
    u->own = *own;
    u->in_preset = 0;
}

void px_arrive(px_use_t *u, const px_set_t *preset, px_set_t *live)
{
    if (!u->in_preset)
        u->own = *live;
    else if (!preset)
        *live = u->own;
    if (preset)
        *live = *preset;
    u->in_preset = preset != 0;
}

void px_taken(px_use_t *u) { u->in_preset = 1; }

void px_leave(px_use_t *u, px_set_t *live)
{
    if (u->in_preset)
        *live = u->own;
    u->in_preset = 0;
}

const px_set_t *px_own(const px_use_t *u, const px_set_t *live) { return u->in_preset ? &u->own : live; }
