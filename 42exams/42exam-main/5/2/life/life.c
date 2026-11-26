#include "life.h"

int main(int ac, char **av) {
    if (ac != 4) return 1;
    int w = atoi(av[1]), h = atoi(av[2]), it = atoi(av[3]), x = 0, y = 0, p = 0, r, c, d;
    char *g = calloc(w * h, 1), *n = calloc(w * h, 1), *t, ch;

    while (read(0, &ch, 1) == 1) {
        if (ch == 'x') p = !p;
        else if (ch == 'w' && y) y--;
        else if (ch == 's' && y + 1 < h) y++;
        else if (ch == 'a' && x) x--;
        else if (ch == 'd' && x + 1 < w) x++;
        if (p) g[y * w + x] = 1;
    }

    while (it--) {
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) {
                for (d = 0, r = -1; r < 2; r++)
                    for (c = -1; c < 2; c++)
                        if ((r || c) && y + r >= 0 && y + r < h && x + c >= 0 && x + c < w)
                            d += g[(y + r) * w + (x + c)];
                n[y * w + x] = g[y * w + x] ? d == 2 || d == 3 : d == 3;
            }
        for (t = g, g = n, n = t, r = 0; r < w * h; r++) n[r] = 0;
    }

    for (y = 0; y < h; y++, putchar('\n'))
        for (x = 0; x < w; x++) putchar(g[y * w + x] ? 'O' : ' ');
    free(g); free(n); return 0;
}
