/* prog_083 - Collatz (3n+1) sequence statistics (WYEM7U)
 * Total stopping times with a memo table for small values, record
 * holders (delay and peak records), the distribution of stopping times,
 * the "shortcut" map T(n) = (3n+1)/2 for odd n, glide (first drop below
 * the start), parity vectors, the inverse tree generated backwards from
 * 1, generalised 5n+1 maps that have non-trivial cycles, and a 128-bit
 * check against overflow for large starting values. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define LIMIT 1000000
static short memo[LIMIT];          /* total stopping time, 0 = unknown (except memo[1]) */

typedef unsigned __int128 u128;

static int steps_memo(uint64_t n) {
    uint64_t path[1000];
    int k = 0;
    uint64_t x = n;
    while (x != 1 && !(x < LIMIT && memo[x])) {
        path[k++] = x;
        x = (x & 1) ? 3 * x + 1 : x / 2;
    }
    int base = x == 1 ? 0 : memo[x];   /* steps from x to 1, already known */
    for (int i = k - 1; i >= 0; i--) {
        base++;                         /* path[i] is one step further from 1 */
        if (path[i] < LIMIT) memo[path[i]] = (short)base;
    }
    return base;                        /* after the loop base belongs to path[0] = n (or 0 if n == 1) */
}

static int steps_plain(uint64_t n, uint64_t *peak) {
    int s = 0;
    *peak = n;
    while (n != 1) {
        n = (n & 1) ? 3 * n + 1 : n / 2;
        if (n > *peak) *peak = n;
        s++;
    }
    return s;
}

/* number of steps until the value first falls below its start */
static int glide(uint64_t n) {
    uint64_t x = n;
    int s = 0;
    if (n <= 1) return 0;
    do {
        x = (x & 1) ? 3 * x + 1 : x / 2;
        s++;
    } while (x >= n);
    return s;
}

static void parity_vector(uint64_t n, int len, char *out) {
    for (int i = 0; i < len; i++) {
        out[i] = (char)('0' + (int)(n & 1));
        n = (n & 1) ? (3 * n + 1) / 2 : n / 2;   /* shortcut map */
    }
    out[len] = '\0';
}

static int steps_128(u128 n, u128 *peak) {
    int s = 0;
    *peak = n;
    while (n != 1) {
        n = (n & 1) ? 3 * n + 1 : n >> 1;
        if (n > *peak) *peak = n;
        s++;
    }
    return s;
}

static void print_u128(u128 v) {
    char buf[48];
    int k = 0;
    if (v == 0) buf[k++] = '0';
    while (v) {
        buf[k++] = (char)('0' + (int)(v % 10));
        v /= 10;
    }
    while (k) putchar(buf[--k]);
}

/* breadth-first inverse tree: predecessors of m are 2m and (m-1)/3 when that is odd and > 1 */
static void inverse_tree(int depth) {
    uint64_t level[4096], next[4096];
    int n = 1;
    level[0] = 1;
    printf("inverse tree from 1 (values reaching 1 in exactly d steps):\n");
    for (int d = 1; d <= depth; d++) {
        int m = 0;
        for (int i = 0; i < n; i++) {
            uint64_t v = level[i];
            if (m < 4096) next[m++] = 2 * v;
            if (v % 6 == 4 && v > 4 && m < 4096) next[m++] = (v - 1) / 3;
        }
        /* insertion sort for readable output */
        for (int i = 1; i < m; i++) {
            uint64_t t = next[i];
            int j = i - 1;
            while (j >= 0 && next[j] > t) {
                next[j + 1] = next[j];
                j--;
            }
            next[j + 1] = t;
        }
        if (d >= depth - 3) {
            printf("  d=%2d (%3d values):", d, m);
            for (int i = 0; i < m && i < 12; i++) printf(" %llu", (unsigned long long)next[i]);
            printf("%s\n", m > 12 ? " ..." : "");
        }
        memcpy(level, next, m * sizeof(uint64_t));
        n = m;
    }
}

/* the 5n+1 map: odd n -> 5n+1, even n -> n/2; some orbits cycle, others appear to diverge */
static void five_n_plus_one(void) {
    printf("5n+1 map orbits:\n");
    for (uint64_t start = 1; start <= 17; start += 2) {
        uint64_t seen[2000];
        int k = 0, cycle_start = -1;
        uint64_t x = start;
        while (k < 2000 && x < (1ULL << 50)) {
            for (int i = 0; i < k; i++)
                if (seen[i] == x) {
                    cycle_start = i;
                    break;
                }
            if (cycle_start >= 0) break;
            seen[k++] = x;
            x = (x & 1) ? 5 * x + 1 : x / 2;
        }
        if (cycle_start >= 0) {
            uint64_t smallest = seen[cycle_start];
            for (int i = cycle_start; i < k; i++)
                if (seen[i] < smallest) smallest = seen[i];
            printf("  start %2llu: enters a cycle of length %d whose minimum is %llu\n", (unsigned long long)start,
                   k - cycle_start, (unsigned long long)smallest);
        } else if (x >= (1ULL << 50)) {
            printf("  start %2llu: exceeds 2^50 after %d steps (appears to diverge)\n", (unsigned long long)start, k);
        } else {
            printf("  start %2llu: no repeat within %d steps\n", (unsigned long long)start, k);
        }
    }
}


/* numbers of the form 2^k - 1 climb for k odd steps before the first division chain */
static void mersenne_table(void) {
    printf("starts of the form 2^k - 1:\n  k   start        steps  peak                 peak/start\n");
    for (int k = 2; k <= 30; k += 4) {
        uint64_t n = (1ULL << k) - 1, peak;
        int st = steps_plain(n, &peak);
        int climbs = 0;
        uint64_t x = n;
        while (x & 1) {                 /* each odd step of the shortcut map multiplies by about 3/2 */
            x = (3 * x + 1) / 2;
            climbs++;
        }
        printf("  %2d  %-11llu  %5d  %-20llu %.1f  (%d consecutive odd steps)\n", k, (unsigned long long)n, st,
               (unsigned long long)peak, (double)peak / n, climbs);
    }
}


/* how many starts below the limit would overflow 32-bit arithmetic, and steps relative to log2(n) */
static void overflow_survey(uint64_t limit) {
    long over32 = 0;
    uint64_t first_over = 0;
    double ratio_sum = 0;
    double max_ratio = 0;
    uint64_t max_ratio_n = 0;
    for (uint64_t n = 2; n < limit; n++) {
        uint64_t peak;
        int st = steps_plain(n, &peak);
        if (peak > 0xFFFFFFFFULL) {
            over32++;
            if (!first_over) first_over = n;
        }
        double r = st / log2((double)n);
        ratio_sum += r;
        if (r > max_ratio) {
            max_ratio = r;
            max_ratio_n = n;
        }
    }
    printf("starts below %llu whose peak needs more than 32 bits: %ld (first: %llu)\n", (unsigned long long)limit,
           over32, (unsigned long long)first_over);
    printf("  steps / log2(n): mean %.3f, maximum %.3f at n = %llu\n", ratio_sum / (limit - 2), max_ratio,
           (unsigned long long)max_ratio_n);
}

int main(void) {
    printf("Collatz statistics [%s]\n", NEPTUN);
    uint64_t peak;
    int s27 = steps_plain(27, &peak);   /* call first: peak is written by the call */
    printf("27 takes %d steps, peak %llu\n", s27, (unsigned long long)peak);
    int best = 0;
    uint64_t best_n = 1, best_peak = 1, peak_holder = 1;
    long hist[400] = {0};
    long total = 0;
    printf("delay records below %d:", LIMIT);
    for (uint64_t n = 1; n < LIMIT; n++) {
        int s = steps_memo(n);
        total += s;
        if (s < 400) hist[s]++;
        if (s > best) {
            best = s;
            best_n = n;
            if (n > 1000) printf(" %llu(%d)", (unsigned long long)n, s);
        }
    }
    printf("\n  longest: %llu with %d steps; mean stopping time %.3f\n", (unsigned long long)best_n, best,
           (double)total / (LIMIT - 1));
    for (uint64_t n = 1; n < 100000; n++) {
        steps_plain(n, &peak);
        if (peak > best_peak) {
            best_peak = peak;
            peak_holder = n;
        }
    }
    printf("  highest peak below 100000: start %llu reaches %llu\n", (unsigned long long)peak_holder,
           (unsigned long long)best_peak);
    int check = 0;
    for (uint64_t n = 1; n < 2000; n++)
        if (steps_memo(n) != steps_plain(n, &peak)) check++;
    printf("  memoised and plain step counts disagree for %d of 1999 values\n", check);
    printf("stopping-time histogram (bins of 25 steps, below 10^6):\n");
    for (int b = 0; b < 16; b++) {
        long c = 0;
        for (int s = b * 25; s < (b + 1) * 25; s++) c += hist[s];
        printf("  %3d-%3d %7ld ", b * 25, b * 25 + 24, c);
        for (long k = 0; k < c / 4000; k++) putchar('#');
        printf("\n");
    }
    printf("glides:");
    uint64_t gl[] = {3, 7, 27, 703, 10087, 35655, 270271};
    for (int i = 0; i < 7; i++) printf(" %llu:%d", (unsigned long long)gl[i], glide(gl[i]));
    printf("\n");
    char pv[33];
    for (uint64_t n = 25; n <= 29; n++) {
        parity_vector(n, 16, pv);
        printf("parity vector of %llu (shortcut map, 16 steps): %s\n", (unsigned long long)n, pv);
    }
    u128 big = ((u128)1 << 64) + 3, pk;
    int s = steps_128(big, &pk);
    printf("2^64 + 3 needs %d steps, peak ", s);
    print_u128(pk);
    printf(" (does not fit in 64 bits: %s)\n", pk >> 64 ? "yes" : "no");
    mersenne_table();
    overflow_survey(200000);
    inverse_tree(18);
    five_n_plus_one();
    printf("done [%s]\n", NEPTUN);
    return 0;
}
