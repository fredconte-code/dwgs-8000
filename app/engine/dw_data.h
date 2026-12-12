/* Copyright (c) 2026 Conte Audio Lab */
/* The build's data: the ROMs and the factory banks, from tools/gen_data.py (the user's own files, never committed),
 * or dw_data_none.c without them. */
#pragma once
#include "dw_engine.h"

const dw_rom_t *dw_rom_builtin(void);                  /* NULL: none (use dw_rom_synthetic) */
int dw_factory_banks(void);                            /* banks of 64 programs built in: 0, 1 or 2 */
const dw_program_t *dw_factory(int bank, int index);   /* NULL: none */
