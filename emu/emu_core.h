#pragma once
#include <stdint.h>
#include <stdio.h>
#include "hikaru.h"
typedef struct {
    const char *rom;            /* directory of ROM files or a MAME zip */
    const char *logpath;        /* hikaru.log or NULL */
    int hleboot, aot, verify, no_slave, idle_skip, pagelog;
    const char *misses, *seen;
    const char *module;         /* game module (swr_game.dll / .so) with the recompiled blocks, or NULL */
    u64 exec_reset_at; int stop_cpu; u32 stop_pc; u64 stop_after; int prof_cpu;
} EmuConfig;
int emu_init(const EmuConfig *cfg);
int emu_run_frame(void);          /* runs until the next vblank; -1 = stop requested */
u64 emu_cycles(void);
Machine *emu_machine(void);
void emu_finish(int dumps);
/* non-volatile memory (backup SRAM + EEPROMs), files opened by the caller in binary mode: read after emu_init */
int emu_nv_read(FILE *f);
int emu_nv_write(FILE *f);
int emu_nv_dirty(void);
void emu_nv_keep(int restore);   /* 0: remember it, 1: put it back (after emu_state_load) */
/* a hidden pilot in the game's EEPROM area (0 = Ben Quadinaros, 1 = Gasgano): shown / hidden; 0 = ok, -1 = the game
   has not written its area yet (first start) */
int emu_unlock(int which, int on);
int emu_unlocked(int which);
/* save states in memory, compressed (malloc'ed); see emu_core.c for the results */
int emu_state_save(unsigned char **out, size_t *n);
int emu_state_load(const unsigned char *p, size_t n);
/* market (MIE EEPROM): 0 Japan, 1 USA, 2 Export, ...; call after emu_nv_load, before running */
int emu_region(void);
void emu_set_region(int r);
#define AUD_N 65536
extern int16_t g_aud[AUD_N * 2];          /* stereo ring buffer, 44.1 kHz */
extern volatile uint32_t g_aud_w;          /* total samples written */

void emu_clear_solenoid_error(void);
const u8 *emu_ram(int cpu);       /* 32 MB (the builder reads the code from it) */
int emu_block_count(void);
