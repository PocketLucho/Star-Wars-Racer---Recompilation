#pragma once
#include "state.h"
StateIO *st_open_save(const char *build_id);
int st_close_save(StateIO *s, unsigned char **out, size_t *n);   /* 0 = ok; *out is malloc'ed */
StateIO *st_open_load(const unsigned char *p, size_t n, const char *build_id);   /* NULL: not a state of this build */
int st_close_load(StateIO *s);   /* 0 = ok, -3 = damaged */
