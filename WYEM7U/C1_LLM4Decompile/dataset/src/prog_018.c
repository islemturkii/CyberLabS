/* prog_018 - Conway's Game of Life on a toroidal grid (WYEM7U)
 * Simulates classic patterns (glider, blinker, pulsar, R-pentomino),
 * tracks population, bounding boxes, period detection via state hashing,
 * and compares toroidal with fixed-boundary neighbourhood rules. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define ROWS 24
#define COLS 32
#define HISTORY 64

typedef unsigned char Grid[ROWS][COLS];

static unsigned long long history[HISTORY];
static int history_len;

static void grid_clear(Grid g) {
    memset(g, 0, sizeof(Grid));
}

static void place(Grid g, int r0, int c0, const char *rows[], int n) {
    for (int r = 0; r < n; r++) {
        for (int c = 0; rows[r][c]; c++) {
            if (rows[r][c] == 'O') {
                g[(r0 + r) % ROWS][(c0 + c) % COLS] = 1;
            }
        }
    }
}

static int neighbours_torus(Grid g, int r, int c) {
    int count = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int rr = (r + dr + ROWS) % ROWS;
            int cc = (c + dc + COLS) % COLS;
            count += g[rr][cc];
        }
    }
    return count;
}

static int neighbours_fixed(Grid g, int r, int c) {
    int count = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int rr = r + dr;
            int cc = c + dc;
            if (rr < 0 || rr >= ROWS || cc < 0 || cc >= COLS) continue;
            count += g[rr][cc];
        }
    }
    return count;
}

static int step(Grid g, int torus) {
    Grid next;
    int births = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int n = torus ? neighbours_torus(g, r, c) : neighbours_fixed(g, r, c);
            if (g[r][c]) {
                next[r][c] = (n == 2 || n == 3);
            } else {
                next[r][c] = (n == 3);
                if (next[r][c]) births++;
            }
        }
    }
    memcpy(g, next, sizeof(Grid));
    return births;
}

static int population(Grid g) {
    int p = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) p += g[r][c];
    return p;
}

static unsigned long long grid_hash(Grid g) {
    unsigned long long h = 1469598103934665603ULL;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            h ^= (unsigned long long)(g[r][c] + r * 131 + c * 7);
            h *= 1099511628211ULL;
        }
    }
    return h;
}

static int bounding_box(Grid g, int *top, int *left, int *bottom, int *right) {
    *top = ROWS;
    *left = COLS;
    *bottom = -1;
    *right = -1;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (!g[r][c]) continue;
            if (r < *top) *top = r;
            if (r > *bottom) *bottom = r;
            if (c < *left) *left = c;
            if (c > *right) *right = c;
        }
    }
    return *bottom >= 0;
}

static void render(Grid g, int max_rows) {
    int top, left, bottom, right;
    if (!bounding_box(g, &top, &left, &bottom, &right)) {
        printf("  (empty)\n");
        return;
    }
    if (bottom - top + 1 > max_rows) bottom = top + max_rows - 1;
    for (int r = top; r <= bottom; r++) {
        printf("  ");
        for (int c = left; c <= right; c++) putchar(g[r][c] ? '#' : '.');
        printf("\n");
    }
}

/* returns detected period, or 0 if none within the step budget */
static int run_and_detect(Grid g, int steps, int torus, int verbose) {
    history_len = 0;
    for (int s = 0; s < steps; s++) {
        unsigned long long h = grid_hash(g);
        for (int k = 0; k < history_len; k++) {
            if (history[k] == h) return history_len - k;
        }
        if (history_len < HISTORY) history[history_len++] = h;
        else {
            memmove(history, history + 1, sizeof(unsigned long long) * (HISTORY - 1));
            history[HISTORY - 1] = h;
        }
        int b = step(g, torus);
        if (verbose && s % 10 == 0) printf("  gen %3d pop %3d births %3d\n", s + 1, population(g), b);
    }
    return 0;
}

static void experiment(const char *name, const char *rows[], int n, int steps, int torus) {
    Grid g;
    grid_clear(g);
    place(g, ROWS / 2 - n / 2, COLS / 2 - 3, rows, n);
    int start_pop = population(g);
    printf("== %s (%s) start population %d\n", name, torus ? "torus" : "fixed", start_pop);
    render(g, 8);
    int period = run_and_detect(g, steps, torus, 0);
    int top, left, bottom, right;
    bounding_box(g, &top, &left, &bottom, &right);
    printf("  after run: population %d, box %dx%d, period %d\n",
           population(g), right - left + 1, bottom - top + 1, period);
}

static int glider_displacement(int gens) {
    const char *glider[] = {".O.", "..O", "OOO"};
    Grid g;
    grid_clear(g);
    place(g, 2, 2, glider, 3);
    int t0, l0, b0, r0;
    bounding_box(g, &t0, &l0, &b0, &r0);
    for (int i = 0; i < gens; i++) step(g, 1);
    int t1, l1, b1, r1;
    bounding_box(g, &t1, &l1, &b1, &r1);
    return (t1 - t0) * 100 + (l1 - l0);
}

/* HighLife (B36/S23): like Life, but 6 neighbours also cause a birth */
static int step_highlife(Grid g) {
    Grid next;
    int births = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int n = neighbours_torus(g, r, c);
            if (g[r][c]) {
                next[r][c] = (n == 2 || n == 3);
            } else {
                next[r][c] = (n == 3 || n == 6);
                if (next[r][c]) births++;
            }
        }
    }
    memcpy(g, next, sizeof(Grid));
    return births;
}

static void random_soup(Grid g, unsigned int seed, int percent) {
    grid_clear(g);
    for (int r = ROWS / 4; r < 3 * ROWS / 4; r++) {
        for (int c = COLS / 4; c < 3 * COLS / 4; c++) {
            seed = seed * 1664525u + 1013904223u;
            g[r][c] = ((seed >> 24) % 100) < (unsigned)percent;
        }
    }
}

static void soup_experiments(void) {
    printf("random soups (16x12 region, 120 generations):\n");
    for (int k = 0; k < 6; k++) {
        Grid g, h;
        unsigned int seed = 7u + (unsigned)k * 97u;
        int pct = 25 + k * 5;
        random_soup(g, seed, pct);
        memcpy(h, g, sizeof(Grid));
        int start = population(g);
        int period = run_and_detect(g, 120, 1, 0);
        for (int t = 0; t < 120; t++) step_highlife(h);
        printf("  seed %3u fill %2d%%: start %3d -> life %3d (period %d), highlife %3d\n",
               seed, pct, start, population(g), period, population(h));
    }
}

static int is_still_life(Grid g) {
    Grid copy;
    memcpy(copy, g, sizeof(Grid));
    step(copy, 1);
    return memcmp(copy, g, sizeof(Grid)) == 0 && population(g) > 0;
}

int main(void) {
    printf("Game of Life [%s]\n", NEPTUN);
    const char *blinker[] = {"OOO"};
    const char *block[] = {"OO", "OO"};
    const char *glider[] = {".O.", "..O", "OOO"};
    const char *toad[] = {".OOO", "OOO."};
    const char *rpent[] = {".OO", "OO.", ".O."};
    const char *pulsar[] = {
        "..OOO...OOO..", ".............", "O....O.O....O", "O....O.O....O",
        "O....O.O....O", "..OOO...OOO..", ".............", "..OOO...OOO..",
        "O....O.O....O", "O....O.O....O", "O....O.O....O", ".............",
        "..OOO...OOO.."
    };
    experiment("blinker", blinker, 1, 20, 1);
    experiment("block", block, 2, 20, 1);
    experiment("toad", toad, 2, 20, 1);
    experiment("pulsar", pulsar, 13, 40, 1);
    experiment("glider", glider, 3, 200, 1);
    experiment("glider", glider, 3, 200, 0);

    printf("glider displacement after 4 gens (rows*100+cols): %d\n", glider_displacement(4));
    printf("glider displacement after 20 gens: %d\n", glider_displacement(20));

    Grid g;
    grid_clear(g);
    place(g, ROWS / 2, COLS / 2, rpent, 3);
    printf("== R-pentomino evolution (torus)\n");
    int period = run_and_detect(g, 60, 1, 1);
    printf("  population after run %d, period %d\n", population(g), period);
    render(g, 10);
    soup_experiments();
    Grid sl;
    grid_clear(sl);
    place(sl, 5, 5, block, 2);
    printf("block is still life: %d\n", is_still_life(sl));
    grid_clear(sl);
    place(sl, 5, 5, blinker, 1);
    printf("blinker is still life: %d\n", is_still_life(sl));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
