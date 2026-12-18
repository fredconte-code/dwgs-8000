/* Copyright (c) 2026 Conte Audio Lab */
/* DWGS-8000 for the FM-1: the app's half of the contract with fm1-base (its template's app.h, MPL-2.0 platform).
 * This directory is the fm1-base app: base/tools/build.py app (see README.md). */
#pragma once
#include <stdint.h>
#include "plat.h"

/* the flash erased in windows of about 1 ms with the sound on between them: presets are saved while the sequencer plays */
#ifndef FM1B_ERASE_SLICED
#define FM1B_ERASE_SLICED 1
#endif
#define APP_NAME "DWGS-8000"
#define APP_SPLASH_RGB RGB(52, 148, 255)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
#define APP_BLE_AT_BOOT 1
#define APP_OVERLOAD                     /* app_overload: the render ran late; release the oldest voice */
void app_overload(void);
#define APP_SYSEX                        /* the DW-8000's SysEx over USB (program dumps, parameter changes, write)
                                          * and the ROM loader's (ui/romload.h) */
int app_sysex(const uint8_t *p, uint32_t n);
#define APP_WIFI_STORE                   /* the Wi-Fi networks kept in the settings (ui/dw_app.h set.wifi): the data area
                                          * has no two sectors left for an object of their own */
uint8_t *app_wifi_store(void);
void app_wifi_store_dirty(void);
#define APP_SPLASH                       /* the boot screen: the logotype over the sixteen DWGS waves (ui/splash.c) */
void app_splash(void);

/* the store: banks A and B's halves and the settings (ui/dw_app.h STORE_*), the panel calibration and Bluetooth's
 * pairings (the platform's), then banks C .. H's halves (added later: the numbers before them kept); two 4 KiB sectors
 * each. C .. H fill the data area between the ROM loader's region (to 0xBC000) and A's first half */
enum { OBJ_BANK_A0, OBJ_BANK_A1, OBJ_BANK_B0, OBJ_BANK_B1, OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_BANK_C0, OBJ_BANK_C1,
       OBJ_BANK_D0, OBJ_BANK_D1, OBJ_BANK_E0, OBJ_BANK_E1, OBJ_BANK_F0, OBJ_BANK_F1, OBJ_BANK_G0, OBJ_BANK_G1,
       OBJ_BANK_H0, OBJ_BANK_H1, OBJ_NOBJ };
#define APP_STORE_MAP {0xD4000u, 0xD6000u, 0xD8000u, 0xDA000u, 0xFC000u, 0xDC000u, 0xDE000u, \
                       0xBC000u, 0xBE000u, 0xC0000u, 0xC2000u, 0xC4000u, 0xC6000u, 0xC8000u, 0xCA000u, \
                       0xCC000u, 0xCE000u, 0xD0000u, 0xD2000u}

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
