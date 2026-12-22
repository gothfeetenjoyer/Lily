/* SPDX-License-Identifier: MPL-2.0 */
/* A landscape into a WAV, as the FM-1 plays it: render LANDSCAPE SECONDS OUT.wav [param=value ...] [fx@from-to ...]
 * [EVENTS.json] (what the drawings move to: [ms, what, note], for the site's page) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lily.h"
int main(int c, char **v)
{
    static uint8_t p[NP];
    static int32_t lr[2 * LI_BLOCK];
    static int16_t o[2 * LI_BLOCK];
    struct { int fx; float a, b; } fx[32];
    int nfx = 0, i, j;
    FILE *ev = 0;
    uint32_t en = 0;
    if (c < 4)
        return 1;
    uint32_t k = (uint32_t)atoi(v[1]), n = (uint32_t)(atof(v[2]) * 44100 / LI_BLOCK), b, sz = n * LI_BLOCK * 4;
    memcpy(p, LI_DEFAULT[k & 7], NP);
    for (i = 4; i < c; i++) {
        char *e = strchr(v[i], '='), *a = strchr(v[i], '@');
        if (e)
            p[atoi(v[i])] = (uint8_t)atoi(e + 1);
        else if (a && nfx < 32) {
            fx[nfx].fx = atoi(v[i]);
            sscanf(a + 1, "%f-%f", &fx[nfx].a, &fx[nfx].b);
            nfx++;
        } else if (strstr(v[i], ".json"))
            ev = fopen(v[i], "w");
    }
    if (ev)
        fprintf(ev, "{\"bpm\":%d,\"len\":%d,\"ev\":[", p[P_TEMPO], atoi(v[2]));
    FILE *f = fopen(v[3], "wb");
    uint32_t h[11] = {0x46464952, 36 + sz, 0x45564157, 0x20746d66, 16, 0x00020001, 44100, 176400, 0x00100004, 0x61746164, sz};
    fwrite(h, 4, 11, f);
    li_init();
    li_landscape(k & 7, p, 0);
    li_cmd(LC_RUN, 1, 0);
    for (b = 0; b < n; b++) {
        float t = (float)b * LI_BLOCK / 44100.0f;
        uint32_t m = 0;
        for (i = 0; i < nfx; i++)
            if (t >= fx[i].a && t < fx[i].b)
                m |= 1u << fx[i].fx;
        li_fx = m & 0x7FFu;
        li.hold = (uint8_t)(m >> 11 & 1u);
        li_render(lr, LI_BLOCK, 1.0f);
        for (j = 0; j < (int)(2 * LI_BLOCK); j++)
            o[j] = (int16_t)(lr[j] >> 8);
        fwrite(o, 4, LI_BLOCK, f);
        for (; en != li.logn; en++)
            if (ev)
                fprintf(ev, "%s[%u,%d,%d]", en ? "," : "", li.log[en % LI_LOG].ms, li.log[en % LI_LOG].k, li.log[en % LI_LOG].m);
#ifdef LI_DEBUG
        extern float li_dbg;
        if (b % 689 == 0)
            fprintf(stderr, "%.4f ", (double)li_dbg);
#endif
        while (li_midi_out())
            ;
    }
    fclose(f);
    if (ev) {
        fprintf(ev, "]}\n");
        fclose(ev);
    }
    return 0;
}
