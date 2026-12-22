/* SPDX-License-Identifier: MPL-2.0 */
/* LILY: the app's half of the contract with fm1-base (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "LILY"
#define APP_SPLASH_RGB RGB(246, 245, 241)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 72u)       /* the screen goes out in bands (ui/draw.c); the platform's own screens too */
#define APP_BATTERY_RAW                  /* (its noise, for the seeds) */
#define APP_TOUCH                        /* the keys' velocity (lib/touch.h): the flute is blown harder */

/* the store. An FM-1 that goes from one firmware to another keeps each one's saves: never TAWA's offsets
 * (0xB6000..0xDFFFF, 0xFC000) nor ALL NIGHTER's (0xB4000). OBJ_PANEL is the unit's calibration, the platform's: the
 * same place for all three */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xB2000u, 0xDC000u}

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved settings (or defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen and to a screen reader */
#define APP_SPLASH
void app_splash(void);                   /* the first screen at boot: the title over the landscape kept last */

/* the host simulator's checks (app.c app_expect): page, k, run, hold, mute, held, fx, pN (a setting), tune, midi, step,
 * chord, bass, melN, layer events (nb_bass ...), hud, card, saved, dirty, bands */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
