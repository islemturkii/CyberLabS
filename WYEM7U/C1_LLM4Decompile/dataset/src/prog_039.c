/* prog_039 - Course grade statistics (WYEM7U)
 * Weighted grade computation for a cohort, descriptive statistics
 * (mean, median, mode, standard deviation, quartiles), grade bands
 * with the course's point thresholds, z-scores, a histogram, ranking
 * with ties, Pearson correlation between components, and curve fitting. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static const char NEPTUN[] = "WYEM7U";

#define NS 24
#define NC 4

typedef struct {
    char id[8];
    double comp[NC];
    double total;
    int grade;
    int rank;
} Student;

static const char *COMPONENT[NC] = {"labs", "midterm", "project", "final"};
static const double WEIGHT[NC] = {0.25, 0.20, 0.25, 0.30};

static Student cohort[NS];

static unsigned int rng_state = 77u;

static double rnd01(void) {
    rng_state = rng_state * 1103515245u + 12345u;
    return (double)((rng_state >> 8) & 0xFFFF) / 65535.0;
}

static void generate(void) {
    for (int i = 0; i < NS; i++) {
        snprintf(cohort[i].id, sizeof(cohort[i].id), "S%03d", i + 1);
        double ability = 45.0 + 50.0 * rnd01();
        for (int c = 0; c < NC; c++) {
            double v = ability + (rnd01() - 0.5) * 30.0;
            if (v < 0) v = 0;
            if (v > 100) v = 100;
            cohort[i].comp[c] = floor(v * 10.0 + 0.5) / 10.0;
        }
    }
}

static double weighted_total(const Student *s) {
    double t = 0.0;
    for (int c = 0; c < NC; c++) t += WEIGHT[c] * s->comp[c];
    return t * 2.0;
}

/* thresholds out of 200: 120-141 -> 2, 142-161 -> 3, 162-179 -> 4, 180-200 -> 5 */
static int band(double points) {
    if (points >= 180.0) return 5;
    if (points >= 162.0) return 4;
    if (points >= 142.0) return 3;
    if (points >= 120.0) return 2;
    return 1;
}

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

static double mean_of(const double *v, int n) {
    double s = 0.0;
    for (int i = 0; i < n; i++) s += v[i];
    return s / n;
}

static double stddev_of(const double *v, int n) {
    double m = mean_of(v, n);
    double s = 0.0;
    for (int i = 0; i < n; i++) s += (v[i] - m) * (v[i] - m);
    return sqrt(s / (n - 1));
}

static double percentile(const double *sorted, int n, double p) {
    double pos = p * (n - 1);
    int lo = (int)pos;
    int hi = lo + 1 < n ? lo + 1 : lo;
    double frac = pos - lo;
    return sorted[lo] + frac * (sorted[hi] - sorted[lo]);
}

static double mode_bucket(const double *v, int n, double width) {
    int counts[64] = {0};
    for (int i = 0; i < n; i++) {
        int b = (int)(v[i] / width);
        if (b > 63) b = 63;
        counts[b]++;
    }
    int best = 0;
    for (int b = 1; b < 64; b++)
        if (counts[b] > counts[best]) best = b;
    return best * width + width / 2.0;
}

static double pearson(const double *x, const double *y, int n) {
    double mx = mean_of(x, n);
    double my = mean_of(y, n);
    double sxy = 0.0;
    double sxx = 0.0;
    double syy = 0.0;
    for (int i = 0; i < n; i++) {
        sxy += (x[i] - mx) * (y[i] - my);
        sxx += (x[i] - mx) * (x[i] - mx);
        syy += (y[i] - my) * (y[i] - my);
    }
    return sxy / sqrt(sxx * syy);
}

static void describe(const char *label, const double *v, int n) {
    double sorted[NS];
    memcpy(sorted, v, sizeof(double) * (size_t)n);
    qsort(sorted, (size_t)n, sizeof(double), cmp_double);
    printf("%-8s mean %6.2f sd %5.2f min %6.2f q1 %6.2f median %6.2f q3 %6.2f max %6.2f\n", label,
           mean_of(v, n), stddev_of(v, n), sorted[0], percentile(sorted, n, 0.25), percentile(sorted, n, 0.5),
           percentile(sorted, n, 0.75), sorted[n - 1]);
}

static void assign_ranks(void) {
    for (int i = 0; i < NS; i++) {
        int better = 0;
        for (int j = 0; j < NS; j++)
            if (cohort[j].total > cohort[i].total + 1e-9) better++;
        cohort[i].rank = better + 1;
    }
}

static void histogram(const double *v, int n) {
    int bins[10] = {0};
    for (int i = 0; i < n; i++) {
        int b = (int)(v[i] / 20.0);
        if (b > 9) b = 9;
        bins[b]++;
    }
    for (int b = 0; b < 10; b++) {
        printf("  %3d-%3d | ", b * 20, b * 20 + 19);
        for (int k = 0; k < bins[b]; k++) printf("##");
        printf(" %d\n", bins[b]);
    }
}

/* linear curve so that the cohort mean maps to target_mean, capped at 200 */
static void apply_curve(double *totals, int n, double target_mean, double *a, double *b) {
    double m = mean_of(totals, n);
    double sd = stddev_of(totals, n);
    *a = 1.0;
    *b = target_mean - m;
    if (sd > 0 && sd < 15.0) *a = 15.0 / sd;
    *b = target_mean - *a * m;
    for (int i = 0; i < n; i++) {
        totals[i] = *a * totals[i] + *b;
        if (totals[i] > 200.0) totals[i] = 200.0;
    }
}

static double next_threshold(int grade) {
    static const double cut[6] = {0.0, 120.0, 142.0, 162.0, 180.0, 1e9};
    return grade < 5 ? cut[grade] : 1e9;
}

/* students within `margin` points of the next band and the final-exam points they would need */
static void boundary_report(double margin) {
    printf("students within %.0f points of the next band:\n", margin);
    int any = 0;
    for (int i = 0; i < NS; i++) {
        Student *s = &cohort[i];
        if (s->grade >= 5) continue;
        double need = next_threshold(s->grade) - s->total;
        if (need > margin) continue;
        double final_pts_needed = need / (2.0 * WEIGHT[3]);
        printf("  %s total %6.2f grade %d needs %+5.2f (=%.1f more final-exam points%s)\n", s->id, s->total,
               s->grade, need, final_pts_needed, s->comp[3] + final_pts_needed > 100.0 ? ", impossible" : "");
        any = 1;
    }
    if (!any) printf("  none\n");
}

static void contribution(void) {
    double share[NC] = {0};
    double total = 0.0;
    for (int i = 0; i < NS; i++) {
        for (int c = 0; c < NC; c++) {
            double part = 2.0 * WEIGHT[c] * cohort[i].comp[c];
            share[c] += part;
            total += part;
        }
    }
    printf("contribution to total points:");
    for (int c = 0; c < NC; c++) printf(" %s %.1f%%", COMPONENT[c], 100.0 * share[c] / total);
    printf("\n");
}

int main(void) {
    printf("Course grade statistics [%s]\n", NEPTUN);
    generate();
    double totals[NS];
    double comp[NC][NS];
    for (int i = 0; i < NS; i++) {
        cohort[i].total = weighted_total(&cohort[i]);
        cohort[i].grade = band(cohort[i].total);
        totals[i] = cohort[i].total;
        for (int c = 0; c < NC; c++) comp[c][i] = cohort[i].comp[c];
    }
    assign_ranks();
    for (int c = 0; c < NC; c++) describe(COMPONENT[c], comp[c], NS);
    describe("total", totals, NS);
    printf("modal 10-point bucket of totals: %.0f\n", mode_bucket(totals, NS, 10.0));

    int grade_count[6] = {0};
    for (int i = 0; i < NS; i++) grade_count[cohort[i].grade]++;
    printf("grade distribution:");
    for (int g = 1; g <= 5; g++) printf(" %d:%d", g, grade_count[g]);
    printf("  pass rate %.1f%%\n", 100.0 * (NS - grade_count[1]) / NS);

    printf("correlations:\n");
    for (int a = 0; a < NC; a++)
        for (int b = a + 1; b < NC; b++)
            printf("  %-8s vs %-8s r = %+.3f\n", COMPONENT[a], COMPONENT[b], pearson(comp[a], comp[b], NS));

    printf("histogram of totals (out of 200):\n");
    histogram(totals, NS);

    double m = mean_of(totals, NS);
    double sd = stddev_of(totals, NS);
    printf("top five:\n");
    for (int r = 1; r <= 5; r++)
        for (int i = 0; i < NS; i++)
            if (cohort[i].rank == r)
                printf("  #%d %s total %6.2f z %+.2f grade %d\n", r, cohort[i].id, cohort[i].total,
                       (cohort[i].total - m) / sd, cohort[i].grade);

    boundary_report(6.0);
    contribution();

    double curved[NS];
    memcpy(curved, totals, sizeof(curved));
    double ca;
    double cb;
    apply_curve(curved, NS, 150.0, &ca, &cb);
    int curved_count[6] = {0};
    for (int i = 0; i < NS; i++) curved_count[band(curved[i])]++;
    printf("curve y = %.3f x %+.2f -> distribution:", ca, cb);
    for (int g = 1; g <= 5; g++) printf(" %d:%d", g, curved_count[g]);
    printf("\ndone [%s]\n", NEPTUN);
    return 0;
}
