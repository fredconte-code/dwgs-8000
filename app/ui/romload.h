/* Copyright (c) 2026 Conte Audio Lab */
/* The user's ROMs in the flash (ui/romload.c): received over SysEx from the loader page (web/), checked, and read in
 * place by the engine. No Korg data ships with the firmware: each player loads the ROMs of their own DW-8000.
 *
 * The flash region, RL_SIZE bytes from the platform's base:
 *   0x00000  the head (written last, once the rest checks out): "DWGSROM1", the payload's size and CRC-32
 *   0x01000  the OS ROM, 16 KiB (its tables: the envelopes, pitch, velocity, MG, delay)
 *   0x05000  the four wave ROMs in wave order, 32 KiB each (waves 1-4, 5-8, 9-12, 13-16)
 *
 * The frames, the bytes between F0 and F7: 7D 44 47 ("non-commercial", "DG"), then a command:
 *   01 SIZE*4                begin: the payload's size (7 bits a byte, low first); the sound stops
 *   02 OFF*4 N*2 DATA        N payload bytes (at most RL_CHUNK) at OFF, in order, 7 bytes packed in 8
 *   03 CRC*5                 end: the payload's CRC-32 (zlib's); checked against the flash, then the head written
 *   04                       status
 *   05                       remove: the head erased, so no ROM in the flash (DWGS-8000's own plays again)
 * Each answered with 7D 44 47 7F CODE ARG*4: RL_OK and the next offset wanted (begin, data), or an error. Commands 06
 * and up are the instrument's (ui/dw_app.h: 06 NAME, the edit buffer's program name), not the loader's. */
#pragma once
#include <stdint.h>

#include "dw_engine.h"

#define RL_HEAD 0x1000u
#define RL_OS_LEN 0x4000u
#define RL_WAVES_LEN 0x20000u
#define RL_PAYLOAD (RL_OS_LEN + RL_WAVES_LEN)
#define RL_SIZE (RL_HEAD + RL_PAYLOAD)          /* 148 KiB: 37 sectors */
#define RL_SECTOR 0x1000u
#define RL_CHUNK 256u
#define RL_REPLY 9u

enum { RL_OK, RL_BAD_FRAME, RL_OUT_OF_ORDER, RL_FLASH, RL_CRC, RL_NOT_DW8000, RL_SIZE_WRONG, RL_IDLE_NOW };
enum { RL_EV_NONE, RL_EV_STOP, RL_EV_LOADED, RL_EV_REMOVED };   /* what the app must do after a frame */

/* the region, offsets from its start: read in place (0: unreadable), a 4 KiB sector erased, bytes written (0 = done) */
typedef struct {
    const uint8_t *(*read)(uint32_t off);
    int (*erase)(uint32_t off);
    int (*write)(uint32_t off, const void *src, uint32_t n);
} rl_flash_t;

typedef struct {
    const rl_flash_t *fl;
    int receiving;
    uint32_t size, next, erased;   /* the payload's size, the next offset wanted, the region erased below this */
} rl_t;

void rl_init(rl_t *r, const rl_flash_t *fl);
/* a SysEx frame (the bytes between F0 and F7): -1 not a loader frame; else its answer's length in out (RL_REPLY
 * bytes, F0 and F7 not included), and *ev what the app must do: RL_EV_STOP stop reading the ROM before the next frame
 * (the flash is about to change), RL_EV_LOADED a new ROM is in (rl_rom), RL_EV_REMOVED the ROM is gone (only its head
 * sector was erased: the waves the engine reads in place are still there until the next load) */
int rl_sysex(rl_t *r, const uint8_t *p, uint32_t n, uint8_t *out, int *ev);
/* the ROM in the flash as the engine's tables, the waves read in place: 1, or 0 none (or torn, or not a DW-8000's) */
int rl_rom(const rl_flash_t *fl, dw_rom_t *rom);
/* whether a 16 KiB OS ROM has the tables the engine reads where it reads them (any DW-8000 version) */
int rl_os_ok(const uint8_t *os);
uint32_t rl_crc32(uint32_t crc, const uint8_t *p, uint32_t n);
