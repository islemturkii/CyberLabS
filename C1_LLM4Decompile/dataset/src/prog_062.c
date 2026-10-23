/* prog_062 - Gravitational N-body simulation (WYEM7U)
 * Planar N-body dynamics in units where G = 1. Integrators: explicit
 * Euler, leapfrog (kick-drift-kick, symplectic) and Yoshida 4th order.
 * Diagnostics: total energy, angular momentum, centre-of-mass drift.
 * Scenarios: a Kepler orbit (period check against 2 pi sqrt(a^3/M)),
 * the Chenciner-Montgomery figure-eight three-body choreography, a
 * Sun-Jupiter-asteroid system near the L4 point, and a close encounter
 * handled with Plummer softening. */
#include <stdio.h>
#include <math.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";
static const double PI = 3.14159265358979323846;

#define MAXN 8

typedef struct {
    int n;
    double m[MAXN];
    double x[MAXN], y[MAXN];
    double vx[MAXN], vy[MAXN];
    double ax[MAXN], ay[MAXN];
    double soft2;
} System;

static void accelerations(System *s) {
    for (int i = 0; i < s->n; i++) s->ax[i] = s->ay[i] = 0;
    for (int i = 0; i < s->n; i++) {
        for (int j = i + 1; j < s->n; j++) {
            double dx = s->x[j] - s->x[i], dy = s->y[j] - s->y[i];
            double r2 = dx * dx + dy * dy + s->soft2;
            double inv3 = 1.0 / (r2 * sqrt(r2));
            s->ax[i] += s->m[j] * dx * inv3;
            s->ay[i] += s->m[j] * dy * inv3;
            s->ax[j] -= s->m[i] * dx * inv3;
            s->ay[j] -= s->m[i] * dy * inv3;
        }
    }
}

static double energy(const System *s) {
    double k = 0, u = 0;
    for (int i = 0; i < s->n; i++) {
        k += 0.5 * s->m[i] * (s->vx[i] * s->vx[i] + s->vy[i] * s->vy[i]);
        for (int j = i + 1; j < s->n; j++) {
            double dx = s->x[j] - s->x[i], dy = s->y[j] - s->y[i];
            u -= s->m[i] * s->m[j] / sqrt(dx * dx + dy * dy + s->soft2);
        }
    }
    return k + u;
}

static double angular_momentum(const System *s) {
    double l = 0;
    for (int i = 0; i < s->n; i++) l += s->m[i] * (s->x[i] * s->vy[i] - s->y[i] * s->vx[i]);
    return l;
}

static void centre_of_mass(const System *s, double *cx, double *cy) {
    double mt = 0;
    *cx = *cy = 0;
    for (int i = 0; i < s->n; i++) {
        mt += s->m[i];
        *cx += s->m[i] * s->x[i];
        *cy += s->m[i] * s->y[i];
    }
    *cx /= mt;
    *cy /= mt;
}

static void step_euler(System *s, double h) {
    accelerations(s);
    for (int i = 0; i < s->n; i++) {
        s->x[i] += h * s->vx[i];
        s->y[i] += h * s->vy[i];
        s->vx[i] += h * s->ax[i];
        s->vy[i] += h * s->ay[i];
    }
}

/* kick-drift-kick; assumes accelerations are current on entry and leaves them current */
static void step_leapfrog(System *s, double h) {
    for (int i = 0; i < s->n; i++) {
        s->vx[i] += 0.5 * h * s->ax[i];
        s->vy[i] += 0.5 * h * s->ay[i];
        s->x[i] += h * s->vx[i];
        s->y[i] += h * s->vy[i];
    }
    accelerations(s);
    for (int i = 0; i < s->n; i++) {
        s->vx[i] += 0.5 * h * s->ax[i];
        s->vy[i] += 0.5 * h * s->ay[i];
    }
}

/* Yoshida's composition of three leapfrog steps gives 4th order accuracy */
static void step_yoshida(System *s, double h) {
    const double cbrt2 = cbrt(2.0);
    const double w1 = 1.0 / (2.0 - cbrt2);
    const double w0 = -cbrt2 / (2.0 - cbrt2);
    step_leapfrog(s, w1 * h);
    step_leapfrog(s, w0 * h);
    step_leapfrog(s, w1 * h);
}

typedef void (*Step)(System *, double);

static void add_body(System *s, double m, double x, double y, double vx, double vy) {
    int i = s->n++;
    s->m[i] = m;
    s->x[i] = x;
    s->y[i] = y;
    s->vx[i] = vx;
    s->vy[i] = vy;
}

static void kepler_setup(System *s, double ecc) {
    memset(s, 0, sizeof(*s));
    /* star of mass 1 and test planet of mass 1e-6 starting at perihelion, a = 1 */
    double rp = 1 - ecc;
    double vp = sqrt((1 + 1e-6) * (1 + ecc) / rp);
    add_body(s, 1.0, 0, 0, 0, 0);
    add_body(s, 1e-6, rp, 0, 0, vp);
    accelerations(s);
}

/* measures the orbital period from successive upward crossings of y = 0 by the planet */
static void kepler_test(const char *name, Step step, double h, double ecc) {
    System s;
    kepler_setup(&s, ecc);
    double e0 = energy(&s), l0 = angular_momentum(&s);
    double prev_y = s.y[1] - s.y[0];
    double t = 0, crossings[4];
    int nc = 0;
    double max_de = 0;
    while (nc < 4 && t < 40) {
        step(&s, h);
        t += h;
        double ry = s.y[1] - s.y[0];
        if (prev_y < 0 && ry >= 0) crossings[nc++] = t - h * ry / (ry - prev_y);
        prev_y = ry;
        double de = fabs((energy(&s) - e0) / e0);
        if (de > max_de) max_de = de;
    }
    double period = nc >= 2 ? (crossings[nc - 1] - crossings[0]) / (nc - 1) : 0;
    printf("  %-8s e=%.1f dt=%.4f  period %.6f (exact %.6f)  max |dE/E| %.2e  dL/L %.2e\n", name, ecc, h, period,
           2 * PI, max_de, fabs(angular_momentum(&s) - l0) / l0);
}

static void figure_eight(Step step, const char *name, double h) {
    System s;
    memset(&s, 0, sizeof(s));
    double x1 = 0.97000436, y1 = -0.24308753, vx3 = -0.93240737, vy3 = -0.86473146;
    add_body(&s, 1, x1, y1, -vx3 / 2, -vy3 / 2);
    add_body(&s, 1, -x1, -y1, -vx3 / 2, -vy3 / 2);
    add_body(&s, 1, 0, 0, vx3, vy3);
    accelerations(&s);
    double e0 = energy(&s);
    double period = 6.32591398;
    int steps = (int)(period / h + 0.5);
    h = period / steps;                      /* land exactly on one period */
    for (int i = 0; i < steps; i++) step(&s, h);
    double err = hypot(s.x[0] - x1, s.y[0] - y1);
    double cx, cy;
    centre_of_mass(&s, &cx, &cy);
    printf("  %-8s dt=%.4f  after one period body 1 is %.2e from its start; dE/E %.2e; COM (%.1e, %.1e)\n", name,
           h, err, fabs((energy(&s) - e0) / e0), cx, cy);
}

/* asteroid placed at the L4 point of a Sun-Jupiter pair should librate around it */
static void trojan(void) {
    System s;
    memset(&s, 0, sizeof(s));
    double mu = 0.001;                       /* Jupiter/Sun mass ratio, rounded */
    double ms = 1 - mu, mj = mu;
    /* circular binary of separation 1, angular speed 1, about the barycentre */
    add_body(&s, ms, -mj, 0, 0, -mj);
    add_body(&s, mj, ms, 0, 0, ms);
    double lx = 0.5 - mj, ly = sqrt(3.0) / 2;  /* L4 position */
    add_body(&s, 1e-12, lx + 0.01, ly, -ly, lx + 0.01);   /* co-rotating velocity */
    accelerations(&s);
    double h = 0.002, t = 0;
    double max_dev = 0;
    for (int i = 0; i < 31416 * 2; i++) {     /* about 20 orbits */
        step_yoshida(&s, h);
        t += h;
        /* rotate into the co-rotating frame (angle t) and measure distance from L4 */
        double c = cos(-t), sn = sin(-t);
        double ax = s.x[2] * c - s.y[2] * sn, ay = s.x[2] * sn + s.y[2] * c;
        double dev = hypot(ax - lx, ay - ly);
        if (dev > max_dev) max_dev = dev;
    }
    printf("Trojan asteroid near L4 over %.1f binary periods: max distance from L4 %.4f (stays bounded)\n",
           t / (2 * PI), max_dev);
}

static void close_encounter(double soft) {
    System s;
    memset(&s, 0, sizeof(s));
    s.soft2 = soft * soft;
    add_body(&s, 1, -1, 0.02, 0.5, 0);
    add_body(&s, 1, 1, -0.02, -0.5, 0);
    accelerations(&s);
    double e0 = energy(&s);
    double max_de = 0, min_r = 1e9;
    for (int i = 0; i < 4000; i++) {
        step_leapfrog(&s, 0.001);
        double r = hypot(s.x[1] - s.x[0], s.y[1] - s.y[0]);
        if (r < min_r) min_r = r;
        double de = fabs(energy(&s) - e0);
        if (de > max_de) max_de = de;
    }
    printf("  softening %.3f: closest approach %.5f, max |dE| %.3e, final speed %.4f\n", soft, min_r, max_de,
           hypot(s.vx[0], s.vy[0]));
}


/* same encounter with a step that shrinks as r^1.5 near pericentre (free-fall time scaling) */
static void adaptive_encounter(void) {
    System s;
    memset(&s, 0, sizeof(s));
    add_body(&s, 1, -1, 0.02, 0.5, 0);
    add_body(&s, 1, 1, -0.02, -0.5, 0);
    accelerations(&s);
    double e0 = energy(&s);
    double t = 0, max_de = 0, min_r = 1e9;
    long steps = 0;
    while (t < 4.0) {
        double r = hypot(s.x[1] - s.x[0], s.y[1] - s.y[0]);
        double h = 0.001 * fmin(1.0, pow(r / 0.2, 1.5));
        if (h < 1e-9) h = 1e-9;
        if (t + h > 4.0) h = 4.0 - t;
        step_leapfrog(&s, h);
        t += h;
        steps++;
        if (r < min_r) min_r = r;
        double de = fabs(energy(&s) - e0);
        if (de > max_de) max_de = de;
    }
    printf("  adaptive dt, no softening: %ld steps, closest approach %.5f, max |dE| %.3e, final speed %.4f\n",
           steps, min_r, max_de, hypot(s.vx[0], s.vy[0]));
}

int main(void) {
    printf("N-body gravity [%s]\n", NEPTUN);
    printf("Kepler two-body orbits (G = M = a = 1, exact period 2 pi)\n");
    kepler_test("euler", step_euler, 0.001, 0.0);
    kepler_test("leapfrog", step_leapfrog, 0.01, 0.0);
    kepler_test("yoshida", step_yoshida, 0.01, 0.0);
    kepler_test("euler", step_euler, 0.001, 0.5);
    kepler_test("leapfrog", step_leapfrog, 0.01, 0.5);
    kepler_test("yoshida", step_yoshida, 0.01, 0.5);
    printf("figure-eight three-body choreography\n");
    figure_eight(step_leapfrog, "leapfrog", 0.001);
    figure_eight(step_yoshida, "yoshida", 0.01);
    figure_eight(step_yoshida, "yoshida", 0.001);
    trojan();
    printf("head-on near miss between equal masses (leapfrog, dt = 0.001)\n");
    close_encounter(0.0);
    close_encounter(0.01);
    close_encounter(0.05);
    adaptive_encounter();
    printf("done [%s]\n", NEPTUN);
    return 0;
}
