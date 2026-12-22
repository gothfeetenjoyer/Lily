/* SPDX-License-Identifier: MPL-2.0 */
/* The screen, a unit of its own at -O2 (ui/paint.c: draw.c, scenes.c, pages.c): what it shows is here, moved by app.c and
 * ui/input.c, which are part of fm1-base's unity build. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "../dsp/lily.h"

enum { PG_HOME, PG_TEMPS, PG_DRONE, PG_DRONE2, PG_BASSE, PG_BASSE2, PG_MOTIF, PG_MOTIF2, PG_MELO, PG_MELO2, PG_BATT, PG_BATT2,
       PG_ESPACE, PG_ETHER, PG_ACCORDS, PG_JOUER, PG_REGL, PG_PAYS, NPG };
enum { G_TUNE = NP, G_MIDI, G_KEYS, G_SCR, NVAL };        /* the settings that are not a landscape's */
#define NVAL_GLOB (NVAL - NP)
typedef struct { const char *l; uint8_t id, n; const char *const *o; } knob_t;   /* its name, what it sets, its choices */
typedef struct {
    const char *name;
    uint8_t btn, tab, tabs;
    int8_t layer;                        /* SELECT: this layer's level (-1: the page's other tab) */
    uint8_t algo, nalgo;                 /* ALGORITHM */
    const char *const *oalgo;
    knob_t k[4];
} page_t;
extern const page_t PG[NPG];
extern const char *const NAMES[8], *const FXN[NFX], *const LAY[NLAY], *const O_ROOT[12];

enum { MARK_KEPT = 1, MARK_RESET };
typedef struct {                         /* what the pages show of the hands */
    uint8_t page, sel;                   /* the page; PAYSAGES: the one chosen */
    uint8_t k;                           /* the landscape */
    int8_t hot;                          /* the setting last turned, 0..3; 9 SELECT; -1 none */
    uint32_t hot_ms, hud_ms;             /* when; the home page's settings are up until */
    uint32_t fx_ms[NFX];                 /* each effect last pressed or let go */
    uint32_t card_ms, mark_ms, frost_ms; /* the forum's message, "c'est gardé", TENIR: since when (0: no) */
    uint8_t mark;                        /* MARK_* */
    uint8_t depart;                      /* the first screen */
    uint8_t boxed;                       /* (the page's top line needs its box) */
    uint8_t bands;                       /* how many bands the last picture sent (the tests look) */
    uint32_t held_ms[16];                /* a bird landed on its wire */
    uint32_t msg_ms;
    char msg[2][24];                     /* a short word, in the small letters */
    const char *version;
} ui_t;
extern ui_t ui;

void paint_init(void);
void paint(void);                        /* one picture, sent */
void paint_hex(uint32_t v, char *b);     /* four digits, as a seed is written */
uint32_t paint_utf(const char **s);      /* a character of UTF-8 */

/* what it asks app.c */
uint8_t *val(uint32_t id);               /* where a setting lives (P_*, G_*) */
void keys_now(void);                     /* the keys read, inside a long drawing */
void paint_blit(uint32_t y, uint32_t h, const uint16_t *px);   /* rows to the screen; returns while they go out */
