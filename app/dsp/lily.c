/* SPDX-License-Identifier: MPL-2.0 */
/* LILY's engine: the voices, the drone, the drum, the space. The writer is gen.h. See lily.h. */
#include "lily.h"
#include "lmath.h"

#define SR 44100.0f
#define N LI_BLOCK
#define BT ((float)N / SR)               /* a block, seconds */

li_state_t li LI_POOL;
volatile uint32_t li_fx;
volatile uint8_t li_mute, li_tune = 1;
volatile uint32_t li_seed;
volatile float li_fade = 1.0f;
static const uint8_t *volatile par = LI_DEFAULT[0];
static uint32_t nrng = 0x1234567u;       /* the noises' dice (the writer has its own) */

static int32_t clamp_i(int32_t v, int32_t a, int32_t b) { return v < a ? a : v > b ? b : v; }
static float tune(void) { static const float T[3] = {432.0f, 440.0f, 442.0f}; return T[li_tune < 3 ? li_tune : 1]; }
static float hz(float m) { return tune() * lm_exp2((m - 69.0f) * (1.0f / 12.0f)); }

/* ---- the state-variable filter ---- */
typedef struct { float a, b, a1, a2, a3, k; } svf_t;
static void sv_set(svf_t *s, float f, float q)
{
    float w = lm_tanpi(lm_clamp(f, 20.0f, 18000.0f) / SR);
    s->k = 1.0f / q;
    s->a1 = 1.0f / (1.0f + w * (w + s->k));
    s->a2 = w * s->a1;
    s->a3 = w * s->a2;
}
LM float sv_lp(svf_t *s, float x, float *bp)
{
    float v3 = x - s->b, v1 = s->a1 * s->a + s->a2 * v3, v2 = s->b + s->a2 * s->a + s->a3 * v3;
    s->a = 2.0f * v1 - s->a;
    s->b = 2.0f * v2 - s->b;
    *bp = v1 * s->k;
    return v2;
}

/* ---- MIDI out and the log ---- */
#define MQ 64u
static uint32_t mq[MQ];
static volatile uint32_t mq_w, mq_r;
static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (mq_w - mq_r < MQ)
        mq[mq_w++ % MQ] = st >> 4 | st << 8 | (d1 & 127u) << 16 | (d2 & 127u) << 24;
}
uint32_t li_midi_out(void) { return mq_r == mq_w ? 0u : mq[mq_r++ % MQ]; }
static void logev(uint32_t k, uint32_t m)
{
    li_ev_t *e = &li.log[li.logn % LI_LOG];
    e->ms = li.ms;
    e->k = (uint8_t)k;
    e->m = (uint8_t)m;
    if (k == E_BASS)
        e->n = li.ci;
    else
        e->n = (uint16_t)li.logn;
    li.logn++;
    li.last[k] = li.ms;
    li.lastm[k] = (uint8_t)m;
    li.cnt[k]++;
}

/* ---- the flutes: a cycle drawn for each note (its harmonics follow its height), breath, a late vibrato ----
 * voices: 0-1 the bass, 2-3 the inner note, 4-6 the motif, 7 the melody, 8-11 the player's keys */
#define NV 12u
#define WL 512u
typedef struct {
    uint32_t ph;
    float m, mt, g, e, sl, age, vp, nl, pan;
    svf_t n;
    uint8_t on, lay, mat, note, key, rsv[3];
} vox_t;
static vox_t V[NV];
static int16_t WV[NV][WL + 1u] LI_POOL;
static uint8_t bi, oi;                   /* the bass pair's and the motif's turn */
static const uint8_t CH_OF[5] = {0, 1, 2, 3, 9};

static void wave(uint32_t v, float m, uint32_t mat)
{
    float up = lm_clamp((m - 54.0f) / 28.0f, 0.0f, 1.0f), h[6], s;
    uint32_t i;
    int16_t *w = WV[v];
    h[0] = 0.10f + 0.05f * up;                           /* the harmonics 2, 3, 5, 7, 9 and 4 */
    h[1] = 0.12f * (1.0f - 0.55f * up);
    h[2] = 0.034f * (1.0f - 0.7f * up);
    h[3] = 0.006f * (1.0f - up);
    h[4] = 0.0045f * (1.0f - up);
    h[5] = 0.0f;
    if (mat == FL_BANDE) {
        h[0] = 0.24f;
        h[1] = 0.17f * (1.0f - 0.4f * up);
        h[5] = 0.06f * (1.0f - up);
    } else if (mat == FL_BAMBOU) {
        h[0] = 0.30f - 0.10f * up;
        h[1] = 0.08f;
        h[5] = 0.07f * (1.0f - 0.6f * up);
    } else if (mat == FL_PURE) {
        h[0] *= 0.6f;
        h[1] *= 0.8f;
    }
    for (i = 0; i <= WL; i++) {
        float p = (float)i * (1.0f / (float)WL);
        s = lm_sint(p) + h[0] * lm_sint(2.0f * p + 0.2f) + h[1] * lm_sint(3.0f * p + 0.5f) + h[2] * lm_sint(5.0f * p)
            + h[3] * lm_sint(7.0f * p + 0.5f) + h[4] * lm_sint(9.0f * p) + h[5] * lm_sint(4.0f * p + 0.1f);
        w[i] = (int16_t)(s * 20000.0f);
    }
}
static void voff(vox_t *f)
{
    if (!f->on)
        return;
    f->on = 0;
    midi(0x80u | CH_OF[f->lay], f->note, 0);
}
static void von(uint32_t v, uint32_t lay, uint32_t m, float amp, uint32_t mat, int glide)
{
    vox_t *f = &V[v];
    if (m < 24u || m > 108u)
        return;
    if (f->on)
        midi(0x80u | CH_OF[f->lay], f->note, 0);
    f->mt = (float)m;
    if (!glide || f->e < 0.004f)
        f->m = f->mt;
    f->g = m > 64u ? amp * lm_max(1.0f - 0.035f * (float)(m - 64u), 0.25f) : amp;
    f->sl = 1.0f;
    f->age = 0.0f;
    f->on = 1;
    f->lay = (uint8_t)lay;
    f->mat = (uint8_t)mat;
    f->note = (uint8_t)m;
    wave(v, f->mt, mat);
    midi(0x90u | CH_OF[lay], m, (uint32_t)lm_clamp(amp * 400.0f, 20.0f, 120.0f));
}
static void v_note(uint32_t lay, uint32_t inner, uint32_t m, float amp)   /* the writer plays */
{
    const uint8_t *p = par;
    if (lay == L_BASSE && !inner) {
        voff(&V[bi]);
        voff(&V[2u + bi]);
        bi ^= 1u;
        von(bi, L_BASSE, m, amp, p[P_BFL], 0);
        logev(E_BASS, m);
    } else if (lay == L_BASSE) {
        von(2u + bi, L_BASSE, m, amp, p[P_BFL], 0);
        logev(E_INNER, m);
    } else if (lay == L_MOTIF) {
        voff(&V[4u + (oi + 2u) % 3u]);
        oi = (uint8_t)((oi + 1u) % 3u);
        von(4u + oi, L_MOTIF, m, amp, p[P_MFL], 0);
        logev(E_MOTIF, m);
    } else {
        von(7, L_MELO, m, amp, p[P_LFL], V[7].on && p[P_LGLI] > 3);
        logev(E_LEAD, m);
    }
}
static void v_off(uint32_t lay)
{
    if (lay == L_BASSE) {
        voff(&V[bi]);
        voff(&V[2u + bi]);
    } else if (lay == L_MELO && V[7].on) {
        voff(&V[7]);
        logev(E_LEADOFF, V[7].note);
    }
}

static uint32_t ri(uint32_t n);
static int32_t penta(uint32_t mode, int32_t i);
/* ---- the drum ---- */
static struct {
    float kp, ke, ks, kv, c1, c2, h1, bq, bz, n1, n2, n3;
    uint8_t late;                        /* blocks before a swung sixteenth's hits */
    uint8_t what;                        /* its hits: bits kick, snare, open hat, hat */
    struct { float ph, f, e; } d[3];     /* the drops */
    uint8_t di;
} dm;
static void drum_hit(uint32_t w)
{
    const uint8_t *p = par;
    float soft = p[P_TKIND] == BT_SOURD ? 1.0f : 0.0f;
    if (p[P_LEV + L_BATT] == 0 || (li_mute >> L_BATT & 1u))
        return;
    if (w & 1u) {
        dm.ke = 1.0f;
        dm.kp = 0.0f;
        dm.kv = p[P_TKIND] == BT_PLUIE ? 0.35f : 1.0f - 0.25f * soft;
        logev(E_KICK, 36);
        midi(0x99u, 36, 96);
    }
    if (w & 2u) {
        dm.c1 = 1.0f - 0.4f * soft;
        logev(E_SNARE, 38);
        midi(0x99u, 38, 84);
    }
    if (w & 4u) {
        if (p[P_TKIND] == BT_PLUIE) {
            int32_t m = li_mel_base(p) + 12 + li_semi(p[P_MODE], penta(p[P_MODE], (int32_t)ri(8)));
            dm.di = (uint8_t)((dm.di + 1u) % 3u);
            dm.d[dm.di].f = hz((float)m) / SR;
            dm.d[dm.di].e = 0.5f + 0.5f * (float)ri(100) * 0.01f;
            dm.d[dm.di].ph = 0.0f;
        } else
            dm.c2 = 1.0f;
        logev(E_HAT, 46);
        midi(0x99u, 46, 60);
    }
    if (w & 8u) {
        dm.h1 = 0.35f;
        logev(E_HAT, 42);
        midi(0x99u, 42, 40);
    }
}
static void drum_step(const uint8_t *p, uint32_t k)
{
    uint32_t w = (li.dr[0] >> k & 1u) | (li.dr[1] >> k & 1u) << 1 | (li.dr[2] >> k & 1u) << 2 | (li.dr[3] >> k & 1u) << 3;
    if (!w)
        return;
    if (dm.late)
        drum_hit(dm.what);
    dm.late = 0;
    if ((k & 1u) && p[P_TSWG]) {                         /* the swing: the odd sixteenths come late */
        dm.late = (uint8_t)(60.0f / (float)p[P_TEMPO] * 0.25f * (float)p[P_TSWG] * 0.0040f / BT);
        dm.what = (uint8_t)w;
    }
    if (!dm.late)
        drum_hit(w);
}

#include "gen.h"

/* ---- the space ---- */
static const uint16_t RD[8] = {2963, 3547, 4177, 4801, 5519, 6277, 7129, 7919};
#define RTOT 42332u
static int16_t RB[RTOT] LI_POOL;         /* the reverb: eight lines, each its length */
static uint16_t rp[8];
static float rl[8], rh[8];
#define EL 50176u                        /* the echo, half rate: 2.27 s */
static int16_t EB[EL] LI_POOL;
static uint32_t ew;
static struct { float t, lp, hp, half, hold, l0, r0, l1, r1; uint32_t hl, hr; uint8_t odd; } ec;
#define SL 2048u                         /* the ether: the reverb, an octave up */
static int16_t SB[SL] LI_POOL;
static uint32_t sw_;
static float seth, sphs, slp, shp;
static float wenv, wgn = 1.0f;          /* the reverb's level, and what holds it when a held note rings one of its lines */
#define WLN 1024u                        /* the tape's wear: a line that wavers */
static int16_t WB[WLN][2] LI_POOL;
static uint32_t ww;
static struct { float p1, p2, d, hs; } wr;

static struct {                          /* what glides, a value a block */
    float lay[NLAY], keys, dark, fb, wet, echo, efb, eth, warp, oct, air, open, cut, run, fade, sil, solo, mast, froz, lum, dk;
} s;
static float dk[4], xl[2];               /* the flutes' tone, the clear effect's */
static svf_t mf[2];

LM int16_t q16(float x) { x = lm_clamp(x, -1.99f, 1.99f) * 16000.0f; return (int16_t)(x + (x < 0.0f ? -0.5f : 0.5f)); }

/* ---- the drone: up to six notes, five substances ---- */
typedef struct {
    uint32_t p1, p2, p3, p4;
    float lp, e, n1, key, sb;            /* key: 1 the player holds it, it comes forward; sb: the octave under the lowest */
    svf_t f, g;
    uint8_t m, want;                     /* the note sounding, the one it goes to */
} dro_t;
static dro_t D[6];
LM float saw(uint32_t *p, uint32_t d, float dt, float rd)   /* polyBLEP; rd = 1 / dt */
{
    float t, y;
    *p += d;
    t = (float)(*p >> 1) * 4.6566129e-10f;
    y = 2.0f * t - 1.0f;
    if (t < dt) {
        t *= rd;
        y -= t + t - t * t - 1.0f;
    } else if (t > 1.0f - dt) {
        t = (t - 1.0f) * rd;
        y -= t * t + t + t + 1.0f;
    }
    return y;
}

static uint32_t near_note(int32_t target, int32_t pc)    /* the nearest note of this class */
{
    int32_t d = ((pc - target) % 12 + 18) % 12 - 6;
    return (uint32_t)(target + d);
}

/* how loud a held note is, each substance: a chord of three a little under the music around it */
static const float HELD[NDM] = {0.24f, 0.19f, 0.21f, 0.165f, 0.21f};
static void drone(const uint8_t *p, float *dl, float *dr, float amp)
{
    uint32_t want[6] = {0}, i, j, n = 0, held = li.pat.held, low = 0;
    int32_t b = li_mel_base(p) - 24, mi;
    float t = (float)(li.ms & 0xFFFFFFu) * 0.001f, open, wid = 0.5f + (float)p[P_DWID] * 0.0025f / 0.7f;
    float oth = 1.25f - wid, det = (float)p[P_DDRI] * 0.0000225f, air = (float)p[P_DAIR] * 0.01f + s.air * 2.0f;
    float ka, kr;
    if (held) {
        for (i = 0; i < 16 && n < 6; i++)
            if (held >> i & 1u)
                want[n++] = (uint32_t)li_held_note(p, i);
        low = want[0];
        for (i = 0; i < 6; i++) {                        /* a note that stays keeps its voice */
            for (j = 0; j < 6 && !(want[j] && want[j] == D[i].want); j++)
                ;
            if (j < 6)
                want[j] = 0;
            else
                D[i].want = 0;
        }
        for (j = 0; j < 6; j++) {                        /* a new one takes the quietest that is free */
            uint32_t v = 6;
            if (!want[j])
                continue;
            for (i = 0; i < 6; i++)
                if (!D[i].want && (v == 6u || D[i].e < D[v].e))
                    v = i;
            if (v < 6u)
                D[v].want = (uint8_t)want[j];
        }
        for (i = 0; i < 6; i++)
            want[i] = D[i].want;
        ka = 0.15f + (float)p[P_DATT] * (float)p[P_DATT] * 0.0004f;
        kr = 0.15f + (float)p[P_DREL] * (float)p[P_DREL] * 0.0010f;
    } else {                                             /* the tonic and its fifth; the two above follow the chords */
        int32_t c = li.pat.win[li.ci], r = li_chord_pc(p, c, 0), q3 = (r + li_semi(p[P_MODE], c + 2) - li_semi(p[P_MODE], c)) % 12,
                q5 = (r + li_semi(p[P_MODE], c + 4) - li_semi(p[P_MODE], c)) % 12, x[3], best;
        want[0] = (uint32_t)b;
        want[1] = (uint32_t)(b + 7);
        x[0] = r;
        x[1] = q3;
        x[2] = q5;
        for (j = 0; j < 2; j++) {
            int32_t aim = b + 12 + 7 * (int32_t)j;
            best = 99;
            for (i = 0; i < 3; i++) {
                int32_t w = (int32_t)near_note(aim, x[i]), a = w > aim ? w - aim : aim - w;
                if (a < best && (j == 0 || w != (int32_t)want[2])) {
                    best = a;
                    want[2u + j] = (uint32_t)w;
                }
            }
        }
        ka = 1.1f;
        kr = 0.7f;
        for (i = 0; i < 6; i++)
            D[i].want = (uint8_t)want[i];
    }
    (void)mi;
    s.dk += (1.0f / (1.0f + 0.16f * (float)(n > 1u ? n - 1u : 0u)) - s.dk) * 0.01f;
    open = s.open + 0.32f * lm_sint(t * 0.0192f);
    ka = lm_min(BT * 3.0f / ka, 0.5f);
    kr = lm_min(BT * 3.0f / kr, 0.5f);
    for (i = 0; i < 6; i++) {
        static const float RATE[6] = {0.029f, 0.039f, 0.049f, 0.069f, 0.057f, 0.043f};
        dro_t *d = &D[i];
        float w, a, f, dt, rd, e0 = d->e, e1, de, fc, *A = i & 1u ? dr : dl, *B = i & 1u ? dl : dr;
        uint32_t i1, i2;
        if (d->m != want[i]) {                           /* another note: this one goes out first */
            d->e -= d->e * kr;
            if (d->e < 0.03f) {
                if (d->m)
                    midi(0x83u, d->m, 0);
                d->m = (uint8_t)want[i];
                d->key = held ? 1.0f : 0.0f;
                if (d->m)
                    midi(0x93u, d->m, 64);
                d->e = 0.0f;
            }
        } else if (d->m) {
            d->e += (1.0f - d->e) * ka;
            d->key += ((held ? 1.0f : 0.0f) - d->key) * 0.01f;
        }
        li.dn[i] = d->m;
        d->lp += RATE[i] * BT;
        if (d->lp >= 1.0f)
            d->lp -= 1.0f;
        w = d->lp;
        e1 = d->e;
        li.de[i] = e1 * (0.6f + 0.4f * lm_sint(w));
        a = (0.6f + 0.4f * lm_sint(w)) * (i < 2u ? 0.12f : 0.07f);
        a += ((0.8f + 0.2f * lm_sint(w)) * HELD[p[P_DMAT] < NDM ? p[P_DMAT] : 0] * s.dk - a) * d->key;
        a *= amp;
        d->sb += ((held && d->m == low ? 0.5f : 0.0f) - d->sb) * 0.02f;
        if (!d->m || a * lm_max(e0, e1) < 1e-5f)
            continue;
        f = hz((float)d->m) * s.warp * (1.0f + (s.oct - 1.0f)) * (1.0f + (float)p[P_DDRI] * 0.000025f * lm_sint(w * 3.0f + 0.1f * (float)i));
        dt = f / SR;
        rd = 1.0f / dt;
        i1 = (uint32_t)(dt * (1.0f + det) * 4294967296.0f);
        i2 = (uint32_t)(dt * (1.0f - det) * 4294967296.0f);
        fc = 1.6f + 5.0f * open * (0.6f + 0.4f * lm_sint(w + 0.3f));
        fc *= 1.0f + 0.6f * d->key;
        de = (e1 - e0) * (1.0f / (float)N);
        a *= 1.0f - 0.25f * s.air;
#define OUT(y) do { float o_ = (y) * a * e0; e0 += de; A[j] += o_ * wid; B[j] += o_ * oth; } while (0)
        switch (p[P_DMAT]) {
        default:                                         /* SHO: two saws behind a filter that breathes */
        case DM_SHO:
        case DM_CORDES: {                                /* CORDES: wider, brighter, a bow's tremor */
            float cord = p[P_DMAT] == DM_CORDES ? 1.0f : 0.0f, na = air * air * 0.35f, bp, y, x;
            if (p[P_DMAT] == DM_CORDES) {
                i1 = (uint32_t)(dt * (1.0f + det * 3.0f + 0.0007f * lm_sint(t * 5.1f + (float)i * 0.3f)) * 4294967296.0f);
                i2 = (uint32_t)(dt * (1.0f - det * 2.6f + 0.0006f * lm_sint(t * 4.3f + (float)i * 0.7f)) * 4294967296.0f);
                a *= 0.80f;
            }
            sv_set(&d->f, lm_clamp(f * fc * (1.0f + 0.9f * cord), 90.0f, 5000.0f), 0.7f);
            for (j = 0; j < N; j++) {
                x = lm_noise(&nrng);
                d->n1 += (x - d->n1) * 0.2f;
                y = (saw(&d->p1, i1, dt, rd) + saw(&d->p2, i2, dt, rd)) * (1.0f - 0.9f * s.air) + d->n1 * na * 6.0f;
                y = sv_lp(&d->f, y, &bp);
                OUT(y);
            }
            break;
        }
        case DM_SOUFFLE: {                               /* the wind in a pipe: noise rung at the note */
            float bp, b2, x, y, ph;
            sv_set(&d->f, f, 26.0f);
            sv_set(&d->g, lm_min(f * 2.0f, 9000.0f), 18.0f);
            for (j = 0; j < N; j++) {
                x = lm_noise(&nrng);
                d->n1 += (x - d->n1) * 0.35f;
                sv_lp(&d->f, d->n1, &bp);
                sv_lp(&d->g, d->n1, &b2);
                d->p1 += i1;
                ph = (float)(d->p1 >> 1) * 4.6566129e-10f;
                y = bp * 9.0f + b2 * (3.0f + 3.0f * d->key) * (0.4f + open) + lm_sint(ph) * 0.75f * (1.0f - s.air) + d->n1 * air * 0.12f;
                OUT(y);
            }
            break;
        }
        case DM_VERRE: {                                 /* glass: a few still partials that beat */
            float y, a1 = 0.45f + 0.35f * lm_sint(w * 5.0f), a2 = (0.20f + 0.18f * lm_sint(w * 7.0f + 0.4f)) * (0.4f + open),
                  a3 = (0.10f + 0.09f * lm_sint(w * 11.0f)) * open;
            uint32_t i3 = (uint32_t)(dt * 2.0015f * 4294967296.0f);
            for (j = 0; j < N; j++) {
                float t1, t3;
                d->p1 += i1;
                d->p2 += i2;
                d->p3 += i3;
                t1 = (float)(d->p1 >> 1) * 4.6566129e-10f;
                t3 = (float)(d->p3 >> 1) * 4.6566129e-10f;
                y = lm_sint(t1) + 0.8f * lm_sint((float)(d->p2 >> 1) * 4.6566129e-10f) + a1 * lm_sint(t3)
                    + a2 * lm_sint(t3 * 2.0f + t1) + a3 * lm_sint(t3 * 4.0f);
                d->n1 += (lm_noise(&nrng) - d->n1) * 0.1f;
                OUT(y * 0.62f * (1.0f - 0.8f * s.air) + d->n1 * air * 0.10f);
            }
            break;
        }
        case DM_TERRE: {                                 /* earth: an octave below, round, a rumble */
            float bp, y, t1;
            uint32_t i3 = (uint32_t)(dt * 0.5f * 4294967296.0f);
            sv_set(&d->f, lm_clamp(f * fc * 0.6f, 70.0f, 2200.0f), 0.8f);
            for (j = 0; j < N; j++) {
                d->p3 += i3;
                t1 = (float)(d->p3 >> 1) * 4.6566129e-10f;
                d->n1 += (lm_noise(&nrng) - d->n1) * 0.02f;
                y = saw(&d->p1, i1, dt, rd) * 0.9f + d->n1 * (2.0f + 6.0f * air);
                y = sv_lp(&d->f, y, &bp) + (i < 3u ? 0.9f : 0.35f) * lm_sint(t1);
                OUT(y);
            }
            break;
        }
        }
        if (d->sb > 0.002f) {                            /* under the lowest one held, its octave, bare */
            uint32_t i4 = (uint32_t)(dt * 0.5f * 4294967296.0f);
            float c = a * e1 * d->sb * 0.8f;
            for (j = 0; j < N; j++) {
                float y;
                d->p4 += i4;
                y = c * lm_sint((float)(d->p4 >> 1) * 4.6566129e-10f);
                dl[j] += y;
                dr[j] += y;
            }
        }
#undef OUT
    }
}

/* ---- a flute into its buses: dry, reverb send, echo send ---- */
typedef struct { float l[N], r[N], a[N], b[N], e[N]; } bus_t;
static bus_t F LI_POOL, Q LI_POOL;       /* the flutes', the drone's and the drum's */

static void flute(uint32_t v, const uint8_t *p, float lev, float air, float vib, float rs, float es)
{
    vox_t *f = &V[v];
    float vd, vb, bend, tgt, k, d, gl, gr, ch, tone, na, nb, scoop, pm = 0.0f, kg;
    const int16_t *w = WV[v];
    uint32_t i, inc;
    if (!f->on && f->e < 1e-4f) {
        f->e = 0.0f;
        return;
    }
    if (f->mat == FL_PURE)
        air *= 0.2f;
    else if (f->mat == FL_BANDE)
        air *= 0.5f;
    else if (f->mat == FL_BAMBOU)
        air *= 1.5f;
    air += s.air * 5.0f;
    f->age += BT;
    vd = lm_clamp((f->age - 0.9f) * 0.7f, 0.0f, 1.0f) * vib;
    f->vp += (f->mat == FL_BAMBOU ? 4.0f : 4.6f) * BT;
    if (f->vp > 1.0f)
        f->vp -= 1.0f;
    vb = lm_sint(f->vp);
    scoop = f->mat == FL_BAMBOU ? -0.7f : air > 0.02f ? -0.25f : 0.0f;
    bend = scoop * lm_exp2(-lm_clamp(f->age * (f->mat == FL_BAMBOU ? 16.0f : 28.0f), 0.0f, 20.0f));
    if (f->mat == FL_BANDE)                              /* the tape under it is never quite steady */
        pm = 0.05f * lm_sint((float)(li.ms & 0xFFFFFu) * 0.00083f + (float)v * 0.37f) + 0.018f * lm_sint((float)(li.ms & 0xFFFFFu) * 0.0067f);
    kg = 1.0f - lm_exp2(-BT * 1.44f / (0.004f + (float)p[P_LGLI] * (float)p[P_LGLI] * 0.00004f));
    f->m += (f->mt - f->m) * kg;
    d = hz(f->m + vd * vb * (f->mat == FL_BAMBOU ? 0.26f : 0.16f) + bend + pm) / SR * s.warp * s.oct;
    inc = (uint32_t)(d * 4294967296.0f);
    k = f->on ? 0.0011f : 0.00042f;
    if (f->mat == FL_BANDE && f->on)
        k = 0.0032f;
    if (f->lay == L_MOTIF && f->on)
        k *= lm_exp2((0.30f - (float)p[P_MATT] * 0.01f) * 4.0f);
    tgt = f->on ? f->g * f->sl * (1.0f + 0.10f * vb * vd) : 0.0f;
    f->sl *= 0.99950f;
    sv_set(&f->n, lm_clamp(hz(f->mt) * 2.0f * s.oct, 150.0f, 6000.0f), 3.0f);
    ch = f->on && f->age < 0.09f ? (f->mat == FL_BAMBOU ? 4.0f : 2.4f) : 1.0f;
    tone = (1.0f - lm_min(0.10f * air, 0.5f)) * (1.0f - s.air) * (1.0f / 20000.0f);
    na = 0.30f * air * ch;
    nb = 0.05f * air * ch;
    gl = (1.0f - f->pan) * lev;
    gr = (1.0f + f->pan) * lev;
    for (i = 0; i < N; i++) {
        uint32_t ix;
        float fr, y, x, bp = 0.0f;
        f->e += (tgt - f->e) * k;
        f->ph += inc;
        ix = f->ph >> 23;
        fr = (float)(f->ph & 0x7FFFFFu) * 1.1920929e-7f;
        y = ((float)w[ix] + (float)(w[ix + 1u] - w[ix]) * fr) * tone;
        x = lm_noise(&nrng);
        f->nl += (x - f->nl) * 0.25f;
        sv_lp(&f->n, f->nl, &bp);
        y = (y + bp * na + f->nl * nb) * f->e;
        x = y * gl;
        y *= gr;
        F.l[i] += x;
        F.r[i] += y;
        F.a[i] += x * rs;
        F.b[i] += y * rs;
        F.e[i] += (x + y) * es;
    }
}

/* ---- the queue from the main loop ---- */
#define CQ 32u
static struct { uint32_t op, a, b; } cq[CQ];
static volatile uint32_t cq_w, cq_r;
static uint32_t ld_k;
static const uint8_t *ld_p;
static const li_pat_t *ld_q;
void li_cmd(uint32_t op, uint32_t a, uint32_t b)
{
    if (cq_w - cq_r >= CQ)
        return;
    cq[cq_w % CQ].op = op;
    cq[cq_w % CQ].a = a;
    cq[cq_w % CQ].b = b;
    cq_w++;
}
void li_landscape(uint32_t k, const uint8_t *p, const li_pat_t *q)
{
    ld_k = k;
    ld_p = p;
    ld_q = q;
    li_cmd(LC_LOAD, 0, 0);
}
void li_set_params(const uint8_t *p) { par = p; }

static void key_on(uint32_t key, uint32_t note, uint32_t vel)   /* a free voice, or the oldest */
{
    uint32_t i, v = 8;
    float old = -1.0f;
    for (i = 8; i < NV; i++) {
        float a = V[i].on ? V[i].age : V[i].e < 0.002f ? 1e6f : 1e3f + V[i].age;
        if (V[i].on && V[i].key == key)
            a = 1e9f;
        if (a > old) {
            old = a;
            v = i;
        }
    }
    von(v, L_MELO, note, 0.11f + 0.17f * (float)vel * (1.0f / 127.0f), par[P_LFL], 0);
    V[v].key = (uint8_t)key;
    logev(E_USER, note);
}
static void key_off(uint32_t key)
{
    uint32_t i;
    for (i = 8; i < NV; i++)
        if (V[i].on && V[i].key == key) {
            voff(&V[i]);
            logev(E_USEROFF, V[i].note);
        }
}
static void all_off(void)
{
    uint32_t i;
    for (i = 0; i < 8; i++)
        voff(&V[i]);
}
static void commands(void)
{
    const uint8_t *p = par;
    while (cq_r != cq_w) {
        uint32_t op = cq[cq_r % CQ].op, a = cq[cq_r % CQ].a, b = cq[cq_r % CQ].b, i;
        cq_r++;
        switch (op) {
        case LC_KEY: case LC_NOTE: key_on(op == LC_KEY ? a : 100u + a, op == LC_KEY ? b & 127u : a, op == LC_KEY ? b >> 8 : b); break;
        case LC_KEYOFF: key_off(a); break;
        case LC_NOTEOFF: key_off(100u + a); break;
        case LC_RUN:
            if (!li.run) {
                li.run = 1;
                if (a) {                                 /* from the start of its bar */
                    li.step &= ~15u;
                    li.sph = 0.0f;
                }
                gen_step(p);
            }
            break;
        case LC_STOP: li.run = 0; all_off(); g.lead_on = 0; break;
        case LC_CHORD: if (li.run) { g.op = 0; next_chord(p); } break;
        case LC_FORGET: g.op = 0; new_cell(p); break;
        case LC_NEW:                                     /* a layer writes something else */
            g.op = 0;
            if (a == L_BASSE) {
                new_window(p, 1);
            } else if (a == L_MOTIF)
                new_cell(p);
            else if (a == L_MELO) {
                for (i = 0; i < 12; i++)
                    li.pat.mem[i / 4][i & 3] = LI_NONE;
                g.ph_n = g.ph_i = 0;
                g.sing = 1;
            } else if (a == L_BATT)
                drum_bar(p, li.step / 16u + ri(4));
            else
                for (i = 0; i < 6; i++)
                    D[i].lp = (float)ri(1000) * 0.001f;
            break;
        case LC_LOAD:
            all_off();
            par = p = ld_p;
            gen_reset(ld_k, p, ld_q);
            if (li.run)
                gen_step(p);
            break;
        case LC_FOLD:                                    /* BOUCLE: the first chords, as many as it says, again and again */
            g.op = 0;
            for (i = 0; i < 8; i++) {
                uint32_t n = 2u << (p[P_BLOOP] < 3 ? p[P_BLOOP] : 1);
                if (i >= n) {
                    li.pat.win[i] = li.pat.win[i - n];
                    li.pat.inn[i] = li.pat.inn[i - n];
                }
            }
            break;
        case LC_HELD: li.pat.held = (uint16_t)a; break;
        case LC_ALLOFF:
            all_off();
            for (i = 8; i < NV; i++)
                key_off(V[i].key);
            break;
        default: break;
        }
    }
}

/* ---- the block ---- */
#define WET_MAX (li.hold ? 0.020f : 0.10f)
#ifdef LI_DEBUG
float li_dbg;
#endif
#define GLIDE(x, to, k) ((x) += ((to) - (x)) * (k))
static void glides(const uint8_t *p)
{
    uint32_t fx = li_fx, i;
    float lum = (float)p[P_LIGHT] * 0.01f - 0.6f, fl = (float)p[P_FLUTE] * (1.0f / 80.0f), x;
    int solo = (int)(fx >> X_SEUL & 1u);
    for (i = 0; i < NLAY; i++) {
        x = (float)p[P_LEV + i] * (1.0f / 70.0f);
        x *= x;
        if (i < L_DRONE)
            x *= fl * fl;
        if ((li_mute >> i & 1u) || (solo && i != L_DRONE))
            x = 0.0f;
        if (solo && i == L_DRONE)
            x *= 2.2f;                                   /* (alone, it comes forward) */
        if (i == L_DRONE && !li.run && !li.pat.held)
            x = 0.0f;
        GLIDE(s.lay[i], x, i == L_DRONE ? 0.008f : 0.03f);
    }
    GLIDE(s.keys, 1.0f, 0.03f);
    x = 0.75f * lm_exp2(-(float)p[P_DARK] * 0.02f + lum * 1.6f);
    if (fx >> X_OUVRIR & 1u)
        x = 0.95f;
    GLIDE(s.dark, lm_clamp(x, 0.05f, 0.95f), 0.02f);
    x = (float)p[P_DCOL] * 0.01f + lum * 0.7f + (fx >> X_OUVRIR & 1u ? 0.7f : 0.0f);
    GLIDE(s.open, x, 0.02f);
    GLIDE(s.lum, fx >> X_OUVRIR & 1u ? 1.0f : 0.0f, 0.02f);
    x = 0.80f + (float)p[P_SIZE] * 0.0017f;
    if (fx >> X_INFINI & 1u)
        x = 0.997f;
    GLIDE(s.fb, x, 0.05f);
    x = (float)p[P_REV] * 0.01f;
    if (li.hold)
        x = lm_max(x * 0.8f, 0.28f);
    else if (fx >> X_INFINI & 1u)
        x *= 1.25f;
    GLIDE(s.wet, x, 0.02f);
    x = (float)p[P_ECHO] * 0.012f;
    if (li.hold || (fx >> X_GELER & 1u))
        x = lm_max(x, 0.42f);
    GLIDE(s.echo, x, 0.03f);
    GLIDE(s.efb, (float)p[P_EFB] * 0.0092f, 0.05f);
    GLIDE(s.eth, (float)p[P_ETHER] * 0.0040f, 0.02f);
    GLIDE(s.warp, fx >> X_RALENTI & 1u ? 0.5f : 1.0f, 0.004f);
    GLIDE(s.oct, fx >> X_OCTAVE & 1u ? 2.0f : 1.0f, 0.05f);
    GLIDE(s.air, fx >> X_SOUFFLE & 1u ? 1.0f : 0.0f, 0.03f);
    GLIDE(s.cut, fx >> X_FERMER & 1u ? 1.0f : 0.0f, fx >> X_FERMER & 1u ? 0.010f : 0.02f);
    GLIDE(s.sil, fx >> X_SILENCE & 1u ? 0.0f : 1.0f, 0.10f);
    GLIDE(s.fade, li_fade, li_fade < s.fade ? 0.03f : 0.006f);
    GLIDE(s.froz, li.hold ? 1.0f : 0.0f, 0.06f);
}

static void echo_block(const uint8_t *p, float *ol, float *or_)
{
    static const float DV[4] = {0.5f, 0.75f, 1.0f, 1.5f};
    float beat = 60.0f / (float)p[P_TEMPO], T, fbk = s.efb;
    uint32_t i, frz = li.hold || (li_fx >> X_GELER & 1u);
    T = lm_min(beat * DV[p[P_ETIME] & 3u] * 0.5f * SR, (float)EL - 600.0f);
    if (ec.t < 100.0f)
        ec.t = T;
    if (frz && ec.hold <= 0.0f) {                        /* the longest whole number of beats the line holds */
        float b = beat * 0.5f * SR, n = (float)(int32_t)(((float)EL - 700.0f) / b);
        ec.hl = (uint32_t)(n < 1.0f ? (float)EL - 700.0f : n * b);
        ec.hr = 0;
        ec.hold = 1.0f;
    } else if (!frz)
        ec.hold = 0.0f;
    for (i = 0; i < N; i += 2u) {
        float in = (F.e[i] + F.e[i + 1u] + Q.e[i] + Q.e[i + 1u]) * 0.5f, y, y2, pos, fr;
        uint32_t a, b;
        if (frz) {                                       /* what it has goes round; a short fade hides the seam */
            uint32_t st = ew + EL - ec.hl, q = ec.hr;
            float x;
            y = (float)EB[(st + q) % EL] * (1.0f / 16000.0f);
            if (q >= ec.hl - 600u && ew + EL >= ec.hl + 600u) {
                x = (float)(q - (ec.hl - 600u)) * (1.0f / 600.0f);
                y = y * (1.0f - x) + (float)EB[(st + EL - (ec.hl - q)) % EL] * (1.0f / 16000.0f) * x;
            }
            y2 = (float)EB[(st + (q + ec.hl - 500u) % ec.hl) % EL] * (1.0f / 16000.0f);
            if (++ec.hr >= ec.hl)
                ec.hr = 0;
        } else {
            ec.t += (T - ec.t) * 0.0002f;
            pos = (float)ew + (float)EL - ec.t;
            a = (uint32_t)pos;
            fr = pos - (float)a;
            b = a % EL;
            y = ((float)EB[b] * (1.0f - fr) + (float)EB[(b + 1u) % EL] * fr) * (1.0f / 16000.0f);
            b = (a + EL - 500u) % EL;
            y2 = (float)EB[b] * (1.0f / 16000.0f);
            ec.lp += (y * fbk + in - ec.lp) * 0.55f;
            ec.hp += (ec.lp - ec.hp) * 0.012f;
            EB[ew] = q16(ec.lp - ec.hp);
            ew = (ew + 1u) % EL;
        }
        ol[i] = (ec.l0 + y) * 0.5f * s.echo;             /* back to the full rate */
        or_[i] = (ec.r0 + y2) * 0.5f * s.echo;
        ol[i + 1u] = y * s.echo;
        or_[i + 1u] = y2 * s.echo;
        ec.l0 = y;
        ec.r0 = y2;
    }
}

static void drums(const uint8_t *p, float *out, float lev)
{
    float gk = 0.42f * (0.5f + (float)p[P_TLOW] * 0.01f) * lev, gs = 0.60f * (float)p[P_TSN] * (1.0f / 60.0f) * lev;
    float gh = (float)p[P_THAT] * (1.0f / 40.0f) * lev, dry = ((float)p[P_TDRY] - 80.0f) * 0.01f;
    float d1 = 0.9989f - 0.0004f * dry * 2.0f, d2 = 0.9990f - 0.0004f * dry * 2.0f, kd = 0.99980f - 0.0001f * dry, r, y;
    uint32_t j, i;
    if (dm.ke + dm.ks + dm.c1 + dm.c2 + dm.h1 + dm.bq + dm.bz + dm.d[0].e + dm.d[1].e + dm.d[2].e < 1e-4f) {
        dm.ke = dm.ks = dm.c1 = dm.c2 = dm.h1 = dm.bq = dm.bz = dm.d[0].e = dm.d[1].e = dm.d[2].e = 0.0f;
        for (j = 0; j < N; j++)
            out[j] = 0.0f;
        return;
    }
    if (p[P_TKIND] == BT_SOURD) {
        gk *= 1.5f;
        gs *= 1.1f;
    }
    for (j = 0; j < N; j++) {
        dm.ks += (dm.ke - dm.ks) * 0.02f;
        dm.ke *= dm.ke > 0.35f ? kd : 0.9990f;
        dm.kp += (51.0f + 22.0f * dm.ks * dm.ks) * s.warp * (1.0f / SR);
        if (dm.kp > 1.0f)
            dm.kp -= 1.0f;
        r = lm_noise(&nrng);
        dm.n1 += (r - dm.n1) * 0.30f;
        dm.n2 += (dm.n1 - dm.n2) * 0.13f;
        dm.n3 += (r - dm.n3) * 0.45f;
        dm.c1 *= d1;
        dm.c2 *= d2;
        dm.h1 *= 0.9975f;
        dm.bq += (dm.c1 - dm.bq) * 0.02f;
        dm.bz += (dm.c2 - dm.bz) * 0.03f;
        y = lm_sint(dm.kp) * dm.ks * dm.kv * gk + (dm.n1 - dm.n2) * dm.bq * gs
            + (r - dm.n3) * (dm.bz * 0.36f + dm.bq * 0.05f + dm.h1 * 0.05f) * gh;
        out[j] = y;
    }
    for (i = 0; i < 3; i++) {                            /* a drop: a short note that rises */
        float e = dm.d[i].e;
        if (e < 1e-4f) {
            dm.d[i].e = 0.0f;
            continue;
        }
        for (j = 0; j < N; j++) {
            dm.d[i].ph += dm.d[i].f * (1.25f - 0.25f * e) * s.warp;
            if (dm.d[i].ph > 1.0f)
                dm.d[i].ph -= 1.0f;
            e *= 0.99965f;
            y = lm_sint(dm.d[i].ph) * e * e * 0.055f * gh;
            out[j] += y;
            F.a[j] += y * 1.4f;
            F.b[j] += y * 1.4f;
        }
        dm.d[i].e = e;
    }
}

static float bt[N] LI_POOL, el[N] LI_POOL, er[N] LI_POOL;

void li_render(int32_t *lr, uint32_t n, float gain)
{
    const uint8_t *p;
    uint32_t i, k, inc;
    float rsd, esd, lev, wear, lvl = 0.0f, x;
    if (n > N)
        n = N;
    commands();
    p = par;
    glides(p);
    if (li.run && !li.hold) {                            /* the sixteenths */
        li.sph += BT * (float)p[P_TEMPO] * (4.0f / 60.0f) * s.warp;
        while (li.sph >= 1.0f) {
            li.sph -= 1.0f;
            li.step++;
            gen_step(p);
        }
        if (dm.late && --dm.late == 0)
            drum_hit(dm.what);
    }
    for (i = 0; i < N; i++)
        F.l[i] = F.r[i] = F.a[i] = F.b[i] = F.e[i] = Q.l[i] = Q.r[i] = 0.0f;
    /* the voices */
    lev = s.run;
    GLIDE(s.run, li.hold ? 0.0f : 1.0f, 0.03f);
    for (i = 0; i < NV; i++) {
        uint32_t la = i < 4u ? L_BASSE : i < 7u ? L_MOTIF : L_MELO;
        const uint8_t *q = p + (la == L_BASSE ? P_BAIR : la == L_MOTIF ? P_MAIR : P_LAIR);
        float vib = (float)p[P_LVIB] * 0.01f;
        if (la == L_BASSE)
            flute(i, p, s.lay[la] * lev * (i < 2u ? 0.4f + (float)p[P_BLOW] * 0.01f : 1.0f), (float)q[0] * 0.01f, 0.0f,
                  (float)p[P_BREV] * 0.02f, (float)p[P_BECH] * 0.01f);
        else if (la == L_MOTIF)
            flute(i, p, s.lay[la] * lev, (float)q[0] * 0.01f, vib * 0.5f, (float)p[P_MREV] * 0.02f, (float)p[P_MECH] * 0.01f);
        else
            flute(i, p, i > 7u ? s.keys * lm_max((float)p[P_FLUTE] * (1.0f / 80.0f), 0.2f) : s.lay[la] * lev, (float)q[0] * 0.01f, vib,
                  (float)p[P_LREV] * 0.02f, (float)p[P_LECH] * 0.01f);
    }
    drone(p, Q.l, Q.r, s.lay[L_DRONE] * lev);
    drums(p, bt, s.lay[L_BATT] * lev);
    /* the flutes' tone, then what goes to the space */
    rsd = (float)p[P_DREV] * 0.02f;
    esd = (float)p[P_DECH] * 0.01f;
    x = (float)p[P_TREV] * 0.02f;
    for (i = 0; i < N; i++) {
        dk[0] += (F.l[i] - dk[0]) * s.dark;
        dk[1] += (F.r[i] - dk[1]) * s.dark;
        dk[2] += (F.a[i] - dk[2]) * s.dark;
        dk[3] += (F.b[i] - dk[3]) * s.dark;
        F.l[i] = dk[0];
        F.r[i] = dk[1];
        F.a[i] = dk[2] + Q.l[i] * rsd + bt[i] * x;
        F.b[i] = dk[3] + Q.r[i] * rsd + bt[i] * x;
        Q.e[i] = (Q.l[i] + Q.r[i]) * esd + bt[i] * (float)p[P_TECH] * 0.01f;
    }
    echo_block(p, el, er);
    /* the reverb: eight lines and a mirror between them; the ether: its sound an octave up, back into it */
    {
        float fr = s.froz > 0.5f || li.hold ? 1.0f : 0.0f, fb = fr > 0.0f ? 1.0f : s.fb, c1 = fr > 0.0f ? 1.0f : 0.30f,
              c2 = fr > 0.0f ? 0.0f : 0.008f, in = 0.5f * (1.0f - s.froz), wet = s.wet * wgn, eth = s.eth * (1.0f - s.froz), we = 0.0f;
        for (i = 0; i < N; i++) {
            float v[8], sum = 0.0f, a = F.a[i] + el[i] * 0.25f + seth, b = F.b[i] + er[i] * 0.25f + seth, l, r, w;
            int16_t *o = RB;
            for (k = 0; k < 8; k++) {
                float z = (float)o[rp[k]] * (1.0f / 16000.0f);
                rl[k] += (z - rl[k]) * c1;
                rh[k] += (rl[k] - rh[k]) * c2;
                v[k] = (rl[k] - rh[k]) * fb;
                sum += v[k];
                o += RD[k];
            }
            sum *= 0.25f;
            o = RB;
            for (k = 0; k < 8; k++) {
                o[rp[k]] = q16((k & 1u ? b : a) * in + v[k] - sum);
                if (++rp[k] >= RD[k])
                    rp[k] = 0;
                o += RD[k];
            }
            l = v[0] + v[2] - v[4] + v[6];
            r = v[1] - v[3] + v[5] + v[7];
            we += l * l + r * r;
            /* an octave up: two heads read the line twice as fast, each fades where the other is whole */
            slp += ((l + r) * 0.5f - slp) * 0.35f;
            shp += (slp - shp) * 0.03f;
            SB[sw_] = q16(slp - shp);
            sphs += 1.0f;
            if (sphs >= (float)(SL / 2u))
                sphs -= (float)(SL / 2u);
            {
                uint32_t h = (uint32_t)sphs, i0 = (sw_ + h * 1u + 1u) % SL, i1 = (i0 + SL / 2u) % SL;
                w = sphs * (2.0f / (float)SL);           /* 0..1 across a half line */
                w = w * w * (3.0f - 2.0f * w);
                /* the first head's delay goes 2048 -> 1024, the second's 1024 -> 0 as the write head moves on */
                seth = ((float)SB[i0] * w + (float)SB[i1] * (1.0f - w)) * (1.0f / 16000.0f) * eth;
            }
            sw_ = (sw_ + 1u) % SL;
            /* everything together */
            x = 0.70f * bt[i];
            F.l[i] = F.l[i] + Q.l[i] + l * wet + el[i] + x;
            F.r[i] = F.r[i] + Q.r[i] + r * wet + er[i] + x;
        }
        we *= 1.0f / (2.0f * (float)N);
        wenv += (we - wenv) * (we > wenv ? 0.02f : 0.006f);
        GLIDE(wgn, wenv * s.wet * s.wet > WET_MAX ? lm_exp2(-0.4f * lm_log2(wenv * s.wet * s.wet * (1.0f / WET_MAX))) : 1.0f, 0.03f);
#ifdef LI_DEBUG
        li_dbg = wenv * s.wet * s.wet;
#endif
    }
    for (k = 0; k < 8; k++) {                            /* (nothing denormal rests in the filters) */
        if (lm_abs(rl[k]) < 1e-9f) rl[k] = 0.0f;
        if (lm_abs(rh[k]) < 1e-9f) rh[k] = 0.0f;
    }
    if (s.cut > 0.002f) {                                /* FERMER: a lid comes down */
        float fc = 9000.0f * lm_exp2(-4.7f * s.cut), bp, mix = lm_min(s.cut * 12.0f, 1.0f);
        sv_set(&mf[0], fc, 0.8f);
        mf[1].k = mf[0].k; mf[1].a1 = mf[0].a1; mf[1].a2 = mf[0].a2; mf[1].a3 = mf[0].a3;
        for (i = 0; i < N; i++) {
            x = sv_lp(&mf[0], F.l[i], &bp);
            F.l[i] += (x - F.l[i]) * mix;
            x = sv_lp(&mf[1], F.r[i], &bp);
            F.r[i] += (x - F.r[i]) * mix;
        }
    }
    if (s.lum > 0.002f)                                  /* OUVRIR: the air above comes forward */
        for (i = 0; i < N; i++) {
            xl[0] += (F.l[i] - xl[0]) * 0.22f;
            xl[1] += (F.r[i] - xl[1]) * 0.22f;
            F.l[i] += (F.l[i] - xl[0]) * s.lum * 1.6f;
            F.r[i] += (F.r[i] - xl[1]) * s.lum * 1.6f;
        }
    /* the tape's wear, MASTER, the ceiling */
    wear = (float)p[P_WEAR] * 0.01f;
    wear *= wear;
    wr.p1 += 0.55f * BT;
    if (wr.p1 >= 1.0f)
        wr.p1 -= 1.0f;
    wr.p2 += 6.3f * BT;
    if (wr.p2 >= 1.0f)
        wr.p2 -= 1.0f;
    x = 40.0f + wear * (380.0f * (1.0f + lm_sint(wr.p1)) + 7.0f * (1.0f + lm_sint(wr.p2)));
    {
        float dd = (x - wr.d) * (1.0f / (float)N), hiss = wear * 0.006f, sl = s.fade * s.sil, m0 = s.mast, m1 = gain * 8300000.0f;
        float dm_ = (m1 - m0) * (1.0f / (float)N);
        for (i = 0; i < N; i++) {
            float y[2], pos, fr;
            uint32_t a, b;
            WB[ww][0] = q16(F.l[i] * 0.72f);
            WB[ww][1] = q16(F.r[i] * 0.72f);
            wr.d += dd;
            pos = (float)(ww + WLN) - wr.d;
            a = (uint32_t)pos;
            fr = pos - (float)a;
            b = (a + 1u) & (WLN - 1u);
            a &= WLN - 1u;
            wr.hs += (lm_noise(&nrng) - wr.hs) * 0.4f;
            m0 += dm_;
            for (k = 0; k < 2; k++) {
                float v = ((float)WB[a][k] * (1.0f - fr) + (float)WB[b][k] * fr) * (1.0f / 16000.0f) + wr.hs * hiss, w;
                v *= sl;
                w = lm_abs(v);
                if (w > 0.75f) {                         /* a soft ceiling */
                    w = (w - 0.75f) * 4.0f;
                    w = 0.75f + 0.25f * w / (1.0f + w);
                    v = v < 0.0f ? -w : w;
                }
                lvl += lm_abs(v);
                y[k] = v * m0;
            }
            ww = (ww + 1u) & (WLN - 1u);
            if (i < n) {
                lr[2u * i] = (int32_t)y[0];
                lr[2u * i + 1u] = (int32_t)y[1];
            }
        }
        s.mast = m1;
    }
    li.opening = g.op != 0;
    for (i = 0; i < 8u; i++)
        li.vn[i] = V[i].on ? V[i].note : 0;
    li.level += (lvl * (1.0f / (2.0f * (float)N)) - li.level) * 0.1f;
    inc = 5805u;                                         /* a block in microseconds */
    {
        static uint32_t us;
        us += inc;
        li.ms += us / 1000u;
        us %= 1000u;
    }
}

void li_panic(void)
{
    uint32_t i;
    li.run = 0;
    for (i = 0; i < NV; i++) {
        V[i].on = 0;
        V[i].e = 0.0f;
    }
    s.fade = 0.0f;
}

void li_init(void)
{
    uint32_t i;
    static const float PAN[NV] = {0.0f, 0.0f, -0.12f, 0.12f, -0.2f, 0.2f, 0.05f, -0.08f, -0.15f, 0.15f, -0.05f, 0.05f};
    for (i = 0; i < NV; i++)
        V[i].pan = PAN[i];
    for (i = 0; i < 6; i++)
        D[i].lp = 0.27f * (float)i - (float)(int32_t)(0.27f * (float)i);
    s.warp = s.oct = s.sil = s.run = s.keys = s.dk = 1.0f;
    s.fb = 0.9f;
    s.dark = 0.4f;
    wr.d = 40.0f;
}

/* ---- the eight landscapes as they come ---- */
#define COMMON_T 20, 60, 40
const uint8_t LI_DEFAULT[NPAY][NP] = {
/*   levels: basse motif melo drone batt | flute light tempo root mode calm
     drone:  mat col air wid drift att rel rev echo
     basse:  flute loop oct hold change air low rev echo
     motif:  flute notes oct pas change air attack rev echo
     melody: flute phrases oct glide memory air vibrato rev echo
     drum:   kind density swing snare hat low dry rev echo
     space:  echo time feedback reverb size ether dark wear | walk length nature wide loop */
 /* RIZIERE */ {70, 70, 70, 70, 70,  80, 60, 57, 2, MO_MAJ, 60,  DM_SHO, 50, 12, 70, 40, 60, 75, 40, 10,
   FL_SOUFFLE, 1, 1, 85, 25, 23, 60, 50, 5,   FL_SOUFFLE, 35, 1, 3, 20, 38, 30, 50, 30,
   FL_SOUFFLE, 30, 1, 35, 60, 38, 75, 50, 40,   BT_LENT, 40, 8, 60, 40, 50, 80, 6, 3,
   25, 1, 45, 34, 66, 22, 40, 15,   1, 0, 1, 40, 0},
 /* AUBE */ {66, 70, 66, 74, 0,  80, 72, 52, 9, MO_MAJ, 66,  DM_VERRE, 58, 10, 80, 45, 62, 78, 46, 15,
   FL_PURE, 1, 1, 85, 30, 14, 52, 56, 6,   FL_PURE, 34, 1, 3, 25, 24, 42, 58, 40,
   FL_SOUFFLE, 26, 1, 45, 55, 34, 60, 62, 48,   BT_AUCUN, 30, 10, 50, 40, 40, 70, 10, 6,
   34, 1, 52, 44, 78, 38, 38, 12,   1, 0, 0, 45, 0},
 /* PLUIE */ {68, 68, 66, 68, 60,  80, 50, 54, 4, MO_DOR, 62,  DM_SOUFFLE, 44, 40, 82, 50, 58, 74, 50, 14,
   FL_SOUFFLE, 1, 1, 85, 30, 30, 58, 54, 6,   FL_PURE, 40, 1, 1, 30, 30, 26, 56, 46,
   FL_SOUFFLE, 28, 1, 35, 60, 44, 70, 58, 46,   BT_PLUIE, 46, 14, 40, 52, 44, 70, 22, 24,
   40, 1, 55, 44, 76, 30, 48, 24,   1, 0, 1, 45, 0},
 /* MOISSON */ {70, 70, 68, 64, 62,  80, 66, 62, 7, MO_LYD, 54,  DM_CORDES, 42, 14, 74, 44, 56, 70, 42, 10,
   FL_BANDE, 1, 1, 85, 28, 24, 62, 46, 5,   FL_BANDE, 38, 1, 3, 24, 34, 24, 48, 30,
   FL_BANDE, 34, 1, 30, 64, 36, 70, 50, 40,   BT_LENT, 34, 22, 56, 34, 56, 74, 7, 4,
   26, 1, 46, 34, 64, 18, 46, 32,   1, 0, 0, 42, 0},
 /* PYLONE */ {70, 70, 70, 80, 0,  80, 60, 46, 11, MO_MIN, 75,  DM_SHO, 34, 14, 70, 40, 60, 75, 40, 12,
   FL_SOUFFLE, 1, 1, 85, 25, 30, 60, 50, 5,   FL_SOUFFLE, 35, 1, 3, 20, 50, 30, 50, 34,
   FL_SOUFFLE, 30, 1, 35, 60, 50, 100, 50, 46,   BT_SOURD, 40, 0, 60, 24, 50, 80, 6, 4,
   28, 1, 50, 46, 85, 28, 76, 18,   1, 0, 1, 40, 0},
 /* VENT */ {64, 66, 72, 76, 0,  80, 56, 50, 4, MO_MIN, 72,  DM_SOUFFLE, 50, 60, 90, 62, 66, 80, 54, 18,
   FL_SOUFFLE, 1, 1, 85, 25, 40, 54, 56, 6,   FL_BAMBOU, 35, 1, 3, 22, 40, 36, 60, 48,
   FL_BAMBOU, 40, 1, 40, 58, 46, 82, 62, 52,   BT_AUCUN, 30, 10, 50, 40, 50, 70, 12, 8,
   38, 3, 52, 48, 84, 30, 58, 22,   1, 0, 1, 40, 0},
 /* NUIT */ {72, 64, 64, 78, 46,  80, 42, 42, 6, MO_MIN, 80,  DM_TERRE, 40, 20, 66, 36, 64, 80, 40, 10,
   FL_PURE, 1, 1, 85, 20, 20, 74, 54, 5,   FL_PURE, 32, 1, 3, 18, 22, 44, 60, 44,
   FL_SOUFFLE, 24, 1, 50, 66, 40, 80, 62, 54,   BT_SOURD, 24, 0, 44, 20, 58, 74, 14, 10,
   36, 3, 54, 50, 90, 34, 84, 20,   1, 0, 2, 40, 0},
 /* HALO */ {60, 64, 66, 82, 0,  80, 70, 44, 0, MO_LYD, 78,  DM_VERRE, 62, 24, 96, 50, 72, 84, 60, 20,
   FL_PURE, 1, 1, 85, 24, 18, 46, 62, 8,   FL_BANDE, 33, 1, 2, 20, 32, 52, 70, 54,
   FL_BANDE, 28, 1, 55, 60, 40, 66, 70, 60,   BT_AUCUN, 24, 10, 44, 40, 44, 70, 16, 10,
   44, 3, 58, 58, 94, 62, 44, 16,   1, 1, 0, 55, 0}};
