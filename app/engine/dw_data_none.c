/* Copyright (c) 2026 Conte Audio Lab */
/* No ROM data in this build: the engine runs on dw_rom_synthetic, and there is no factory bank. */
#include "dw_data.h"

const dw_rom_t *dw_rom_builtin(void) { return 0; }
int dw_factory_banks(void) { return 0; }
const dw_program_t *dw_factory(int bank, int index)
{
    (void)bank;
    (void)index;
    return 0;
}
