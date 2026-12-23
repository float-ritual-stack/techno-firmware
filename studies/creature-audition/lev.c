/* lev GAIN < in.f32 > out.f32 : a gain, then CHITIN's own leveller and knee (chitin_render's last lines) */
#include <stdio.h>
#include <stdlib.h>
#include "p_chitin.h"
int main(int a, char **v) { float g0 = (float)atof(v[1]), x[2], la[2][CHITIN_LA] = {{0}}, lev = 0, at = 1 - p_fall(CHITIN_LA / (3.0f * P_SR)), re = p_fall(0.040f); unsigned w = 0; (void)a;
    while (fread(x, 4, 2, stdin) == 2) { float l = g0 * x[0], r = g0 * x[1], p = l < 0 ? -l : l, q = r < 0 ? -r : r, g, y[2];
        if (q > p) p = q; y[0] = la[0][w]; y[1] = la[1][w]; la[0][w] = l; la[1][w] = r; w = (w + 1) % CHITIN_LA;
        lev = p > lev ? lev + (p - lev) * at : lev * re; g = lev > CHITIN_LEV ? CHITIN_LEV / lev : 1; y[0] = chitin_knee(g * y[0]); y[1] = chitin_knee(g * y[1]); fwrite(y, 4, 2, stdout); }
    return 0; }
