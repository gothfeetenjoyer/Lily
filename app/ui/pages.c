/* SPDX-License-Identifier: MPL-2.0 */
/* The pages: what each shows, its four settings, and how it is drawn (the board "Lily, maquette des écrans" is their
 * plan). Part of ui/paint.c. */

/* ---- the plan ---- */
const char *const O_ROOT[12] = {"DO", "DO#", "RÉ", "RÉ#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI"};
static const char *const O_MODE[] = {"MAJEUR", "MINEUR", "DORIEN", "LYDIEN", "PENTA"};
static const char *const O_DM[] = {"SOUFFLE", "SHŌ", "CORDES", "VERRE", "TERRE"};
static const char *const O_FL[] = {"PURE", "SOUFFLÉE", "BANDE", "BAMBOU"};
static const char *const O_BT[] = {"AUCUN", "LENT", "SOURD", "PLUIE"};
static const char *const O_WALK[] = {"FIDÈLE", "PROMENADE", "LIBRE"};
static const char *const O_LOOP[] = {"2", "4", "8"};
static const char *const O_OCT[] = {"-1", "0", "+1"};
static const char *const O_STEP[] = {"8", "12", "14", "16"};
static const char *const O_TIME[] = {"1/8", "1/8.", "1/4", "1/4."};
static const char *const O_DUR[] = {"1 MES.", "2 MES.", "4 MES.", "8 MES.", "JAMAIS"};
static const char *const O_NAT[] = {"CLAIR", "MÊLÉ", "TRISTE"};
static const char *const O_INF[] = {"INFINI", "BOUCLE"};
static const char *const O_TUNE[] = {"432 Hz", "440 Hz", "442 Hz"};
static const char *const O_MIDI[] = {"muet", "sortie", "tout"};
static const char *const O_KEYS[] = {"éteintes", "douces", "vives"};
static const char *const O_SCR[] = {"calme", "vivant"};
const char *const NAMES[8] = {"RIZIÈRE", "AUBE", "PLUIE", "MOISSON", "PYLÔNE", "VENT", "NUIT", "HALO"};
#define V(l, id) {l, id, 0, 0}
#define C(l, id, o) {l, id, sizeof o / sizeof o[0], o}
#define NOALGO 0xFF, 0, 0
#define ALGO(id, o) id, sizeof o / sizeof o[0], o
const page_t PG[NPG] = {
    {0, B_HOME, 0, 2, -1, NOALGO, {V("FLÛTE", P_FLUTE), V("DRONE", P_LEV + L_DRONE), V("BATT.", P_LEV + L_BATT), V("LUMIÈRE", P_LIGHT)}},
    {"TEMPS", B_HOME, 1, 2, -1, NOALGO, {V("TEMPO", P_TEMPO), C("TONIQUE", P_ROOT, O_ROOT), C("MODE", P_MODE, O_MODE), V("CALME", P_CALM)}},
    {"DRONE", B_ENV, 0, 2, L_DRONE, ALGO(P_DMAT, O_DM), {V("COULEUR", P_DCOL), V("AIR", P_DAIR), V("LARGEUR", P_DWID), V("DÉRIVE", P_DDRI)}},
    {"DRONE", B_ENV, 1, 2, L_DRONE, ALGO(P_DMAT, O_DM), {V("ATTAQUE", P_DATT), V("RELÂCHE", P_DREL), V("RÉVERBE", P_DREV), V("ÉCHO", P_DECH)}},
    {"BASSE", B_ARP, 0, 2, L_BASSE, ALGO(P_BFL, O_FL), {C("BOUCLE", P_BLOOP, O_LOOP), C("OCTAVE", P_BOCT, O_OCT), V("TENUE", P_BHOLD), V("CHANGE", P_BCHG)}},
    {"BASSE", B_ARP, 1, 2, L_BASSE, ALGO(P_BFL, O_FL), {V("SOUFFLE", P_BAIR), V("GRAVE", P_BLOW), V("RÉVERBE", P_BREV), V("ÉCHO", P_BECH)}},
    {"MOTIF", B_LFO, 0, 2, L_MOTIF, ALGO(P_MFL, O_FL), {V("NOTES", P_MDENS), C("OCTAVE", P_MOCT, O_OCT), C("PAS", P_MSTEP, O_STEP), V("CHANGE", P_MCHG)}},
    {"MOTIF", B_LFO, 1, 2, L_MOTIF, ALGO(P_MFL, O_FL), {V("SOUFFLE", P_MAIR), V("ATTAQUE", P_MATT), V("RÉVERBE", P_MREV), V("ÉCHO", P_MECH)}},
    {"MÉLODIE", B_SEQ, 0, 2, L_MELO, ALGO(P_LFL, O_FL), {V("PHRASES", P_LPHR), C("OCTAVE", P_LOCT, O_OCT), V("GLISSE", P_LGLI), V("MÉMOIRE", P_LMEM)}},
    {"MÉLODIE", B_SEQ, 1, 2, L_MELO, ALGO(P_LFL, O_FL), {V("SOUFFLE", P_LAIR), V("VIBRATO", P_LVIB), V("RÉVERBE", P_LREV), V("ÉCHO", P_LECH)}},
    {"BATTERIE", B_SAVE, 0, 2, L_BATT, ALGO(P_TKIND, O_BT), {V("DENSITÉ", P_TDENS), V("SWING", P_TSWG), V("CAISSE", P_TSN), V("CHARLEY", P_THAT)}},
    {"BATTERIE", B_SAVE, 1, 2, L_BATT, ALGO(P_TKIND, O_BT), {V("GRAVE", P_TLOW), V("SEC", P_TDRY), V("RÉVERBE", P_TREV), V("ÉCHO", P_TECH)}},
    {"ESPACE", B_FX, 0, 2, -1, NOALGO, {V("ÉCHO", P_ECHO), C("TEMPS", P_ETIME, O_TIME), V("RETOUR", P_EFB), V("RÉVERBE", P_REV)}},
    {"ÉTHER", B_FX, 1, 2, -1, NOALGO, {V("TAILLE", P_SIZE), V("ÉTHER", P_ETHER), V("SOMBRE", P_DARK), V("USURE", P_WEAR)}},
    {"ACCORDS", B_EDIT, 0, 1, -1, ALGO(P_WALK, O_WALK), {C("DURÉE", P_DUR, O_DUR), C("NATURE", P_NAT, O_NAT), V("ÉTENDUE", P_WIDE), C("JOUE", P_LOOP, O_INF)}},
    {"JOUER", B_SEL, 0, 1, -1, NOALGO, {V("LUMIÈRE", P_LIGHT), V("ESPACE", P_REV), V("CALME", P_CALM), V("USURE", P_WEAR)}},
    {"RÉGLAGES", B_GLO, 0, 1, -1, NOALGO, {C("ACCORD", G_TUNE, O_TUNE), C("MIDI", G_MIDI, O_MIDI), C("TOUCHES", G_KEYS, O_KEYS), C("ÉCRAN", G_SCR, O_SCR)}},
    {"PAYSAGES", 0xFF, 0, 1, -1, NOALGO, {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}}};
#undef V
#undef C

static float hud;                        /* how far up the home page's settings are, 0..1 */
static uint8_t trail[88];                /* the melody page: what sang, a note every 0.13 s */
static uint32_t trail_ms;
static float pv(uint32_t id) { return (float)*val(id) * 0.01f; }

static char *num(uint32_t v, char *b)
{
    char t[10];
    int32_t n = 0;
    do
        t[n++] = (char)('0' + v % 10u);
    while ((v /= 10u) && n < 9);
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}
void paint_hex(uint32_t v, char *b)
{
    int32_t i;
    for (i = 0; i < 4; i++)
        b[i] = "0123456789ABCDEF"[v >> (12 - 4 * i) & 15u];
    b[4] = 0;
}
static const char *knob_text(const knob_t *k, char *b)
{
    uint32_t v = *val(k->id);
    if (k->n)
        return k->o[v < k->n ? v : 0];
    num(v, b);
    return b;
}
static float knob_val(const knob_t *k) { return k->id == P_TEMPO ? ((float)*val(P_TEMPO) - 40.0f) * (1.0f / 40.0f) : pv(k->id); }

/* ---- the engine's events, seen now ---- */
static float age(uint32_t e) { return li.cnt[e] ? lm_min((float)(li.ms - li.last[e]) * 0.001f, 99.0f) : 99.0f; }
static float act(uint32_t l)             /* how much a layer moves, 0..1 */
{
    float a;
    if (!z.play && l != L_DRONE)
        return 0.0f;
    switch (l) {
    case L_BASSE: return ex(-age(E_BASS) * 0.5f);
    case L_MOTIF: return ex(-age(E_MOTIF) * 1.3f);
    case L_MELO: return z.lead > 0.0f ? 0.95f : ex(z.lead * 1.5f) * 0.9f;
    case L_DRONE:
        a = lm_max(li.de[0], lm_max(li.de[1], lm_max(li.de[2], li.de[3])));
        return a * (0.5f + 0.4f * z.breath);
    default: a = ex(-age(E_KICK) * 5.0f); return lm_max(a, ex(-age(E_SNARE) * 6.0f) * 0.8f);
    }
}

/* ---- the top line, the layer's scale, the settings ---- */
static void head(const char *name, int32_t tabs, int32_t tab)
{
    char bp[8];
    int32_t x = 8 + tl(name), i, b = z.w || ui.boxed, r;
    chip(name, 2, 2, 0);
    if (tabs > 1)
        for (i = 0; i < tabs; i++, x += 5) {
            box(x, 5, 3, 3, R->ink);
            if (i != tab)
                px(x + 1, 6, R->lt);
        }
    num(*val(P_TEMPO), bp);
    x = 117 - tl(bp);
    if (b)
        box(x - 12, 2, tl(bp) + 15, 9, R->ink);
    txt(bp, x, 4, b ? R->lt : R->ink);
    r = z.play && wrapf(z.be, 1.0f) < 0.22f;
    if (z.w)
        box(x - 7 - r, 5 - r, 3 + 2 * r, 3 + 2 * r, 15);
    else {
        box(x - 8, 5 - r, 5, 4, 9);
        box(x - 7, 4 - r, 3, 6, 9);
        px(x - 6, 3 - r, b ? 13 : 12);
        px(x - 5, 2 - r, b ? 13 : 12);
        px(x - 7, 5 - r, 11);
    }
}
static void sub(const char *name, int32_t layer)
{
    int32_t i, h, a;
    if (name)
        chip(name, 2, 14, 0);
    if (layer < 0)
        return;
    box(2, 26, 5, 62, R->ink);
    h = rnd_i(pv(P_LEV + (uint32_t)layer) * 58.0f);
    a = rnd_i((float)h * lm_clamp(act((uint32_t)layer), 0.0f, 1.0f));
    if (li_mute >> layer & 1u)
        a = 0;
    for (i = 0; i < h; i++)
        box(3, 86 - i, 3, 1, i < a ? (i > 50 ? R->hit : R->on) : R->dim);
    if (ui.hot == 9) {
        char t[8];
        num(*val(P_LEV + (uint32_t)layer), t);
        box(8, 80 - h, tl(t) + 4, 9, R->ink);
        txt(t, 10, 82 - h, R->lt);
    }
}
static void strip(const page_t *p, float v)      /* K1 to K4: blades of grass for a value, seeds for a choice */
{
    int32_t y0, x, i, j, u;
    if (v <= 0.02f)
        return;
    y0 = rnd_i(120.0f - 26.0f * v);
    box(0, y0, 120, 27, R->ink);
    for (x = 0; x < W; x++)
        if (NZ[x * 5] > 158)
            px(x, y0 - 1, R->ink);
    for (i = 0; i < 4; i++) {
        const knob_t *k = &p->k[i];
        char t[8];
        int h = ui.hot == i;
        x = i * 30;
        if (i)
            for (j = 6; j < 24; j += 2)
                px(x, y0 + j, R->dim);
        mid(k->l, (float)x + 15.5f, y0 + 4, h ? R->lt : R->mid);
        if (k->n) {
            int32_t m = k->n > 7 ? 1 : k->n > 5 ? 2 : 3, L = k->n * (m + 1) - 1, x1 = rnd_i((float)x + 15.5f - (float)L * 0.5f);
            for (j = 0; j < k->n; j++)
                box(x1 + j * (m + 1), y0 + 12, m, 3, j == *val(k->id) ? (h ? R->hit : R->on) : R->dim);
        } else {
            int32_t on = rnd_i(knob_val(k) * 11.0f);
            for (j = 0; j < 11; j++)
                for (u = 0; u < 2 + rnd_i((float)j * 0.42f); u++)
                    px(x + 5 + j * 2, y0 + 15 - u, j < on ? (h ? R->hit : R->on) : R->dim);
        }
        mid(knob_text(k, t), (float)x + 15.5f, y0 + 20, h ? R->lt : R->mid);
    }
}

/* ---- pieces of landscape ---- */
static void sky(int32_t y1, int deep)
{
    int32_t x, y;
    float T = z.T;
    if (z.w) {
        clouds(80.0f, 44.0f, 1.7f, 0.36f + 0.2f * ex(-z.b_age * 0.55f), 0.28f - (deep ? 0.24f : 0.0f), 0.0f, deep ? 1 : 2, deep ? 5 : 8, y1);
        return;
    }
    for (y = 0; y < y1; y++) {
        for (x = 0; x < W; x++)
            row_[x] = (float)y / (float)y1 * 0.3f;
        nzrow(row_, W, T * 0.05f, 0.035f, (float)y * 0.09f + 3.0f, 0.65f);
        nzrow(row_, W, T * 0.09f, 0.09f, (float)y * 0.2f, 0.35f);
        for (x = 0; x < W; x++) {
            float v = row_[x] + dith(x, y) * 0.18f;
            int32_t c = v > 0.98f ? 2 : v > 0.72f ? 1 : 0;
            scn[y * W + x] = (uint8_t)(deep ? (c == 0 ? 1 : c == 1 ? 2 : 14) : c);
        }
    }
    keys_now();
}
static void far_(int32_t hz)
{
    int32_t x, y;
    for (x = 0; x < W; x++) {
        float a = 2.0f + nz((float)x * 0.16f, 1.0f) * 5.0f, f = 1.0f + nz((float)x * 0.24f + 20.0f, 4.0f) * 3.4f;
        for (y = 0; (float)y < a; y++)
            px(x, hz - y, 2);
        for (y = 0; (float)y < f; y++)
            px(x, hz - y + 1, z.w ? 1 : 3);
    }
}
static void blade(float x, float y, float h, float ln, float c)
{
    int32_t m = rnd_i(h), i;
    for (i = 0; i < m; i++) {
        float u = (float)i / (float)m;
        PX(x + ln * u * u, y - (float)i, G(c - 0.28f + u * 0.42f));
        if (h > 16.0f && u < 0.5f)
            PX(x + ln * u * u + 1.0f, y - (float)i, G(c - 0.4f));
    }
}
static float bl(int32_t i, float *a, float *b, float *c)
{
    *a = (float)BL[i].y * (1.0f / 255.0f);
    *b = (float)BL[i].z * (1.0f / 255.0f);
    *c = (float)BL[i].r * (1.0f / 255.0f);
    return (float)BL[i].x * (1.0f / 64.0f);
}
static void verge(float y, float h)
{
    int32_t i;
    float a, b, c;
    for (i = 0; i < 90; i++) {
        float x = bl(i, &a, &b, &c);
        blade(x, y + a * 4.0f, h * (0.45f + 0.7f * b), (sn(z.T * 0.9f + x * 0.09f) + 0.7f) * h * 0.22f, 0.25f + c * 0.4f);
    }
}

/* ---- DRONE: the wires. Each note held is a bird sitting on them ---- */
static void swallow(float x, float y, int flip)
{
    static const char *const S[10] = {"...ooo......", ".xoooooo....", "xxoo.oooo...", "...ooooooo..", "...lloooooo.",
                                      "...llloooooo", "....llloooo.", ".....lllooo.", "......f..ooo", "......f...oo"};
    int32_t i, j;
    for (j = 0; j < 10; j++)
        for (i = 0; i < 12; i++) {
            char q = S[j][i];
            if (q != '.')
                PX(x + (float)(flip ? 11 - i : i) - 5.0f, y + (float)j - 9.0f, q == 'l' ? (z.w ? 9 : 13) : q == 'x' ? (z.w ? 15 : 14) : R->ink);
        }
    PX(x + (flip ? 1.0f : -1.0f), y - 7.0f, R->lt);
}
static float wy(int32_t n, float x, float am)
{
    float u = (x - 14.0f) * (1.0f / 112.0f), fn = (float)n;
    return 26.0f + fn * 12.5f + u * 7.0f + sn(lm_max(0.0f, u) * PIF) * (4.0f + fn * 0.6f) + sn(z.T * (9.0f + fn) + x * 0.09f) * am * 0.55f;
}
static void page_drone(void)
{
    float am = z.drone * (z.play || li.pat.held ? 1.0f : 0.3f), T = z.T;
    int32_t n, i, x;
    uint32_t held = li.pat.held;
    sky(96, 0);
    far_(95);
    box(11, 14, 4, 82, R->line);
    box(14, 14, 1, 82, z.w ? 2 : 3);
    for (n = 0; n < 5; n++) {
        int32_t y = 26 + (n * 25 >> 1);
        box(7, y, 12, 2, R->line);
        px(18, y - 1, R->lt);
        px(8, y - 1, R->lt);
        for (x = 0; x < W; x++)
            PX(x, x < 14 ? 26.0f + (float)n * 12.5f - (float)(14 - x) * 0.3f : wy(n, (float)x, am), R->line);
    }
    if (z.drone < 0.04f)
        return;
    if (held) {
        for (i = 0; i < 16; i++)
            if (held >> i & 1u) {
                float bx = 25.0f + (float)i * 5.9f, a = (float)(plat_ms() - ui.held_ms[i]) * 0.001f;
                n = 4 - clamp(i * 5 >> 4, 0, 4);
                if (a < 0.5f)
                    bird(bx, wy(n, bx, am) - 6.0f - (0.5f - a) * 30.0f, 0.5f, cs(a * 25.0f), 0.0f, R->ink, R->ink, R->ink);
                else
                    swallow(bx, wy(n, bx, am) - (sn(T * 2.0f + (float)i) > 0.93f ? 1.0f : 0.0f), i % 3 == 1);
            }
    } else
        for (i = 0; i < 4; i++) {
            float bx = 34.0f + (float)i * 21.0f, y = wy(4 - i, bx, am), u = li.de[i] * am;
            if (!li.dn[i] || (!z.play && li.de[i] < 0.05f))
                continue;
            swallow(bx, y - (u > 0.62f ? 1.0f : 0.0f), i & 1);
            chip(O_ROOT[li.dn[i] % 12u], (int32_t)bx + 8, rnd_i(y) - 9, 0);
        }
}

/* ---- BASSE: the flooded field. A low note, a ring in the water ---- */
static float bs_x(int32_t i) { return 20.0f + (float)i * 27.0f; }
static float bs_y(int32_t i) { return 54.0f + (float)(i & 1) * 13.0f; }
static float chord_left(void) { return li.clen ? ((float)li.clen - (float)li.cstep - li.sph) * z.beat * 0.25f : 99.0f; }
static void page_basse(void)
{
    enum { HZ_ = 30 };
    int32_t x, y, r, i, q, n = li.ci & 3u, gr = li.ci & 4u;
    float T = z.T, a_ = z.play ? z.b_age : 9.0f, rest = chord_left();
    static float wob[W];
    sky(HZ_, 0);
    far_(HZ_ - 1);
    for (x = 0; x < W; x++)
        wob[x] = sn((float)x * 0.07f + T * 0.6f) * 2.0f + T;
    for (y = HZ_; y < 96; y++) {                         /* the sky, upside down in the water */
        float d = (float)(y - HZ_), sh = sn((float)y * 0.9f + T * 1.4f) * d * 0.03f, w0 = (float)y * 1.7f / (1.0f + d * 0.05f);
        const uint8_t *m = scn + clamp(rnd_i((float)(HZ_ - 1) - d * 0.42f), 0, HZ_ - 1) * W;
        for (x = 0; x < W; x++) {
            int32_t v = m[clamp(rnd_i((float)x + sh), 0, W - 1)], c;
            float rip = sn(w0 + wob[x]);
            if (z.w)
                c = clamp(v - 1 - (rip > 0.75f), 1, 7);
            else {
                c = v == 0 ? (rip > 0.6f || dith(x, y) > 0.8f) : v == 1 ? (rip > 0.5f ? 2 : 1) : v == 2 ? 2 : 3;
                if (y > 70 && dith(x, y) < (float)(y - 70) * (1.0f / 60.0f))
                    c = c == 0 ? 1 : c == 1 ? 2 : 14;
            }
            scn[y * W + x] = (uint8_t)c;
        }
    }
    keys_now();
    for (q = 0; q < 4; q++) {
        float rr = (a_ - (float)q * 0.34f) * 15.0f * (0.6f + pv(P_LEV + L_BASSE) * 0.6f), f, t, st;
        if (rr < 1.0f || rr > 58.0f)
            continue;
        f = 1.0f - rr / 58.0f;
        st = 0.7f / rr;
        for (t = 0.0f; t < TAU; t += st) {
            float s1 = sn(t);
            int32_t xx = (int32_t)(bs_x(n) + cs(t) * rr), yy = (int32_t)(bs_y(n) + s1 * rr * 0.34f);
            if (yy > HZ_ && dith(xx, yy) < f * 1.1f)
                px(xx, yy, s1 > 0.0f ? R->lt : z.w ? 1u : 3u);
        }
    }
    if (z.play && rest < 0.55f && rest > 0.0f) {         /* the next drop falls */
        int32_t k = (n + 1) & 3;
        float yy = mixf(bs_y(k), 8.0f, rest / 0.55f);
        box((int32_t)bs_x(k), (int32_t)yy - 3, 1, 3, R->lt);
        box((int32_t)bs_x(k) - 1, (int32_t)yy, 3, 3, z.w ? 8 : 15);
    }
    for (r = 0; r < 6; r++) {                            /* the young rice */
        float fr = (float)r, yy = 36.0f + fr * fr * 1.35f + fr * 4.0f, s = 1.4f + fr * 1.35f;
        for (i = -1; i < 16 - r; i++) {
            float xx = ((float)i + (float)(r & 1) * 0.5f) * (8.4f + fr * 1.7f) + 3.0f, w = sn(T + xx * 0.1f) * s * 0.13f;
            for (q = -1; q < 2; q++)
                blade(xx + (float)q * (s * 0.22f), yy, s * (q ? 1.05f : 1.3f), (float)q * s * 0.45f + w, 0.45f + fr * 0.05f);
            PX(xx, yy + 1.0f, z.w ? 1 : 3);
        }
    }
    for (i = 0; i < 4; i++) {
        const char *l = O_ROOT[li_chord_pc(val(0), li.pat.win[gr + i], 0)];
        chip(l, rnd_i(bs_x(i) - (float)tl(l) * 0.5f) - 2, (int32_t)bs_y(i) - 4, i == n && z.play);
    }
}

/* ---- MOTIF: sixteen stalks. A ripe ear is a note, its height the note's ---- */
static void page_motif(void)
{
    int32_t i, k, y, x, n = li.mlen ? li.mlen : 16;
    float T = z.T, s4 = z.beat * 0.25f, p = (float)li.mi + li.sph, oa = age(E_MOTIF);
    int32_t base = li_mel_base(val(0)) + ((int32_t)*val(P_MOCT) - 1) * 12;
    sky(96, 0);
    far_(70);
    for (y = 71; y < 96; y++) {
        for (x = 0; x < W; x++)
            row_[x] = 0.55f - (float)(y - 70) * 0.018f;
        nzrow(row_, W, 0.0f, 0.3f, (float)y * 0.6f, 0.3f);
        for (x = 0; x < W; x++)
            scn[y * W + x] = (uint8_t)G(row_[x]);
    }
    for (i = 0; i < 16; i++) {
        int32_t d = i < n ? li.pat.cell[i] : LI_NONE;
        float xx = 11.0f + (float)i * 6.9f, ag, h, sw;
        int cur = z.play && li.mi == i, lit;
        if (d == LI_NONE) {
            blade(xx, 96, 13.0f + (float)NZ[i * 9] * (7.0f / 255.0f), 2.0f + sn(T * 0.9f + (float)i) * 2.0f, i < n ? 0.4f : 0.15f);
            if (cur)
                box((int32_t)xx - 1, 91, 2, 2, R->lt);
            continue;
        }
        ag = wrapf(p - (float)i, (float)n) * s4;
        h = lm_clamp(24.0f + (float)(base + li_semi(*val(P_MODE), d) - 61) * 2.6f, 12.0f, 66.0f);
        lit = z.play && ag < 1.1f && oa < ag + 0.12f;
        sw = sn(T * 0.9f + (float)i * 0.6f) * 1.6f + (z.play && oa < ag + 0.12f ? ex(-ag * 2.0f) * sn(ag * 11.0f) * 4.0f : 0.0f);
        for (k = 0; (float)k < h; k++) {
            float u = (float)k / h;
            int32_t q = rnd_i(xx + sw * u * u);
            px(q, 96 - k, G(0.22f + u * 0.2f));
            px(q + 1, 96 - k, G(0.42f + u * 0.25f));
        }
        blade(xx, 84, 15, 9, 0.5f);
        blade(xx + 1.0f, 90, 15, -9, 0.45f);
        {
            int32_t ea[11], eb[11];
            for (k = 0; k < 11; k++) {
                float u = (float)k * (1.0f / 11.0f);
                ea[k] = rnd_i(xx + sw + u * 10.0f + u * u * 3.0f);
                eb[k] = rnd_i(96.0f - h - 5.0f * sn(u * 2.5f) + u * u * 13.0f);
                box(ea[k] - 1, eb[k] - 1, 4, 4, z.w ? 0 : lit ? 12 : 4);
            }
            for (k = 0; k < 11; k++) {
                box(ea[k], eb[k], 2, 2, lit ? (k & 1 ? R->lt : R->hit) : k & 1 ? G(0.55f) : G(0.8f));
                px(ea[k] + 1, eb[k], lit ? R->lt : G(1.0f));
            }
        }
        if (lit)
            for (k = 0; k < 4; k++)
                PX(xx + 8.0f + (float)k * 3.0f + ag * 9.0f, 96.0f - h - ag * (9.0f + (float)k * 5.0f) + (float)k * 2.0f, R->lt);
    }
    for (i = 0; i < 16; i += 4)
        box((int32_t)(11.0f + (float)i * 6.9f) - 1, 93, 3, 2, R->ink);
}

/* ---- MÉLODIE: the phrase is written in the sky ---- */
static void trail_tick(uint32_t now)     /* what sings now, kept a note every 0.13 s */
{
    int32_t i, n = 0;
    if (now - trail_ms > 2000u)
        trail_ms = now;
    while (now - trail_ms >= 130u) {
        trail_ms += 130u;
        if (li.cnt[E_USER] && (!li.cnt[E_USEROFF] || li.last[E_USER] - li.last[E_USEROFF] < 0x80000000u) && li.ms - li.last[E_USER] < 20000u
            && li.last[E_USER] != li.last[E_USEROFF])
            n = li.lastm[E_USER];
        else if (z.lead > 0.0f && !(li_mute >> L_MELO & 1u))
            n = li.lastm[E_LEAD];
        else
            n = 0;
        for (i = 0; i < 87; i++)
            trail[i] = trail[i + 1];
        trail[87] = (uint8_t)n;
    }
}
static float ml_y(int32_t m) { return lm_clamp(82.0f - (float)(m - 59) * 2.75f, 14.0f, 90.0f); }
static void page_melo(void)
{
    enum { P_ = 86 };
    int32_t x, k, m, u, v;
    float ly = 0.0f, hy = -1.0f, T = z.T;
    sky(96, 1);
    for (x = 0; x <= P_; x++) {
        float back = (float)(P_ - x) * 0.13f, f = 1.0f - back * (1.0f / 12.5f), wd, yy;
        m = trail[x + 1];
        if (!m) {
            ly = 0.0f;
            continue;
        }
        ly = ly > 0.0f ? ly + (ml_y(m) - ly) * 0.35f : ml_y(m);
        wd = 1.0f + back * 0.34f;
        yy = ly + sn((float)x * 0.13f + T * 0.3f) * back * 0.12f;
        for (k = -(int32_t)(wd + 0.999f); (float)k <= wd; k++)
            if (dith(x, (int32_t)(yy + (float)k)) < f * (1.25f - lm_abs((float)k) / wd * 0.7f))
                PX(x, yy + (float)k, (float)k > wd * 0.45f && !z.w ? 2 : R->lt);
        if (x == P_)
            hy = yy;
    }
    if (hy >= 0.0f) {                                    /* what writes it: a kite, a swift */
        if (z.w) {
            for (u = 0; u < 9; u++) {
                float h = 4.6f - (float)(u > 4 ? u - 4 : 4 - u) * 0.9f;
                for (v = 0; (float)v < h; v++)
                    PX(P_ + 2 + u, hy - 3.0f + (float)v + (float)u * 0.4f, 15);
            }
        } else {
            line(P_ + 1, hy, P_ + 7, hy - 1.0f, 12);
            line(P_ + 3, hy - 3.0f, P_ + 4, hy + 2.0f, 12);
            PX(P_ + 1, hy - 2.0f, 12);
        }
    }
    for (m = 62; m <= 82; m += 4)
        for (x = 112; x < 118; x += 2)
            PX(x, ml_y(m), R->ink);
    far_(92);
    verge(99.0f, 18.0f);
}

/* ---- BATTERIE: the CD player from above. Three grooves, sixteen steps, the music passes under the head ---- */
static void page_batt(void)
{
    static const uint8_t A0[4] = {15, 15, 12, 12}, A1[4] = {9, 10, 11, 0};
    static const float GR_[4] = {15.0f, 22.5f, 30.0f, 30.0f};
    const uint8_t *A = z.w ? A1 : A0;
    int32_t x, y, i, r, k, on = z.drums > 0.04f && *val(P_TKIND) != BT_AUCUN, cx = 62, cy = 54;
    float a, b, c, ph = on ? ((float)(li.step & 15u) + li.sph) * (1.0f / 16.0f) : 0.0f, T = z.T, cp, sp;
    for (y = 0; y < 96; y++) {
        for (x = 0; x < W; x++)
            row_[x] = 0.18f;
        nzrow(row_, W, (float)y * 0.12f, 0.55f, (float)y * 0.13f, 0.42f);
        for (x = 0; x < W; x++)
            scn[y * W + x] = (uint8_t)G(row_[x]);
    }
    for (i = 0; i < 90; i++) {
        float xx = bl(i, &a, &b, &c);
        for (r = 0; r < 3; r++)
            blade(wrapf(xx + (float)(r * 37), 122.0f) - 1.0f, 26.0f + (float)r * 36.0f + a * 10.0f, 14.0f + b * 14.0f,
                  (sn(T * 0.8f + xx * 0.08f + (float)r) + 0.8f) * 5.0f, 0.3f + c * 0.42f);
    }
    keys_now();
    for (y = -41; y <= 41; y++)
        for (x = -45; x <= 45; x++) {
            int32_t dx = (x < 0 ? -x : x) - 33, dy = (y < 0 ? -y : y) - 29, d;
            dx = dx < 0 ? 0 : dx;
            dy = dy < 0 ? 0 : dy;
            d = dx * dx + dy * dy;
            if (d <= 144)
                px(cx + x, cy + y, d > 112 ? R->ink : y > 34 ? A[2] : x + y < -62 ? R->mid : A[0]);
            else if (d < 210 && x + y > 10)
                px(cx + x + 1, cy + y + 1, R->g[0]);
        }
    for (y = -35; y <= 35; y++) {                        /* the disc turns */
        for (x = -35; x <= 35; x++) {
            int32_t r2 = x * x + y * y;
            float q;
            uint32_t cc;
            if (r2 > 1225)
                continue;
            if (r2 > 1156 || r2 < 16)
                cc = R->ink;
            else if (r2 < 49)
                cc = z.w ? 10 : 14;
            else {
                q = wrapf(at2((float)y, (float)x) - ph * TAU, PIF);
                cc = q < 0.34f ? R->lt : q < 0.62f ? (z.w ? 6 : 11) : q > 1.7f && q < 1.95f ? (z.w ? 7 : 0)
                     : (r2 > 207 && r2 < 244) || (r2 > 479 && r2 < 534) || (r2 > 864 && r2 < 937) ? (z.w ? 5 : 14) : (z.w ? 7 : 1);
            }
            px(cx + x, cy + y, cc);
        }
        if ((y & 15) == 0)
            keys_now();
    }
    for (k = 0; k < 4; k++)
        for (i = 0; i < 16; i++) {
            float an, ag, fx_, fy;
            int32_t s = k < 2 ? 3 : 2, q;
            if (!(li.dr[k] >> i & 1u) || !on)
                continue;
            an = ((float)i * (1.0f / 16.0f) - ph) * TAU - PIF * 0.5f;
            cp = cs(an);
            sp = sn(an);
            fx_ = (float)cx + cp * GR_[k];
            fy = (float)cy + sp * GR_[k];
            ag = wrapf(ph * 16.0f - (float)i, 16.0f) * z.beat * 0.25f;
            box(rnd_i(fx_ - (float)s * 0.5f), rnd_i(fy - (float)s * 0.5f), s, s, k == 0 ? R->ink : k == 1 ? (z.w ? 15 : 6) : 3);
            if (z.play && ag < 0.22f)
                for (q = 0; q < 8; q++)
                    PX(fx_ + cs((float)q * 0.785f) * 4.0f, fy + sn((float)q * 0.785f) * 4.0f, R->hit);
        }
    box(cx - 1, cy - 41, 3, 8, R->ink);
    for (i = 0; i < 30; i += 2)
        px(cx, cy - 34 + i, 15);
    px(cx, cy - 37, on && z.play ? R->hit : R->mid);
    for (i = 0; i < 15; i++)
        PX(cx + 45 + i, (float)(cy + 22) + sn((float)i * 0.5f) * 3.0f, R->ink);
    if (!on)
        chip("SANS BATTERIE", cx - 27, cy - 4, 0);
}

/* ---- ESPACE: the line of poles. The echo runs from one to the next, the reverb is the mist ---- */
static void page_espace(void)
{
    enum { HZ_ = 46 };
    static const float DL[4] = {0.28f, 0.39f, 0.52f, 0.78f};
    const float vx = 84.0f, T = z.T;
    float fbk = pv(P_EFB), rev = pv(P_REV), ech = pv(P_ECHO), dl = DL[*val(P_ETIME) & 3u];
    int32_t x, y, i, j, k;
    sky(HZ_ + 1, 0);
    far_(HZ_);
    for (y = HZ_ + 1; y < 96; y++) {
        float zz = (float)(y - HZ_) * (1.0f / 49.0f), iz = 1.0f / (zz + 0.02f), i3 = 3.0f / zz, i1 = 1.0f / zz;
        for (x = 0; x < W; x++) {
            float u = ((float)x - vx) * iz, c;
            if (u > -34.0f && u < -8.0f)
                c = 0.12f + nz(u * 0.3f, i1) * 0.12f + (u > -25.0f && u < -17.0f ? 0.3f : 0.0f);
            else
                c = nz((float)x * 0.6f, (float)y * 0.35f) > 0.68f ? 0.78f : 0.34f + nz(u * 0.22f, i3) * 0.42f;
            scn[y * W + x] = (uint8_t)G(c);
        }
        if ((y & 15) == 0)
            keys_now();
    }
    {
        float att[9];
        att[0] = 1.0f;
        for (j = 1; j < 9; j++)
            att[j] = att[j - 1] * (0.25f + fbk * 0.78f);
        for (j = 8; j >= 0; j--) {
            float q = 0.75f + (float)j * 0.62f, kk = 1.0f / q, xx = vx - 88.0f * kk, yb = (float)HZ_ + 58.0f * kk, h = 82.0f * kk, g = 0.0f;
            float k2 = 1.0f / (q + 0.62f), xb = vx - 88.0f * k2, yb2 = (float)HZ_ + 58.0f * k2 - 82.0f * k2;
            uint32_t c = j > 4 ? (z.w ? 1 : 3) : R->line;
            int32_t wd, w1;
            for (i = 0; i < z.nn; i++)
                g += lm_max(0.0f, 1.0f - lm_abs(z.nt[i].age - (float)j * dl) * 5.0f) * att[j] * (ech > 0.03f || !j ? 1.0f : 0.0f);
            if (j < 8)
                for (w1 = -1; w1 <= 1; w1 += 2) {
                    float o = (float)w1 * 0.13f, xa = xx + o * h, ya = yb - h * 0.93f, xc = xb + o * 82.0f * k2, yc = yb2 + 82.0f * k2 * 0.07f;
                    for (i = 0; i <= 24; i++) {
                        float u = (float)i * (1.0f / 24.0f);
                        PX(mixf(xa, xc, u), mixf(ya, yc, u) + sn(u * PIF) * 3.5f * kk, c);
                    }
                }
            wd = rnd_i(3.0f * kk);
            wd = wd < 1 ? 1 : wd;
            box(rnd_i(xx - (float)wd * 0.5f), rnd_i(yb - h), wd, rnd_i(h), c);
            line(xx - h * 0.15f, yb - h * 0.92f, xx + h * 0.15f, yb - h * 0.92f, c);
            if (kk > 0.5f)
                line(xx - h * 0.11f, yb - h * 0.84f, xx + h * 0.11f, yb - h * 0.84f, c);
            if (g > 0.04f) {
                float r = 1.5f + lm_min(1.0f, g) * 7.0f * sqf(kk);
                for (y = -8; y <= 8; y++)
                    for (k = -8; k <= 8; k++) {
                        float d = sqf((float)(k * k + y * y));
                        if (d < r && dith(k + 20, y + 20) < g * 1.7f - d * 0.12f)
                            PX(xx + (float)k, yb - h - 1.0f + (float)y, d < r * 0.45f ? R->lt : 15);
                    }
            }
        }
    }
    for (y = 20; y < 94; y++) {
        float f = (0.42f + rev * 1.3f) * ex(-lm_abs((float)(y - HZ_ - 3)) / (4.0f + rev * 11.0f));
        if (f < 0.03f)
            continue;
        for (x = 0; x < W; x++)
            row_[x] = 0.0f;
        nzrow(row_, W, T * 0.12f, 0.05f, (float)y * 0.13f, 0.7f);
        for (x = 0; x < W; x++)
            if (row_[x] + dith(x, y) * 0.5f < f)
                scn[y * W + x] = (uint8_t)(z.w ? (dith(x + 1, y) > 0.5f ? 6 : 7) : (dith(x + 1, y) > 0.5f ? 1 : 0));
    }
}

/* ---- ÉTHER: the halo, the feathers that fall and do not hurry ---- */
static void plume(float x, float y, float a)
{
    float c = cs(a), d = sn(a), q;
    int32_t i;
    for (i = -6; i <= 6; i++) {
        float fi = (float)i, v = (1.0f - lm_abs(fi) / 6.6f) * 2.3f;
        for (q = -v; q <= v; q += 0.8f)
            PX(x + fi * c - q * d, y + fi * d + q * c, i < 4 ? R->lt : z.w ? 7u : 1u);
        PX(x + fi * c, y + fi * d, z.w ? 4 : 14);
    }
    line(x + 6.0f * c, y + 6.0f * d, x + 9.0f * c, y + 9.0f * d, z.w ? 4 : 14);
}
static void page_ether(void)
{
    int32_t x, y, i, n = 0;
    float et = pv(P_ETHER), pu = z.play ? ex(-z.b_age * 0.6f) : 0.4f, k = 0.35f + 0.75f * et + 0.2f * pu, T = z.T, ring[80];
    sky(96, !z.w);
    for (i = 0; i < 80; i++)                             /* by distance: 0, 1, 2 ... */
        ring[i] = (sn(((float)i - T * 3.2f) * 0.42f) * 0.5f + 0.5f) * (1.0f - (float)i * (1.0f / 72.0f)) * k;
    for (y = 0; y < 96; y++) {
        for (x = 0; x < W; x++) {
            float r = sqf((float)((x - 60) * (x - 60) + (y - 48) * (y - 48))), f;
            int32_t q = (int32_t)r;
            if (q > 77)
                continue;
            f = ring[q] + (ring[q + 1] - ring[q]) * (r - (float)q);
            if (f + dith(x, y) * 0.34f > 0.74f)
                scn[y * W + x] = (uint8_t)(z.w ? (q < 20 ? 8 : q < 44 ? 7 : 6) : q < 30 ? 13 : 0);
        }
        if ((y & 31) == 0)
            keys_now();
    }
    for (i = 0; i < z.nn && n < 7; i++) {
        float a = z.nt[i].age;
        if (a > 7.5f)
            continue;
        n++;
        plume(18.0f + (float)((z.nt[i].m * 37 + z.nt[i].n * 23) % 86) + sn(a * 1.6f + (float)z.nt[i].n) * 7.0f, -4.0f + a * 13.0f,
              sn(a * 1.6f + (float)z.nt[i].n) * 0.7f + 0.3f);
    }
    if (!z.play) {
        plume(32, 34, 0.5f);
        plume(88, 60, -0.4f);
    }
    say("エーテル", 56, 72, z.w ? 0 : 12, 2, 99);
}

/* ---- ACCORDS: the plots seen from above. The one that plays is full of water ---- */
static void page_accords(void)
{
    static const float TO[8] = {0.3f, 0.52f, 0.4f, 0.62f, 0.46f, 0.34f, 0.58f, 0.26f};
    static float jy_[W];
    int32_t x, y, i, n = li.ci, q;
    float T = z.T, fr = z.play && li.clen ? lm_clamp(((float)li.cstep + li.sph) / (float)li.clen, 0.0f, 1.0f) : 0.0f;
    for (x = 0; x < W; x++)
        jy_[x] = (float)(x - 60) * 0.07f + sn((float)x * 0.06f) * 1.6f;
    for (y = 0; y < 96; y++) {
        float jx = (float)(y - 54) * 0.14f + sn((float)y * 0.08f) * 1.5f;
        for (x = 0; x < W; x++) {
            float X = ((float)x + jx) * (1.0f / 30.0f), Y = ((float)y + jy_[x] - 13.0f) * (1.0f / 41.0f), fx_, fy;
            int32_t c = flo(X), r = flo(Y), id = r * 4 + c, dir;
            fx_ = X - (float)c;
            fy = Y - (float)r;
            if (fx_ < 0.05f || fy < 0.045f || r > 1 || r < 0) {
                px(x, y, G(nz((float)x * 0.4f, (float)y * 0.4f) > 0.55f ? 0.78f : 0.62f));
                continue;
            }
            dir = (c * 3 + r * 5) & 3;
            q = dir == 0 ? y : dir == 1 ? x : dir == 2 ? x + y : x - y;
            if (c >= 0 && c < 4 && id == n) {
                float v = nz((float)x * 0.09f + T * 0.25f, (float)y * 0.16f) + nz((float)x * 0.3f + T * 0.4f, (float)y * 0.4f) * 0.35f + dith(x, y) * 0.2f;
                px(x, y, z.w ? (v > 0.92f ? 8 : v > 0.68f ? 7 : 6) : (v > 0.95f ? 13 : v > 0.7f ? 0 : 1));
                if ((q & 3) == 0 && dith(x + 1, y) > 0.4f)
                    px(x, y, z.w ? 5 : 2);
                if (fy > 0.94f && fx_ < fr)
                    px(x, y, R->hit);
            } else
                px(x, y, G(TO[(id + 16) & 7] + ((q & 3) < 2 ? 0.12f : -0.08f) + (nz((float)x * 0.5f, (float)y * 0.5f) - 0.5f) * 0.2f));
        }
        if ((y & 15) == 0)
            keys_now();
    }
    for (i = 0; i < 8; i++) {
        char t[8];
        const char *s;
        int32_t mi, cx = (i & 3) * 30 + 16 - (i > 3 ? 5 : -3), cy = (i >> 2) * 41 + 34, k = 0;
        s = O_ROOT[li_chord_pc(val(0), li.pat.win[i], &mi)];
        while (s[k]) {
            t[k] = s[k];
            k++;
        }
        if (mi)
            t[k++] = 'm';
        t[k] = 0;
        chip(t, rnd_i((float)cx - (float)tl(t) * 0.5f) - 2, cy - 4, i == n);
    }
    bird(wrapf(T * 7.0f + 50.0f, 160.0f) - 20.0f, 58.0f + sn(T * 0.5f) * 4.0f, 0.42f, cs(T * 3.0f), 0.3f, R->ink, R->ink, R->ink);
}

/* ---- TEMPS: the blue cat's apple swings to the tempo ---- */
static void apple2(float x, float y, float a)
{
    static const uint8_t SG[8] = {5, 6, 7, 8, 9, 10, 11, 13}, SB_[8] = {12, 13, 13, 14, 14, 14, 7, 8};
    float c = cs(a), d = sn(a), sx = x + d * 13.0f, sy = y - c * 13.0f;
    int32_t i, j, k;
    for (j = -24; j <= 24; j++)
        for (i = -24; i <= 24; i++) {
            float u = (float)i * c + (float)j * d, v = (float)j * c - (float)i * d, r2 = u * u + v * v, s1, c2, e, l, q, n, r, up, dn, p2, p4, p8;
            if (r2 > 330.0f)
                continue;
            r = sqf(r2) + 1e-4f;
            s1 = v / r;
            c2 = u / r;
            up = lm_max(0.0f, -s1);
            p2 = up * up, p4 = p2 * p2, p8 = p4 * p4;
            up = p8 * p4 * p2;                           /* ^14 */
            dn = lm_max(0.0f, s1);
            p2 = dn * dn, p4 = p2 * p2, p8 = p4 * p4;
            dn = p8 * p8 * p2;                           /* ^18 */
            e = 17.0f * (1.0f + 0.045f * (c2 * c2 - s1 * s1) - 0.17f * up - 0.09f * dn - 0.05f * s1);
            if (r > e)
                continue;
            n = sqf(lm_max(0.0f, 1.0f - r2 / (e * e)));
            l = -u / e * 0.5f - v / e * 0.55f + n * 0.7f;
            q = l * 0.8f + dith((int32_t)x + i, (int32_t)y + j) * 0.16f + 0.1f;
            k = clamp((int32_t)(q * 8.0f), 0, 7);
            PX(x + (float)i, y + (float)j, r > e - 1.1f && l < 0.5f ? (z.w ? 12 : 5) : z.w ? SB_[k] : SG[k]);
        }
    for (i = 0; i < 9; i++)
        box((int32_t)(sx + d * (float)i * 0.9f + (float)(i * i) * 0.03f), (int32_t)(sy - c * (float)i), 2, 1, R->ink);
    for (i = 0; i < 9; i++)
        for (k = 0; (float)k < sn((float)i / 9.0f * PIF) * 4.0f; k++)
            PX(sx + 4.0f + (float)i, sy - 5.0f - (float)i * 0.35f + (float)k, k < 1 ? G(1.0f) : G(0.7f));
}
static void page_temps(void)
{
    static const char *const NR[12] = {"Do", "Do#", "Ré", "Ré#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"};
    static const char *const NM[5] = {"majeur", "mineur", "dorien", "lydien", "penta"};
    int32_t i, ox = 80, oy = 8;
    float an = z.play ? sn(wrapf(z.be, 2.0f) * PIF) * 0.3f : 0.1f;
    const char *r = NR[*val(P_ROOT) % 12u], *m = NM[*val(P_MODE) % 5u];
    sky(96, 0);
    far_(92);
    verge(98.0f, 12.0f);
    for (i = 0; i < 60; i++)
        box(62 + i, (int32_t)((float)(oy - 3) + sn((float)i * 0.12f) * 2.0f - (float)i * 0.05f), 1, i > 30 ? 3 : 2, R->line);
    for (i = 0; i < 9; i++)
        blade(112.0f - (float)i * 6.0f, (float)(oy - 4 + (i & 1) * 3), 7.0f, i & 1 ? 6.0f : -5.0f, 0.6f);
    line((float)ox, (float)oy, (float)ox - sn(an) * 30.0f, (float)oy + cs(an) * 30.0f, R->line);
    apple2((float)ox - sn(an) * 51.0f, (float)oy + cs(an) * 51.0f, an);
    for (i = 0; i < 2; i++) {
        say(r, 16 + i, 66, R->ink, 2, 99);
        say(m, 16 + i, 110, R->ink, 1, 99);
    }
    for (i = 0; i < 4; i++) {
        box(8 + i * 8, 70, 5, 5, R->ink);
        box(9 + i * 8, 71, 3, 3, z.play && (int32_t)wrapf(z.be, 4.0f) == i ? R->hit : z.w ? 3 : 2);
    }
    if (li.pat.seed - 1u < 0xFFFFu && li_fade > 0.0f) {  /* the seed all this grew from (not while another comes) */
        char t[16] = "GRAINE ";
        paint_hex(li.pat.seed, t + 7);
        chip(t, 7, 80, 0);
    }
}

/* ---- JOUER: the effects under the black keys, the layers under the white ones ---- */
const char *const FXN[NFX] = {"OUVRIR", "FERMER", "GELER", "OCTAVE", "SOUFFLE", "INFINI", "RALENTI", "SEUL", "SILENCE", "ACCORD", "OUBLI"};
const char *const LAY[NLAY] = {"BASSE", "MOTIF", "MÉLO", "DRONE", "BATT."};
static void page_jouer(void)
{
    int32_t i, j, k, h;
    float a, b, c;
    for (i = 0; i < W * H; i++)
        scn[i] = R->ink;
    for (i = 0; i < 90; i++) {
        float x = bl(i, &a, &b, &c);
        blade(x, 121.0f, 5.0f + b * 7.0f, 3.0f, 0.02f + c * 0.12f);
    }
    for (i = 0; i < NLAY; i++) {
        int32_t x = 2 + i * 117 / 5, m = (int32_t)(li_mute >> i & 1u);
        box(x, 14, 22, 20, m ? (z.w ? 1u : 4u) : R->dim);
        for (j = 0; j < 5; j++)
            for (k = 0; k < 7; k++)
                if (LICON[i][j] >> (6 - k) & 1)
                    px(x + 8 + k, 17 + j, m ? R->dim : R->lt);
        mid(LAY[i], (float)x + 11.0f, 25, m ? (z.w ? 3u : 7u) : R->lt);
        h = m ? 0 : rnd_i(pv(P_LEV + (uint32_t)i) * act((uint32_t)i) * 20.0f);
        for (k = 0; k < 20; k++)
            px(x + 1 + k, 32, k < h ? R->hit : R->ink);
    }
    for (i = 0; i < NFX; i++) {
        int32_t x = 2 + (i & 3) * 147 / 5, y = 38 + (i >> 2) * 27, on = (int32_t)(li_fx >> i & 1u);
        box(x, y, 28, 25, on ? R->on : z.w ? 1u : 4u);
        for (j = 0; j < 7; j++)
            for (k = 0; k < 9; k++)
                if (ICON[i][j] >> (8 - k) & 1)
                    px(x + 9 + k, y + 4 + j, on ? R->ink : z.w ? 6u : 10u);
        mid(FXN[i], (float)x + 14.0f, y + 16, on ? R->ink : R->lt);
    }
    apple(102, 109);
    if (z.play && wrapf(z.be, 1.0f) < 0.2f)
        for (i = 0; i < 8; i++)
            PX(105.0f + cs((float)i * 0.785f) * 8.0f, 105.0f + sn((float)i * 0.785f) * 8.0f, R->hit);
}

/* ---- the effects held, on every page: over the page's name, top left, one under the other ---- */
static void effects(uint32_t now)
{
    int32_t i, j, k, n = 0, y = 1, most = ui.page == PG_JOUER ? 1 : 3;   /* (JOUER lights them itself) */
    for (i = 0; i < NFX && n < most; i++) {
        int32_t on = (int32_t)(li_fx >> i & 1u), w = 15 + 4 * ulen(FXN[i]);
        if (!on && !(ui.fx_ms[i] && now - ui.fx_ms[i] < 700u))   /* (a short tap can still be read) */
            continue;
        box(1, y, w + 2, 14, R->ink);
        if (on)
            box(2, y + 1, w, 12, R->on);
        for (j = 0; j < 7; j++)
            for (k = 0; k < 9; k++)
                if (ICON[i][j] >> (8 - k) & 1)
                    px(4 + k, y + 3 + j, on ? R->ink : R->on);
        say(FXN[i], 2 * 14, 2 * y + 4, on ? R->ink : R->on, 1, 99);
        y += 13;
        n++;
    }
}

/* ---- the weather, on the home page ---- */
static void meteo(void)
{
    float T = z.T;
    int32_t i, x, y;
    if (z.k == 1)
        for (y = -7; y <= 7; y++)
            for (x = -7; x <= 7; x++) {
                int32_t r = x * x + y * y;
                if (r < 64 && scn[(24 + y) * W + 92 + x] < 2)
                    px(92 + x, 24 + y, r < 44 ? 11 : 0);
            }
    if (z.k == 2)
        for (i = 0; i < 70; i++) {
            float a = wrapf((float)NZ[i] * (150.0f / 255.0f) - T * 26.0f, 130.0f), b = wrapf((float)NZ[i + 99] * (130.0f / 255.0f) + T * (95.0f + (float)NZ[i + 300] * (50.0f / 255.0f)), 130.0f);
            line(a, b, a - 1.0f, b + 4.0f, i & 1 ? 13 : 0);
        }
    if (z.k == 3)
        for (i = 0; i < 5; i++) {
            float a = 20.0f + (float)i * 21.0f + sn(T * 0.9f + (float)i * 2.0f) * 9.0f, b = 52.0f + cs(T * 1.3f + (float)i) * 11.0f + (float)i * 4.0f, w = sn(T * 30.0f + (float)i);
            line(a - 2.0f, b, a + 2.0f, b, 12);
            PX(a + (w > 0.0f ? 1.0f : 0.0f), b - 1.0f, 13);
            PX(a - 1.0f, b + (w > 0.0f ? 1.0f : -1.0f), 13);
            PX(a + 3.0f, b, 15);
        }
    if (z.k == 5)                                        /* (the wind: what it carries) */
        for (i = 0; i < 26; i++) {
            float a = wrapf((float)NZ[i + 50] * (150.0f / 255.0f) + T * (34.0f + (float)(NZ[i + 80] & 31u)), 134.0f) - 6.0f,
                  b = 20.0f + (float)NZ[i + 120] * (84.0f / 255.0f) + sn(T * 1.7f + (float)i) * 5.0f;
            PX(a, b, i % 3 ? 14 : 8);
            PX(a - 1.0f, b, i % 3 ? 13 : 7);
        }
    if (z.k == 6)
        for (i = 0; i < 46; i++) {
            x = NZ[i + 500] * 120 >> 8;
            y = NZ[i + 600] * 74 >> 8;
            if (scn[y * W + x] <= 4 && sn(T * 1.5f + (float)i) > -0.6f)
                px(x, y, i % 5 ? 7 : 8);
        }
    if (z.k == 7)
        for (i = 0; i < 315; i++) {
            float c = cs((float)i * 0.02f), s = sn((float)i * 0.02f);
            for (x = 0; x < 3; x++) {
                float r = (float)(30 + x);
                int32_t a = (int32_t)(84.0f + c * r), b = (int32_t)(45.0f + s * r), q;
                if ((uint32_t)a >= W || (uint32_t)b >= H)
                    continue;
                q = scn[b * W + a];
                if (q > 1 && q < 9 && dith(a, b) < 0.7f)
                    px(a, b, x == 0 ? 15 : x == 1 ? 8 : 6);
            }
        }
}

/* ---- PAYSAGES: eight strips of landscape. The two scenes are drawn in turn, one a picture ---- */
static uint8_t shot[8][18 * 56] PLAT_POOL;
static uint8_t shot_ok;
static void page_pays(void)
{
    static uint8_t turn;
    static const uint8_t SY[8] = {24, 26, 22, 25, 34, 30, 38, 28};
    int32_t i, x, y, q, w = z.w, pass, sel = ui.sel;
    float lum = z.lum, dr = z.drone;
    for (pass = shot_ok == 3u ? 1 : 0; pass < 2; pass++) {
        turn ^= 1u;
        z.w = turn;
        R = &ROLE[turn];
        z.lum = 0.6f;
        z.drone = 0.7f;
        if (turn)
            tower();
        else
            rice();
        for (i = 0; i < 4; i++)
            for (y = 0; y < 18; y++)
                for (x = 0; x < 56; x++)
                    shot[turn * 4 + i][y * 56 + x] = scn[(SY[turn * 4 + i] + y) * W + (turn ? 18 : 34) + x];
        shot_ok |= (uint8_t)(1u << turn);
    }
    z.w = w;
    z.lum = lum;
    z.drone = dr;
    R = &ROLE[w];
    for (i = 0; i < W * H; i++)
        scn[i] = R->ink;
    for (i = 0; i < 8; i++) {
        int32_t x0 = i > 3 ? 62 : 2, y0 = 14 + (i & 3) * 26;
        if (i == sel)
            box(x0 - 1, y0 - 1, 58, 20, R->hit);
        txt(NAMES[i], x0 + 1, y0 + 20, i == sel ? R->lt : R->mid);
    }
    ui.boxed = 1;
    head("PAYSAGES", 1, 0);
    for (i = 0; i < W * H; i++)                          /* this landscape's colours, then each strip's own */
        scn[i] |= (uint8_t)(z.k << 4);
    for (i = 0; i < 8; i++)
        for (y = 0; y < 18; y++)
            for (x = 0; x < 56; x++) {
                q = (14 + (i & 3) * 26 + y) * W + (i > 3 ? 62 : 2) + x;
                scn[q] = (uint8_t)(shot[i][y * 56 + x] | i << 4);
            }
    z.po = 0;
}

/* ---- the forum's screens: the first message, the settings, "c'est gardé" ---- */
typedef struct { const char *who, *a, *b; } card_t;
static const card_t CARD[8] = {
    {"philia", "l'herbe bouge toute seule.", "écoute l'éther."}, {"philia", "il fait déjà jour ?", "je n'ai pas dormi."},
    {"philia", "il pleut sur le casque.", "ça sonne mieux."}, {"philia", "l'été est fini, hier.", "personne ne l'a dit."},
    {"chat bleu", "le ciel est trop grand", "ce soir."}, {"chat bleu", "les fils parlent encore.", "je réponds tout bas."},
    {"chat bleu", "une lumière rouge, là-haut.", "elle respire."}, {"chat bleu", "tout est blanc ici.", "tu m'entends ?"}};
static void forum(const char *who, const char *l1, const char *l2, float a, const char *foot)
{
    uint32_t c = z.w ? 6 : 10, k = z.w ? 8 : 11;
    int32_t i, n = (int32_t)(a * 24.0f), len, m, w;
    char q[24];
    const char *L[3];
    for (i = 0; i < W * H; i++)
        scn[i] = z.w ? 0 : 4;
    for (i = 0; who[i] && i < 20; i++)
        q[i] = who[i];
    q[i++] = ' ';
    q[i++] = ':';
    q[i] = 0;
    L[0] = q;
    L[1] = l1;
    L[2] = l2;
    for (i = 0; i < 3; i++) {
        int32_t y = i ? 110 + (i - 1) * 20 : 84;
        if (n <= 0 && i)
            break;
        len = ulen(L[i]);
        m = n < len ? n : len;
        say(L[i], 16, y, i ? k : c, 1, m);
        if (n <= len + 3 && ((int32_t)(a * 4.0f) & 1) == 0)
            say("_", 18 + wide(L[i], 1, m), y + 1, c, 1, 1);
        n -= len + 2;
    }
    w = wide(foot, 1, 99);
    say(foot, 224 - w, 204, z.w ? 3 : 7, 1, 99);
}
static void page_regl(void)
{
    static const char *const LB[4] = {"accord", "midi", "touches", "écran"};
    uint32_t c = z.w ? 6 : 10, k = z.w ? 8 : 11;
    int32_t i, q;
    for (i = 0; i < W * H; i++)
        scn[i] = z.w ? 0 : 4;
    say("philia :", 16, 30, c, 1, 99);
    say("réglages", 16 + wide("philia : ", 1, 99), 30, k, 1, 99);
    for (i = 0; i < 4; i++) {
        const knob_t *kn = &PG[PG_REGL].k[i];
        const char *v = kn->o[*val(kn->id) % kn->n];
        int32_t y = 62 + i * 28, x = 224 - wide(v, 1, 99);
        say(LB[i], 16, y, ui.hot == i ? k : c, 1, 99);
        for (q = (16 + wide(LB[i], 1, 99) + 6) / 2 + 1; q < x / 2 - 4; q += 4)
            box(q, y / 2 + 7, 1, 1, z.w ? 3 : 7);
        say(v, x, y, k, 1, 99);
        if (ui.hot == i)
            say(">", 4, y, k, 1, 1);
    }
    say(ui.version, 224 - wide(ui.version, 1, 99), 204, z.w ? 3 : 7, 1, 99);
}

/* ---- one picture ---- */
static void eyes(void)                   /* the music, for the drawings */
{
    uint32_t i, ms = li.ms, n;
    const uint8_t *p = val(0);
    float slow = *val(G_SCR) ? 1.0f : 0.45f;
    z.T = (float)(ms & 0xFFFFFFu) * 0.001f * slow;
    z.beat = 60.0f / (float)p[P_TEMPO];
    z.bar = z.beat * 4.0f;
    z.be = (float)(li.step & 0xFFFFu) * 0.25f + li.sph * 0.25f;
    z.k = ui.k & 7;
    z.w = z.k >> 2;
    z.play = li.run;
    z.lum = pv(P_LIGHT);
    z.drone = li_mute >> L_DRONE & 1u || (!li.run && !li.pat.held) ? 0.0f : pv(P_LEV + L_DRONE);
    if (!li.run && li.cnt[E_BASS] == 0)
        z.drone = 0.0f;
    z.drums = li_mute >> L_BATT & 1u ? 0.0f : pv(P_LEV + L_BATT);
    z.breath = 0.5f + 0.32f * lm_sint((float)(ms & 0xFFFFFFu) * 0.0000192f);
    z.b_age = age(E_BASS);
    z.k_age = z.drums > 0.04f ? age(E_KICK) : 9.0f;
    z.s_age = z.drums > 0.04f ? age(E_SNARE) : 9.0f;
    z.lead = !li.cnt[E_LEAD] ? -99.0f : !li.cnt[E_LEADOFF] || li.last[E_LEAD] - li.last[E_LEADOFF] - 1u < 0x7FFFFFFFu ? age(E_LEAD) + 0.001f : -age(E_LEADOFF) - 0.001f;
    if (li_mute >> L_MELO & 1u)
        z.lead = -99.0f;
    z.nn = 0;
    n = li.logn;
    for (i = 1; i <= LI_LOG - 8u && i <= n && z.nn < 10; i++) {
        const li_ev_t *e = &li.log[(n - i) % LI_LOG];
        float a = (float)(ms - e->ms) * 0.001f;
        if (a > 7.5f)
            break;
        if (e->k == E_USER || (e->k == E_MOTIF && !(li_mute >> L_MOTIF & 1u))) {
            z.nt[z.nn].age = a;
            z.nt[z.nn].m = (uint8_t)clamp(e->m, 61, 81);
            z.nt[z.nn].n = (uint8_t)e->n;
            z.nn++;
        }
    }
    R = &ROLE[z.w];
    z.po = (uint32_t)z.k;
}

void paint(void)
{
    uint32_t now = plat_ms(), pg = ui.page;
    const page_t *p = &PG[pg];
    int32_t i;
    float a = (float)(now - ui.card_ms) * 0.001f;
    eyes();
    trail_tick(li.ms);
    tqn = 0;
    ui.boxed = 0;
    if (ui.hot >= 0 && now - ui.hot_ms > 1500u)
        ui.hot = -1;
    hud += ((now < ui.hud_ms ? 1.0f : 0.0f) - hud) * 0.35f;
    if (hud < 0.03f)
        hud = 0.0f;
    if (ui.mark_ms && now - ui.mark_ms > 2400u)
        ui.mark_ms = 0;
    if (ui.card_ms && a > 2.6f)
        ui.card_ms = 0;
    if (ui.mark_ms)
        forum("chat bleu", ui.mark == MARK_KEPT ? "c'est gardé." : "c'est oublié.",
              ui.mark == MARK_KEPT ? "tu peux dormir." : "on recommence.", (float)(now - ui.mark_ms) * 0.001f, "ok");
    else if (ui.depart) {
        if (z.w) {
            static const int8_t O[5][2] = {{-2, 0}, {2, 0}, {0, -2}, {0, 2}, {2, 2}};
            tower();
            for (i = 0; i < 5; i++) {
                say("リリイ", 14 + O[i][0], 6 + O[i][1], 0, 2, 99);
                say("LILY", 126 + O[i][0], 6 + O[i][1], 0, 2, 99);
            }
        } else
            rice();
        say("リリイ", 14, 6, z.w ? 8 : 12, 2, 99);
        say("LILY", 126, 6, z.w ? 8 : 12, 2, 99);
    } else if (ui.card_ms)
        forum(CARD[z.k].who, CARD[z.k].a, CARD[z.k].b, a, "エーテル");
    else if (li.hold && pg == PG_HOME) {                 /* TENIR: the landscape frozen */
        float F = (float)(now - ui.frost_ms) * 0.001f;
        z.po = 8u + (uint32_t)z.w;
        if (z.w)
            tower();
        else
            rice();
        for (i = 0; i < 60; i++)
            PX(wrapf((float)NZ[i + 40] * (130.0f / 255.0f) + sn(F * 0.4f + (float)i) * 4.0f, 122.0f),
               wrapf((float)NZ[i + 200] * (120.0f / 255.0f) + F * (3.0f + (float)NZ[i] * (4.0f / 255.0f)), 120.0f), R->lt);
        head("TENU", 1, 0);
        chip("L'ÉCHO TOURNE", 34, 66, 0);
        strip(p, hud);
    } else {
        switch (pg) {
        case PG_HOME:
            if (z.w)
                tower();
            else
                rice();
            meteo();
            head(NAMES[z.k], 2, 0);
            strip(p, hud);
            break;
        case PG_PAYS: page_pays(); break;
        case PG_REGL: page_regl(); break;
        case PG_JOUER:
            page_jouer();
            ui.boxed = 1;
            head("JOUER", 1, 0);
            strip(p, hud);
            break;
        default:
            ui.boxed = pg == PG_BATT || pg == PG_BATT2 || pg == PG_ACCORDS || pg == PG_TEMPS;
            switch (pg) {
            case PG_TEMPS: page_temps(); break;
            case PG_DRONE: case PG_DRONE2: page_drone(); break;
            case PG_BASSE: case PG_BASSE2: page_basse(); break;
            case PG_MOTIF: case PG_MOTIF2: page_motif(); break;
            case PG_MELO: case PG_MELO2: page_melo(); break;
            case PG_BATT: case PG_BATT2: page_batt(); break;
            case PG_ESPACE: page_espace(); break;
            case PG_ETHER: page_ether(); break;
            default: page_accords(); break;
            }
            head(p->name, p->tabs, p->tab);
            if (p->layer >= 0 || p->nalgo)
                sub(p->nalgo ? p->oalgo[*val(p->algo) % p->nalgo] : 0, p->layer);
            strip(p, 1.0f);
            break;
        }
    }
    if (!ui.depart && !ui.mark_ms)
        effects(now);
    if (ui.msg_ms && now - ui.msg_ms < 1400u && !ui.card_ms && !ui.mark_ms) {   /* a short word */
        int32_t w = tl(ui.msg[0]);
        chip(ui.msg[0], 60 - w / 2 - 2, 52, 1);
        if (ui.msg[1][0])
            chip(ui.msg[1], 60 - tl(ui.msg[1]) / 2 - 2, 63, 0);
    } else
        ui.msg_ms = 0;
    show();
}
