/* SPDX-License-Identifier: MPL-2.0 */
/* LILY's engine, checked: the level and the notes of the eight landscapes, the openings, every effect, whatever a save
 * may hold, notes let go, and the seeds: the same one the same music, another another. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lily.h"

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAILED %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static uint8_t par_[NP];
static int32_t lr[2 * LI_BLOCK];
static int on_[16][128], ons;            /* the MIDI notes sounding */
static uint32_t tune_, tune_n;           /* the bass, motif and melody notes that came, as one number; how many */

static double run(float seconds, float *peak)    /* the mean level (dB of full scale) */
{
    uint32_t n = (uint32_t)(seconds * 44100.0f / LI_BLOCK), b, i, p;
    double s = 0.0;
    *peak = 0.0f;
    for (b = 0; b < n; b++) {
        li_render(lr, LI_BLOCK, 1.0f);
        for (i = 0; i < 2 * LI_BLOCK; i++) {
            float v = (float)lr[i] / 8300000.0f;
            CHECK(v > -1.01f && v < 1.01f, "a sample out of range: %f", (double)v);
            if (fabsf(v) > *peak)
                *peak = fabsf(v);
            s += (double)v * v;
        }
        while ((p = li_midi_out()) != 0) {
            uint32_t st = p >> 8 & 255u, d = p >> 16 & 127u, v = p >> 24;
            if ((st & 0xF0u) == 0x90u && v && (st & 15u) != 9u) {
                on_[st & 15u][d]++;
                ons++;
                if ((st & 15u) < 3u) {
                    tune_ = (tune_ ^ (d + 128u * (st & 15u))) * 16777619u;
                    tune_n++;
                }
            } else if ((st & 0xF0u) == 0x80u) {
                on_[st & 15u][d]--;
                CHECK(on_[st & 15u][d] >= 0, "a note off with no note: channel %u note %u", st & 15u, d);
            }
        }
        if (bad > 20)
            exit(1);
    }
    return 10.0 * log10(s / (2.0 * LI_BLOCK * (n ? n : 1)) + 1e-12);
}
static void load(uint32_t k, const li_pat_t *q)
{
    memcpy(par_, LI_DEFAULT[k], NP);
    li_landscape(k, par_, q);
    li_fade = 1.0f;
}

static void sown(uint32_t from)          /* four landscapes, seven seeds each */
{
    static const uint32_t S[7] = {1, 2, 3, 0x4F2A, 0x8000, 0xFFFE, 0xFFFF};
    uint32_t k, i, j, h[7], n, first;
    float pk;
    double lv;
    for (k = from; k < from + 4u; k++) {
        for (i = 0; i < 7; i++) {
            li_seed = S[i];
            load(k, 0);
            tune_ = tune_n = 0;
            first = li.cnt[E_LEAD];
            lv = run(45.0f, &pk);
            h[i] = tune_;
            n = tune_n;
            CHECK(li.pat.seed == S[i] && !li.opening, "landscape %u: seed %u, not %u", k, li.pat.seed, S[i]);
            CHECK(lv > -25.0 && lv < -11.0 && pk < 0.98f, "landscape %u seed %u: %.1f dB, peak %.2f", k, S[i], lv, (double)pk);
            CHECK(n > 14, "landscape %u seed %u: %u notes", k, S[i], n);
            for (j = 0; j < 16; j++)
                CHECK(li.pat.cell[j] == LI_NONE || (li.pat.cell[j] >= -14 && li.pat.cell[j] <= 21), "a motif too far: %d", li.pat.cell[j]);
            for (j = 0; j < i; j++)
                CHECK(h[j] != h[i], "landscape %u: seeds %u and %u, the same music", k, S[j], S[i]);
            printf("landscape %u seed %5u: %.1f dB, %u notes, %u melody\n", k, S[i], lv, n, li.cnt[E_LEAD] - first);
        }
        li_seed = S[3];
        load(k, 0);
        tune_ = 0;
        run(45.0f, &pk);
        CHECK(tune_ == h[3], "landscape %u: the same seed, another music", k);
    }
    li_seed = 0;
}

int main(int argc, char **argv)          /* 0, 1: four landscapes each; 2: the rest; 3: the storm; 4, 5: the seeds; none: all */
{
    int only = argc > 1 ? atoi(argv[1]) : -1;
    uint32_t k, i, j;
    float pk;
    double lv;
    li_init();
    li_cmd(LC_RUN, 1, 0);
    if (only >= 4) {
        sown(only == 4 ? 0 : 4);
        goto done;
    }
    for (k = 0; k < NPAY; k++) {                         /* each landscape, two minutes */
        uint32_t c0 = li.cnt[E_BASS], m0 = li.cnt[E_MOTIF], l0 = li.cnt[E_LEAD], n, t0 = li.ms;
        if (only >= 0 && only != (int)k / 4)
            continue;
        load(k, 0);
        lv = run(120.0f, &pk);
        CHECK(lv > -22.0 && lv < -11.0, "landscape %u: %.1f dB", k, lv);
        CHECK(pk < 0.98f, "landscape %u: peak %.2f", k, (double)pk);
        CHECK(li.cnt[E_BASS] > c0 + 5, "landscape %u: %u basses", k, li.cnt[E_BASS] - c0);
        CHECK(li.cnt[E_MOTIF] > m0 + 10, "landscape %u: %u motif notes", k, li.cnt[E_MOTIF] - m0);
        CHECK(li.cnt[E_LEAD] > l0 + 2, "landscape %u: %u melody notes", k, li.cnt[E_LEAD] - l0);
        for (n = li.logn > LI_LOG ? li.logn - LI_LOG : 0; n < li.logn; n++) {   /* every note in the scale */
            const li_ev_t *e = &li.log[n % LI_LOG];
            int in = 0;
            if (e->k > E_LEAD || e->ms <= t0 + 20u)      /* (another landscape's) */
                continue;
            for (i = 0; i < 7; i++)
                in |= ((int)e->m - li_mel_base(par_) - li_semi(par_[P_MODE], (int)i)) % 12 == 0;
            CHECK(in, "landscape %u: note %u out of the scale", k, e->m);
        }
        printf("landscape %u: %.1f dB, peak %.2f, level steady, %u basses, %u motif, %u melody\n", k, lv, (double)pk,
               li.cnt[E_BASS] - c0, li.cnt[E_MOTIF] - m0, li.cnt[E_LEAD] - l0);
    }
    if (only >= 0 && only < 2)
        goto done;
    if (only == 3)
        goto storm;
    {                                                    /* the same dice, the same music */
        li_pat_t q;
        static li_ev_t a[LI_LOG];
        uint32_t na, nb, m = 0;
        load(7, 0);
        run(20.0f, &pk);
        q = li.pat;
        q.used = 1;
        load(3, &q);
        na = li.logn;
        run(40.0f, &pk);
        memcpy(a, li.log, sizeof a);
        nb = li.logn - na;
        load(3, &q);
        i = li.logn;
        run(40.0f, &pk);
        CHECK(li.logn - i == nb, "%u events, then %u", nb, li.logn - i);
        for (j = 0; j < nb && j < LI_LOG; j++)
            m += a[(na + nb - 1 - j) % LI_LOG].m != li.log[(li.logn - 1 - j) % LI_LOG].m;
        CHECK(m == 0, "%u notes differ", m);
    }
    load(0, 0);                                          /* the opening of Riziere: its first basses */
    run(17.0f, &pk);
    CHECK(li.opening, "no opening");
    CHECK(li.pat.win[0] == 5 && li.pat.win[1] == 3 && li.pat.win[2] == 0, "another opening");
    for (i = 0; i < NFX; i++) {                          /* each effect, held and let go */
        li_fx = 1u << i;
        if (i == X_ACCORD)
            li_cmd(LC_CHORD, 0, 0);
        if (i == X_OUBLI)
            li_cmd(LC_FORGET, 0, 0);
        lv = run(4.0f, &pk);
        CHECK(i == X_SILENCE ? lv < -28.0 : lv > -45.0, "effect %u: %.1f dB", i, lv);
        CHECK(pk <= 1.0f, "effect %u: peak %.2f", i, (double)pk);
        li_fx = 0;
        run(2.0f, &pk);
    }
    li.hold = 1;                                         /* TENIR: it goes round, no step passes */
    i = li.step;
    lv = run(20.0f, &pk);
    CHECK(li.step == i, "the steps go on while it is held");
    CHECK(lv > -30.0 && lv < -10.0, "held: %.1f dB", lv);
    li.hold = 0;
    run(3.0f, &pk);
    li_cmd(LC_HELD, 0x15, 0);                            /* the drone alone, then silence */
    li_cmd(LC_STOP, 0, 0);
    run(20.0f, &pk);
    lv = run(5.0f, &pk);
    CHECK(lv > -45.0, "the held drone went out: %.1f dB", lv);
    li_cmd(LC_HELD, 0, 0);
    run(40.0f, &pk);
    lv = run(5.0f, &pk);
    CHECK(lv < -50.0, "stopped, still %.1f dB", lv);
    li_cmd(LC_RUN, 1, 0);
    if (only == 2)
        goto done;
storm:
    if (only == 3)
        load(0, 0);
    srand(7);                                            /* anything a hand can ask, and more */
    for (j = 0; j < 700; j++) {
        uint32_t id = (uint32_t)rand() % NP, top = 100;
        static const uint8_t TOP[][2] = {{P_ROOT, 11}, {P_MODE, NMO - 1}, {P_DMAT, NDM - 1}, {P_BFL, 3}, {P_MFL, 3}, {P_LFL, 3},
            {P_TKIND, 3}, {P_BLOOP, 2}, {P_BOCT, 2}, {P_MOCT, 2}, {P_LOCT, 2}, {P_WALK, 2}, {P_NAT, 2}, {P_MSTEP, 3},
            {P_ETIME, 3}, {P_DUR, 4}, {P_LOOP, 1}};
        for (i = 0; i < sizeof TOP / sizeof TOP[0]; i++)
            if (TOP[i][0] == id)
                top = TOP[i][1];
        par_[id] = (uint8_t)(rand() % 3 ? (uint32_t)rand() % (top + 1) : rand() & 1 ? top : 0);
        if (id == P_TEMPO)
            par_[id] = (uint8_t)(40 + rand() % 41);
        li_fx = rand() % 3 ? 0 : 1u << rand() % NFX;
        li_mute = rand() % 5 ? 0 : (uint8_t)(rand() & 31);
        li.hold = rand() % 12 == 0;
        switch (rand() % 9) {
        case 0: li_cmd(LC_KEY, (uint32_t)rand() % 27, (uint32_t)(24 + rand() % 85) | (uint32_t)(rand() % 127 + 1) << 8); break;
        case 1: li_cmd(LC_KEYOFF, (uint32_t)rand() % 27, 0); break;
        case 2: li_cmd(LC_NEW, (uint32_t)rand() % NLAY, 0); break;
        case 3: li_cmd(LC_HELD, (uint32_t)rand() & rand() & 0xFFFF, 0); break;
        case 4: li_cmd(rand() & 1 ? LC_FOLD : LC_CHORD, 0, 0); break;
        case 5: li_cmd(rand() & 1 ? LC_STOP : LC_RUN, 1, 0); break;
        case 6: li_cmd(rand() & 1 ? LC_NOTE : LC_NOTEOFF, (uint32_t)rand() % 128, 90); break;
        case 7: if (rand() % 6 == 0) { li_landscape((uint32_t)rand() % NPAY, par_, 0); } break;
        default: break;
        }
        run(0.7f, &pk);
    }
    li_fx = li_mute = 0;
    li.hold = 0;
    li_cmd(LC_HELD, 0, 0);
    li_cmd(LC_ALLOFF, 0, 0);
    li_cmd(LC_STOP, 0, 0);
    run(30.0f, &pk);
    load(0, 0);                                          /* and after all that, the first landscape as it is */
    li_cmd(LC_RUN, 1, 0);
    run(12.0f, &pk);
    lv = run(40.0f, &pk);
    CHECK(lv > -22.0 && lv < -11.0, "after the storm: %.1f dB", lv);
    li_cmd(LC_STOP, 0, 0);
    li_cmd(LC_ALLOFF, 0, 0);
    run(12.0f, &pk);
    for (k = 0, i = 0; i < 16; i++)
        for (j = 0; j < 128; j++)
            if (i != 3)                                  /* (the drone's notes go with its layer) */
                k += on_[i][j] != 0;
    CHECK(k == 0, "%u MIDI notes never let go", k);
    if (only < 0) {
        sown(0);
        sown(4);
    }
done:
    printf("%s, %d notes out over MIDI\n", bad ? "FAILED" : "engine: all well", ons);
    return bad != 0;
}
