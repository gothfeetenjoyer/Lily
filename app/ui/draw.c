/* SPDX-License-Identifier: MPL-2.0 */
/* The drawing board: a 120 x 120 scene of 16 colours that the screen doubles, the small letters (3 x 5, in the scene),
 * the big ones (DotGothic16, at the screen's own size, put on last), the soft noise. Part of ui/paint.c. */
#define W 120
#define H 120
static uint8_t scn[W * H] PLAT_POOL __attribute__((aligned(4)));     /* the scene: colours 0..15 (with a palette in the high bits: PAYSAGES) */
static uint8_t seen[W * H] PLAT_POOL __attribute__((aligned(4)));    /* what the screen shows: only the bands that changed go out */

/* the frame being drawn: the music, seen from the drawings */
typedef struct { float age; uint8_t m; uint8_t n; } nt_t;
static struct {
    float T;                             /* seconds, the wind's clock */
    float be;                            /* beats since the music began */
    float beat;                          /* a beat, seconds */
    float bar;                           /* a bar, seconds */
    int w, k, play;                      /* 0 the rice field, 1 the tower; the landscape; playing */
    float lum, drone, drums, breath;
    float b_age, k_age, s_age, lead;     /* seconds since the bass, the kick, the snare; the melody: > 0 it sings, since */
    int nn;
    nt_t nt[10];                         /* the motif's and the player's last notes */
    uint32_t po;                         /* the palette */
} z;

typedef struct { uint8_t ink, lt, mid, dim, on, ac, hit, line, g[8]; } role_t;   /* who wears which colour */
static const role_t ROLE[2] = {{12, 13, 14, 5, 10, 9, 11, 12, {4, 5, 6, 7, 8, 9, 10, 11}},
                               {0, 8, 6, 2, 5, 15, 15, 1, {0, 12, 12, 13, 13, 14, 14, 8}}};
static const role_t *R = &ROLE[0];

#define TAU 6.2831853f
#define PIF 3.14159265f
static inline float sn(float r) { return lm_sin(r); }
static inline float cs(float r) { return lm_cos(r); }
static inline float ex(float x) { return lm_exp(x); }      /* e^x, x <= 0 mostly */
static inline float mixf(float a, float b, float k) { return a + (b - a) * k; }
static inline int32_t rnd_i(float v) { return (int32_t)(v + (v < 0.0f ? -0.5f : 0.5f)); }
static inline int32_t flo(float v) { int32_t i = (int32_t)v; return v < (float)i ? i - 1 : i; }
static float sqf(float x)                /* square root, to 1e-4 of it */
{
    union { float f; uint32_t u; } r;
    float y;
    if (x <= 0.0f)
        return 0.0f;
    r.f = x;
    r.u = 0x5F375A86u - (r.u >> 1);
    y = r.f * (1.5f - 0.5f * x * r.f * r.f);
    return x * y * (1.5f - 0.5f * x * y * y);
}

static inline void px(int32_t x, int32_t y, uint32_t c)
{
    if ((uint32_t)x < W && (uint32_t)y < H)
        scn[y * W + x] = (uint8_t)c;
}
#define PX(x, y, c) px((int32_t)(x), (int32_t)(y), (uint32_t)(c))
static inline uint32_t G(float v) { return R->g[clamp(rnd_i(v * 7.0f), 0, 7)]; }   /* the grass's shades, 0..1 */

static void line(float ax, float ay, float bx, float by, uint32_t c)
{
    int32_t x0 = rnd_i(ax), y0 = rnd_i(ay), x1 = rnd_i(bx), y1 = rnd_i(by);
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy, q, n;
    for (n = 0; n < 400; n++) {
        px(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        q = 2 * e;
        if (q >= dy) { e += dy; x0 += sx; }
        if (q <= dx) { e += dx; y0 += sy; }
    }
}
static void box(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c)
{
    int32_t i, j;
    for (j = y < 0 ? 0 : y; j < y + h && j < H; j++)
        for (i = x < 0 ? 0 : x; i < x + w && i < W; i++)
            scn[j * W + i] = (uint8_t)c;
}

/* the soft noise: a 64 x 64 board that repeats, smoothed */
static float nz(float x, float y)
{
    int32_t i = flo(x), j = flo(y);
    float f = x - (float)i, g = y - (float)j, a = f * f * (3.0f - 2.0f * f), b = g * g * (3.0f - 2.0f * g);
    const uint8_t *p = NZ + ((j & 63) << 6), *q = NZ + (((j + 1) & 63) << 6);
    float n0 = mixf(p[i & 63], p[(i + 1) & 63], a), n1 = mixf(q[i & 63], q[(i + 1) & 63], a);
    return mixf(n0, n1, b) * (1.0f / 255.0f);
}
static void nzrow(float *o, int32_t n, float x, float dx, float y, float k)   /* o[i] += k * nz(x + i dx, y), dx small */
{
    int32_t i, j = flo(y), at = 0, c = -999999;
    float g = y - (float)j, b = g * g * (3.0f - 2.0f * g), l = 0.0f, r = 0.0f;
    const uint8_t *p = NZ + ((j & 63) << 6), *q = NZ + (((j + 1) & 63) << 6);
    k *= 1.0f / 255.0f;
    for (i = 0; i < n; i++) {
        float f;
        at = flo(x);
        if (at != c) {
            c = at;
            l = mixf(p[at & 63], q[at & 63], b) * k;
            r = mixf(p[(at + 1) & 63], q[(at + 1) & 63], b) * k - l;
        }
        f = x - (float)at;
        o[i] += l + r * f * f * (3.0f - 2.0f * f);
        x += dx;
    }
}
static const float BAY[16] = {0.03125f, 0.53125f, 0.15625f, 0.65625f, 0.78125f, 0.28125f, 0.90625f, 0.40625f,
                              0.21875f, 0.71875f, 0.09375f, 0.59375f, 0.96875f, 0.46875f, 0.84375f, 0.34375f};
static inline float dith(int32_t x, int32_t y) { return BAY[(y & 3) * 4 + (x & 3)]; }

/* ---- UTF-8 ---- */
uint32_t paint_utf(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    uint32_t c = *p++;
    if (c >= 0xE0u && p[0] && p[1]) {
        c = (c & 15u) << 12 | (p[0] & 63u) << 6 | (p[1] & 63u);
        p += 2;
    } else if (c >= 0xC0u && p[0])
        c = (c & 31u) << 6 | (*p++ & 63u);
    *s = (const char *)p;
    return c;
}
static int32_t ulen(const char *s) { int32_t n = 0; while (*s) { paint_utf(&s); n++; } return n; }

#define utf paint_utf

/* ---- the small letters ---- */
static const struct { uint16_t c; char b, a; } ACC[] = {{0xC9, 'E', '/'}, {0xC8, 'E', '\\'}, {0xCA, 'E', '^'}, {0xD4, 'O', '^'},
    {0xDB, 'U', '^'}, {0xC2, 'A', '^'}, {0xC0, 'A', '\\'}, {0xC7, 'C', ','}, {0xCE, 'I', '^'}, {0x14C, 'O', '-'}};
static uint32_t accent(uint32_t *c)
{
    uint32_t i;
    for (i = 0; i < sizeof ACC / sizeof ACC[0]; i++)
        if (ACC[i].c == *c) {
            *c = (uint8_t)ACC[i].b;
            return (uint8_t)ACC[i].a;
        }
    return 0;
}
static int32_t txt(const char *s, int32_t x, int32_t y, uint32_t c)
{
    while (*s) {
        uint32_t ch = utf(&s), a = accent(&ch), g = ch < 128u ? F35[ch] : 0u, i;
        for (i = 0; i < 15u; i++)
            if (g >> (14u - i) & 1u)
                px(x + (int32_t)(i % 3u), y + (int32_t)(i / 3u), c);
        if (a == '/') { px(x + 1, y - 2, c); px(x + 2, y - 2, c); }
        else if (a == '\\') { px(x, y - 2, c); px(x + 1, y - 2, c); }
        else if (a == '-') box(x, y - 2, 3, 1, c);
        else if (a == '^') { px(x + 1, y - 3, c); px(x, y - 2, c); px(x + 2, y - 2, c); }
        else if (a == ',') px(x + 1, y + 5, c);
        x += 4;
    }
    return x;
}
static int32_t tl(const char *s) { return ulen(s) * 4 - 1; }
static void mid(const char *s, float x, int32_t y, uint32_t c) { txt(s, rnd_i(x - (float)tl(s) * 0.5f), y, c); }
static void chip(const char *s, int32_t x, int32_t y, int on)
{
    const char *p = s;
    int32_t a = 0;
    while (*p) {
        uint32_t c = utf(&p);
        if (accent(&c))
            a = 1;
    }
    box(x, y - a, tl(s) + 4, 9 + a, on ? R->on : R->ink);
    txt(s, x + 2, y + 2, on ? R->ink : R->lt);
}

/* ---- the big letters: a list, put on the screen's own pixels when the scene goes out ---- */
#define NTQ 40
static struct { char s[40]; int16_t x, y; uint8_t c, k, n; } tq[NTQ];
static int32_t tqn;
static const glyph_t *big(uint32_t c)
{
    int32_t a = 0, b = NGL - 1;
    while (a <= b) {
        int32_t m = (a + b) / 2;
        if (GL[m].c == c)
            return &GL[m];
        if (GL[m].c < c)
            a = m + 1;
        else
            b = m - 1;
    }
    return 0;
}
static void say(const char *s, int32_t x, int32_t y, uint32_t c, int32_t k, int32_t n)
{
    uint32_t i;
    if (tqn >= NTQ || n <= 0)
        return;
    for (i = 0; i < sizeof tq[0].s - 1u && s[i]; i++)
        tq[tqn].s[i] = s[i];
    tq[tqn].s[i] = 0;
    tq[tqn].x = (int16_t)x;
    tq[tqn].y = (int16_t)y;
    tq[tqn].c = (uint8_t)c;
    tq[tqn].k = (uint8_t)k;
    tq[tqn].n = (uint8_t)n;
    tqn++;
}
static int32_t wide(const char *s, int32_t k, int32_t n)
{
    int32_t w = 0;
    while (*s && n-- > 0) {
        const glyph_t *g = big(utf(&s));
        w += (g ? g->w : 8) * k;
    }
    return w;
}

/* ---- the scene onto the screen, ten bands ---- */
#define BAND 24
static uint16_t strip_px[2][240 * BAND] PLAT_POOL;   /* one goes out while the other is drawn */
static uint8_t said[10];                 /* a band that had big letters: drawn again when they go */
static void letters(uint16_t *out, int32_t y0, uint32_t po)
{
    int32_t q;
    for (q = 0; q < tqn; q++) {
        const char *s = tq[q].s;
        int32_t x = tq[q].x, k = tq[q].k, n = tq[q].n, i, j, a, b;
        uint16_t c = PAL[po][tq[q].c & 15u];
        if (tq[q].y >= y0 + BAND || tq[q].y + 20 * k <= y0)
            continue;
        for (; *s && n > 0; n--) {
            const glyph_t *g = big(utf(&s));
            if (!g) {
                x += 8 * k;
                continue;
            }
            for (j = 0; j < 20; j++) {
                uint32_t r = g->r[j];
                int32_t yy = tq[q].y + j * k - y0;
                if (!r || yy + k <= 0 || yy >= BAND)
                    continue;
                for (i = 0; i < 16; i++)
                    if (r >> (15 - i) & 1u)
                        for (b = 0; b < k; b++)
                            for (a = 0; a < k; a++) {
                                int32_t X = x + i * k + a, Y = yy + b;
                                if ((uint32_t)X < 240u && (uint32_t)Y < BAND)
                                    out[Y * 240 + X] = c;
                            }
            }
            x += g->w * k;
        }
    }
}
static void show(void)
{
    static uint32_t was = 99, turn;
    int32_t b, x, y, q;
    int all = was != z.po;                               /* (other colours: everything) */
    was = z.po;
    ui.bands = 0;
    for (b = 0; b < 10; b++) {
        const uint8_t *s = scn + b * (BAND / 2) * W;
        uint8_t *o = seen + b * (BAND / 2) * W;
        uint16_t *out;
        const uint16_t *pal;
        int big_ = 0;
        for (q = 0; q < tqn; q++)
            if (tq[q].y < (b + 1) * BAND && tq[q].y + 20 * tq[q].k > b * BAND)
                big_ = 1;
        if (!all && !big_ && !said[b]) {
            const uint32_t *a = (const uint32_t *)(const void *)s, *c = (const uint32_t *)(const void *)o;
            for (x = 0; x < W * BAND / 8 && a[x] == c[x]; x++)
                ;
            if (x == W * BAND / 8)
                continue;
        }
        said[b] = (uint8_t)big_;
        turn ^= 1u;
        out = strip_px[turn];
        pal = PAL[z.po];
        for (y = 0; y < BAND / 2; y++) {
            uint16_t *d = out + y * 480;
            for (x = 0; x < W; x++) {
                uint32_t v = s[y * W + x];
                uint16_t c = pal[v & 0x7Fu];             /* (the high bits: another landscape's, PAYSAGES) */
                d[2 * x] = d[2 * x + 1] = d[240 + 2 * x] = d[241 + 2 * x] = c;
                o[y * W + x] = (uint8_t)v;
            }
        }
        if (big_)
            letters(out, b * BAND, z.po);
        paint_blit((uint32_t)(b * BAND), BAND, out);
        ui.bands++;
        keys_now();
    }
}
