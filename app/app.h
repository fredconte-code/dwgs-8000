/* Copyright (c) 2026 Conte Audio Lab */
/* DWGS-8000 for the FM-1: the app's half of the contract with fm1-base (its template's app.h, MPL-2.0 platform).
 * This directory is the fm1-base app: base/tools/build.py app (see README.md). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "DWGS-8000"
#define APP_SPLASH_RGB RGB(52, 148, 255)
#define LOADER_URL "FREDCONTE-CODE.GITHUB.IO/DWGS-8000"   /* the ROM loader page (web/), on the screen without ROMs */
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
#define APP_BLE_AT_BOOT 1
#define APP_OVERLOAD                     /* app_overload: the render ran late; release the oldest voice */
void app_overload(void);
#define APP_SYSEX                        /* the DW-8000's SysEx over USB (program dumps, parameter changes, write)
                                          * and the ROM loader's (ui/romload.h) */
int app_sysex(const uint8_t *p, uint32_t n);
#define APP_SPLASH                       /* the boot screen: the logotype over the sixteen DWGS waves (ui/splash.c) */
void app_splash(void);

/* the store: the four bank halves and the settings (ui/dw_app.h STORE_*), the panel calibration and Bluetooth's
 * pairings (the platform's); two 4 KiB sectors each */
enum { OBJ_BANK_A0, OBJ_BANK_A1, OBJ_BANK_B0, OBJ_BANK_B1, OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0xD4000u, 0xD6000u, 0xD8000u, 0xDA000u, 0xFC000u, 0xDC000u, 0xDE000u}

/* the contract: the platform calls these */
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the host simulator's checks (fm1-base host/plat_host.c "expect"): program, param, value, page, voices */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
