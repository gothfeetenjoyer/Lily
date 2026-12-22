/* SPDX-License-Identifier: MPL-2.0 */
/* LILY, a slow flute that plays by itself, and the landscape it moves. This file: the settings, the sound's glue with the
 * platform (the render, MIDI), the controls (ui/input.c). The sound itself is dsp/lily.c and the screen ui/paint.c, units of
 * their own (-O2). */
#include "fastmath.h"
#include "dsp/lily.h"
#include "ui/paint.h"

#ifndef APP_VERSION
#define APP_VERSION "DEV"
#endif

/* ------------------------------------------------------------- what is kept --- */
#define SET_MAGIC 0x4C494C31u            /* "LIL1": another magic, the landscapes as they come */
typedef struct {
    uint8_t p[NP];                       /* its settings */
    uint8_t rsv[(4u - (NP & 3u)) & 3u];
    uint16_t held, rsv2;                 /* the drone's held notes (bit k: the white key k) */
    li_pat_t pat;                        /* what it had written when it was kept (used 0: it starts anew) */
} land_t;
typedef struct {
    uint32_t magic;
    uint8_t k;                           /* the landscape */
    int8_t oct;                          /* the white keys' octave, -2..2 */
    uint8_t glob[NVAL_GLOB];             /* tuning, MIDI, the keys' lights, the screen */
    uint8_t rsv[2];
    land_t land[NPAY];
} settings_t;
static settings_t set;
_Static_assert(sizeof(settings_t) <= 3840u, "a store object holds 3840 bytes");

/* a setting's place: a landscape's (P_*), or everybody's */
uint8_t *val(uint32_t id) { return id < NP ? &set.land[set.k].p[id] : &set.glob[id - NP]; }

/* the most a landscape's setting may be (0..100 for those not here): what a damaged save could break */
static uint32_t top_of(uint32_t id)
{
    switch (id) {
    case P_TEMPO: return 80;
    case P_ROOT: return 11;
    case P_MODE: return NMO - 1;
    case P_DMAT: return NDM - 1;
    case P_BFL: case P_MFL: case P_LFL: return NFL - 1;
    case P_TKIND: return NBT - 1;
    case P_BLOOP: case P_BOCT: case P_MOCT: case P_LOCT: case P_WALK: case P_NAT: return 2;
    case P_MSTEP: case P_ETIME: return 3;
    case P_DUR: return 4;
    case P_LOOP: return 1;
    case G_TUNE: case G_MIDI: case G_KEYS: return 2;
    case G_SCR: return 1;
    default: return 100;
    }
}

static void land_default(uint32_t k)
{
    uint32_t i;
    land_t *l = &set.land[k];
    for (i = 0; i < sizeof *l; i++)
        ((uint8_t *)l)[i] = 0;
    for (i = 0; i < NP; i++)
        l->p[i] = LI_DEFAULT[k][i];
}
static void settings_defaults(void)
{
    static const uint8_t GD[NVAL_GLOB] = {1, 1, 1, 1};   /* 440 Hz, MIDI out, the keys soft, the screen alive */
    uint32_t i;
    set.magic = SET_MAGIC;
    set.k = 0;
    set.oct = 0;
    for (i = 0; i < NVAL_GLOB; i++)
        set.glob[i] = GD[i];
    for (i = 0; i < NPAY; i++)
        land_default(i);
}
static void settings_sane(void)          /* whatever the flash held, made safe */
{
    uint32_t k, i;
    set.k &= 7u;
    set.oct = (int8_t)clamp(set.oct, -2, 2);
    for (i = 0; i < NVAL_GLOB; i++)
        if (set.glob[i] > top_of(NP + i))
            set.glob[i] = 1;
    for (k = 0; k < NPAY; k++) {
        land_t *l = &set.land[k];
        for (i = 0; i < NP; i++)
            if (l->p[i] > top_of(i))
                l->p[i] = LI_DEFAULT[k][i];
        if (l->p[P_TEMPO] < 40u)
            l->p[P_TEMPO] = LI_DEFAULT[k][P_TEMPO];
        for (i = 0; i < 8; i++) {
            l->pat.win[i] = (int8_t)(((int32_t)l->pat.win[i] % 7 + 7) % 7);
            l->pat.inn[i] = (int8_t)clamp(l->pat.inn[i], -14, 14);
        }
        for (i = 0; i < 16; i++)
            if (l->pat.cell[i] != LI_NONE)
                l->pat.cell[i] = (int8_t)clamp(l->pat.cell[i], -14, 21);
        for (i = 0; i < 12; i++)
            if (l->pat.mem[i / 4][i & 3] != LI_NONE)
                l->pat.mem[i / 4][i & 3] = (int8_t)clamp(l->pat.mem[i / 4][i & 3], -14, 21);
        if (l->pat.used > 2u)
            l->pat.used = 0;
        if (!l->pat.used)
            l->pat.seed = 0;
    }
}
static void settings_load(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC)
        settings_defaults();
    settings_sane();
}

/* ------------------------------------------------------------ to the engine --- */
static void cmd(uint32_t op, uint32_t a, uint32_t b)   /* the main loop's way in (MIDI's is the render's) */
{
    uint32_t l = plat_lock();
    li_cmd(op, a, b);
    plat_unlock(l);
}

/* chance: the FM-1 has no clock that runs while it is off and nothing random in it, but the readings of its keys at rest
 * (lib/sense.c, before each touch) carry the converter's noise, and nobody presses anything at the same instant twice */
static uint32_t pot = 0x4C494C59u;
static void stir(uint32_t x)
{
    pot = (pot ^ x) * 0x9E3779B1u;
    pot ^= pot >> 15;
}
static void stir_noise(void)
{
    const uint8_t *b = (const uint8_t *)sn_key;
    uint32_t i, x = 0;
    for (i = 0; i < sizeof sn_key; i++)
        x = x * 31u + b[i];
    stir(x);
#ifndef PLAT_HOST                                        /* (a scenario plays the same twice) */
    stir(plat_ticks24());
    stir((uint32_t)plat_battery_raw());
#else
    stir(plat_ms());
#endif
}
static uint32_t seed_new(void)           /* 1..65535, never the last one */
{
    uint32_t s;
    do {
        stir_noise();
        s = (pot ^ pot >> 16) & 0xFFFFu;
    } while (!s || s == li_seed);
    return s;
}
static void land_start(int piece, uint32_t s)   /* the landscape chosen, from its beginning, from the seed s (0: another);
                                                 * piece: its written one */
{
    static const li_pat_t WRITTEN = {.used = 2};
    land_t *l = &set.land[set.k];
    uint32_t q;
    if (!s)
        s = seed_new();
    q = plat_lock();
    li_seed = s;
    li_landscape(set.k, l->p, piece ? &WRITTEN : l->pat.used ? &l->pat : 0);
    li_cmd(LC_HELD, l->held, 0);
    plat_unlock(q);
}

/* ------------------------------------------------------------ the interrupt --- */
static volatile uint32_t midi_seen;      /* notes that came in (the tests look) */
static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = pkt >> 8 & 0xF0u, d1 = pkt >> 16 & 127u, d2 = pkt >> 24 & 127u;
        if (set.glob[1] != 2u)               /* MIDI: tout */
            continue;
        if (st == 0x90u && d2) {
            li_cmd(LC_NOTE, d1, d2);
            midi_seen++;
        } else if (st == 0x80u || st == 0x90u)
            li_cmd(LC_NOTEOFF, d1, 0);
        else if (st == 0xB0u && d1 >= 120u)
            li_cmd(LC_ALLOFF, 0, 0);
    }
}
static void midi_out(void)
{
    static uint32_t tick, was;
    uint32_t pkt, on = set.glob[1], t;
    while ((pkt = li_midi_out()) != 0u)
        if (on)
            plat_midi_send(pkt, TO_USB);
    if (li.run != was) {                     /* Start, Stop, the clock: 24 a beat */
        was = li.run;
        if (on)
            plat_midi_send(0x0Fu | (was ? 0xFAu : 0xFCu) << 8, TO_USB);
        tick = li.step * 6u + (uint32_t)(li.sph * 6.0f);
    }
    if (!was)
        return;
    t = li.step * 6u + (uint32_t)(li.sph * 6.0f);
    if (t < tick || t - tick > 24u)          /* (the landscape began again) */
        tick = t;
    for (; tick != t; tick++)
        if (on)
            plat_midi_send(0x0Fu | 0xF8u << 8, TO_USB);
}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    midi_in();
    li_render(lr, n, (float)master_q12 * (1.0f / 4096.0f));
    midi_out();
}
void app_panic(void) { li_panic(); }

void app_init(void)
{
    settings_load();
    li_init();
    li_tune = set.glob[0];
    li_set_params(set.land[set.k].p);
    li_fade = 0.0f;                          /* (it begins once the keys' noise has been heard: app_frame) */
    li_landscape(set.k, set.land[set.k].p, 0);
    plat_usb_audio_full(1);                  /* the computer records at full level, MASTER is the speaker's */
}

/* ------------------------------------------------------------------- the UI --- */
#include "ui/input.c"
