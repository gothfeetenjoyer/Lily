/* SPDX-License-Identifier: MPL-2.0 */
/* The screen's unit: see paint.h. */
#include "paint.h"
#include "../dsp/lmath.h"
#include "../art_data.h"

ui_t ui;
#include "draw.c"
#include "scenes.c"
#include "pages.c"

void paint_init(void) { scenes_init(); }
