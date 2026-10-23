/* prog_061 - Projectile motion with and without air drag (WYEM7U)
 * Analytic vacuum trajectories (range, apex, flight time), numerical
 * integration with explicit Euler, semi-implicit Euler and classical RK4
 * (errors against the analytic solution), quadratic drag for a baseball,
 * the optimal launch angle under drag found by golden-section search,
 * a shooting method that hits a target by bisecting on the angle, and
 * the effect of launch height. Units: metres, seconds, kilograms. */
#include <stdio.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";
static const double G = 9.80665;
static const double DEG = 3.14159265358979323846 / 180.0;

typedef struct {
    double x, y, vx, vy;
} State;

typedef struct {
    double mass;
    double drag_k;      /* F = -k |v| v */
} Body;

static void deriv(const Body *b, const State *s, State *d) {
    double v = sqrt(s->vx * s->vx + s->vy * s->vy);
    double f = b->drag_k / b->mass * v;
    d->x = s->vx;
    d->y = s->vy;
    d->vx = -f * s->vx;
    d->vy = -G - f * s->vy;
}

static State add_scaled(State a, State d, double h) {
    State r = {a.x + h * d.x, a.y + h * d.y, a.vx + h * d.vx, a.vy + h * d.vy};
    return r;
}

static State step_euler(const Body *b, State s, double h) {
    State d;
    deriv(b, &s, &d);
    return add_scaled(s, d, h);
}

static State step_semi_implicit(const Body *b, State s, double h) {
    State d;
    deriv(b, &s, &d);
    s.vx += h * d.vx;
    s.vy += h * d.vy;
    s.x += h * s.vx;
    s.y += h * s.vy;
    return s;
}

static State step_rk4(const Body *b, State s, double h) {
    State k1, k2, k3, k4;
    deriv(b, &s, &k1);
    State t = add_scaled(s, k1, h / 2);
    deriv(b, &t, &k2);
    t = add_scaled(s, k2, h / 2);
    deriv(b, &t, &k3);
    t = add_scaled(s, k3, h);
    deriv(b, &t, &k4);
    State r;
    r.x = s.x + h / 6 * (k1.x + 2 * k2.x + 2 * k3.x + k4.x);
    r.y = s.y + h / 6 * (k1.y + 2 * k2.y + 2 * k3.y + k4.y);
    r.vx = s.vx + h / 6 * (k1.vx + 2 * k2.vx + 2 * k3.vx + k4.vx);
    r.vy = s.vy + h / 6 * (k1.vy + 2 * k2.vy + 2 * k3.vy + k4.vy);
    return r;
}

typedef State (*Stepper)(const Body *, State, double);

typedef struct {
    double range;
    double apex;
    double time;
    double impact_speed;
    double impact_angle;
} Flight;

/* integrates until the projectile comes back to y = 0, interpolating the landing point */
static Flight fly(const Body *b, Stepper step, double speed, double angle_deg, double height, double h) {
    State s = {0, height, speed * cos(angle_deg * DEG), speed * sin(angle_deg * DEG)};
    Flight f = {0, height, 0, 0, 0};
    double t = 0;
    for (int i = 0; i < 2000000; i++) {
        State n = step(b, s, h);
        if (n.y > f.apex) f.apex = n.y;
        if (n.y < 0 && i > 0) {
            double frac = s.y / (s.y - n.y);
            f.range = s.x + frac * (n.x - s.x);
            f.time = t + frac * h;
            double vx = s.vx + frac * (n.vx - s.vx), vy = s.vy + frac * (n.vy - s.vy);
            f.impact_speed = sqrt(vx * vx + vy * vy);
            f.impact_angle = atan2(-vy, vx) / DEG;
            return f;
        }
        s = n;
        t += h;
    }
    return f;
}

static Flight vacuum_exact(double speed, double angle_deg, double height) {
    double vx = speed * cos(angle_deg * DEG), vy = speed * sin(angle_deg * DEG);
    Flight f;
    f.time = (vy + sqrt(vy * vy + 2 * G * height)) / G;
    f.range = vx * f.time;
    f.apex = height + vy * vy / (2 * G);
    double vy_end = vy - G * f.time;
    f.impact_speed = sqrt(vx * vx + vy_end * vy_end);
    f.impact_angle = atan2(-vy_end, vx) / DEG;
    return f;
}

static void compare_integrators(void) {
    Body vac = {1.0, 0.0};
    Flight exact = vacuum_exact(30, 40, 0);
    printf("vacuum, v=30 m/s at 40 deg: exact range %.6f m, apex %.6f m, time %.6f s\n", exact.range, exact.apex,
           exact.time);
    printf("  %-14s %8s %14s %14s\n", "method", "dt", "range error", "time error");
    struct {
        const char *name;
        Stepper s;
    } methods[] = {{"euler", step_euler}, {"semi-implicit", step_semi_implicit}, {"rk4", step_rk4}};
    for (int m = 0; m < 3; m++) {
        for (double h = 0.1; h > 0.0009; h /= 10) {
            Flight f = fly(&vac, methods[m].s, 30, 40, 0, h);
            printf("  %-14s %8.3f %14.3e %14.3e\n", methods[m].name, h, fabs(f.range - exact.range),
                   fabs(f.time - exact.time));
        }
    }
}

static const Body *opt_body;
static double opt_speed;

static double range_at(double angle) { return fly(opt_body, step_rk4, opt_speed, angle, 0, 0.001).range; }

static double golden_max(double (*f)(double), double a, double b, double tol, int *evals) {
    const double phi = (sqrt(5.0) - 1) / 2;
    double c = b - phi * (b - a), d = a + phi * (b - a);
    double fc = f(c), fd = f(d);
    *evals = 2;
    while (b - a > tol) {
        if (fc > fd) {
            b = d;
            d = c;
            fd = fc;
            c = b - phi * (b - a);
            fc = f(c);
        } else {
            a = c;
            c = d;
            fc = fd;
            d = a + phi * (b - a);
            fd = f(d);
        }
        (*evals)++;
    }
    return (a + b) / 2;
}

/* lowest angle that lands at distance target (bisection on the rising part of range(angle)) */
static double shoot(const Body *b, double speed, double target, double lo, double hi) {
    opt_body = b;
    opt_speed = speed;
    if (range_at(hi) < target) return -1;
    for (int i = 0; i < 60; i++) {
        double mid = 0.5 * (lo + hi);
        if (range_at(mid) < target) lo = mid;
        else hi = mid;
    }
    return 0.5 * (lo + hi);
}


/* drop from rest: speed approaches the terminal value sqrt(m g / k); exact v(t) = vt tanh(g t / vt) */
static void terminal_velocity(const Body *b) {
    double vt = sqrt(b->mass * G / b->drag_k);
    State s = {0, 1000, 0, 0};
    double h = 0.01, t = 0;
    printf("free fall with drag: terminal velocity %.3f m/s\n", vt);
    printf("  t(s)   rk4 speed   exact speed   fraction of terminal\n");
    for (int i = 1; i <= 1200; i++) {
        s = step_rk4(b, s, h);
        t += h;
        if (i % 200 == 0) {
            double exact = vt * tanh(G * t / vt);
            printf("  %4.1f  %10.5f  %12.5f   %6.2f%%\n", t, -s.vy, exact, 100 * -s.vy / vt);
        }
    }
}

/* mechanical energy per unit mass is conserved in vacuum; check the symplectic-like integrator */
static void energy_drift(void) {
    Body vac = {1, 0};
    State s = {0, 0, 30 * cos(40 * DEG), 30 * sin(40 * DEG)};
    double e0 = 0.5 * (s.vx * s.vx + s.vy * s.vy) + G * s.y;
    double worst = 0;
    for (int i = 0; i < 390; i++) {
        s = step_semi_implicit(&vac, s, 0.01);
        double e = 0.5 * (s.vx * s.vx + s.vy * s.vy) + G * s.y;
        if (fabs(e - e0) > worst) worst = fabs(e - e0);
    }
    printf("semi-implicit Euler energy error stays bounded: max |dE| = %.4f J/kg of %.1f J/kg\n", worst, e0);
}

int main(void) {
    printf("Projectile motion [%s]\n", NEPTUN);
    compare_integrators();

    /* baseball: m = 0.145 kg, Cd = 0.35, A = 0.00426 m^2, rho = 1.2 kg/m^3 */
    double k = 0.5 * 1.2 * 0.35 * 0.00426;
    Body ball = {0.145, k};
    Body vac = {0.145, 0};
    printf("baseball at 45 m/s, drag constant k = %.6f kg/m\n", k);
    printf("  angle  vacuum range  drag range  apex(drag)  time(drag)  impact speed  impact angle\n");
    for (int a = 15; a <= 75; a += 10) {
        Flight v = fly(&vac, step_rk4, 45, a, 0, 0.001);
        Flight d = fly(&ball, step_rk4, 45, a, 0, 0.001);
        printf("  %5d  %12.2f  %10.2f  %10.2f  %10.3f  %12.2f  %12.2f\n", a, v.range, d.range, d.apex, d.time,
               d.impact_speed, d.impact_angle);
    }
    opt_body = &ball;
    opt_speed = 45;
    int evals;
    double best = golden_max(range_at, 20, 60, 1e-4, &evals);
    printf("optimal angle with drag: %.3f deg (range %.2f m, %d evaluations); vacuum optimum is 45 deg\n", best,
           range_at(best), evals);
    opt_speed = 20;
    best = golden_max(range_at, 20, 60, 1e-4, &evals);
    printf("at 20 m/s drag matters less: optimum %.3f deg\n", best);

    double targets[] = {60, 100, 130, 200};
    for (int i = 0; i < 4; i++) {
        double ang = shoot(&ball, 45, targets[i], 1, 40);
        if (ang < 0) printf("target %.0f m: out of reach on the low trajectory\n", targets[i]);
        else printf("target %.0f m: launch at %.4f deg (check: lands at %.4f m)\n", targets[i], ang, range_at(ang));
    }
    printf("launch height effect (vacuum, 20 m/s): best angle for h = 0, 10, 50 m\n");
    Body v2 = {1, 0};
    double heights[] = {0, 10, 50};
    for (int i = 0; i < 3; i++) {
        double h = heights[i];
        double best_a = 0, best_r = 0;
        for (double a = 1; a <= 60; a += 0.01) {
            double r = vacuum_exact(20, a, h).range;
            if (r > best_r) {
                best_r = r;
                best_a = a;
            }
        }
        double theory = atan(20 / sqrt(400 + 2 * G * h)) / DEG;
        Flight num = fly(&v2, step_rk4, 20, best_a, h, 0.001);
        printf("  h=%4.0f: best %.2f deg (theory %.2f), range %.3f m, rk4 %.3f m\n", h, best_a, theory, best_r,
               num.range);
    }
    terminal_velocity(&ball);
    energy_drift();
    printf("done [%s]\n", NEPTUN);
    return 0;
}
