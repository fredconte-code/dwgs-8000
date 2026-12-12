/* Copyright (c) 2026 Conte Audio Lab */
/* The boot screen (fm1-base's APP_SPLASH): the DWGS-8000 logotype, drawn from geometry, over the sixteen DWGS waves. */
#pragma once
#include <stdint.h>

#include "dw_engine.h"

/* draw rows y0 .. y0 + h - 1 into px (GFX_W wide); rom NULL: the logotype alone */
void splash_draw(const dw_rom_t *rom, uint16_t *px, int y0, int h);
