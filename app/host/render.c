/* Copyright (c) 2026 Conte Audio Lab */
/* Render one program to a WAV: render BANK PROGRAM NOTES SECONDS GATE OUT.wav
 * BANK 0/1 (A/B, from the build's data; -1 the init program), PROGRAM 11..88, NOTES comma-separated MIDI notes
 * (a chord), GATE the seconds the keys are held. DW_SET="1=5,15=63" sets parameters (SysEx order) on the program. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dw_data.h"
#include "hostio.h"

static dw_synth_t synth;
static int16_t delay_line[DW_DELAY_MAX];

int main(int argc, char **argv)
{
    const dw_rom_t *rom = dw_rom_builtin();
    const dw_program_t *p = 0;
    dw_program_t prog_set;
    int bank, prog, notes[16], nn = 0;
    float secs, gate, *buf;
    uint32_t n, gate_n, i;
    char *tok;
    if (argc != 7) {
        fprintf(stderr, "usage: render BANK PROGRAM NOTES SECONDS GATE OUT.wav\n");
        return 2;
    }
    if (!rom)
        rom = &DW_OWN_ROM;
    bank = atoi(argv[1]);
    prog = atoi(argv[2]);
    for (tok = strtok(argv[3], ","); tok && nn < 16; tok = strtok(0, ","))
        notes[nn++] = atoi(tok);
    secs = (float)atof(argv[4]);
    if (getenv("DW_MODEL")) {                  /* "upo=28,cal=132,hz=523.25,kbd=1,rs=0.214,rt=8.9,eg=1": a fit's trial */
        char spec[256], *kv;
        snprintf(spec, sizeof spec, "%s", getenv("DW_MODEL"));
        for (kv = strtok(spec, ","); kv; kv = strtok(0, ",")) {
            float v = (float)atof(strchr(kv, '=') ? strchr(kv, '=') + 1 : "0");
            if (!strncmp(kv, "upo=", 4)) dw_model.units_per_octave = v;
            else if (!strncmp(kv, "cal=", 4)) dw_model.cal_units = v;
            else if (!strncmp(kv, "hz=", 3)) dw_model.cal_hz = v;
            else if (!strncmp(kv, "kbd=", 4)) dw_model.kbd_scale = v;
            else if (!strncmp(kv, "rs=", 3)) dw_model.reso_slope = v;
            else if (!strncmp(kv, "rt=", 3)) dw_model.reso_threshold = v;
            else if (!strncmp(kv, "eg=", 3)) dw_model.eg_scale = v;
        }
    }
    gate = (float)atof(argv[5]);
    dw_synth_init(&synth, rom, delay_line);
    if (bank >= 0) {
        p = dw_factory(bank, (prog / 10 - 1) * 8 + prog % 10 - 1);
        if (!p) {
            fprintf(stderr, "render: no factory bank %d program %d in this build\n", bank, prog);
            return 1;
        }
        printf("%c%d %s\n", 'A' + bank, prog, p->name);
    }
    if (p)
        prog_set = *p;
    else
        dw_program_init(&prog_set);
    if (getenv("DW_SET")) {                    /* "index=value,...": parameters in SysEx order */
        char spec[512], *kv;
        snprintf(spec, sizeof spec, "%s", getenv("DW_SET"));
        for (kv = strtok(spec, ","); kv; kv = strtok(0, ",")) {
            int idx = atoi(kv), v = strchr(kv, '=') ? atoi(strchr(kv, '=') + 1) : 0;
            if (idx < 0 || idx >= DW_NPARAM || v < 0 || v > DW_PARAM[idx].max) {
                fprintf(stderr, "render: DW_SET %s out of range\n", kv);
                return 2;
            }
            prog_set.p[idx] = (uint8_t)v;
        }
    }
    dw_synth_program(&synth, &prog_set);
    n = (uint32_t)(secs * DW_OUT_RATE);
    gate_n = (uint32_t)(gate * DW_OUT_RATE);
    buf = calloc(n, sizeof *buf);
    for (i = 0; i < (uint32_t)nn; i++)
        dw_synth_note_on(&synth, notes[i], 100);
    dw_synth_render(&synth, buf, gate_n < n ? gate_n : n);
    for (i = 0; i < (uint32_t)nn; i++)
        dw_synth_note_off(&synth, notes[i]);
    if (gate_n < n)
        dw_synth_render(&synth, buf + gate_n, n - gate_n);
    printf("peak %.3f\n", synth.out_peak);
    return wav_write(argv[6], buf, n, DW_OUT_RATE) ? 1 : 0;
}
