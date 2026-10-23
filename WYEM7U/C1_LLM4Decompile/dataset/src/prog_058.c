/* prog_058 - Descriptive statistics and regression (WYEM7U)
 * A fixed data set of study hours, attendance and exam scores is analysed:
 * mean, median, mode, variance (Welford's online algorithm vs two-pass),
 * quartiles and IQR outliers, skewness and kurtosis, Pearson and Spearman
 * correlation, simple least-squares regression with R^2 and residuals,
 * multiple regression via normal equations solved by Gaussian
 * elimination, and a text histogram. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define N 24

static const double HOURS[N] = {2, 4, 5, 1, 7, 8, 3, 6, 9, 10, 4, 5, 6, 7, 3, 2, 8, 9, 11, 5, 6, 4, 7, 12};
static const double ATTEND[N] = {60, 75, 80, 40, 85, 90, 70, 88, 92, 95, 65, 78, 82, 86, 55, 50,
                                 91, 89, 97, 74, 79, 68, 84, 99};
static const double SCORE[N] = {52, 61, 66, 38, 74, 80, 57, 71, 83, 88, 60, 64, 70, 75, 55, 47,
                                81, 84, 91, 65, 69, 59, 76, 95};

static double mean(const double *x, int n) {
    double s = 0;
    for (int i = 0; i < n; i++) s += x[i];
    return s / n;
}

static double variance_two_pass(const double *x, int n) {
    double m = mean(x, n), s = 0;
    for (int i = 0; i < n; i++) s += (x[i] - m) * (x[i] - m);
    return s / (n - 1);
}

typedef struct {
    long n;
    double mean;
    double m2;
} Welford;

static void welford_add(Welford *w, double x) {
    w->n++;
    double delta = x - w->mean;
    w->mean += delta / w->n;
    w->m2 += delta * (x - w->mean);
}

static double welford_var(const Welford *w) { return w->n > 1 ? w->m2 / (w->n - 1) : 0; }

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

/* linear interpolation between closest ranks (type 7, as in R/numpy default) */
static double quantile(const double *sorted, int n, double q) {
    double pos = q * (n - 1);
    int lo = (int)floor(pos);
    int hi = lo + 1 < n ? lo + 1 : lo;
    return sorted[lo] + (pos - lo) * (sorted[hi] - sorted[lo]);
}

static double mode(const double *sorted, int n, int *freq) {
    double best = sorted[0];
    int best_run = 1, run = 1;
    for (int i = 1; i < n; i++) {
        run = sorted[i] == sorted[i - 1] ? run + 1 : 1;
        if (run > best_run) {
            best_run = run;
            best = sorted[i];
        }
    }
    *freq = best_run;
    return best;
}

static void moments(const double *x, int n, double *skew, double *kurt) {
    double m = mean(x, n), m2 = 0, m3 = 0, m4 = 0;
    for (int i = 0; i < n; i++) {
        double d = x[i] - m;
        m2 += d * d;
        m3 += d * d * d;
        m4 += d * d * d * d;
    }
    m2 /= n;
    m3 /= n;
    m4 /= n;
    *skew = m3 / pow(m2, 1.5);
    *kurt = m4 / (m2 * m2) - 3;
}

static double pearson(const double *x, const double *y, int n) {
    double mx = mean(x, n), my = mean(y, n), sxy = 0, sxx = 0, syy = 0;
    for (int i = 0; i < n; i++) {
        sxy += (x[i] - mx) * (y[i] - my);
        sxx += (x[i] - mx) * (x[i] - mx);
        syy += (y[i] - my) * (y[i] - my);
    }
    return sxy / sqrt(sxx * syy);
}

/* average ranks, ties share the mean of their positions */
static void ranks(const double *x, int n, double *r) {
    for (int i = 0; i < n; i++) {
        int less = 0, equal = 0;
        for (int j = 0; j < n; j++) {
            if (x[j] < x[i]) less++;
            else if (x[j] == x[i]) equal++;
        }
        r[i] = less + (equal + 1) / 2.0;
    }
}

static double spearman(const double *x, const double *y, int n) {
    double rx[N], ry[N];
    ranks(x, n, rx);
    ranks(y, n, ry);
    return pearson(rx, ry, n);
}

static void simple_regression(const double *x, const double *y, int n, double *slope, double *icept, double *r2) {
    double mx = mean(x, n), my = mean(y, n), sxy = 0, sxx = 0;
    for (int i = 0; i < n; i++) {
        sxy += (x[i] - mx) * (y[i] - my);
        sxx += (x[i] - mx) * (x[i] - mx);
    }
    *slope = sxy / sxx;
    *icept = my - *slope * mx;
    double ss_res = 0, ss_tot = 0;
    for (int i = 0; i < n; i++) {
        double e = y[i] - (*icept + *slope * x[i]);
        ss_res += e * e;
        ss_tot += (y[i] - my) * (y[i] - my);
    }
    *r2 = 1 - ss_res / ss_tot;
}

/* solves A b = c in place by Gaussian elimination with partial pivoting */
static int gauss_solve(double A[3][3], double *c, double *b, int k) {
    for (int col = 0; col < k; col++) {
        int piv = col;
        for (int r = col + 1; r < k; r++)
            if (fabs(A[r][col]) > fabs(A[piv][col])) piv = r;
        if (fabs(A[piv][col]) < 1e-12) return 0;
        for (int j = 0; j < k; j++) {
            double t = A[col][j];
            A[col][j] = A[piv][j];
            A[piv][j] = t;
        }
        double t = c[col];
        c[col] = c[piv];
        c[piv] = t;
        for (int r = col + 1; r < k; r++) {
            double f = A[r][col] / A[col][col];
            for (int j = col; j < k; j++) A[r][j] -= f * A[col][j];
            c[r] -= f * c[col];
        }
    }
    for (int r = k - 1; r >= 0; r--) {
        double s = c[r];
        for (int j = r + 1; j < k; j++) s -= A[r][j] * b[j];
        b[r] = s / A[r][r];
    }
    return 1;
}

static double multiple_regression(double *beta) {
    double A[3][3] = {{0}};
    double c[3] = {0};
    for (int i = 0; i < N; i++) {
        double row[3] = {1, HOURS[i], ATTEND[i]};
        for (int a = 0; a < 3; a++) {
            c[a] += row[a] * SCORE[i];
            for (int b = 0; b < 3; b++) A[a][b] += row[a] * row[b];
        }
    }
    if (!gauss_solve(A, c, beta, 3)) return -1;
    double my = mean(SCORE, N), ss_res = 0, ss_tot = 0;
    for (int i = 0; i < N; i++) {
        double pred = beta[0] + beta[1] * HOURS[i] + beta[2] * ATTEND[i];
        ss_res += (SCORE[i] - pred) * (SCORE[i] - pred);
        ss_tot += (SCORE[i] - my) * (SCORE[i] - my);
    }
    return 1 - ss_res / ss_tot;
}

static void histogram(const double *x, int n, double lo, double width, int bins) {
    int count[16] = {0};
    for (int i = 0; i < n; i++) {
        int b = (int)((x[i] - lo) / width);
        if (b < 0) b = 0;
        if (b >= bins) b = bins - 1;
        count[b]++;
    }
    for (int b = 0; b < bins; b++) {
        printf("  [%5.1f,%5.1f) %2d ", lo + b * width, lo + (b + 1) * width, count[b]);
        for (int k = 0; k < count[b]; k++) putchar('*');
        printf("\n");
    }
}

static void describe(const char *name, const double *x, int n) {
    double s[N];
    memcpy(s, x, n * sizeof(double));
    qsort(s, n, sizeof(double), cmp_double);
    int freq;
    double md = mode(s, n, &freq);
    double q1 = quantile(s, n, 0.25), q2 = quantile(s, n, 0.5), q3 = quantile(s, n, 0.75);
    double iqr = q3 - q1;
    Welford w = {0, 0, 0};
    for (int i = 0; i < n; i++) welford_add(&w, x[i]);
    double sk, ku;
    moments(x, n, &sk, &ku);
    char mode_text[32];
    if (freq > 1) snprintf(mode_text, sizeof(mode_text), "%.0f (x%d)", md, freq);
    else snprintf(mode_text, sizeof(mode_text), "none (all distinct)");
    printf("%s: n=%d mean=%.4f median=%.2f mode=%s min=%.0f max=%.0f\n", name, n, mean(x, n), q2, mode_text,
           s[0], s[n - 1]);
    printf("  variance two-pass %.6f, Welford %.6f, sd %.4f\n", variance_two_pass(x, n), welford_var(&w),
           sqrt(welford_var(&w)));
    printf("  Q1=%.2f Q3=%.2f IQR=%.2f fences [%.2f, %.2f] skew=%.4f excess kurtosis=%.4f\n", q1, q3, iqr,
           q1 - 1.5 * iqr, q3 + 1.5 * iqr, sk, ku);
    int outliers = 0;
    for (int i = 0; i < n; i++)
        if (x[i] < q1 - 1.5 * iqr || x[i] > q3 + 1.5 * iqr) {
            printf("  outlier: index %d value %.0f\n", i, x[i]);
            outliers++;
        }
    if (!outliers) printf("  no outliers\n");
}

int main(void) {
    printf("Statistics and regression [%s]\n", NEPTUN);
    describe("hours", HOURS, N);
    describe("attendance", ATTEND, N);
    describe("score", SCORE, N);
    printf("correlations: pearson(hours,score)=%.4f spearman=%.4f\n", pearson(HOURS, SCORE, N),
           spearman(HOURS, SCORE, N));
    printf("              pearson(attend,score)=%.4f spearman=%.4f\n", pearson(ATTEND, SCORE, N),
           spearman(ATTEND, SCORE, N));
    printf("              pearson(hours,attend)=%.4f\n", pearson(HOURS, ATTEND, N));
    double m, b, r2;
    simple_regression(HOURS, SCORE, N, &m, &b, &r2);
    printf("score = %.4f + %.4f * hours   R^2 = %.4f\n", b, m, r2);
    printf("  predictions: 0h -> %.1f, 6h -> %.1f, 15h -> %.1f (extrapolated)\n", b, b + 6 * m, b + 15 * m);
    double worst = 0;
    int wi = 0;
    for (int i = 0; i < N; i++) {
        double e = SCORE[i] - (b + m * HOURS[i]);
        if (fabs(e) > fabs(worst)) {
            worst = e;
            wi = i;
        }
    }
    printf("  largest residual %.3f at student %d (hours %.0f, score %.0f)\n", worst, wi, HOURS[wi], SCORE[wi]);
    double beta[3];
    double mr2 = multiple_regression(beta);
    printf("score = %.4f + %.4f * hours + %.4f * attendance   R^2 = %.4f\n", beta[0], beta[1], beta[2], mr2);
    printf("score histogram:\n");
    histogram(SCORE, N, 35, 10, 7);
    /* numerical stability: Welford keeps precision when values share a huge offset */
    double shifted[N];
    for (int i = 0; i < N; i++) shifted[i] = 1e9 + SCORE[i];
    Welford w = {0, 0, 0};
    double naive_s = 0, naive_s2 = 0;
    for (int i = 0; i < N; i++) {
        welford_add(&w, shifted[i]);
        naive_s += shifted[i];
        naive_s2 += shifted[i] * shifted[i];
    }
    double naive_var = (naive_s2 - naive_s * naive_s / N) / (N - 1);
    printf("variance of scores + 1e9: Welford %.6f, naive sum-of-squares %.6f, true %.6f\n", welford_var(&w),
           naive_var, variance_two_pass(SCORE, N));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
