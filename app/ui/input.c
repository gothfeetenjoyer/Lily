/* SPDX-License-Identifier: MPL-2.0 */
/* The hands: buttons, encoders, keys, lights; the landscape that changes; what is kept. Unity build, end of app.c. */

static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
static struct {
    uint32_t keys, btn;                  /* held at the last look */
    uint32_t down_ms[NB];                /* a button went down (0: up, or its hold is over) */
    uint8_t held[NB];                    /* how far its hold went: 1 half a second, 2 longer */
    uint8_t toggle;                      /* the button that went down was its page's own: up, the other tab */
    uint8_t sounding[16];                /* a white key plays the flute (0: it does something else) */
    uint32_t enc_ms[NE];
    uint32_t load_ms, pick_ms, thin_ms;  /* a landscape waits for the silence; one is being chosen; NOTES turned */
    uint32_t start_ms;                   /* just switched on: the music begins in a moment */
    uint32_t sown;                       /* PLAY held: the seed it drew, until the sound is down */
    uint8_t piece;                       /* the landscape's written piece, next */
    uint8_t go;                          /* PLAY went down on silence: up, it plays */
    uint32_t depart_ms;                  /* the title is up since */
    uint32_t keep_ms;                    /* GLO held: kept as soon as the sound is down */
    uint8_t back;                        /* the page before PAYSAGES */
    uint8_t dirty;                       /* changed since it was kept */
    uint32_t frame_ms, saves;
    uint32_t key_ms[16];                 /* a white key last played the flute: its echo lights it again */
    uint32_t lit, soft, flashes;         /* the keys' lights by themselves: full, half, changes (the tests look) */
} in;
static uint32_t dice = 0x4C494C59u;

static void word(const char *a, const char *b)
{
    app_say(a, b);
}
void app_say(const char *a, const char *b)
{
    const char *s[2];
    uint32_t i, j;
    s[0] = a ? a : "";
    s[1] = b ? b : "";
    for (j = 0; j < 2; j++) {
        for (i = 0; i < sizeof ui.msg[0] - 1u && s[j][i]; i++)
            ui.msg[j][i] = s[j][i];
        ui.msg[j][i] = 0;
    }
    ui.msg_ms = plat_ms() | 1u;
}
void paint_blit(uint32_t y, uint32_t h, const uint16_t *px) { lcd_blit(0, y, 240, h, px); }

static uint32_t roll(uint32_t n)
{
    dice ^= dice << 13;
    dice ^= dice >> 17;
    dice ^= dice << 5;
    return (dice >> 7) % n;
}

/* ---- PLAY held: another seed. It draws the piece whole: the key, the pace, the flutes, the drone's matter, how the
 * chords walk, from the landscape as it came, then the engine writes the music from the same number. What is left alone:
 * the levels, the space, and the drum where there is none ---- */
static void sow(uint32_t s)               /* the settings from the seed; the sound is down */
{
    static const uint8_t GREEN[4] = {MO_MAJ, MO_MAJ, MO_LYD, MO_PENTA}, BLUE[4] = {MO_MIN, MO_MIN, MO_MIN, MO_DOR};
    static const uint8_t FLUTE[6] = {FL_SOUFFLE, FL_SOUFFLE, FL_PURE, FL_PURE, FL_BANDE, FL_BAMBOU};
    static const uint8_t STEP[8] = {3, 3, 3, 3, 1, 1, 2, 0}, LOOP[8] = {1, 1, 1, 1, 2, 2, 2, 0}, WALK[8] = {1, 1, 1, 1, 1, 2, 2, 0};
    static const uint8_t OCT[8] = {1, 1, 1, 1, 1, 1, 0, 0}, TIME[4] = {1, 1, 3, 2};
    uint32_t k = set.k, blue = k >> 2, own = dice, q;
    const uint8_t *d = LI_DEFAULT[k];
    uint8_t *p = set.land[k].p;
    dice = (s * 0x9E3779B1u ^ k * 0x85EBCA77u) | 1u;
    for (q = 0; q < 8u; q++)
        (void)roll(2);
    q = plat_lock();
    p[P_ROOT] = (uint8_t)roll(12);
    p[P_MODE] = roll(10) < 4u ? d[P_MODE] : (blue ? BLUE : GREEN)[roll(4)];
    p[P_TEMPO] = (uint8_t)clamp((int32_t)d[P_TEMPO] + (int32_t)roll(13) - 6, 40, 80);
    p[P_CALM] = (uint8_t)clamp((int32_t)d[P_CALM] + (int32_t)roll(25) - 12, 0, 100);
    p[P_DMAT] = (uint8_t)roll(NDM);
    p[P_DCOL] = (uint8_t)clamp((int32_t)d[P_DCOL] + (int32_t)roll(25) - 12, 0, 100);
    p[P_BFL] = FLUTE[roll(6)];
    p[P_MFL] = FLUTE[roll(6)];
    p[P_LFL] = FLUTE[roll(6)];
    p[P_BLOOP] = LOOP[roll(8)];
    p[P_MDENS] = (uint8_t)(28u + roll(22));
    p[P_MOCT] = OCT[roll(8)];
    p[P_MSTEP] = STEP[roll(8)];
    p[P_LPHR] = (uint8_t)(24u + roll(26));
    p[P_LOCT] = OCT[roll(8)];
    p[P_ETIME] = TIME[roll(4)];
    p[P_WALK] = WALK[roll(8)];
    p[P_DUR] = roll(4) ? 0 : 1;
    p[P_NAT] = (uint8_t)(blue + roll(2));
    p[P_WIDE] = (uint8_t)(30u + roll(35));
    if (d[P_TKIND] != BT_AUCUN && p[P_TKIND] != BT_AUCUN)
        p[P_TKIND] = (uint8_t)(1u + roll(3));
    set.land[k].pat.used = 0;
    plat_unlock(q);
    dice = own;
    in.dirty = 1;
}

static void sow_go(uint32_t now)
{
    char t[5];
    li_fade = 0.0f;
    li.hold = 0;
    in.sown = seed_new();
    in.go = 2;
    in.load_ms = now | 1u;
    paint_hex(in.sown, t);
    word("GRAINE", t);
}

/* ---- the landscape changes: the sound goes down, the forum speaks, the next one comes up ---- */
static void land_go(uint32_t k)
{
    uint32_t now = plat_ms();
    set.k = (uint8_t)(k & 7u);
    ui.k = ui.sel = set.k;
    li_fade = 0.0f;
    li_mute = 0;
    in.load_ms = now | 1u;
    in.pick_ms = 0;
    in.sown = 0;
    if (li.hold)
        li.hold = 0;
    ui.card_ms = now | 1u;
    ui.page = PG_HOME;
    ui.hud_ms = 0;
    ui.hot = -1;
}
static void land_poll(uint32_t now)
{
    if (in.load_ms && now - in.load_ms > 700u) {
        in.load_ms = 0;
        if (in.sown)
            sow(in.sown);
        land_start(in.piece, in.sown);
        in.piece = 0;
        in.sown = 0;
        li_fade = 1.0f;
        if (in.go == 2u) {
            in.go = 0;
            cmd(LC_RUN, 1, 0);
        }
    }
    if (in.start_ms) {
        stir_noise();
        if (now - in.start_ms > 400u) {
            in.start_ms = 0;
            land_start(0, 0);
            li_fade = 1.0f;
            cmd(LC_RUN, 1, 0);                           /* it plays by itself */
        }
    }
    if (in.depart_ms && now - in.depart_ms > 1800u) {
        in.depart_ms = 0;
        ui.depart = 0;
        ui.card_ms = now | 1u;
    }
    if (in.pick_ms && now - in.pick_ms > 1100u) {        /* chosen: it stayed on that one */
        in.pick_ms = 0;
        if (ui.sel != set.k) {
            in.dirty = 1;
            land_go(ui.sel);
        } else
            ui.page = in.back;
    }
}

/* ---- GLO held: kept. The flash stops the sound while it is written: it goes down first ---- */
static void keep(void)                   /* (called again until the sound is down) */
{
    land_t *l = &set.land[set.k];
    uint32_t q;
    if (!in.keep_ms) {
        in.keep_ms = plat_ms() | 1u;
        li_fade = 0.0f;
    }
    if (in.load_ms || (li.level > 0.002f && plat_ms() - in.keep_ms < 400u))
        return;
    in.keep_ms = 0;
    q = plat_lock();
    l->pat = li.pat;
    l->pat.used = li.opening ? 2 : 1;                    /* (the written piece: it will play it again) */
    plat_unlock(q);
    l->held = li.pat.held;
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
        in.dirty = 0;
        in.saves++;
        ui.mark = MARK_KEPT;
        ui.mark_ms = plat_ms() | 1u;
    } else
        word("RIEN N'EST GARDÉ", "");
    li_fade = 1.0f;
}

/* ---- a layer's button held: its timbre moves a little; longer: it writes something else ---- */
static void retouch(uint32_t layer)
{
    static const uint8_t T[NLAY][5] = {{P_BAIR, P_BLOW, P_BREV, P_BECH, P_BFL}, {P_MAIR, P_MATT, P_MREV, P_MECH, P_MFL},
                                       {P_LAIR, P_LVIB, P_LREV, P_LECH, P_LFL}, {P_DCOL, P_DAIR, P_DWID, P_DDRI, P_DMAT},
                                       {P_TLOW, P_TDRY, P_TSN, P_THAT, P_THAT}};
    uint32_t i;
    dice += plat_ms();
    for (i = 0; i < 4; i++) {
        uint8_t *v = val(T[layer][i]);
        *v = (uint8_t)clamp((int32_t)*v + (int32_t)roll(37) - 18, 4, 92);
    }
    if (layer != L_BATT && roll(3) != 0u) {
        uint8_t *v = val(T[layer][4]);
        *v = (uint8_t)((*v + 1u + roll(top_of(T[layer][4]))) % (top_of(T[layer][4]) + 1u));
    }
    in.dirty = 1;
}

/* ---- a setting turned ---- */
static void set_val(uint32_t id, int32_t v)
{
    uint8_t *p = val(id);
    v = clamp(v, id == P_TEMPO ? 40 : 0, (int32_t)top_of(id));
    if (*p == v)
        return;
    *p = (uint8_t)v;
    in.dirty = 1;
    if (id == G_TUNE)
        li_tune = (uint8_t)v;
    else if (id == P_NAT || id == P_WALK)                /* the chords to come */
        cmd(LC_NEW, L_BASSE, 0);
    else if (id == P_BLOOP)
        cmd(LC_FOLD, 0, 0);
    else if (id == P_MDENS)
        in.thin_ms = plat_ms() | 1u;
}
static int32_t quick(uint32_t e, int32_t d, uint32_t now)   /* turned fast, it goes faster */
{
    uint32_t dt = now - in.enc_ms[e];
    in.enc_ms[e] = now;
    return d * (dt < 45u ? 4 : dt < 160u ? 2 : 1);
}
static void knob(uint32_t i, int32_t d, uint32_t now)
{
    const knob_t *k = &PG[ui.page].k[i];
    if (!k->l)
        return;
    set_val(k->id, *val(k->id) + (k->n ? d : k->id == P_TEMPO ? d : quick(EN_K1 + i, d, now)));
    ui.hot = (int8_t)i;
    ui.hot_ms = now;
    ui.hud_ms = now + 2500u;
}
static void encoders(uint32_t now)
{
    const page_t *p = &PG[ui.page];
    uint32_t i;
    int32_t d;
    for (i = 0; i < 4; i++)
        if ((d = plat_enc((int)(EN_K1 + i))) != 0)
            knob(i, d, now);
    if ((d = plat_enc(EN_SELECT)) != 0) {
        if (p->layer >= 0) {
            set_val(P_LEV + (uint32_t)p->layer, *val(P_LEV + (uint32_t)p->layer) + quick(EN_SELECT, d, now));
            ui.hot = 9;
            ui.hot_ms = now;
        } else if (p->tabs > 1 && (d > 0) != (p->tab > 0))
            ui.page = (uint8_t)(ui.page + (d > 0 ? 1 : -1));
    }
    if ((d = plat_enc(EN_ALGO)) != 0 && p->nalgo)
        set_val(p->algo, *val(p->algo) + d);
    if ((d = plat_enc(EN_PRESET)) != 0 && (!in.load_ms || in.sown)) {
        if (ui.page != PG_PAYS) {
            in.back = ui.page;
            ui.page = PG_PAYS;
            ui.sel = set.k;
        }
        ui.sel = (uint8_t)((int32_t)(ui.sel + 800 + d) % 8);
        in.pick_ms = now | 1u;
    }
}

/* ---- the buttons ---- */
static const int8_t LAYER_OF[NB] = {-1, -1, L_DRONE, L_MOTIF, -1, -1, -1, L_BATT, L_BASSE, L_MELO, -1, -1, -1, -1};
static uint32_t page_of(uint32_t b)
{
    uint32_t i;
    for (i = 0; i < NPG; i++)
        if (PG[i].btn == b)
            return i;
    return NPG;
}
static void press(uint32_t b, uint32_t now)
{
    static const char *const OT[5] = {"-2", "-1", "0", "+1", "+2"};
    uint32_t pg = page_of(b);
    in.down_ms[b] = now | 1u;
    in.held[b] = 0;
    in.toggle = 0;
    ui.mark_ms = 0;                                      /* (a press goes past any message) */
    if (now - ui.card_ms > 300u)
        ui.card_ms = 0;
    if (in.depart_ms) {
        in.depart_ms = 0;
        ui.depart = 0;
    }
    if (b == B_PLAY) {
        in.go = !li.run;                                 /* (it starts on the way up: held, it sows) */
        if (li.run)
            cmd(LC_STOP, 0, 0);
    }
    else if (b == B_REC) {                               /* TENIR: the echo keeps what it has */
        li.hold = !li.hold;
        ui.frost_ms = now;
        if (li.hold)
            ui.page = PG_HOME;
    } else if (b == B_OCTDN || b == B_OCTUP) {
        set.oct = (int8_t)clamp(set.oct + (b == B_OCTUP ? 1 : -1), -2, 2);
        in.dirty = 1;
        word("OCTAVE", OT[set.oct + 2]);
    } else if (b != B_GLO && pg < NPG) {
        if (in.pick_ms) {
            in.pick_ms = 0;
            ui.sel = set.k;
        }
        if (ui.page == pg && PG[pg].tabs > 1)
            in.toggle = 1;                               /* (on the way up: a hold is not a second press) */
        else
            ui.page = (uint8_t)pg;
        ui.hot = -1;
    }
}
static void release(uint32_t b)
{
    if (b == B_GLO && in.down_ms[b] && !in.held[b]) {
        ui.page = ui.page == PG_REGL ? PG_HOME : PG_REGL;
        ui.hot = -1;
    } else if (b == B_PLAY) {
        if (in.go == 1u && !in.held[b])
            cmd(LC_RUN, 1, 0);
        if (in.go == 1u)
            in.go = 0;
    } else if (in.toggle && !in.held[b] && PG[ui.page].btn == b)
        ui.page++;
    in.toggle = 0;
    in.down_ms[b] = 0;
}
static void holds(uint32_t now)
{
    static const char *const NEW_[NLAY] = {"AUTRE BASSE", "AUTRE MOTIF", "AUTRE MÉLODIE", "DRONE DÉPLACÉ", "AUTRE RYTHME"};
    uint32_t b, t;
    for (b = 0; b < NB; b++) {
        if (!in.down_ms[b])
            continue;
        t = now - in.down_ms[b];
        if (b == B_PLAY && t >= 600u && !in.held[b]) {
            in.held[b] = 1;
            if (!in.load_ms && !in.start_ms)
                sow_go(now);
        } else if (b == B_GLO && t >= 500u && !in.held[b]) {
            in.held[b] = 1;
            keep();
        } else if (b == B_HOME && t >= 2000u && !in.held[b]) {   /* the landscape as it came */
            in.held[b] = 1;
            land_default(set.k);
            in.piece = 1;
            in.dirty = 1;
            land_go(set.k);
            ui.card_ms = 0;
            ui.mark = MARK_RESET;
            ui.mark_ms = now | 1u;
        } else if (b == B_EDIT && t >= 500u && !in.held[b]) {
            in.held[b] = 1;
            cmd(LC_NEW, L_BASSE, 0);
            word("ENCORE", "D'AUTRES ACCORDS");
        } else if (LAYER_OF[b] >= 0) {
            uint32_t l = (uint32_t)LAYER_OF[b];
            if (t >= 500u && !in.held[b]) {
                in.held[b] = 1;
                retouch(l);
                word("TIMBRE", "RETOUCHÉ");
            } else if (t >= 1500u && in.held[b] == 1u) {
                in.held[b] = 2;
                cmd(LC_NEW, l, 0);
                word(NEW_[l], "");
            }
        }
    }
}

/* ---- the keys ---- */
static void white(uint32_t w, int down, uint32_t vel, uint32_t now)
{
    if (!down) {
        if (in.sounding[w])
            cmd(LC_KEYOFF, w, 0);
        in.sounding[w] = 0;
        return;
    }
    if (ui.page == PG_DRONE || ui.page == PG_DRONE2) {   /* a note held on the wires, or let go */
        uint32_t h = li.pat.held ^ 1u << w, i, n = 0;
        for (i = 0; i < 16; i++)
            n += h >> i & 1u;
        if (n > 6u) {
            word("SIX OISEAUX", "PAS PLUS");
            return;
        }
        set.land[set.k].held = (uint16_t)h;
        cmd(LC_HELD, h, 0);
        ui.held_ms[w] = now;
        in.dirty = 1;
        return;
    }
    if (ui.page == PG_JOUER && w < NLAY) {
        li_mute ^= (uint8_t)(1u << w);
        return;
    }
    in.sounding[w] = 1;
    in.key_ms[w] = now | 1u;
    cmd(LC_KEY, w, (uint32_t)clamp(li_key_note(set.land[set.k].p, w) + 12 * set.oct, 24, 108) | vel << 8);
}
static void black(uint32_t b, int down)
{
    uint32_t bit = 1u << b;
    li_fx = down ? li_fx | bit : li_fx & ~bit;
    ui.fx_ms[b] = plat_ms() | 1u;
    if (!down)
        return;
    if (b == X_ACCORD)
        cmd(LC_CHORD, 0, 0);
    else if (b == X_OUBLI)
        cmd(LC_FORGET, 0, 0);
}

static void input(void)
{
    uint32_t now = plat_ms(), keys, btn = plat_buttons(), i, ch;
    touch_poll();
    keys = touch_keys();
    ch = keys ^ in.keys;
    if (ch) {
        for (i = 0; i < 16; i++)
            if (ch >> WK[i] & 1u)
                white(i, (int)(keys >> WK[i] & 1u), touch_vel(WK[i]), now);
        for (i = 0; i < 11; i++)
            if (ch >> BK[i] & 1u)
                black(i, (int)(keys >> BK[i] & 1u));
        in.keys = keys;
    }
    ch = btn ^ in.btn;
    in.btn = btn;
    for (i = 0; ch >> i; i++)
        if (ch >> i & 1u) {
            if (btn >> i & 1u)
                press(i, now);
            else
                release(i);
        }
    holds(now);
    encoders(now);
    land_poll(now);
    if (in.keep_ms)
        keep();
    if (in.thin_ms && now - in.thin_ms > 350u) {         /* NOTES at rest: the motif written again, as dense */
        in.thin_ms = 0;
        cmd(LC_FORGET, 0, 0);
    }
}
void keys_now(void)
{
    static uint32_t last;
    uint32_t now = plat_ms();
    if (now - last >= 4u) {
        last = now;
        input();
    }
}
void app_input_only(void) { input(); }

/* ---- the lights: the page's button, the keys that do something; vives: the notes light their keys ---- */
static uint32_t key_for(uint32_t note)    /* the white key (a bit) that plays this note, or its nearest octave */
{
    const uint8_t *p = set.land[set.k].p;
    int32_t n = (int32_t)note - 12 * set.oct, w;
    if (!note)
        return 0;
    while (n < li_key_note(p, 0))
        n += 12;
    while (n > li_key_note(p, 15))
        n -= 12;
    for (w = 0; w < 16; w++)
        if (li_key_note(p, (uint32_t)w) == n)
            return 1u << w;
    return 0;
}
static uint32_t wk(uint32_t white)       /* white keys, bit 0 the lowest -> the platform's */
{
    uint32_t i, k = 0;
    for (i = 0; i < 16; i++)
        if (white >> i & 1u)
            k |= 1u << WK[i];
    return k;
}
/* what LILY plays by itself, on the keys that would play it: the motif and the melody lit, a note a flash; the drone and
 * the bass under them at half, lit when they change; the echo of the keys played */
static void sounding(uint32_t now, uint32_t *full, uint32_t *half)
{
    static uint32_t since[14];
    static uint8_t was[14];
    static const uint8_t LAYER[8] = {L_BASSE, L_BASSE, L_BASSE, L_BASSE, L_MOTIF, L_MOTIF, L_MOTIF, L_MELO};
    const uint8_t *p = set.land[set.k].p;
    uint32_t i, j;
    for (i = 0; i < 14; i++) {
        uint32_t drone = i > 7u, l = drone ? L_DRONE : LAYER[i], n = drone ? li.dn[i - 8u] : li.vn[i], age;
        if ((li_mute >> l & 1u) || (drone ? li.de[i - 8u] < 0.12f : !li.run))
            n = 0;
        if ((li_fx >> X_SEUL & 1u) && !drone)
            n = 0;
        if (n != was[i]) {
            was[i] = (uint8_t)n;
            since[i] = now;
        }
        if (!n)
            continue;
        age = now - since[i];
        if (l == L_MELO)
            *full |= key_for(n);
        else if (l == L_MOTIF)
            *(age < 260u ? full : half) |= age < 700u ? key_for(n) : 0u;
        else
            *(age < 300u ? full : half) |= key_for(n);
    }
    if (p[P_ECHO] > 8 && p[P_LECH] > 8)                  /* the echo says it again, fainter each time */
        for (i = 0; i < 16; i++) {
            static const uint8_t DV[4] = {2, 3, 4, 6};   /* the echo's time, in quarters of a beat */
            uint32_t t = 60000u / p[P_TEMPO] * DV[p[P_ETIME] & 3u] / 4u, a = now - in.key_ms[i];
            j = a / t;
            if (in.key_ms[i] && j >= 1u && j <= 1u + p[P_EFB] / 25u && a % t < 150u)
                *(j == 1u ? full : half) |= 1u << i;
        }
}
static void lights(void)
{
    uint32_t b = 0, db = 0, k = in.keys, dk = 0, mk = 0, i, m = *val(G_KEYS), f = 0, h = 0;
    if (PG[ui.page].btn < NB)
        b |= 1u << PG[ui.page].btn;
    if (li.run)
        b |= LED_PLAY_GREEN;
    if (li.hold)
        b |= 1u << B_REC;
    for (i = 0; i < 11; i++)
        if (li_fx >> i & 1u)
            k |= 1u << BK[i];
    if (ui.page == PG_DRONE || ui.page == PG_DRONE2) {
        for (i = 0; i < 16; i++)
            if (li.pat.held >> i & 1u)
                k |= 1u << WK[i];
    } else if (ui.page == PG_JOUER)
        for (i = 0; i < NLAY; i++)
            if (!(li_mute >> i & 1u))
                k |= 1u << WK[i];
    if (m) {
        db = ((1u << NB) - 1u) & ~(1u << B_PLAY);
        if (!li.run)
            db |= LED_PLAY_GREEN;
        for (i = 0; i < 16; i += 7u)
            dk |= 1u << WK[i];                           /* the tonics */
        for (i = 0; i < 11; i++)
            dk |= 1u << BK[i];
    }
    if (m) {
        sounding(plat_ms(), &f, &h);
        if (ui.page == PG_DRONE || ui.page == PG_DRONE2) {   /* there the keys say what is held */
            if (li.pat.held)
                f = h = 0;
        } else if (ui.page == PG_JOUER) {
            f &= ~31u;
            h &= ~31u;
        }
        k |= wk(f);
        mk = wk(h) & ~k;
    }
    in.flashes += f != in.lit;
    in.lit = f;
    in.soft = h & ~f;
    plat_lights(b, k, db & ~b, dk & ~k, m ? (int)m : 0);
    plat_lights_mid(0, mk);
}

/* ---- the frame ---- */
static void title(void)                  /* the title, over the landscape kept last */
{
    ui.k = ui.sel = set.k;
    ui.depart = 1;
    ui.hot = -1;
    ui.version = "v" APP_VERSION;
    paint_init();
    paint();
}
void app_splash(void)                    /* (before app_init) */
{
    settings_load();
    title();
}
void app_ui_init(void)
{
    uint32_t now;
    title();
    now = plat_ms();
    touch_on(1);
    in.keys = 0;
    in.btn = plat_buttons();
    in.start_ms = now | 1u;
    ui.depart = 1;                                       /* the title a moment more, then the forum's message */
    in.depart_ms = now | 1u;
    ui.page = PG_HOME;
}
void app_frame(void)
{
    uint32_t now = plat_ms(), gap = *val(G_SCR) ? 45u : 120u;
    ui.k = set.k;
    input();
    lights();
    if (now - in.frame_ms < gap)                         /* ~20 pictures a second: the sound comes first */
        return;
    in.frame_ms = now;
    paint();
}

#ifdef PLAT_HOST
/* ---- the simulator's checks ---- */
int app_expect(const char *what, int *got)
{
    static const char *const LN[NLAY] = {"n_bass", "n_motif", "n_lead", "n_drone", "n_kick"};
    static const uint8_t LE[NLAY] = {E_BASS, E_MOTIF, E_LEAD, E_USER, E_KICK};
    uint32_t i, v = 0;
#define IS(s) (!strcmp(what, s))
    if (IS("page")) *got = ui.page;
    else if (IS("k")) *got = set.k;
    else if (IS("sel")) *got = ui.sel;
    else if (IS("run")) *got = li.run;
    else if (IS("hold")) *got = li.hold;
    else if (IS("mute")) *got = li_mute;
    else if (IS("held")) *got = li.pat.held;
    else if (IS("fx")) *got = (int)li_fx;
    else if (IS("tune")) *got = li_tune;
    else if (IS("midi")) *got = *val(G_MIDI);
    else if (IS("step")) *got = (int)li.step;
    else if (IS("chord")) *got = li.ci;
    else if (IS("bass")) *got = li.bass;
    else if (IS("opening")) *got = li.opening;
    else if (IS("used")) *got = set.land[set.k].pat.used;
    else if (IS("level")) *got = (int)(li.level * 1000.0f);
    else if (IS("card")) *got = ui.card_ms != 0;
    else if (IS("mark")) *got = ui.mark_ms ? ui.mark : 0;
    else if (IS("dirty")) *got = in.dirty;
    else if (IS("saves")) *got = (int)in.saves;
    else if (IS("oct")) *got = set.oct;
    else if (IS("bands")) *got = ui.bands;
    else if (IS("midi_seen")) *got = (int)midi_seen;
    else if (IS("n_user")) *got = (int)li.cnt[E_USER];
    else if (IS("msg")) *got = ui.msg_ms != 0;
    else if (IS("seed")) *got = (int)li.pat.seed;
    else if (IS("other")) {                              /* another seed than when it was last asked */
        static uint32_t was;
        *got = li.pat.seed != was;
        was = li.pat.seed;
    }
    else if (IS("lit")) *got = (int)in.lit;
    else if (IS("flashes")) *got = (int)in.flashes;
    else if (IS("soft")) *got = (int)in.soft;
    else if (what[0] == 'p' && what[1] >= '0' && what[1] <= '9') {
        for (i = 1; what[i] >= '0' && what[i] <= '9'; i++)
            v = v * 10u + (uint32_t)(what[i] - '0');
        if (v >= NVAL)
            return 0;
        *got = *val(v);
    } else {
        for (i = 0; i < NLAY; i++)
            if (IS(LN[i])) {
                *got = (int)li.cnt[LE[i]];
                return 1;
            }
        return 0;
    }
#undef IS
    return 1;
}
#endif
