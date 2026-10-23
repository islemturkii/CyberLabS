/* prog_019 - Elementary cellular automata explorer (WYEM7U)
 * Runs Wolfram's 1-D rules on a ring of cells, prints space-time diagrams,
 * measures density and entropy, finds cycles, classifies rules by their
 * long-run behaviour and uses rule 30 as a pseudo-random bit generator. */
#include <stdio.h>
#include <string.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define WIDTH 63
#define MAX_STEPS 256

typedef struct {
    unsigned char cells[WIDTH];
} Row;

static void row_single(Row *r) {
    memset(r->cells, 0, sizeof(r->cells));
    r->cells[WIDTH / 2] = 1;
}

static void row_pattern(Row *r, unsigned int seed) {
    for (int i = 0; i < WIDTH; i++) {
        seed = seed * 1103515245u + 12345u;
        r->cells[i] = (seed >> 16) & 1u;
    }
}

static void apply_rule(const Row *in, Row *out, int rule) {
    for (int i = 0; i < WIDTH; i++) {
        int l = in->cells[(i + WIDTH - 1) % WIDTH];
        int c = in->cells[i];
        int r = in->cells[(i + 1) % WIDTH];
        int idx = (l << 2) | (c << 1) | r;
        out->cells[i] = (unsigned char)((rule >> idx) & 1);
    }
}

static void print_row(const Row *r) {
    for (int i = 0; i < WIDTH; i++) putchar(r->cells[i] ? '#' : ' ');
    putchar('\n');
}

static int density(const Row *r) {
    int d = 0;
    for (int i = 0; i < WIDTH; i++) d += r->cells[i];
    return d;
}

static double block_entropy(const Row *r, int k) {
    int counts[16] = {0};
    for (int i = 0; i < WIDTH; i++) {
        int v = 0;
        for (int j = 0; j < k; j++) v = (v << 1) | r->cells[(i + j) % WIDTH];
        counts[v]++;
    }
    double h = 0.0;
    for (int v = 0; v < (1 << k); v++) {
        if (!counts[v]) continue;
        double p = (double)counts[v] / WIDTH;
        h -= p * log2(p);
    }
    return h / k;
}

static void diagram(int rule, int steps) {
    Row cur, nxt;
    row_single(&cur);
    printf("rule %d:\n", rule);
    for (int t = 0; t < steps; t++) {
        printf("  |");
        for (int i = 0; i < WIDTH; i++) putchar(cur.cells[i] ? '#' : ' ');
        printf("|\n");
        apply_rule(&cur, &nxt, rule);
        cur = nxt;
    }
}

static int rows_equal(const Row *a, const Row *b) {
    return memcmp(a->cells, b->cells, WIDTH) == 0;
}

/* returns cycle length reached from initial row (transient in *transient) */
static int find_cycle(int rule, const Row *start, int *transient) {
    static Row seen[MAX_STEPS];
    Row cur = *start;
    for (int t = 0; t < MAX_STEPS; t++) {
        for (int k = 0; k < t; k++) {
            if (rows_equal(&seen[k], &cur)) {
                *transient = k;
                return t - k;
            }
        }
        seen[t] = cur;
        Row nxt;
        apply_rule(&cur, &nxt, rule);
        cur = nxt;
    }
    *transient = -1;
    return 0;
}

static const char *classify(int rule) {
    Row start, cur, nxt;
    row_pattern(&start, 2024u + (unsigned)rule);
    cur = start;
    for (int t = 0; t < 120; t++) {
        apply_rule(&cur, &nxt, rule);
        cur = nxt;
    }
    int d = density(&cur);
    if (d == 0 || d == WIDTH) return "uniform";
    int transient;
    int cyc = find_cycle(rule, &cur, &transient);
    if (cyc > 0 && cyc <= 2) return "fixed/periodic";
    if (cyc > 0) return "long period";
    double h = block_entropy(&cur, 3);
    return h > 0.85 ? "chaotic" : "complex";
}

static unsigned int rule30_random(int bits) {
    Row cur, nxt;
    row_single(&cur);
    unsigned int value = 0;
    for (int i = 0; i < bits; i++) {
        value = (value << 1) | cur.cells[WIDTH / 2];
        apply_rule(&cur, &nxt, 30);
        cur = nxt;
    }
    return value;
}

static int count_ones_in_rule(int rule) {
    int c = 0;
    for (int i = 0; i < 8; i++) c += (rule >> i) & 1;
    return c;
}

static int mirror_rule(int rule) {
    int m = 0;
    for (int idx = 0; idx < 8; idx++) {
        int l = (idx >> 2) & 1, c = (idx >> 1) & 1, r = idx & 1;
        int midx = (r << 2) | (c << 1) | l;
        if ((rule >> idx) & 1) m |= 1 << midx;
    }
    return m;
}

/* damage spreading: flip one cell and track the Hamming distance */
static void damage_spreading(int rule, int steps) {
    Row a, b, na, nb;
    row_pattern(&a, 99u);
    b = a;
    b.cells[WIDTH / 2] ^= 1;
    printf("rule %3d damage:", rule);
    for (int t = 0; t < steps; t++) {
        int dist = 0;
        for (int i = 0; i < WIDTH; i++) dist += a.cells[i] != b.cells[i];
        if (t % 4 == 0) printf(" %d", dist);
        apply_rule(&a, &na, rule);
        apply_rule(&b, &nb, rule);
        a = na;
        b = nb;
    }
    printf("\n");
}

/* 3-colour totalistic automaton: next state from the neighbourhood sum 0..6 */
static void totalistic_demo(const int table[7], int steps) {
    unsigned char cur[WIDTH] = {0}, nxt[WIDTH];
    cur[WIDTH / 2] = 1;
    const char glyph[3] = {' ', '+', '#'};
    for (int t = 0; t < steps; t++) {
        printf("  |");
        for (int i = 0; i < WIDTH; i++) putchar(glyph[cur[i]]);
        printf("|\n");
        for (int i = 0; i < WIDTH; i++) {
            int sum = cur[(i + WIDTH - 1) % WIDTH] + cur[i] + cur[(i + 1) % WIDTH];
            nxt[i] = (unsigned char)table[sum];
        }
        memcpy(cur, nxt, WIDTH);
    }
}

static int complement_rule(int rule) {
    int c = 0;
    for (int idx = 0; idx < 8; idx++) {
        int out = (rule >> (7 - idx)) & 1;
        if (!out) c |= 1 << idx;
    }
    return c;
}

static int is_additive(int rule) {
    /* additive rules satisfy f(a xor b) = f(a) xor f(b) on every neighbourhood */
    for (int a = 0; a < 8; a++)
        for (int b = 0; b < 8; b++) {
            int fa = (rule >> a) & 1, fb = (rule >> b) & 1, fx = (rule >> (a ^ b)) & 1;
            if ((fa ^ fb) != fx) return 0;
        }
    return 1;
}

int main(void) {
    printf("Elementary cellular automata [%s]\n", NEPTUN);
    diagram(30, 16);
    diagram(90, 16);
    diagram(110, 12);

    int rules[] = {0, 4, 18, 30, 45, 54, 60, 90, 102, 110, 150, 184, 204, 250};
    int nr = (int)(sizeof(rules) / sizeof(rules[0]));
    printf("classification after 120 steps from a random row:\n");
    for (int i = 0; i < nr; i++) {
        printf("  rule %3d (lambda %d/8, mirror %3d): %s\n", rules[i],
               count_ones_in_rule(rules[i]), mirror_rule(rules[i]), classify(rules[i]));
    }

    Row start, cur, nxt;
    row_single(&start);
    for (int i = 0; i < 4; i++) {
        int rule = rules[i * 3 + 1];
        int transient;
        int cyc = find_cycle(rule, &start, &transient);
        printf("rule %d from single cell: cycle %d after transient %d\n", rule, cyc, transient);
    }

    cur = start;
    printf("rule 30 density over time:");
    for (int t = 0; t < 40; t++) {
        if (t % 5 == 0) printf(" %d", density(&cur));
        apply_rule(&cur, &nxt, 30);
        cur = nxt;
    }
    printf("\nrule 30 entropy (k=1..4):");
    for (int k = 1; k <= 4; k++) printf(" %.3f", block_entropy(&cur, k));
    printf("\n");

    unsigned int r1 = rule30_random(16);
    unsigned int r2 = rule30_random(24);
    printf("rule 30 random 16 bits: %u, 24 bits: %u\n", r1, r2);
    print_row(&cur);
    damage_spreading(30, 32);
    damage_spreading(90, 32);
    damage_spreading(4, 32);
    damage_spreading(110, 32);
    printf("additive rules among the sample:");
    for (int i = 0; i < nr; i++) if (is_additive(rules[i])) printf(" %d", rules[i]);
    printf("\n");
    printf("complements: 30->%d 110->%d 90->%d\n",
           complement_rule(30), complement_rule(110), complement_rule(90));
    const int table[7] = {0, 1, 2, 1, 0, 2, 1};
    printf("3-colour totalistic automaton:\n");
    totalistic_demo(table, 10);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
