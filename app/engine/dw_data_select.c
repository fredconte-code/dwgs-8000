/* Copyright (c) 2026 Conte Audio Lab */
/* The fm1-base build's one data unit (fm1.toml o2): the user's ROMs and banks when tools/gen_data.py wrote
 * build/gen/dw_data_gen.c (on the include path), else no data. */
#if defined(__has_include)
#if __has_include("dw_data_gen.c")
#include "dw_data_gen.c"
#define DW_DATA_BUILT_IN 1
#endif
#endif
#ifndef DW_DATA_BUILT_IN
#include "dw_data_none.c"
#endif
