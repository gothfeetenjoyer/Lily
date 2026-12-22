/* SPDX-License-Identifier: MPL-2.0 */
/* LILY's engine: a slow flute ambient that writes itself (a bass, a motif, a melody, a drone, a drum), its echo, its
 * reverb and its ether. Platform-free (no plat_*, no fm1-base header, no libc): the FM-1, the simulator and tests/engine
 * build the same file. Single precision only.
 *   the main loop: li_cmd (a queue), the parameters (bytes the engine reads each block), li (read only)
 *   the audio interrupt: li_render */
#pragma once
#include <stdint.h>

#define LI_BLOCK 256u
#define LI_NKEYS 27u

enum { L_BASSE, L_MOTIF, L_MELO, L_DRONE, L_BATT, NLAY };

/* a landscape's parameters, a byte each: 0..100, or a choice's index. Their names and pages: ui/pages.c */
enum {
    P_LEV, P_FLUTE = P_LEV + NLAY, P_LIGHT, P_TEMPO, P_ROOT, P_MODE, P_CALM,
    P_DMAT, P_DCOL, P_DAIR, P_DWID, P_DDRI, P_DATT, P_DREL, P_DREV, P_DECH,
    P_BFL, P_BLOOP, P_BOCT, P_BHOLD, P_BCHG, P_BAIR, P_BLOW, P_BREV, P_BECH,
    P_MFL, P_MDENS, P_MOCT, P_MSTEP, P_MCHG, P_MAIR, P_MATT, P_MREV, P_MECH,
    P_LFL, P_LPHR, P_LOCT, P_LGLI, P_LMEM, P_LAIR, P_LVIB, P_LREV, P_LECH,
    P_TKIND, P_TDENS, P_TSWG, P_TSN, P_THAT, P_TLOW, P_TDRY, P_TREV, P_TECH,
    P_ECHO, P_ETIME, P_EFB, P_REV, P_SIZE, P_ETHER, P_DARK, P_WEAR,
    P_WALK, P_DUR, P_NAT, P_WIDE, P_LOOP, NP
};
enum { FL_PURE, FL_SOUFFLE, FL_BANDE, FL_BAMBOU, NFL };
enum { DM_SOUFFLE, DM_SHO, DM_CORDES, DM_VERRE, DM_TERRE, NDM };
enum { BT_AUCUN, BT_LENT, BT_SOURD, BT_PLUIE, NBT };
enum { MO_MAJ, MO_MIN, MO_DOR, MO_LYD, MO_PENTA, NMO };

/* the eleven effects of the black keys, bits of li_fx */
enum { X_OUVRIR, X_FERMER, X_GELER, X_OCTAVE, X_SOUFFLE, X_INFINI, X_RALENTI, X_SEUL, X_SILENCE, X_ACCORD, X_OUBLI, NFX };

#define NPAY 8u                          /* the landscapes: 0..3 green, 4..7 blue */
extern const uint8_t LI_DEFAULT[NPAY][NP];

/* what a landscape has written so far (saved with it) */
typedef struct {
    uint32_t seed;
    int8_t win[8], inn[8];               /* the eight chords (degrees 0..6) and their inner notes (degrees) */
    int8_t cell[16];                     /* the motif: a degree a step, LI_NONE: a rest */
    int8_t mem[3][4];                    /* the melody's last phrases */
    uint16_t held;                       /* the drone's held notes: bit k = the scale's k-th degree */
    uint8_t used, rsv;                   /* 1: as it was when kept; 2: the landscape's written piece (Riziere, Pylone) */
} li_pat_t;
#define LI_NONE (-99)

/* events, newest last: what the drawings move to */
enum { E_BASS, E_INNER, E_MOTIF, E_LEAD, E_LEADOFF, E_KICK, E_SNARE, E_HAT, E_USER, E_USEROFF, NEV };
typedef struct { uint32_t ms; uint8_t k, m; uint16_t n; } li_ev_t;   /* when (li.ms), what, its MIDI note, its count */
#define LI_LOG 128u

typedef struct {
    volatile uint32_t ms;                /* the engine's clock, ms since the start */
    li_ev_t log[LI_LOG];
    volatile uint32_t logn;
    volatile uint32_t last[NEV];         /* each event's last time (ms), its note, how many so far */
    volatile uint8_t lastm[NEV];
    volatile uint32_t cnt[NEV];
    li_pat_t pat;
    volatile uint32_t step;              /* sixteenths since the music began */
    volatile float sph;                  /* where in the sixteenth, 0..1 */
    volatile uint8_t ci;                 /* the chord playing, 0..7 of pat.win */
    volatile uint8_t mi, mlen;           /* the motif's step and length */
    volatile uint16_t dr[4];             /* the drum's bar: kick, snare, open hat, hats (bit = step) */
    volatile uint32_t cstep, clen;       /* sixteenths into the chord, its length (0: it stays) */
    volatile uint8_t run, hold;          /* playing; TENIR */
    volatile uint8_t dn[6];              /* the drone's notes (MIDI), 0: none */
    volatile float de[6];                /* and how loud each is, 0..1 */
    volatile uint8_t vn[8];              /* the flutes the writer plays: 0-1 bass, 2-3 inner, 4-6 motif, 7 melody; 0: silent */
    volatile uint8_t bass;               /* the bass note playing */
    volatile uint8_t opening;            /* the landscape still plays its written opening */
    volatile float level;                /* the output's level, slow */
} li_state_t;
extern li_state_t li;
extern volatile uint32_t li_fx;          /* effects held: bit X_* */
extern volatile uint32_t li_seed;        /* the next piece's seed, 1..65535: the same seed on the same settings, the same
                                          * music; 0: the landscape's written piece (the tests, the site's extracts) */
extern volatile uint8_t li_mute;         /* layers cut: bit L_* */
extern volatile uint8_t li_tune;         /* 0: 432 Hz, 1: 440, 2: 442 */
extern volatile float li_fade;           /* 0: the music goes down (a landscape changes), 1: up */

void li_init(void);
void li_landscape(uint32_t k, const uint8_t *p, const li_pat_t *pat);   /* render stopped or faded out: queue LC_LOAD */
enum { LC_NONE, LC_KEY, LC_KEYOFF, LC_RUN, LC_STOP, LC_CHORD, LC_FORGET, LC_NEW, LC_LOAD, LC_HELD, LC_ALLOFF, LC_NOTE,
       LC_NOTEOFF, LC_FOLD };
void li_cmd(uint32_t op, uint32_t a, uint32_t b);
void li_set_params(const uint8_t *p);
void li_render(int32_t *lr, uint32_t n, float gain);   /* n: LI_BLOCK at most; gain: MASTER, 0..1 */
void li_panic(void);

/* MIDI the engine would send: (status, d1, d2) packed as a USB-MIDI packet; 0: none */
uint32_t li_midi_out(void);

/* scale: a degree (0 the tonic, any octave) -> semitones above the tonic */
int32_t li_semi(uint32_t mode, int32_t deg);
int32_t li_mel_base(const uint8_t *p);   /* the melody's tonic, MIDI (62 in D) */
int32_t li_chord_pc(const uint8_t *p, int32_t deg, int32_t *minor);   /* a chord's root, 0..11 */
int32_t li_key_note(const uint8_t *p, uint32_t white);   /* the note the white key plays */
int32_t li_held_note(const uint8_t *p, uint32_t k);      /* the drone note the white key holds */
