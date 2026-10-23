/* prog_059 - Random walks: simulation versus exact combinatorics (WYEM7U)
 * 1D simple walk statistics (return to origin, maximum, last visit),
 * gambler's ruin probabilities and expected duration compared with the
 * closed forms, the ballot/reflection principle counted exactly, 2D and
 * 3D lattice walks with mean squared displacement, cover times of cycles,
 * first passage times (Catalan numbers), and exhaustive enumeration of
 * self-avoiding walks on the square lattice with an estimate of the
 * connective constant. */
#include <stdio.h>
#include <math.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

/* xoshiro128** generator: small, fast and deterministic */
static unsigned int st[4] = {0x9E3779B9u, 0x243F6A88u, 0xB7E15162u, 0x12345678u};

static unsigned int rotl(unsigned int x, int k) { return (x << k) | (x >> (32 - k)); }

static unsigned int next_u32(void) {
    unsigned int result = rotl(st[1] * 5, 7) * 9;
    unsigned int t = st[1] << 9;
    st[2] ^= st[0];
    st[3] ^= st[1];
    st[1] ^= st[2];
    st[0] ^= st[3];
    st[2] ^= t;
    st[3] = rotl(st[3], 11);
    return result;
}

static double uniform(void) { return (next_u32() >> 8) * (1.0 / 16777216.0); }

static int coin(void) { return (next_u32() >> 31) ? 1 : -1; }

static double binomial(int n, int k) {
    if (k < 0 || k > n) return 0;
    double r = 1;
    for (int i = 1; i <= k; i++) r = r * (n - k + i) / i;
    return r;
}

static void one_dimensional(int steps, int trials) {
    long returned = 0;
    double max_sum = 0, final_sq = 0;
    long last_zero_hist[4] = {0};
    for (int t = 0; t < trials; t++) {
        int x = 0, mx = 0, last_zero = 0, hit = 0;
        for (int s = 1; s <= steps; s++) {
            x += coin();
            if (x > mx) mx = x;
            if (x == 0) {
                hit = 1;
                last_zero = s;
            }
        }
        returned += hit;
        max_sum += mx;
        final_sq += (double)x * x;
        last_zero_hist[last_zero * 4 / (steps + 1)]++;
    }
    /* P(no return in 2n steps) = C(2n, n) / 4^n */
    double p_no_return = exp(lgamma(steps + 1.0) - 2 * lgamma(steps / 2 + 1.0) - steps * log(2.0));
    printf("1D walk, %d steps, %d trials\n", steps, trials);
    printf("  returned to 0: %.4f (exact %.4f)\n", (double)returned / trials, 1 - p_no_return);
    printf("  E[max] %.3f (asymptotic sqrt(2n/pi) = %.3f), E[x^2] %.2f (exact %d)\n", max_sum / trials,
           sqrt(2.0 * steps / 3.14159265358979), final_sq / trials, steps);
    printf("  last visit to 0 by quarter of the walk (arcsine law favours the ends):");
    for (int q = 0; q < 4; q++) printf(" %.3f", (double)last_zero_hist[q] / trials);
    double arcsine[4];
    for (int q = 0; q < 4; q++)
        arcsine[q] = 2 / 3.14159265358979 * (asin(sqrt((q + 1) / 4.0)) - asin(sqrt(q / 4.0)));
    printf("\n  arcsine law prediction:                                       ");
    for (int q = 0; q < 4; q++) printf(" %.3f", arcsine[q]);
    printf("\n");
}

static void gamblers_ruin(int start, int target, double p, int trials) {
    long wins = 0;
    double total_steps = 0;
    for (int t = 0; t < trials; t++) {
        int x = start;
        long steps = 0;
        while (x > 0 && x < target) {
            x += uniform() < p ? 1 : -1;
            steps++;
        }
        if (x == target) wins++;
        total_steps += steps;
    }
    double exact_win, exact_dur;
    if (fabs(p - 0.5) < 1e-12) {
        exact_win = (double)start / target;
        exact_dur = (double)start * (target - start);
    } else {
        double r = (1 - p) / p;
        exact_win = (1 - pow(r, start)) / (1 - pow(r, target));
        exact_dur = start / (1 - 2 * p) - target / (1 - 2 * p) * exact_win;
    }
    printf("  start %2d target %2d p=%.2f: win %.4f (exact %.4f)  duration %.2f (exact %.2f)\n", start, target, p,
           (double)wins / trials, exact_win, total_steps / trials, exact_dur);
}

/* number of +-1 paths of length a+b with a ups that stay strictly positive after step 0 */
static double ballot_count_brute(int a, int b) {
    int n = a + b;
    double count = 0;
    for (long mask = 0; mask < (1L << n); mask++) {
        if (__builtin_popcountl(mask) != a) continue;
        int x = 0, ok = 1;
        for (int i = 0; i < n && ok; i++) {
            x += (mask >> i) & 1 ? 1 : -1;
            if (x <= 0) ok = 0;
        }
        if (ok) count++;
    }
    return count;
}

static void ballot(void) {
    printf("ballot theorem: paths always ahead = (a-b)/(a+b) * C(a+b, a)\n");
    int cases[][2] = {{3, 1}, {5, 3}, {7, 4}, {10, 6}, {12, 8}};
    for (int i = 0; i < 5; i++) {
        int a = cases[i][0], b = cases[i][1];
        double formula = (double)(a - b) / (a + b) * binomial(a + b, a);
        printf("  a=%2d b=%2d  brute force %8.0f  formula %8.0f\n", a, b, ballot_count_brute(a, b), formula);
    }
}

static void lattice(int dim, int steps, int trials) {
    double msd[5] = {0};
    int checkpoints[5] = {10, 50, 100, 500, 1000};
    long origin_returns = 0;
    for (int t = 0; t < trials; t++) {
        int pos[3] = {0, 0, 0};
        int c = 0, back = 0;
        for (int s = 1; s <= steps; s++) {
            int axis = (int)(next_u32() % (unsigned)dim);
            pos[axis] += coin();
            if (pos[0] == 0 && pos[1] == 0 && pos[2] == 0) back = 1;
            if (c < 5 && s == checkpoints[c]) {
                msd[c] += (double)pos[0] * pos[0] + (double)pos[1] * pos[1] + (double)pos[2] * pos[2];
                c++;
            }
        }
        origin_returns += back;
    }
    printf("%dD lattice walk (%d trials): mean squared displacement", dim, trials);
    for (int c = 0; c < 5; c++) printf("  n=%d: %.1f", checkpoints[c], msd[c] / trials);
    printf("\n  fraction returning to origin within %d steps: %.3f%s\n", steps, (double)origin_returns / trials,
           dim == 3 ? " (Polya: 0.3405 eventually)" : " (Polya: 1 eventually, slowly)");
}

/* self-avoiding walks counted by depth-first search */
#define SAW_SIZE 40
static unsigned char visited[SAW_SIZE][SAW_SIZE];
static long saw_count[16];
static double saw_r2[16];

static void saw_dfs(int x, int y, int len, int max_len) {
    saw_count[len]++;
    int dx = x - SAW_SIZE / 2, dy = y - SAW_SIZE / 2;
    saw_r2[len] += dx * dx + dy * dy;
    if (len == max_len) return;
    static const int mv[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int k = 0; k < 4; k++) {
        int nx = x + mv[k][0], ny = y + mv[k][1];
        if (visited[nx][ny]) continue;
        visited[nx][ny] = 1;
        saw_dfs(nx, ny, len + 1, max_len);
        visited[nx][ny] = 0;
    }
}

static void self_avoiding(int max_len) {
    memset(visited, 0, sizeof(visited));
    memset(saw_count, 0, sizeof(saw_count));
    memset(saw_r2, 0, sizeof(saw_r2));
    visited[SAW_SIZE / 2][SAW_SIZE / 2] = 1;
    saw_dfs(SAW_SIZE / 2, SAW_SIZE / 2, 0, max_len);
    printf("self-avoiding walks on Z^2:\n  n   c_n        c_n/c_(n-1)  <R^2>    <R^2>/n^1.5\n");
    for (int n = 1; n <= max_len; n++)
        printf("  %2d %10ld   %.4f     %7.3f  %.4f\n", n, saw_count[n], (double)saw_count[n] / saw_count[n - 1],
               saw_r2[n] / saw_count[n], saw_r2[n] / saw_count[n] / pow(n, 1.5));
    printf("  connective constant estimate c_n^(1/n) at n=%d: %.4f (known 2.6382)\n", max_len,
           pow((double)saw_count[max_len], 1.0 / max_len));
}


/* expected cover time of the cycle C_n is n(n-1)/2 */
static void cycle_cover(int n, int trials) {
    double total = 0;
    long longest = 0;
    unsigned char seen[64];
    for (int t = 0; t < trials; t++) {
        memset(seen, 0, sizeof(seen));
        int pos = 0, covered = 1;
        long steps = 0;
        seen[0] = 1;
        while (covered < n) {
            pos = (pos + (coin() > 0 ? 1 : n - 1)) % n;
            steps++;
            if (!seen[pos]) {
                seen[pos] = 1;
                covered++;
            }
        }
        total += steps;
        if (steps > longest) longest = steps;
    }
    printf("  cycle C_%-2d cover time %.2f (exact %d), longest run %ld\n", n, total / trials, n * (n - 1) / 2,
           longest);
}

/* first passage to +1: P(T = 2k-1) = Catalan(k-1) / 2^(2k-1) */
static void first_passage(int trials) {
    long hist[8] = {0};
    long never = 0;
    for (int t = 0; t < trials; t++) {
        int x = 0, s = 0;
        while (x < 1 && s < 13) {
            x += coin();
            s++;
        }
        if (x == 1) hist[(s + 1) / 2]++;
        else never++;
    }
    printf("first passage time to +1 (%d trials)\n", trials);
    double cumulative = 0;
    for (int k = 1; k <= 7; k++) {
        double catalan = binomial(2 * (k - 1), k - 1) / k;
        double exact = catalan / pow(2.0, 2 * k - 1);
        cumulative += exact;
        printf("  T=%2d  simulated %.4f  exact %.4f\n", 2 * k - 1, (double)hist[k] / trials, exact);
    }
    printf("  not reached within 13 steps: %.4f (exact %.4f); E[T] is infinite\n", (double)never / trials,
           1 - cumulative);
}

int main(void) {
    printf("Random walks [%s]\n", NEPTUN);
    one_dimensional(100, 20000);
    printf("gambler's ruin\n");
    gamblers_ruin(5, 10, 0.5, 20000);
    gamblers_ruin(3, 12, 0.5, 20000);
    gamblers_ruin(5, 10, 0.45, 20000);
    gamblers_ruin(10, 20, 0.48, 20000);
    ballot();
    lattice(2, 1000, 2000);
    lattice(3, 1000, 2000);
    printf("cover times\n");
    cycle_cover(8, 5000);
    cycle_cover(20, 2000);
    cycle_cover(40, 500);
    first_passage(40000);
    self_avoiding(13);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
