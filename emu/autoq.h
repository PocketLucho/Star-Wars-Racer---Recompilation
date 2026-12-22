/* Automatic quality for slow PCs (shared by the Windows and SDL frontends): in the first game with recompiled
 * code it measures 480 frames after 600 frames of warm-up; below 55 FPS it turns MSAA off and the internal
 * resolution down to 2x, measures again, then 1x. The state is saved (auto_quality: 1 measuring, 2 done). */
#pragma once
typedef struct { int frames; double t0; } AutoQ;
/* once per emulated frame. Returns 0 nothing, 1 *scale / *msaa changed (reconfigure the renderer),
   2 finished (save the settings). Call autoq_reset after a pause, a menu or a settings change. */
static inline int autoq_tick(AutoQ *a, int *state, double now, int *scale, int *msaa) {
    if (*state != 1) return 0;
    a->frames++;
    if (a->frames == 600) a->t0 = now;
    if (a->frames < 600 + 480) return 0;
    double fps = now > a->t0 ? 480.0 / (now - a->t0) : 60.0;
    a->frames = 480;                     /* next measurement after 120 frames */
    if (fps >= 55.0) { *state = 2; return 2; }
    if (*msaa > 1 || *scale > 2) { *msaa = 1; if (*scale > 2) *scale = 2; return 1; }
    if (*scale > 1) { *scale = 1; return 1; }
    *state = 2; return 2;
}
static inline void autoq_reset(AutoQ *a) { if (a->frames > 0) a->frames = a->frames >= 600 ? 480 : 0; }
