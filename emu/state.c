/* Save-state stream in memory: a header, then everything deflated (miniz) in the order the modules write it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "miniz.h"
#include "state_io.h"

struct StateIO { int load, err; mz_stream z; unsigned char *out; size_t cap, n; const unsigned char *in; size_t left; };
static const char MAGIC[8] = { 'S', 'W', 'S', 'T', 'A', 'T', 'E', '1' };
enum { HDR = 8 + 64 };

int st_loading(const StateIO *s) { return s->load; }

static int grow(StateIO *s, size_t more) {
    if (s->n + more <= s->cap) return 1;
    size_t c = s->cap ? s->cap * 2 : (size_t)16 << 20; while (c < s->n + more) c *= 2;
    unsigned char *p = realloc(s->out, c); if (!p) { s->err = -1; return 0; }
    s->out = p; s->cap = c; return 1;
}
static void deflate_all(StateIO *s, int finish) {
    while (!s->err) {
        if (!grow(s, 1 << 20)) return;
        s->z.next_out = s->out + s->n; s->z.avail_out = 1 << 20;
        int r = mz_deflate(&s->z, finish ? MZ_FINISH : MZ_NO_FLUSH);
        s->n += (1 << 20) - s->z.avail_out;
        if (finish ? r == MZ_STREAM_END : s->z.avail_in == 0) return;
        if (r != MZ_OK && r != MZ_BUF_ERROR) s->err = -1;
    }
}
void st_io(StateIO *s, void *p, size_t n) {   /* every block is far below 4 GB */
    if (s->err || !n) return;
    if (!s->load) { s->z.next_in = p; s->z.avail_in = (unsigned)n; deflate_all(s, 0); return; }
    s->z.next_out = p; s->z.avail_out = (unsigned)n;
    while (s->z.avail_out) {
        if (!s->z.avail_in && s->left) { unsigned k = s->left > (1u << 30) ? 1u << 30 : (unsigned)s->left; s->z.next_in = s->in; s->z.avail_in = k; s->in += k; s->left -= k; }
        unsigned before = s->z.avail_out;
        int r = mz_inflate(&s->z, MZ_NO_FLUSH);
        if ((r != MZ_OK && r != MZ_BUF_ERROR && r != MZ_STREAM_END) || (s->z.avail_out == before && !s->z.avail_in && !s->left) || (r == MZ_STREAM_END && s->z.avail_out)) { s->err = -3; return; }
    }
}
StateIO *st_open_save(const char *id) {
    StateIO *s = calloc(1, sizeof *s); if (!s) return 0;
    if (grow(s, HDR)) { memset(s->out, 0, HDR); memcpy(s->out, MAGIC, 8); snprintf((char *)s->out + 8, 64, "%s", id); s->n = HDR; }
    if (mz_deflateInit(&s->z, 1) != MZ_OK) s->err = -1;   /* level 1: ~150 MB of machine in well under a second */
    return s;
}
int st_close_save(StateIO *s, unsigned char **out, size_t *n) {
    deflate_all(s, 1); mz_deflateEnd(&s->z);
    int err = s->err; if (err) free(s->out); else { *out = s->out; *n = s->n; }
    free(s); return err;
}
StateIO *st_open_load(const unsigned char *p, size_t n, const char *id) {
    char want[64] = { 0 }; snprintf(want, sizeof want, "%s", id);
    if (n < HDR || memcmp(p, MAGIC, 8) || memcmp(p + 8, want, 64)) return 0;
    StateIO *s = calloc(1, sizeof *s); if (!s) return 0;
    s->load = 1; s->in = p + HDR; s->left = n - HDR;
    if (mz_inflateInit(&s->z) != MZ_OK) s->err = -3;
    return s;
}
int st_close_load(StateIO *s) { int err = s->err; mz_inflateEnd(&s->z); free(s); return err; }
