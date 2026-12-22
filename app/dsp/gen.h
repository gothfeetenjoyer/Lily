/* SPDX-License-Identifier: MPL-2.0 */
/* LILY's writer: chords, inner notes, motif, melody and drum, a sixteenth at a time. Part of lily.c (included there). */

static const int8_t SC[NMO][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10},
                                  {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 11}};
static int32_t fdiv7(int32_t d, int32_t *r)
{
    int32_t o = d >= 0 ? d / 7 : -((6 - d) / 7);
    *r = d - 7 * o;
    return o;
}
int32_t li_semi(uint32_t mode, int32_t deg)
{
    int32_t r, o = fdiv7(deg, &r);
    return 12 * o + SC[mode < NMO ? mode : 0][r];
}
static int minorish(uint32_t mode) { return mode == MO_MIN || mode == MO_DOR; }
static int32_t root_off(const uint8_t *p)    /* the tonic, semitones from D, -5..+6 */
{
    int32_t r = ((int32_t)p[P_ROOT] + 10) % 12;
    return r > 6 ? r - 12 : r;
}
int32_t li_mel_base(const uint8_t *p) { return 62 + root_off(p); }
int32_t li_chord_pc(const uint8_t *p, int32_t deg, int32_t *minor)
{
    int32_t a = li_semi(p[P_MODE], deg), b = li_semi(p[P_MODE], deg + 2);
    if (minor)
        *minor = b - a == 3;
    return ((a + p[P_ROOT]) % 12 + 12) % 12;
}
int32_t li_key_note(const uint8_t *p, uint32_t white) { return li_mel_base(p) - 12 + li_semi(p[P_MODE], (int32_t)white); }
int32_t li_held_note(const uint8_t *p, uint32_t k) { return li_key_note(p, k); }   /* (its flute's own note) */

/* ---- what each landscape knows: its own chords, its way of moving ---- */
enum { ST_WALK, ST_FALL, ST_RISE, ST_FEW };
typedef struct {
    int8_t prog[4][4];                   /* its written progressions */
    uint8_t style;
    int8_t lift;                         /* the motif's register, in notes of its five-note scale */
    float gb, gi, go, gl;                /* how loud the bass, the inner note, the motif, the melody */
} pay_t;
static const pay_t PAY[NPAY] = {
    {{{5, 3, 0, 5}, {5, 3, 0, 4}, {2, 5, 1, 2}, {0, 4, 5, 3}}, ST_WALK, 0, .34f, .13f, .13f, .105f},   /* Riziere */
    {{{0, 4, 3, 0}, {0, 2, 3, 4}, {3, 0, 4, 5}, {0, 5, 3, 4}}, ST_RISE, 0, .28f, .15f, .13f, .11f},    /* Aube */
    {{{0, 6, 3, 0}, {0, 3, 2, 6}, {5, 6, 0, 0}, {0, 2, 3, 6}}, ST_WALK, 1, .30f, .13f, .115f, .10f},   /* Pluie */
    {{{0, 1, 0, 4}, {0, 5, 1, 4}, {3, 0, 1, 0}, {5, 1, 4, 0}}, ST_RISE, -1, .34f, .15f, .13f, .115f},  /* Moisson */
    {{{0, 5, 3, 4}, {0, 2, 5, 4}, {3, 5, 0, 4}, {5, 3, 0, 4}}, ST_FALL, 0, .33f, .12f, .125f, .12f},   /* Pylone */
    {{{0, 6, 5, 6}, {0, 3, 6, 0}, {5, 6, 0, 3}, {0, 2, 6, 5}}, ST_FEW, 0, .30f, .12f, .13f, .13f},     /* Vent */
    {{{0, 0, 5, 5}, {0, 0, 3, 3}, {5, 4, 0, 0}, {0, 6, 5, 4}}, ST_FALL, -1, .34f, .12f, .11f, .11f},   /* Nuit */
    {{{0, 1, 0, 1}, {0, 2, 1, 4}, {5, 1, 0, 0}, {3, 4, 0, 1}}, ST_FEW, 1, .26f, .16f, .12f, .12f}};    /* Halo */

/* ---- the two pieces the landscapes open on (the first hundred seconds of Riziere and of Pylone) ---- */
#define X_ LI_NONE
typedef struct { int16_t at; int8_t d; } lead_t;   /* a sixteenth from the start, a degree (LI_NONE: it stops) */
typedef struct {
    int8_t win[3][8], inn[3][8], cell[6][16];
    uint32_t rest;                       /* bars whose motif is silent */
    const lead_t *lead;
    uint8_t nlead;
} opening_t;
static const lead_t LEAD_V[] = {{64, 5}, {76, X_}, {80, 7}, {88, X_}, {96, 5}, {102, X_}, {110, 9}, {118, X_}, {126, 5},
    {132, X_}, {138, 9}, {148, X_}, {158, 7}, {166, X_}, {174, 8}, {182, X_}, {186, 9}, {192, X_}, {256, 7}, {262, X_},
    {270, 9}, {282, X_}, {290, 7}, {298, X_}, {306, 7}, {318, X_}, {328, 5}, {336, X_}, {344, 7}, {354, X_}, {360, 7},
    {372, X_}};
static const lead_t LEAD_B[] = {{50, 11}, {56, 10}, {63, X_}, {114, 10}, {120, 8}, {127, X_}, {178, 11}, {184, 10},
    {191, X_}, {242, 10}, {248, 8}, {255, X_}, {306, 11}, {312, 10}, {319, X_}, {370, 10}, {376, 8}, {383, X_}};
static const opening_t OPEN[2] = {
    {{{5, 3, 0, 5, 5, 3, 0, 5}, {5, 3, 0, 4, 5, 3, 0, 5}, {5, 3, 0, 5, 2, 5, 1, 2}},
     {{2, -2, -3, 2, 0, -2, 2, 0}, {2, -2, -3, 1, 2, -2, -3, 0}, {0, -2, -3, 2, -3, 0, -2, -3}},
     {{5, X_, X_, X_, 7, X_, X_, X_, 5, X_, X_, X_, 2, X_, X_, X_}, {5, X_, X_, X_, 7, X_, X_, X_, 5, X_, X_, X_, 1, X_, X_, X_},
      {5, X_, X_, X_, 8, X_, X_, X_, 5, X_, X_, X_, 1, X_, X_, X_}, {5, X_, X_, X_, 7, X_, X_, X_, 5, X_, X_, X_, 2, X_, X_, X_},
      {7, X_, X_, X_, 7, X_, X_, X_, 5, X_, X_, X_, 2, X_, X_, X_}, {7, X_, X_, X_, 7, X_, X_, X_, 7, X_, X_, X_, 2, X_, X_, X_}},
     1u << 13 | 1u << 15 | 1u << 17 | 1u << 19 | 1u << 21, LEAD_V, sizeof LEAD_V / sizeof LEAD_V[0]},
    {{{0, 5, 3, 4, 0, 5, 3, 4}, {0, 2, 5, 4, 0, 2, 5, 4}, {3, 5, 0, 4, 3, 5, 0, 4}},
     {{2, 0, -2, 1, 2, 0, -2, 1}, {2, -1, 0, 1, 2, -1, 0, 1}, {-2, 0, 2, 1, -2, 0, 2, 1}},
     {{9, X_, X_, X_, X_, 8, X_, X_, X_, X_, 6, X_, X_, X_, X_, X_}, {9, X_, X_, X_, X_, X_, 7, X_, X_, X_, X_, 6, X_, X_, X_, X_},
      {9, X_, X_, X_, X_, X_, 7, X_, X_, X_, X_, 6, X_, X_, X_, X_}, {X_, X_, 7, X_, X_, X_, X_, 6, X_, X_, X_, X_, 4, X_, X_, X_},
      {X_, X_, 8, X_, X_, X_, X_, 7, X_, X_, X_, X_, 4, X_, X_, X_}, {7, X_, X_, X_, X_, 6, X_, X_, X_, X_, 4, X_, X_, X_, X_, X_}},
     0x888888u, LEAD_B, sizeof LEAD_B / sizeof LEAD_B[0]}};
#undef X_

static struct {
    uint32_t rng, k;                     /* the writer's dice; the landscape */
    uint32_t st, sown;                   /* the motif's way of moving (ST_*); a piece from a seed (0: as the landscape is written) */
    const opening_t *op;                 /* its written opening, while it lasts */
    uint8_t opi, hold, alt, lead_on;     /* the opening's next melody note; bars before a new motif; a bar in two silent */
    int32_t lead_t;                      /* sixteenths before the melody's next move */
    uint8_t ph_n, ph_i, sing;            /* the phrase: its notes, the next one; these four bars sing */
    int8_t ph[4], win_new;
} g;

static uint32_t ri(uint32_t n) { return (lm_rand(&g.rng) >> 8) % n; }
static int chance(int32_t pc) { return (int32_t)ri(100) < pc; }
static uint32_t spread(uint32_t x)       /* a small seed -> the dice, far from its neighbours' */
{
    x = (x + 0x4C494C59u) * 0x9E3779B1u;
    x = (x ^ x >> 15) * 0x85EBCA77u;
    return (x ^ x >> 13) | 1u;
}

/* the five-note scale the motif and the melody walk on, as degrees */
static int32_t penta(uint32_t mode, int32_t i)
{
    static const uint8_t PT[2][5] = {{0, 1, 2, 4, 5}, {0, 2, 3, 4, 6}};
    int32_t o = 0;
    while (i < 0) { i += 5; o -= 7; }
    while (i >= 5) { i -= 5; o += 7; }
    return PT[minorish(mode)][i] + o;
}

static int32_t inner_for(const uint8_t *p, int32_t d)   /* the note between the bass and the motif */
{
    int32_t w = p[P_WIDE], t, m, r = (int32_t)ri(100);
    t = w < 15 || r < 50 - w / 4 ? d + 4 : r < 100 - (w > 55 ? w - 55 : 0) ? d + 2 : r & 1 ? d + 6 : d + 8;
    m = li_semi(p[P_MODE], t);
    while (m > 6) { t -= 7; m -= 12; }
    while (m < -7) { t += 7; m += 12; }
    return t;
}

static int32_t next_deg(const uint8_t *p, int32_t d)     /* a chord that may follow */
{
    static const uint8_t MAJ[7][3] = {{1, 4, 5}, {0, 4, 2}, {5, 1, 3}, {0, 1, 4}, {5, 0, 2}, {1, 3, 0}, {0, 2, 5}};
    static const uint8_t MIN[7][3] = {{5, 2, 3}, {4, 0, 3}, {5, 6, 3}, {5, 4, 0}, {0, 5, 3}, {3, 2, 4}, {2, 5, 0}};
    int32_t i, n = 0, mi;
    for (i = 0; i < 4; i++) {
        n = p[P_WALK] >= 2 && ri(3) == 0 ? (int32_t)ri(7) : (minorish(p[P_MODE]) ? MIN : MAJ)[d % 7][ri(3)];
        li_chord_pc(p, n, &mi);
        if (n != d && (p[P_NAT] == 1 || (p[P_NAT] == 0 && !mi) || (p[P_NAT] == 2 && mi)))
            break;
    }
    return n;
}

static void new_window(const uint8_t *p, int all)        /* the next eight chords */
{
    static const uint8_t LN[3] = {2, 4, 8};
    uint32_t n = LN[p[P_BLOOP] < 3 ? p[P_BLOOP] : 1], i;
    li_pat_t *q = &li.pat;
    if (all || chance(p[P_BCHG] * 2)) {
        if (p[P_WALK] == 0 || (p[P_WALK] == 1 && ri(2))) {
            uint32_t a = ri(4), b = ri(4), ka = g.k, kb = g.k, r = 0;
            if (g.sown) {                                /* a neighbour's chords too, begun anywhere */
                if (chance(40))
                    ka = (g.k & 4u) | ri(4);
                if (chance(40))
                    kb = (g.k & 4u) | ri(4);
                r = chance(35) ? ri(4) : 0u;
            }
            for (i = 0; i < n; i++)
                q->win[i] = PAY[i < 4 ? ka : kb].prog[i < 4 ? a : b][(i + r) & 3u];
        } else {
            q->win[0] = PAY[g.k].prog[ri(4)][0];
            for (i = 1; i < n; i++)
                q->win[i] = (int8_t)next_deg(p, q->win[i - 1]);
        }
    } else if (chance(p[P_BCHG] * 3) && n > 1) {
        i = 1 + ri(n - 1);
        q->win[i] = (int8_t)next_deg(p, q->win[i - 1]);
    }
    for (i = n; i < 8; i++)
        q->win[i] = q->win[i - n];
    for (i = 0; i < 8; i++)
        q->inn[i] = (int8_t)inner_for(p, q->win[i]);
}

static uint32_t cell_len(const uint8_t *p)
{
    static const uint8_t LN[4] = {8, 12, 14, 16};
    return LN[p[P_MSTEP] & 3];
}

static void new_cell(const uint8_t *p)
{
    static const uint16_t RY[6] = {0x0409, 0x0811, 0x1041, 0x0209, 0x2081, 0x1111};   /* where a walking motif falls */
    static const int8_t FALL[6][3] = {{9, 8, 6}, {8, 7, 4}, {7, 6, 4}, {9, 7, 6}, {6, 4, 3}, {11, 9, 7}};
    static const uint8_t FRY[3][3] = {{0, 5, 10}, {2, 7, 12}, {0, 6, 11}};
    static const int8_t RISE[5][4] = {{0, 2, 4, 7}, {2, 4, 7, 8}, {-3, 0, 2, 4}, {4, 5, 7, 9}, {0, 4, 5, 7}};
    static const uint8_t RRY[3][4] = {{0, 3, 6, 10}, {0, 4, 8, 12}, {2, 5, 8, 11}};
    static const int8_t S[6] = {1, -1, 2, -1, 1, -2};
    int8_t *c = li.pat.cell;
    uint32_t i, n = cell_len(p), st = g.st, a, b;
    int32_t d = p[P_MDENS], q, l = PAY[g.k].lift;
    for (i = 0; i < 16; i++)
        c[i] = LI_NONE;
    if (g.sown && chance(60)) {                          /* a motif of its own: where it falls, then how it moves */
        uint32_t on[5], k = st == ST_FEW ? 2 : 3 + ri(2), at = ri(3), gap = n / k;
        for (i = 0; i < k; i++) {
            on[i] = at;
            at += gap - 1u + ri(3);
        }
        q = st == ST_FALL ? 6 + (int32_t)ri(4) : st == ST_RISE ? 1 + (int32_t)ri(4) : 3 + (int32_t)ri(4);
        for (i = 0; i < k; i++) {
            if (on[i] < n)
                c[on[i]] = (int8_t)penta(p[P_MODE], q + l);
            q += st == ST_FALL ? -1 - (int32_t)ri(2) : st == ST_RISE ? 1 + (int32_t)ri(2) : S[ri(6)];
            q = q < 1 ? 2 : q > 9 ? 8 : q;
        }
    } else if (st == ST_FALL) {
        a = ri(6);
        b = ri(3);
        for (i = 0; i < 3; i++)
            c[FRY[b][i] % n] = (int8_t)(FALL[a][i] + 2 * l);
    } else if (st == ST_RISE) {
        a = ri(5);
        b = ri(3);
        for (i = 0; i < 4; i++)
            if (i < 3 || ri(2))
                c[RRY[b][i] % n] = (int8_t)penta(p[P_MODE], (RISE[a][i] + 7) * 5 / 7 - 4 + l);
    } else {
        uint32_t r = RY[ri(6)];
        if (st == ST_FEW)
            r = ri(2) ? 0x0101 : 0x0041;
        q = 3 + (int32_t)ri(3) + l;
        for (i = 0; i < n; i++)
            if (r >> i & 1u) {
                c[i] = (int8_t)penta(p[P_MODE], q);
                q += S[ri(6)];
                q = q < 2 + l ? 3 + l : q > 7 + l ? 6 + l : q;
            }
    }
    for (i = 1; i < n; i++) {                            /* NOTES: thinner, or notes added between */
        if (c[i] != LI_NONE && d < 35 && chance((35 - d) * 2))
            c[i] = LI_NONE;
        else if (c[i] == LI_NONE && d > 35 && c[i - 1] == LI_NONE && chance((d - 35) / 2))
            c[i] = (int8_t)penta(p[P_MODE], 3 + (int32_t)ri(5) + l);
    }
    for (i = 0; i < n && c[i] == LI_NONE; i++)
        ;
    if (i == n)
        c[0] = (int8_t)penta(p[P_MODE], 4 + l);
    g.hold = 4;
    g.alt = (uint8_t)chance(clamp_i(((int32_t)p[P_CALM] - 25) * 6 / 5, 0, 95));
}

static void tweak_cell(const uint8_t *p)                 /* one note of the motif moves to its neighbour */
{
    int8_t *c = li.pat.cell;
    int32_t t, k;
    for (t = 0; t < 24; t++) {
        uint32_t i = ri(16);
        if (c[i] == LI_NONE)
            continue;
        for (k = -5; k < 14; k++)
            if (penta(p[P_MODE], k) >= c[i]) {
                k += ri(2) ? 1 : -1;
                if (penta(p[P_MODE], k) >= 0 && penta(p[P_MODE], k) <= 11)
                    c[i] = (int8_t)penta(p[P_MODE], k);
                return;
            }
        return;
    }
}

static void new_phrase(const uint8_t *p)                 /* one to four notes: remembered, or new */
{
    int8_t (*m)[4] = li.pat.mem;
    uint32_t i, k = ri(3), st = g.st;
    static const int8_t PL[4][2] = {{11, 10}, {10, 8}, {9, 8}, {11, 9}};
    if (m[k][0] != LI_NONE && chance(p[P_LMEM])) {
        for (i = 0; i < 4; i++)
            g.ph[i] = m[k][i];
    } else {
        for (i = 0; i < 4; i++)
            g.ph[i] = LI_NONE;
        if (st == ST_FALL && !(g.sown && ri(2))) {
            i = ri(4);
            g.ph[0] = PL[i][0];
            g.ph[1] = PL[i][1];
        } else {
            uint32_t n = 1 + ri(st == ST_FEW ? 4 : 3);
            int32_t q = 4 + (int32_t)ri(4);
            for (i = 0; i < n; i++) {
                g.ph[i] = (int8_t)penta(p[P_MODE], q);
                q += (int32_t)ri(4) - 2 + (ri(2) ? 0 : 1);
                q = q < 3 ? 4 : q > 8 ? 7 : q;
            }
        }
        for (i = 0; i < 4; i++)
            m[k][i] = g.ph[i];
    }
    for (g.ph_n = 0; g.ph_n < 4 && g.ph[g.ph_n] != LI_NONE; g.ph_n++)
        ;
    g.ph_i = 0;
}

static void drum_bar(const uint8_t *p, uint32_t bar)     /* the bar's kick, snare, open hat, hats */
{
    uint32_t k, dn = p[P_TDENS], K = 0, S = 0, C = 0, H = 0;
    switch (p[P_TKIND]) {
    case BT_LENT:
        for (k = 0; k < 16; k++) {
            uint32_t q = k & 7u;
            if (q == 0 || (q == (bar % 4 == 3 ? 3u : 2u) && dn >= 15))
                K |= 1u << k;
            if (q == 4)
                S |= 1u << k;
            if (q == 6 && dn >= 25)
                C |= 1u << k;
            if ((k & 1u) && chance((int32_t)dn * 3 / 4))
                H |= 1u << k;
        }
        if (dn > 60 && chance((int32_t)dn - 40))
            K |= 1u << (ri(2) ? 7 : 11);
        break;
    case BT_SOURD:
        K = 1u | ((bar & 1u) && dn >= 15 ? 1u << 10 : 0u);
        S = 1u << 8;
        for (k = 1; k < 16; k += 2)
            if (dn > 45 && chance((int32_t)dn - 40))
                H |= 1u << k;
        break;
    case BT_PLUIE:
        if ((bar & 1u) == 0u && dn >= 20)
            K = 1u;
        for (k = 0; k < 16; k++)
            if (chance(6 + (int32_t)dn / 2))
                (ri(3) ? &C : &H)[0] |= 1u << k;
        break;
    default:
        break;
    }
    li.dr[0] = (uint16_t)K;
    li.dr[1] = (uint16_t)S;
    li.dr[2] = (uint16_t)C;
    li.dr[3] = (uint16_t)H;
}

static uint32_t chord_len(const uint8_t *p) { static const uint8_t LN[5] = {16, 32, 64, 128, 0}; return LN[p[P_DUR] < 5 ? p[P_DUR] : 0]; }

static void play_chord(const uint8_t *p)
{
    const pay_t *y = &PAY[g.k];
    uint32_t c = li.ci;
    int32_t b = li_mel_base(p) - 12, o = ((int32_t)p[P_BOCT] - 1) * 12;
    if (li_semi(p[P_MODE], li.pat.win[c]) > 9)
        o -= 12;                                         /* (the seventh degree sits under the tonic) */
    li.cstep = 0;
    li.clen = chord_len(p);
    li.bass = (uint8_t)(b + li_semi(p[P_MODE], li.pat.win[c]) + o);
    v_note(L_BASSE, 0, li.bass, y->gb);
    v_note(L_BASSE, 1, (uint32_t)(b + 12 + li_semi(p[P_MODE], li.pat.inn[c])), y->gi);
}

static void next_chord(const uint8_t *p)
{
    li.ci = (uint8_t)((li.ci + 1u) & 7u);
    if (li.ci == 0 && !p[P_LOOP]) {
        uint32_t w = li.step / 128u;
        if (g.op && w < 3u) {
            uint32_t i;
            for (i = 0; i < 8; i++) {
                li.pat.win[i] = g.op->win[w][i];
                li.pat.inn[i] = g.op->inn[w][i];
            }
        } else {
            g.op = 0;
            new_window(p, 0);
        }
    }
    play_chord(p);
}

static void lead_step(const uint8_t *p)                  /* the melody: phrases, and the silence around them */
{
    int32_t b = li_mel_base(p) + ((int32_t)p[P_LOCT] - 1) * 12, v = p[P_LPHR], calm = p[P_CALM];
    if (g.op) {
        while (g.opi < g.op->nlead && (uint32_t)g.op->lead[g.opi].at <= li.step) {
            int32_t d = g.op->lead[g.opi++].d;
            if (d == LI_NONE)
                v_off(L_MELO);
            else if (v)
                v_note(L_MELO, 0, (uint32_t)(b + li_semi(p[P_MODE], d)), PAY[g.k].gl);
        }
        return;
    }
    if ((li.step & 63u) == 0u)                           /* every four bars: does it sing? */
        g.sing = (uint8_t)(v && chance(clamp_i(35 + v - (calm - 60) / 2, 10, 100)));
    if (--g.lead_t > 0)
        return;
    if (g.lead_on) {
        if (g.ph_i < g.ph_n && !(g.st == ST_WALK && ri(2))) {   /* the phrase goes on, tied */
            v_note(L_MELO, 0, (uint32_t)(b + li_semi(p[P_MODE], g.ph[g.ph_i++])), PAY[g.k].gl);
            g.lead_t = 6 + 2 * (int32_t)ri(4);
            return;
        }
        v_off(L_MELO);
        g.lead_on = 0;
        g.lead_t = (4 + 2 * (int32_t)ri(4)) * (20 + 2 * calm) / (110 + v) + (g.ph_i >= g.ph_n ? 4 : 0);
        return;
    }
    if (!g.sing) {
        g.lead_t = 2;
        return;
    }
    if (g.ph_i >= g.ph_n)
        new_phrase(p);
    v_note(L_MELO, 0, (uint32_t)(b + li_semi(p[P_MODE], g.ph[g.ph_i++])), PAY[g.k].gl);
    g.lead_on = 1;
    g.lead_t = 6 + 2 * (int32_t)ri(4);
}

static void motif_step(const uint8_t *p)
{
    uint32_t s = li.step, bar = s / 16u, n = cell_len(p);
    int32_t b = li_mel_base(p) + ((int32_t)p[P_MOCT] - 1) * 12, d;
    int rest;
    if ((s & 63u) == 0u && s && !p[P_LOOP]) {            /* every four bars: another note, or another motif */
        if (g.op) {
            if (bar < 24u)
                for (d = 0; d < 16; d++)
                    li.pat.cell[d] = g.op->cell[bar / 4u][d];
        } else if (chance(p[P_MCHG] * 5)) {
            if (g.hold <= 1u || p[P_MCHG] > 75)
                new_cell(p);
            else {
                tweak_cell(p);
                g.hold--;
            }
        }
    }
    li.mlen = (uint8_t)n;
    li.mi = (uint8_t)(n == 16u ? s & 15u : s % n);
    rest = g.op ? (int)(g.op->rest >> (bar % 24u) & 1u)
         : g.st == ST_FALL ? (bar & 3u) == 3u : g.alt && (bar & 1u);
    d = li.pat.cell[li.mi];
    if (d != LI_NONE && !rest)
        v_note(L_MOTIF, 0, (uint32_t)(b + li_semi(p[P_MODE], d)), PAY[g.k].go);
}

static void gen_step(const uint8_t *p)                   /* a sixteenth begins */
{
    uint32_t s = li.step, k = s & 15u;
    if (k == 0u)
        drum_bar(p, s / 16u);
    if (s == 0u)
        play_chord(p);
    else {
        li.cstep++;
        if (li.clen != chord_len(p))
            li.clen = chord_len(p);
        if (li.clen && li.cstep >= li.clen)
            next_chord(p);
        else if (li.clen && li.cstep * 85u >= li.clen * p[P_BHOLD] && p[P_BHOLD] < 85u)
            v_off(L_BASSE);
    }
    motif_step(p);
    lead_step(p);
    drum_step(p, k);
}

static void sow_style(void)              /* a seed's motif moves as the landscape's, or as another's */
{
    g.sown = 1;
    if (chance(45))
        g.st = ri(4);
}
static void gen_reset(uint32_t k, const uint8_t *p, const li_pat_t *pat)   /* a landscape begins */
{
    uint32_t i, piece;
    g.k = k < NPAY ? k : 0;
    g.lead_on = g.ph_n = g.ph_i = g.opi = g.alt = 0;
    g.sing = 0;
    g.lead_t = 24;
    g.hold = 4;
    g.op = 0;
    li.step = 0;
    li.ci = 0;
    li.sph = 0.0f;
    g.sown = 0;
    g.st = PAY[g.k].style;
    if (pat && pat->used == 1u) {                        /* kept: it begins as it was, then goes its own way */
        li.pat = *pat;
        g.rng = li.pat.seed | 1u;
        if (li.pat.seed <= 0xFFFFu) {
            g.rng = spread(li.pat.seed);
            sow_style();
        }
        if (li_seed)
            g.rng = spread(li_seed ^ 0x5A5Au);
        return;
    }
    li.pat.used = 0;
    li.pat.held = 0;
    for (i = 0; i < 12; i++)
        li.pat.mem[i / 4][i & 3] = LI_NONE;
    piece = (g.k & 3u) == 0u && p[P_DUR] == 0 && p[P_BLOOP] == 1 && p[P_MSTEP] == 3 && !p[P_LOOP];
    if (li_seed && !(piece && pat && pat->used == 2u)) {     /* sown: chords, motif, melody, all from it */
        li.pat.seed = li_seed & 0xFFFFu;
        g.rng = spread(li.pat.seed);
        sow_style();
        new_window(p, 1);
        new_cell(p);
        return;
    }
    if (!li.pat.seed)
        li.pat.seed = 0x4C494C59u;                       /* "LILY" */
    li.pat.seed = li.pat.seed * 1664525u + 1013904223u;
    g.rng = li.pat.seed | 1u;
    if (li_seed) {                                       /* the written piece, and the seed's music after it */
        li.pat.seed = li_seed & 0xFFFFu;
        g.rng = spread(li.pat.seed);
        sow_style();
    }
    if (piece) {
        g.op = &OPEN[g.k == 4u];
        for (i = 0; i < 8; i++) {
            li.pat.win[i] = g.op->win[0][i];
            li.pat.inn[i] = g.op->inn[0][i];
        }
        for (i = 0; i < 16; i++)
            li.pat.cell[i] = g.op->cell[0][i];
    } else {
        new_window(p, 1);
        new_cell(p);
    }
}
