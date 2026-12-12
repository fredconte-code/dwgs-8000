/* Copyright (c) 2026 Conte Audio Lab */
/* The screens (ui/ui.c). */
#pragma once
#include <stdint.h>

#include "dw_app.h"

void ui_prepare(const dw_app_t *a);                          /* once a frame, before the bands */
void ui_draw(const dw_app_t *a, uint16_t *px, int y0, int h);   /* rows y0 .. y0 + h - 1 into px (240 wide) */
