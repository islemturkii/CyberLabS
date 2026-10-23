/* prog_060 - Monte Carlo experiments with confidence intervals (WYEM7U)
 * Estimates pi (dart throwing and Buffon's needle), volumes of the unit
 * n-ball against the Gamma-function formula, the birthday problem, the
 * Monty Hall game, the coupon collector, a dice-sum distribution with a
 * chi-square goodness-of-fit test, and variance reduction by antithetic
 * variates and importance sampling. Each estimate carries a 95% interval. */
#include <stdio.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";
static const double PI = 3.14159265358979323846;

/* PCG32 generator */
static unsigned long long pcg_state = 0x853c49e6748fea9bULL;
static const unsigned long long PCG_INC = 0xda3e39cb94b95bdbULL;

static unsigned int pcg32(void) {
    unsigned long long old = pcg_state;
    pcg_state = old * 6364136223846793005ULL + PCG_INC;
    unsigned int xorshifted = (unsigned int)(((old >> 18u) ^ old) >> 27u);
    unsigned int rot = (unsigned int)(old >> 59u);
    return (xorshifted >> rot) | (xorshifted << ((32 - rot) & 31));
}

static double rnd(void) { return pcg32() * (1.0 / 4294967296.0); }

static int roll(int sides) { return 1 + (int)(pcg32() % (unsigned)sides); }

typedef struct {
    double sum;
    double sum2;
    long n;
} Acc;

static void acc_add(Acc *a, double x) {
    a->sum += x;
    a->sum2 += x * x;
    a->n++;
}

static double acc_mean(const Acc *a) { return a->sum / a->n; }

static double acc_halfwidth(const Acc *a) {
    double m = acc_mean(a);
    double var = (a->sum2 / a->n - m * m) * a->n / (a->n - 1);
    return 1.96 * sqrt(var / a->n);
}

static int intervals_total = 0;
static int intervals_covered = 0;

static void report(const char *label, const Acc *a, double scale, double exact) {
    double m = acc_mean(a) * scale, h = acc_halfwidth(a) * scale;
    int inside = fabs(m - exact) <= h;
    intervals_total++;
    intervals_covered += inside;
    printf("  %-34s %.5f +- %.5f  exact %.5f  %s\n", label, m, h, exact, inside ? "covered" : "outside CI");
}

static void estimate_pi(long n) {
    Acc darts = {0, 0, 0};
    for (long i = 0; i < n; i++) {
        double x = rnd(), y = rnd();
        acc_add(&darts, x * x + y * y <= 1.0 ? 1.0 : 0.0);
    }
    report("pi by darts (x4)", &darts, 4.0, PI);
    /* Buffon: needle length l = 1, line spacing t = 1, P(cross) = 2/pi */
    long crosses = 0;
    for (long i = 0; i < n; i++) {
        double centre = rnd() * 0.5;           /* distance to nearest line */
        double angle = rnd() * PI / 2;
        if (centre <= 0.5 * sin(angle)) crosses++;
    }
    double p = (double)crosses / n;
    double se = sqrt(p * (1 - p) / n);
    double est = 2.0 / p;
    printf("  %-34s %.5f +- %.5f  exact %.5f\n", "pi by Buffon's needle", est, 1.96 * se * 2.0 / (p * p), PI);
}

static double ball_volume_exact(int d) { return pow(PI, d / 2.0) / tgamma(d / 2.0 + 1); }

static void ball_volumes(long n) {
    printf("volume of the unit d-ball (hit-or-miss in [-1,1]^d)\n");
    for (int d = 2; d <= 10; d += 2) {
        Acc a = {0, 0, 0};
        for (long i = 0; i < n; i++) {
            double r2 = 0;
            for (int k = 0; k < d; k++) {
                double x = 2 * rnd() - 1;
                r2 += x * x;
            }
            acc_add(&a, r2 <= 1 ? 1.0 : 0.0);
        }
        char label[40];
        snprintf(label, sizeof(label), "d=%d (hit rate %.4f)", d, acc_mean(&a));
        report(label, &a, pow(2.0, d), ball_volume_exact(d));
    }
}

static void birthday(int trials) {
    printf("birthday problem: P(shared birthday) among k people\n");
    int groups[] = {10, 23, 30, 50};
    for (int g = 0; g < 4; g++) {
        int k = groups[g];
        Acc a = {0, 0, 0};
        for (int t = 0; t < trials; t++) {
            unsigned char seen[365] = {0};
            int shared = 0;
            for (int i = 0; i < k && !shared; i++) {
                int d = (int)(pcg32() % 365u);
                if (seen[d]) shared = 1;
                seen[d] = 1;
            }
            acc_add(&a, shared);
        }
        double p_distinct = 1;
        for (int i = 0; i < k; i++) p_distinct *= (365.0 - i) / 365.0;
        char label[24];
        snprintf(label, sizeof(label), "k=%d", k);
        report(label, &a, 1.0, 1 - p_distinct);
    }
}

static void monty_hall(int trials) {
    Acc stay = {0, 0, 0}, swap = {0, 0, 0};
    for (int t = 0; t < trials; t++) {
        int car = roll(3) - 1;
        int pick = roll(3) - 1;
        int opened;
        do opened = roll(3) - 1; while (opened == car || opened == pick);
        int other = 3 - pick - opened;
        acc_add(&stay, pick == car);
        acc_add(&swap, other == car);
    }
    printf("Monty Hall\n");
    report("win rate if staying", &stay, 1.0, 1.0 / 3);
    report("win rate if switching", &swap, 1.0, 2.0 / 3);
}

static void coupon_collector(int n, int trials) {
    Acc a = {0, 0, 0};
    for (int t = 0; t < trials; t++) {
        unsigned char have[100] = {0};
        int got = 0, draws = 0;
        while (got < n) {
            int c = (int)(pcg32() % (unsigned)n);
            draws++;
            if (!have[c]) {
                have[c] = 1;
                got++;
            }
        }
        acc_add(&a, draws);
    }
    double harmonic = 0;
    for (int k = 1; k <= n; k++) harmonic += 1.0 / k;
    char label[40];
    snprintf(label, sizeof(label), "coupons n=%d, draws needed", n);
    report(label, &a, 1.0, n * harmonic);
}

static void dice_chi_square(int rolls) {
    long observed[19] = {0};
    for (int i = 0; i < rolls; i++) observed[roll(6) + roll(6) + roll(6)]++;
    double chi = 0;
    printf("three dice, %d rolls: sum  observed  expected\n", rolls);
    for (int s = 3; s <= 18; s++) {
        int ways = 0;
        for (int a = 1; a <= 6; a++)
            for (int b = 1; b <= 6; b++)
                for (int c = 1; c <= 6; c++)
                    if (a + b + c == s) ways++;
        double expected = rolls * ways / 216.0;
        chi += (observed[s] - expected) * (observed[s] - expected) / expected;
        if (s % 3 == 0) printf("    %2d  %8ld  %9.1f\n", s, observed[s], expected);
    }
    printf("  chi-square = %.2f with 15 degrees of freedom (5%% critical value 25.00): %s\n", chi,
           chi < 25.0 ? "consistent with fair dice" : "reject fairness");
}

/* E[e^U] for U ~ U(0,1) = e - 1; antithetic pairs U and 1-U reduce variance */
static void variance_reduction(long n) {
    Acc plain = {0, 0, 0}, anti = {0, 0, 0};
    for (long i = 0; i < n; i++) acc_add(&plain, exp(rnd()));
    for (long i = 0; i < n / 2; i++) {
        double u = rnd();
        acc_add(&anti, 0.5 * (exp(u) + exp(1 - u)));
    }
    printf("variance reduction for E[e^U] = e - 1\n");
    report("plain sampling", &plain, 1.0, exp(1.0) - 1);
    report("antithetic variates (same budget)", &anti, 1.0, exp(1.0) - 1);
    /* P(Z > 4) for standard normal: rare event, importance sample from N(4,1) */
    Acc naive = {0, 0, 0}, is = {0, 0, 0};
    for (long i = 0; i < n; i++) {
        double u1 = rnd(), u2 = rnd();
        if (u1 < 1e-300) u1 = 1e-300;
        double z = sqrt(-2 * log(u1)) * cos(2 * PI * u2);
        acc_add(&naive, z > 4 ? 1.0 : 0.0);
        double y = z + 4;                          /* sample from N(4,1) */
        double w = exp(-4 * y + 8);               /* density ratio phi(y)/phi(y-4) */
        acc_add(&is, y > 4 ? w : 0.0);
    }
    double exact = 0.5 * erfc(4 / sqrt(2.0));
    printf("  rare event P(Z > 4): naive %.3e, importance sampling %.6e +- %.1e, exact %.6e\n", acc_mean(&naive),
           acc_mean(&is), acc_halfwidth(&is), exact);
}


/* the number of U(0,1) draws needed for the running sum to exceed 1 has mean e */
static void estimate_e(long n) {
    Acc a = {0, 0, 0};
    long hist[8] = {0};
    for (long i = 0; i < n; i++) {
        double s = 0;
        int k = 0;
        while (s <= 1.0) {
            s += rnd();
            k++;
        }
        acc_add(&a, k);
        hist[k < 7 ? k : 7]++;
    }
    printf("draws until the sum of uniforms exceeds 1\n");
    report("mean number of draws", &a, 1.0, exp(1.0));
    /* P(N = k) = (k-1)/k! */
    double fact = 1;
    for (int k = 2; k <= 6; k++) {
        fact *= k;
        printf("    P(N=%d) simulated %.4f exact %.4f\n", k, (double)hist[k] / n, (k - 1) / fact);
    }
}

/* repeats a small experiment many times to measure how often the 95% interval covers the truth */
static void coverage_study(int repeats, int samples) {
    int covered = 0;
    for (int r = 0; r < repeats; r++) {
        Acc a = {0, 0, 0};
        for (int i = 0; i < samples; i++) {
            double x = rnd(), y = rnd();
            acc_add(&a, x * x + y * y <= 1.0 ? 1.0 : 0.0);
        }
        if (fabs(acc_mean(&a) - PI / 4) <= acc_halfwidth(&a)) covered++;
    }
    printf("coverage study: %d of %d darts intervals (n=%d) contain pi/4 = %.1f%% (nominal 95%%)\n", covered,
           repeats, samples, 100.0 * covered / repeats);
}

int main(void) {
    printf("Monte Carlo experiments [%s]\n", NEPTUN);
    printf("estimating pi with 400000 samples\n");
    estimate_pi(400000);
    ball_volumes(200000);
    birthday(20000);
    monty_hall(30000);
    printf("coupon collector\n");
    coupon_collector(10, 20000);
    coupon_collector(50, 5000);
    dice_chi_square(108000);
    variance_reduction(200000);
    estimate_e(200000);
    printf("intervals reported above: %d of %d cover the exact value\n", intervals_covered, intervals_total);
    coverage_study(400, 2000);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
