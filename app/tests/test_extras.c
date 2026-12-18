/* Copyright (c) 2026 Conte Audio Lab */
/* A preset's extras (ui/extras.c): every setting there and back, the records that must not be used (none, damaged),
 * and the player's own extras across presets with and without. */
#include <stdio.h>
#include <string.h>

#include "extras.h"

static int checks, fails;
#define CHECK(c, ...)                                  \
    do {                                               \
        checks++;                                      \
        if (!(c)) {                                    \
            fails++;                                   \
            printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__);                       \
            printf("\n");                              \
        }                                              \
    } while (0)

static px_set_t with(int tempo, uint8_t on)      /* the defaults at a tempo */
{
    px_set_t s;
    px_defaults(&s);
    px_set(&s, PX_TEMPO, tempo);
    s.on = on;
    return s;
}

static int tempo(const px_set_t *s) { return px_get(s, PX_TEMPO); }

static void there_and_back(const uint8_t *v, uint8_t on)
{
    px_set_t s = with(120, on), back;
    uint8_t r[PX_BYTES];
    int f;
    for (f = 0; f < PX_NFIELD; f++)
        CHECK(px_set(&s, f, v[f]), "setting %d takes %d", f, v[f]);
    px_pack(r, &s);
    memset(&back, 0, sizeof back);
    CHECK(px_unpack(r, &back), "a record");
    for (f = 0; f < PX_NFIELD; f++)
        CHECK(px_get(&back, f) == v[f], "setting %d: %d, want %d", f, px_get(&back, f), v[f]);
    CHECK(back.on == on && px_same(&s, &back), "on: %d", back.on);
}

static void records(void)
{
    static const uint8_t HIGH[PX_NFIELD] = {3, 4, 171, 5, 85, 1, 32, 32, 31, 127, 1, 0, 0, 0, 12, 5, 11, 99, 7, 7, 6, 60, 1,
                                            35, 9, 6, 4, 5};
    static const uint8_t LOW[PX_NFIELD] = {0, 1, 40, 0, 10, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 10, 0, 0, 0, 0};
    const px_set_t s = with(120, PX_ARP);
    px_set_t back = with(77, 0);
    uint8_t r[PX_BYTES], damaged[PX_BYTES];
    uint32_t i;
    there_and_back(HIGH, PX_ARP | PX_CHORD);
    there_and_back(LOW, 0);
    there_and_back(HIGH, PX_CHORD);
    px_pack(r, &s);
    for (i = 0; i < PX_BYTES; i++) {
        memcpy(damaged, r, sizeof r);
        damaged[i] = 255;
        CHECK(!px_unpack(damaged, &back) && tempo(&back) == 77, "byte %u out of its range", (unsigned)i);
    }
    memset(r, 0, sizeof r);
    CHECK(!px_unpack(r, &back), "zeros: the preset has none");
    memset(r, 0xFF, sizeof r);
    CHECK(!px_unpack(r, &back) && tempo(&back) == 77 && !back.on, "an erased flash's bytes");
    CHECK(!px_set(&back, PX_NFIELD, 1) && !px_set(&back, -1, 1) && !px_set(&back, PX_TEMPO, 300), "no such setting");
}

static void presets(void)
{
    const px_set_t a = with(90, PX_ARP), b = with(150, PX_CHORD);
    px_set_t live = with(120, 0);
    px_use_t u;
    px_use_init(&u, &live);
    px_arrive(&u, 0, &live);
    CHECK(tempo(&live) == 120, "a preset without extras changes nothing");
    px_set(&live, PX_TEMPO, 125);                /* the player's own changed, between presets without extras */
    px_arrive(&u, 0, &live);
    CHECK(tempo(&live) == 125 && px_own(&u, &live) == &live, "and what is changed there stays");
    px_arrive(&u, &a, &live);
    CHECK(px_same(&live, &a) && u.in_preset, "a preset's extras");
    live.on = 0;                                 /* changed there, not saved */
    px_arrive(&u, &b, &live);
    CHECK(px_same(&live, &b) && tempo(px_own(&u, &live)) == 125, "another's, the player's own still kept");
    px_arrive(&u, 0, &live);
    CHECK(tempo(&live) == 125 && !live.on && !u.in_preset, "the player's own again");

    live = with(200, PX_ARP);                    /* set up on a preset without extras, then saved in it */
    px_taken(&u);
    CHECK(tempo(&live) == 200 && tempo(px_own(&u, &live)) == 125, "saved: in use as they are");
    px_arrive(&u, 0, &live);
    CHECK(tempo(&live) == 125 && !live.on, "what was saved in a preset stays in it");

    px_arrive(&u, &a, &live);
    px_leave(&u, &live);
    CHECK(tempo(&live) == 125 && !u.in_preset, "the presets' extras off: the player's own");
    px_set(&live, PX_TEMPO, 60);
    px_leave(&u, &live);
    CHECK(tempo(&live) == 60, "off already: nothing changes");
}

int main(void)
{
    records();
    presets();
    printf("extras: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
