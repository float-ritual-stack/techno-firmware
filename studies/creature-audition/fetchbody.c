/* FETCH's creature, one hit through its own hit_sample() at its default knobs, tuned to the place asked for */
#include "core.c"
void fetch_body(float *A, float *B, unsigned N, unsigned t, float hz, float amp, int stress, float gl, float gr)
{
    static Fetch f; static float d[2][F_DELAY]; static int up; FetchHit h; unsigned i; float m = stress ? .86f : .48f, lo, hi;
    if (!up) { fetch_init(&f, d[0], d[1]); up = 1; }
    lo = 300 * (1 - m) + 75 * m; hi = 300 * (1 - m) + 210 * m;
    while (hz > lo + hi) hz *= .5f;
    while (hz < lo) hz *= 2;
    f.smooth[F_CREATURE] = unit((hz - lo) / hi);
    h = (FetchHit){.env = 1, .accent = amp, .material = m, .pinch = 1, .voice = 3, .manual = 1};
    for (i = t; i < N; i++) { float y = hit_sample(&f, &h); A[i] += gl * y; B[i] += gr * y; if (h.env <= 0) break; }
}
