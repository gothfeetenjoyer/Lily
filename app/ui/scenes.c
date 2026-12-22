/* SPDX-License-Identifier: MPL-2.0 */
/* The two landscapes and who lives in them: the rice field (green), the telecom tower (blue), the bird that is the drone,
 * the grass, the flags, the kites, the CD player, the green apple. Everything moves to the notes. Part of ui/paint.c. */

static float at2(float y, float x)       /* atan2, to 0.005 */
{
    float ax = lm_abs(x), ay = lm_abs(y), a, s, r;
    if (ax + ay < 1e-6f)
        return 0.0f;
    a = lm_min(ax, ay) / lm_max(ax, ay);
    s = a * a;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax)
        r = 1.5707964f - r;
    if (x < 0.0f)
        r = PIF - r;
    return y < 0.0f ? -r : r;
}
static float wrapf(float v, float m) { v -= (float)flo(v / m) * m; return v; }   /* v modulo m, never negative */
static float glow_t[242];                /* 1 - r / 62 for r2 = 16 i: the light behind the tower */
static void scenes_init(void)
{
    int32_t i;
    for (i = 0; i < 242; i++)
        glow_t[i] = lm_max(0.0f, 1.0f - sqf((float)(i * 16)) / 62.0f);
}
static inline float glow_at(float dx, float dy) { float r2 = dx * dx + dy * dy; return r2 >= 3844.0f ? 0.0f : glow_t[(int32_t)(r2 * 0.0625f)]; }

/* ---- the bird: it glides, beats its wings on the beat, climbs when the drone opens ---- */
static void bird(float x, float y, float s, float flap, float bank, uint32_t c, uint32_t sh, uint32_t tip)
{
    int32_t d, i, j, k, n = (int32_t)(20.0f * s);
    for (d = -1; d <= 1; d += 2)
        for (i = 0; i <= n; i++) {
            float u = (float)i / (20.0f * s), lift = flap * u * (1.15f - 0.45f * u) * 11.0f * s + sn(u * PIF) * 3.2f * s * (flap > -0.2f ? 1.0f : 0.4f);
            float bx = x + (float)d * (2.0f * s + (float)i * (1.0f - 0.18f * lm_abs(flap))), by = y - lift + (float)d * bank * u * 6.0f * s;
            int32_t th = rnd_i((1.0f - u) * 3.6f * s + 0.6f);
            if (th < 1)
                th = 1;
            for (k = 0; k < th; k++)
                PX(bx, by + (float)k, u > 0.74f ? tip : k == th - 1 && th > 1 ? sh : c);
        }
    for (j = 0; j <= (int32_t)(7.0f * s); j++) {
        float jj = -3.0f * s + (float)j;
        int32_t w = rnd_i((1.0f - lm_abs(jj) / (5.0f * s)) * 2.4f * s);
        if (w < 1)
            w = 1;
        for (i = -w; i <= w; i++)
            PX(x + (float)i, y + 1.0f + jj * 0.7f, i > 0 ? sh : c);
    }
    PX(x, y - 2.6f * s, tip);
    PX(x, y - 3.4f * s, tip);
}
static void sprite(const char *const *r, int32_t n, float x, float y, const uint8_t col[4])   /* '1'..'4': col */
{
    int32_t i, j;
    for (j = 0; j < n; j++)
        for (i = 0; r[j][i]; i++)
            if (r[j][i] != '.')
                PX(x + (float)i, y + (float)j, col[r[j][i] - '1']);
}
static void perched(float x, float y, uint32_t c, uint32_t sh, uint32_t tip, int32_t hop)
{
    static const char *const P[8] = {"..11...", ".1111..", "31111..", "..1112.", "..11122", "...1222", "....1..", "....1.."};
    uint8_t col[4] = {(uint8_t)c, (uint8_t)sh, (uint8_t)tip, 0};
    sprite(P, 8, x - 3.0f, y - 7.0f - (float)hop, col);
}
static void bird_pose(float *flap, float *up)
{
    float q = wrapf(z.be, 4.0f);
    *flap = q < 2.0f && z.play ? cs(q * TAU) : 0.32f + 0.12f * sn(z.T * 1.7f);
    *up = lm_clamp(z.drone * (0.35f + 0.65f * z.breath), 0.0f, 1.0f);
}

/* ---- the plane's trail: it grows while the melody sings ---- */
static void contrail(int32_t y0, float sl, uint32_t c1, uint32_t c2, uint32_t head)
{
    int on = z.lead > 0.0f;
    float a = on ? z.lead : -z.lead, f = on ? 1.0f : lm_clamp(1.0f - a / 3.0f, 0.0f, 1.0f), L = on ? lm_clamp(a * 26.0f, 0.0f, 100.0f) : 100.0f;
    int32_t i;
    if (f <= 0.0f)
        return;
    for (i = 0; (float)i < L; i++) {
        int32_t x = 6 + i, y = (int32_t)((float)y0 + (float)i * sl);
        if (dith(x, y) < f * (on ? 1.0f : 0.9f)) {
            px(x, y, c1);
            if ((float)i < L - 12.0f)
                px(x, y + 1, c2);
        }
    }
    if (on && L < 100.0f) {
        PX(6.0f + L, (float)y0 + L * sl, head);
        PX(7.0f + L, (float)y0 + L * sl, head);
    }
}

/* ---- the CD player in the grass: it turns while it plays ---- */
static void cdp(int32_t x, int32_t y, uint32_t c, uint32_t cb, uint32_t ck, uint32_t cw)
{
    int32_t i, j;
    float sp = z.be * z.beat * 5.0f;
    for (j = -6; j <= 6; j++)
        for (i = -11; i <= 11; i++) {
            float r = (float)(i * i) / 121.0f + (float)(j * j) / 36.0f;
            if (r <= 1.0f)
                px(x + i, y + j + (j > 3 ? 1 : 0), r > 0.86f ? ck : cb);
        }
    for (j = -4; j <= 4; j++)
        for (i = -8; i <= 8; i++) {
            float r = (float)(i * i) / 64.0f + (float)(j * j) / 16.0f, a;
            if (r > 1.0f || r <= 0.05f)
                continue;
            a = wrapf(at2((float)(j * 2), (float)i) - sp, PIF);
            px(x + i, y + j - 1, a < 0.42f ? cw : a < 0.7f ? 1u : r > 0.78f ? c : a > 2.5f ? 2u : 1u);
        }
    px(x, y - 1, ck);
    for (i = 0; i < 14; i++)
        px(x - 11 - i, y + rnd_i(sn((float)i * 0.55f) * 1.8f) + (i >> 2), ck);
    for (i = 0; i < 2; i++) {
        int32_t a = i ? -24 : -27, b = i ? 7 : 3;
        box(x + a, y + b, 3, 3, ck);
        px(x + a + 1, y + b, c);
    }
}

/* the chat's green apple */
static void apple(float x, float y)
{
    static const char *const A[8] = {"....11..", "...1....", ".444244.", "44334444", "43344444", "44444442", ".444442.", "..42.22."};
    static const uint8_t C[4] = {0, 13, 8, 14};
    sprite(A, 8, x, y - 7.0f, C);
}

/* ==================================================================== the rice field ==== */
static inline float note_x(uint32_t m) { return 14.0f + ((float)m - 61.0f) * 5.4f; }
static inline float hz_y(float x) { return 35.0f + (x - 60.0f) * 0.055f; }
static void flag(float x, float y, float s, int32_t n)   /* it snaps on the snare */
{
    float top = y - (24.0f * s + 6.0f), fl = z.s_age > 8.0f ? 0.0f : ex(-z.s_age * 5.0f), hh = 9.0f * s + 2.0f;
    int32_t L = rnd_i(13.0f * s + 3.0f), u, q;
    line(x, top - 2.0f, x + 1.0f, y, 12);
    for (u = 0; u < L; u++) {
        float k = (float)u / (float)L, h2 = (1.0f - k) * hh;
        float wv = sn((float)u * 0.45f - z.T * (2.4f + (float)n) - fl * 4.0f) * (0.4f + fl * 1.8f) * k;
        for (q = 0; (float)q <= h2; q++)
            PX(x + 1.0f + (float)u, top + (float)q + (hh - h2) * 0.35f + wv, 12);
    }
}

static float row_[W];
static void rice(void)
{
    static const float FL[3][3] = {{88, 56, 0.62f}, {27, 49, 0.5f}, {108, 45, 0.34f}};
    static const int16_t PO[4] = {14, 45, 77, 106}, PX6[6] = {-18, 14, 45, 77, 106, 138};
    float T = z.T, flap, up, by, bx, bs, shy = 0.0f, shx = 0.0f, amp, g, dlum = z.lum - 0.6f, sw1, d0 = -1.0f, Z = 0.0f, rowc = 0.0f;
    int32_t x, y, i, j, fi = 2, nx[10], sh = 0;
    uint32_t t;
    for (y = 0; y < 46; y++) {
        for (x = 0; x < W; x++)
            row_[x] = (float)y * (1.0f / 90.0f) - dlum * 0.25f;
        nzrow(row_, W, T * 0.05f, 0.035f, (float)y * 0.11f + 3.0f, 0.65f);
        nzrow(row_, W, T * 0.09f, 0.09f, (float)y * 0.2f, 0.35f);
        for (x = 0; x < W; x++)
            scn[y * W + x] = row_[x] + dith(x, y) * 0.16f > 0.74f ? 1 : 0;
    }
    contrail(13, 0.10f, 13, 1, 12);
    keys_now();
    for (x = 0; x < W; x++) {                            /* the horizon: mist, trees, poles and their wires */
        float h = hz_y((float)x), a = 2.0f + nz((float)x * 0.16f, 1.0f) * 5.0f + (nz((float)x * 0.5f, 9.0f) > 0.6f ? 1.0f : 0.0f),
              f = 1.0f + nz((float)x * 0.24f + 20.0f, 4.0f) * 3.4f;
        for (y = 0; (float)y < a; y++)
            PX(x, h - (float)y, 2);
        for (y = 0; (float)y < f; y++)
            PX(x, h - (float)y + 1.0f, 3);
    }
    for (i = 0; i < 4; i++) {
        float h = hz_y(PO[i]);
        line(PO[i], h - 11.0f, PO[i], h, 3);
        line((float)PO[i] - 2.0f, h - 9.0f, (float)PO[i] + 2.0f, h - 9.0f, 3);
    }
    for (x = 1; x < W; x += 2) {
        float u;
        for (i = 1; i < 5 && PX6[i] <= x; i++)
            ;
        u = (float)(x - PX6[i - 1]) / (float)(PX6[i] - PX6[i - 1]);
        PX(x, hz_y((float)x) - 9.0f + sn(u * PIF) * 2.4f, 2);
    }
    for (x = 0; x < W; x++)
        for (y = rnd_i(hz_y((float)x)) + 1; y < H; y++)
            scn[y * W + x] = y < 40 ? 10 : y < 50 ? 9 : y < 71 ? 7 : 6;
    /* the grass: a gust runs through it at each bass note, a note of the motif shakes the blades under it */
    bird_pose(&flap, &up);
    by = mixf(54.0f, 16.0f, up);
    bx = 60.0f + 30.0f * sn(T * 0.23f) + 6.0f * sn(T * 0.61f);
    bs = mixf(1.25f, 0.95f, up);
    if (z.drone > 0.04f) {
        sh = 1;
        shx = bx + 8.0f;
        shy = lm_clamp(74.0f + up * 6.0f, 60.0f, 96.0f);
    }
    amp = 1.9f * ex(-z.b_age * 0.35f);
    g = z.b_age / 2.6f;
    for (i = 0; i < z.nn; i++)
        nx[i] = (int32_t)note_x(z.nt[i].m);
    sw1 = T * 1.5f;
    for (t = 0; t < NTUFT; t++) {
        const tuft_t *q = &TUFT[t];
        float fx_ = (float)q->x * (1.0f / 64.0f), fy = (float)q->y * (1.0f / 64.0f), s = (float)q->z * (1.0f / 64.0f), d = (float)q->d * (1.0f / 230.0f);
        float w, u, e = 0.0f, h, ln, c, ea = 0.0f;
        int32_t m;
        while (fi >= 0 && FL[fi][1] < fy) {
            flag(FL[fi][0], FL[fi][1], FL[fi][2], fi);
            fi--;
        }
        if ((t & 255u) == 0u)
            keys_now();
        if (d != d0) {
            d0 = d;
            Z = 1.5f / (d + 0.09f) - sw1;
            rowc = (d < 0.12f ? 9.4f : 9.1f - d * 1.1f) + dlum * 1.6f - 1.2f;
        }
        w = 0.62f * sn(Z + fx_ * 0.045f) + 0.42f * sn(fx_ * 0.1f - fy * 0.06f + T * 0.85f);
        if (amp > 0.02f) {
            u = (fx_ * (0.55f / (float)W) + (1.0f - d) * 0.45f - g) * 5.8823529f;
            u *= u;
            if (u < 6.0f)
                w += amp * ex(-u);
        }
        if (d > 0.45f)
            for (i = 0; i < z.nn; i++) {
                float dx = (float)nx[i] - fx_;
                if (dx < 7.0f && dx > -7.0f) {
                    ea = z.nt[i].age;
                    e = ex(-ea * 2.0f) * 2.2f;
                    break;
                }
            }
        h = s * (1.0f - 0.05f * lm_abs(w));
        ln = (w * 0.55f + 0.55f) * h * 0.36f + (e > 0.01f ? e * sn(ea * 9.0f) * h * 0.12f : 0.0f);
        c = rowc + w * 1.2f + (float)q->r * (2.4f / 255.0f) + e * 0.7f;
        if (sh && fy - shy < 3.4f && fy - shy > -3.4f) {
            float a = (fx_ - shx) * (1.0f / 15.0f), b = (fy - shy) * (1.0f / 3.4f);
            if (a * a + b * b < 1.0f)
                c -= 2.2f;
        }
        if (h < 2.2f) {
            PX(fx_, fy, clamp(rnd_i(c), 6, 11));
            if (h > 1.6f)
                PX(fx_ + (ln > 0.0f ? 1.0f : ln < 0.0f ? -1.0f : 0.0f), fy - 1.0f, clamp(rnd_i(c + 0.8f), 6, 11));
            continue;
        }
        m = rnd_i(h);
        {
            float du = 1.0f / (float)m, uu = 0.0f;
            for (i = 0; i < m; i++, uu += du) {
                int32_t k = clamp(rnd_i(c - 3.0f + uu * 3.4f), 4, 11), xx = (int32_t)(fx_ + ln * uu * uu);
                px(xx, (int32_t)(fy - (float)i), (uint32_t)k);
                if (h > 8.0f && uu < 0.55f)
                    px(xx + 1, (int32_t)(fy - (float)i), (uint32_t)(k > 4 ? k - 1 : 4));
            }
        }
    }
    for (i = 0; i < z.nn; i++)                           /* each note lifts a few seeds */
        for (j = 0; j < 4; j++) {
            float a = z.nt[i].age - (float)j * 0.09f, sx, sy;
            if (a < 0.0f || a >= 3.2f - (float)j * 0.2f)
                continue;
            sx = note_x(z.nt[i].m) + a * (5.0f + (float)j * 2.6f) + sn(a * 3.0f + (float)j * 2.0f) * 2.0f;
            sy = 98.0f - (float)j * 4.0f - a * (15.0f - (float)j * 1.6f);
            PX(sx, sy, a < 0.5f ? 13 : j & 1 ? 11 : 13);
            if (a < 0.7f) {
                PX(sx + 1.0f, sy, 13);
                PX(sx, sy - 1.0f, 13);
                PX(sx - 1.0f, sy, 11);
            }
        }
    cdp(96, 107, 14, 15, 4, 13);
    if (z.drone > 0.04f)
        bird(bx, by + (z.k_age < 0.18f ? 1.0f : 0.0f), bs, flap, 0.55f * cs(T * 0.23f), 13, 14, 12);
    else
        perched(89.0f, 33.5f, 13, 14, 12, z.k_age < 0.12f);
}

/* ============================================================================ the tower ==== */
static void clouds(float gx, float gy, float k, float glow, float add, float sub, int32_t lo, int32_t hi, int32_t y1)
{
    int32_t x, y;                                        /* the storm sky, lit from (gx, gy) */
    float T = z.T;
    for (y = 0; y < y1; y++) {
        float fy = (float)y, base = add + fy * (0.26f / (float)H) - 0.5f * k;
        for (x = 0; x < W; x++)
            row_[x] = 0.0f;
        nzrow(row_, W, T * 0.035f + fy * 0.012f, 0.030f, fy * 0.055f + T * 0.006f, 0.6f);
        nzrow(row_, W, T * 0.06f, 0.075f, fy * 0.13f + 7.0f, 0.28f);
        nzrow(row_, W, T * 0.08f, 0.2f, fy * 0.26f, 0.12f);
        for (x = 0; x < W; x++) {
            float v = row_[x] * k + glow * glow_at((float)x - gx, (fy - gy) * 1.15f) + base - sub * lm_abs((float)x - 60.0f);
            scn[y * W + x] = (uint8_t)clamp((int32_t)(2.0f + v * 5.4f + dith(x, y) * 0.95f), lo, hi);
        }
        if ((y & 31) == 0)
            keys_now();
    }
}
static float tw_x(float y) { return 37.0f + (113.0f - y) * 0.31f; }
static float tw_w(float y) { return mixf(2.4f, 7.2f, lm_clamp((y - 6.0f) / 106.0f, 0.0f, 1.0f)); }
static void wire(float x0, float y0, float x1, float y1, float sag, uint32_t id, uint32_t c)   /* a note plucks it */
{
    float a = 0.0f, x;
    int32_t i;
    for (i = 0; i < z.nn; i++)
        if (z.nt[i].n % 3u == id)
            a += ex(-z.nt[i].age * 1.5f) * sn(z.nt[i].age * 21.0f) * 2.3f;
    for (x = x0; x <= x1; x += 1.0f) {
        float u = (x - x0) / (x1 - x0);
        PX(x, mixf(y0, y1, u) + sn(u * PIF) * (sag + a), c);
    }
}
static void flyer(float flap, float up)
{
    float a = z.T * 0.31f;
    bird(66.0f + 44.0f * cs(a), mixf(80.0f, 34.0f, up) + sn(a) * 7.0f + (z.k_age < 0.18f ? 1.0f : 0.0f), 1.0f - sn(a) * 0.16f, flap,
         -0.5f * sn(a), 0, 1, 0);
}
static void tower(void)
{
    static const float KI[3][3] = {{0, 99, 30}, {1, 108, 58}, {2, 18, 24}};
    float T = z.T, puls = ex(-z.b_age * 0.55f), glow = 0.30f + 0.16f * puls + (z.lum - 0.6f) * 0.4f, flap, up, ax, a;
    int32_t x, y, i, j, u, v;
    bird_pose(&flap, &up);
    clouds(84.0f, 45.0f, 1.75f, glow * 1.5f, 0.30f, 0.001f, 2, 8, H - 8);
    contrail(20, 0.14f, 8, 7, 8);
    for (i = 0; i < 3; i++) {                            /* the red kites: they rise with the melody */
        float n = KI[i][0], rise = z.lead > 0.0f ? lm_min(1.0f, z.lead * 0.6f) * 5.0f : 0.0f, q = KI[i][1] + sn(T * 0.8f + n * 2.0f) * 3.0f,
              w = KI[i][2] + cs(T * 1.1f + n) * 2.0f - rise;
        for (u = 0; u < 7; u++) {
            float h = 3.4f - (float)(u > 3 ? u - 3 : 3 - u) * 0.8f;
            for (v = 0; (float)v < h; v++)
                PX(q + (float)(u - 3), w + (float)v + (float)(int32_t)((float)u * 0.45f), 15);
        }
        for (u = 0; u < 9; u++)
            PX(q - 1.0f + sn((float)u * 0.7f + T * 3.0f) * 1.2f, w + 5.0f + (float)u, u & 1 ? 15 : 3);
    }
    if (z.drone > 0.04f && sn(T * 0.31f) > 0.0f)
        flyer(flap, up);
    wire(-1, 70, 15, 75, 2, 0, 1);
    wire(-1, 78, 15, 78, 2, 1, 1);
    wire(17, 75, 121, 104, 7, 0, 2);
    wire(17, 78, 121, 109, 6, 1, 2);
    wire(17, 81, 121, 113, 5, 2, 2);
    line(18, 73, 8, 112, 1);
    line(19, 73, 9, 112, 1);
    line(13, 75, 22, 77, 1);
    line(12, 79, 21, 81, 1);
    for (y = 8; y < 118; y++) {                          /* the shaft */
        float c = tw_x((float)y), w = tw_w((float)y);
        int32_t r = rnd_i(w);
        for (i = -r; i <= r; i++) {
            float q = (float)i / w + (dith((int32_t)(c + (float)i), y) - 0.5f) * 0.35f;
            PX(c + (float)i, y, q < -0.62f ? 10 : q < -0.05f ? 9 : q < 0.5f ? 10 : 11);
        }
    }
    for (j = 0; j < 3; j++) {                            /* its rings */
        float yy = j == 0 ? 21.0f : j == 1 ? 52.0f : 84.0f, c = tw_x(yy), w = tw_w(yy) + 1.4f;
        int32_t r = rnd_i(w);
        for (i = -r; i <= r; i++) {
            PX(c + (float)i, yy + (float)i * 0.14f, 11);
            PX(c + (float)i, yy + 1.0f + (float)i * 0.14f, i < 0 ? 9 : 0);
        }
    }
    for (y = 14; y < 104; y++) {                         /* the ladder's cage */
        float c = tw_x((float)y) - tw_w((float)y);
        PX(c - 1.4f, y, 2);
        PX(c - 6.6f - (y > 60 ? 1.0f : 0.0f), y, 3);
        if (y % 5 == 0)
            for (i = 0; i <= 6; i++)
                PX(c - 7.0f + (float)i, y + rnd_i(sn((float)i / 6.0f * PIF) * 1.6f), i < 2 ? 2 : 3);
    }
    {                                                    /* the platform and the aerials */
        static const int8_t AN[3][2] = {{-5, 1}, {4, 0}, {-2, 3}};
        float c = tw_x(12.0f);
        int32_t ci = (int32_t)c;
        box(ci - 7, 12, 13, 1, 0);
        box(ci - 6, 13, 11, 2, 1);
        for (i = -7; i < 7; i += 3)
            line(c + (float)i, 8, c + (float)i, 12, 1);
        line(c - 7.0f, 8, c + 6.0f, 8, 1);
        line(c + 1.0f, 0, c - 1.0f, 12, 0);
        line(c + 2.0f, 0, c, 12, 10);
        for (i = 0; i < 3; i++) {
            box(ci + AN[i][0], AN[i][1], 3, 6, 9);
            box(ci + AN[i][0] + 2, AN[i][1], 1, 6, 11);
        }
    }
    ax = tw_x(2.0f) + 1.0f;                              /* each note leaves the aerial as waves */
    for (i = 0; i < z.nn; i++)
        for (j = 0; j < 2; j++) {
            float r = (z.nt[i].age - (float)j * 0.16f) * 24.0f, f, da, c = 1.0f, s = 0.0f, cd, sd;
            if (r < 5.0f || r > 72.0f)
                continue;
            f = (1.0f - r / 72.0f) * 0.8f;
            da = 1.1f / r;
            cd = cs(da);
            sd = sn(da);
            for (a = 0.0f; a < TAU; a += da) {           /* (the lower half and what the screen has of it) */
                int32_t xx = (int32_t)(ax + c * r), yy = (int32_t)(3.0f + s * r);
                float c2 = c * cd - s * sd;
                s = s * cd + c * sd;
                c = c2;
                if (yy >= 0 && dith(xx, yy) < f)
                    px(xx, yy, j ? 7 : 8);
            }
        }
    if (wrapf(z.be, 2.0f) < 0.55f) {                     /* its red light, on the beat */
        int32_t i0 = (int32_t)(ax - 1.0f);
        box(i0, 0, 3, 3, 15);
        px(i0 - 1, 1, 15);
        px(i0 + 3, 1, 15);
    }
    if (z.drone > 0.04f) {
        if (sn(T * 0.31f) <= 0.0f)
            flyer(flap, up);
    } else
        perched(20, 73, 0, 0, 2, z.k_age < 0.12f);
    for (x = 0; x < W; x++) {                            /* trees and grass, dark */
        float h = 7.0f + nz((float)x * 0.13f, 30.0f) * 11.0f + nz((float)x * 0.4f, 40.0f) * 4.0f - (x > 40 && x < 92 ? 5.0f : 0.0f);
        for (y = 0; (float)y < h; y++)
            px(x, 112 - y, (float)y > h - 2.0f && nz((float)x * 0.6f, (float)y) > 0.45f ? 1 : 0);
    }
    for (y = 110; y < H; y++)
        for (x = 0; x < W; x++)
            scn[y * W + x] = dith(x, y) > 0.6f ? 12 : 0;
    for (i = 0; i < 150; i++) {
        float gx = (float)GR[i].x * (1.0f / 64.0f), gy = (float)GR[i].y * (1.0f / 64.0f), h = (float)GR[i].z * (1.0f / 64.0f);
        float w = sn(T * 0.8f + gx * 0.07f) * 0.5f + 0.5f + puls * 0.5f * sn(T * 3.0f + gx * 0.2f);
        int32_t m = rnd_i(h);
        for (j = 0; j < m; j++) {
            float k = (float)j / (float)m;
            PX(gx + w * h * 0.35f * k * k, gy - (float)j,
               h > 11.0f ? (k > 0.7f ? 8 : 14) : k > 0.66f ? (GR[i].r > 140 ? 14 : 13) : k > 0.3f ? 13 : 12);
        }
    }
    apple(86, 114);
}
