/* Save states: the whole machine (both SH-4s, RAM, GPU, sound boards, MIE, protection) in one compressed file.
 * A state belongs to the build that wrote it (the layout of the structures is saved as they are in memory). */
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef struct StateIO StateIO;
void st_io(StateIO *s, void *p, size_t n);      /* saves or restores n bytes */
int  st_loading(const StateIO *s);
#define ST(s, v) st_io((s), &(v), sizeof(v))

/* per module (each saves its own state) */
void gpu_state(StateIO *s);
void mie_state(StateIO *s);
void crypt_state(StateIO *s);
void blk_invalidate_all(void);

