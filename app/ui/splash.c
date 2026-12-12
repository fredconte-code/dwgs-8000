/* Copyright (c) 2026 Conte Audio Lab */
/* The boot screen: the DWGS-8000 logotype drawn from vectors, and the sixteen DWGS waves from the user's wave ROMs as
 * the panel's OSC WAVEFORM print. No bitmap: every pixel is computed when its band is drawn.
 *
 * The DWGS-8000 logotype, Conte Audio Lab's drawing: upright letters with chamfered corners, a line of one width along
 * each outline and slot, then slanted. The line's corners are mitred, so it has no curve. */
#include "splash.h"

#include "dw_math.h"
#include "gfx.h"

#define C_BG RGB(7, 8, 11)
#define C_BLUE RGB(64, 140, 255)
#define C_GREY RGB(120, 128, 142)
#define C_DIM RGB(78, 84, 96)
#define MAKER_Y 226           /* the maker's name, small, at the foot */

#define SHEAR 0.38f           /* the slant: x moves right by SHEAR per unit up */
#define BASE 316.0f           /* the baseline, which the slant leaves in place */
#define LINE 10.2f            /* the line's width; the cap height is 290 between the line's centres */
#define NPOLY 15
#define NVERT 125
#define MAXN 24               /* the most vertices in one polygon (the S) */

/* the line's centre, upright, polygon after polygon */
static const uint8_t POLY_N[NPOLY] = {6, 4, 13, 16, 24, 4, 14, 4, 4, 8, 4, 8, 4, 8, 4};
static const float POLY_V[NVERT][2] = {
    {25, 26}, {127, 26}, {181, 80}, {181, 262}, {127, 316}, {25, 316},                                     /* D */
    {91.5f, 81}, {114.5f, 81}, {114.5f, 261}, {91.5f, 261},
    {205, 26}, {270, 26}, {299, 167}, {315, 26}, {379, 26}, {411, 168}, {425, 26}, {493, 26}, {459, 316},  /* W */
    {386, 316}, {357, 188}, {341, 316}, {267, 316},
    {575, 26}, {654, 26}, {690, 62}, {690, 81}, {603, 81}, {603, 261}, {649, 261}, {649, 196}, {626, 196}, /* G */
    {626, 141}, {690, 141}, {690, 280}, {654, 316}, {575, 316}, {539, 280}, {539, 62},
    {772, 26}, {851, 26}, {887, 62}, {887, 96}, {823, 96}, {823, 81}, {800, 81}, {800, 141}, {823, 141},    /* S */
    {823, 126}, {887, 126}, {887, 280}, {851, 316}, {772, 316}, {736, 280}, {736, 246}, {800, 246},
    {800, 261}, {823, 261}, {823, 201}, {800, 201}, {800, 216}, {736, 216}, {736, 62},
    {931, 147.5f}, {1027, 147.5f}, {1027, 194.5f}, {931, 194.5f},                                         /* - */
    {1115, 26}, {1194, 26}, {1230, 62}, {1230, 145}, {1199, 171}, {1230, 197}, {1230, 280}, {1194, 316},   /* 8 */
    {1115, 316}, {1079, 280}, {1079, 197}, {1110, 171}, {1079, 145}, {1079, 62},
    {1143, 81}, {1166, 81}, {1166, 141}, {1143, 141},
    {1143, 201}, {1166, 201}, {1166, 261}, {1143, 261},
    {1311, 26}, {1390, 26}, {1426, 62}, {1426, 280}, {1390, 316}, {1311, 316}, {1275, 280}, {1275, 62},    /* 0 */
    {1339, 81}, {1362, 81}, {1362, 261}, {1339, 261},
    {1508, 26}, {1587, 26}, {1623, 62}, {1623, 280}, {1587, 316}, {1508, 316}, {1472, 280}, {1472, 62},    /* 0 */
    {1536, 81}, {1559, 81}, {1559, 261}, {1536, 261},
    {1705, 26}, {1784, 26}, {1820, 62}, {1820, 280}, {1784, 316}, {1705, 316}, {1669, 280}, {1669, 62},    /* 0 */
    {1733, 81}, {1756, 81}, {1756, 261}, {1733, 261},
};

/* slanted, the line's two edges: each polygon's outside and inside, and the outside's bounds */
static float edge_out[NVERT][2], edge_in[NVERT][2];
static float bounds[NPOLY][4];
static float word[4];         /* the whole logotype's bounds */
static int ready;

/* polygon p (n vertices) with every edge moved `d` outward, joined by mitres */
static void offset(const float (*p)[2], int n, float d, float (*out)[2])
{
    int i;
    float area = 0.0f, s;
    for (i = 0; i < n; i++)
        area += p[i][0] * p[(i + 1) % n][1] - p[(i + 1) % n][0] * p[i][1];
    s = area > 0.0f ? -d : d;                           /* the outward normal's side for this winding */
    for (i = 0; i < n; i++) {
        const float *a = p[(i + n - 1) % n], *b = p[i], *c = p[(i + 1) % n];
        float ux = b[0] - a[0], uy = b[1] - a[1], vx = c[0] - b[0], vy = c[1] - b[1];
        float lu = dw_sqrtf(ux * ux + uy * uy), lv = dw_sqrtf(vx * vx + vy * vy);
        float ax, ay, bx, by, den, t;
        ux /= lu;
        uy /= lu;
        vx /= lv;
        vy /= lv;
        ax = a[0] - uy * s;                             /* a point on each moved edge */
        ay = a[1] + ux * s;
        bx = b[0] - vy * s;
        by = b[1] + vx * s;
        den = ux * vy - uy * vx;
        t = ((bx - ax) * vy - (by - ay) * vx) / den;
        out[i][0] = ax + t * ux;
        out[i][1] = ay + t * uy;
    }
}

static void prepare(void)
{
    float slanted[MAXN][2];
    int i, k, v = 0;
    word[0] = word[1] = 1e9f;
    word[2] = word[3] = -1e9f;
    for (i = 0; i < NPOLY; v += POLY_N[i], i++) {
        int n = POLY_N[i];
        for (k = 0; k < n; k++) {
            slanted[k][0] = POLY_V[v + k][0] - SHEAR * (POLY_V[v + k][1] - BASE);
            slanted[k][1] = POLY_V[v + k][1];
        }
        offset(slanted, n, LINE * 0.5f, &edge_out[v]);
        offset(slanted, n, -LINE * 0.5f, &edge_in[v]);
        bounds[i][0] = bounds[i][1] = 1e9f;
        bounds[i][2] = bounds[i][3] = -1e9f;
        for (k = 0; k < n; k++) {
            const float *q = edge_out[v + k];
            bounds[i][0] = q[0] < bounds[i][0] ? q[0] : bounds[i][0];
            bounds[i][1] = q[1] < bounds[i][1] ? q[1] : bounds[i][1];
            bounds[i][2] = q[0] > bounds[i][2] ? q[0] : bounds[i][2];
            bounds[i][3] = q[1] > bounds[i][3] ? q[1] : bounds[i][3];
        }
        for (k = 0; k < 4; k++)
            word[k] = k < 2 ? (bounds[i][k] < word[k] ? bounds[i][k] : word[k])
                            : (bounds[i][k] > word[k] ? bounds[i][k] : word[k]);
    }
    ready = 1;
}

/* how much of a pixel `k` units wide centred on (x, y) lies inside polygon p, from its signed distance to the edges */
static float cover(const float (*p)[2], int n, float x, float y, float k)
{
    int i, in = 0;
    float best = 1e18f, d;
    for (i = 0; i < n; i++) {
        const float *a = p[i], *b = p[(i + 1) % n];
        float dx = b[0] - a[0], dy = b[1] - a[1];
        float t = ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy);
        float qx, qy;
        if ((a[1] > y) != (b[1] > y) && x < a[0] + (y - a[1]) * dx / dy)
            in = !in;
        t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
        qx = a[0] + t * dx - x;
        qy = a[1] + t * dy - y;
        d = qx * qx + qy * qy;
        best = d < best ? d : best;
    }
    d = dw_sqrtf(best) / k;
    d = in ? 0.5f + d : 0.5f - d;
    return d < 0.0f ? 0.0f : d > 1.0f ? 1.0f : d;
}

#define LOGO_W 228            /* px */
#define LOGO_CY 72            /* px: the logotype's centre */

static void logo(void)
{
    float k;
    int x, y, left, top, h;
    if (!ready)
        prepare();
    k = (word[2] - word[0]) / LOGO_W;                   /* units a pixel */
    h = (int)((word[3] - word[1]) / k) + 1;
    left = (GFX_W - LOGO_W) / 2;
    top = LOGO_CY - h / 2;
    if (!gfx_band_hits(top - 1, h + 2))
        return;
    for (y = top - 1; y <= top + h; y++) {
        if (!gfx_band_hits(y, 1))
            continue;
        for (x = left - 1; x <= left + LOGO_W; x++) {
            float u = word[0] + ((float)(x - left) + 0.5f) * k, v = word[1] + ((float)(y - top) + 0.5f) * k, a = 0.0f;
            int i, first = 0;
            for (i = 0; i < NPOLY; first += POLY_N[i], i++) {
                float c;
                if (u < bounds[i][0] - k || u > bounds[i][2] + k || v < bounds[i][1] - k || v > bounds[i][3] + k)
                    continue;
                c = cover(&edge_out[first], POLY_N[i], u, v, k) * (1.0f - cover(&edge_in[first], POLY_N[i], u, v, k));
                a = c > a ? c : a;
            }
            if (a > 0.0f)
                gfx_pixel(x, y, gfx_mix(C_BG, C_BLUE, (int)(a * 256.0f)));
        }
    }
}

#define CELL_W 25
#define CELL_H 18
#define CELL_GAP 3
#define WAVES_Y 140
#define ROW_STEP (CELL_H + 14)
#define TABLE5_OFF (2048 + 2048 + 1024 + 1024 + 512)   /* the wave's sixth octave table: 512 samples, ~10 harmonics */
#define TABLE5_N 512

/* one wave as a column trace: each column lit from its lowest to its highest sample (joined to the last) */
static void wave(const uint8_t *t, int x0, int y0)
{
    int c, prev = -1;
    for (c = 0; c < CELL_W; c++) {
        int j0 = c * TABLE5_N / CELL_W, j1 = (c + 1) * TABLE5_N / CELL_W, j, lo = 1 << 20, hi = -1;
        for (j = j0; j < j1; j++) {
            int yy = (255 - t[j]) * (CELL_H - 1);       /* in 1/255 px */
            lo = yy < lo ? yy : lo;
            hi = yy > hi ? yy : hi;
        }
        if (prev >= 0) {
            lo = prev < lo ? prev : lo;
            hi = prev > hi ? prev : hi;
        }
        prev = (255 - t[j1 - 1]) * (CELL_H - 1);
        {
            int ya = lo / 255, yb = hi / 255, yy;
            int fa = 255 - lo % 255, fb = hi % 255 + 1;    /* the ends' coverage */
            for (yy = ya; yy <= yb; yy++) {
                int a = yy == ya && yy != yb ? fa : yy == yb && yy != ya ? fb : 255;
                gfx_pixel(x0 + c, y0 + yy, gfx_mix(C_BG, C_BLUE, (a * 256 + 128) / 255));
            }
        }
    }
}

static void waves(const dw_rom_t *rom)
{
    int i;
    const int span = 8 * CELL_W + 7 * CELL_GAP, x_first = (GFX_W - span) / 2;
    if (!gfx_band_hits(WAVES_Y, 2 * ROW_STEP))
        return;
    for (i = 0; i < 16; i++) {
        int x0 = x_first + (i % 8) * (CELL_W + CELL_GAP), y0 = WAVES_Y + (i / 8) * ROW_STEP;
        char n[3] = {(char)(i >= 9 ? '1' : '0' + i + 1), (char)(i >= 9 ? '0' + i - 9 : 0), 0};
        wave(rom->waves + i * 8192 + TABLE5_OFF, x0, y0);
        gfx_text_center(x0 + CELL_W / 2, y0 + CELL_H + 3, n, C_GREY, 1);
    }
}

void splash_draw(const dw_rom_t *rom, uint16_t *px, int y0, int h)
{
    gfx_band(px, y0, h);
    gfx_rect(0, y0, GFX_W, h, C_BG);
    logo();
    gfx_text_center(GFX_W / 2, LOGO_CY + 34, "DIGITAL WAVEFORM SYNTHESIZER", C_GREY, 1);
    if (rom)
        waves(rom);
    gfx_text_center(GFX_W / 2, MAKER_Y, "CONTE AUDIO LAB", C_DIM, 1);
}
