/* prog_056 - Numerical integration methods compared (WYEM7U)
 * Left/midpoint/trapezoid/Simpson composite rules, Romberg extrapolation,
 * adaptive Simpson with error control, 5-point Gauss-Legendre with panel
 * subdivision, Monte Carlo with a fixed generator, and a convergence
 * study that estimates the observed order of accuracy of each rule.
 * Integrands have known closed forms so every error is exact. */
#include <stdio.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

typedef double (*Fn)(double);

static long evaluations;

static double f_poly(double x) { evaluations++; return x * x * x - 2 * x + 1; }
static double f_sin(double x) { evaluations++; return sin(x); }
static double f_exp(double x) { evaluations++; return exp(-x * x); }
static double f_sqrt(double x) { evaluations++; return sqrt(x); }
static double f_osc(double x) { evaluations++; return cos(20 * x) * exp(-x); }
static double f_inv(double x) { evaluations++; return 1.0 / (1.0 + x * x); }

typedef struct {
    const char *name;
    Fn f;
    double a;
    double b;
    double exact;
} Problem;

static double left_rule(Fn f, double a, double b, int n) {
    double h = (b - a) / n, s = 0;
    for (int i = 0; i < n; i++) s += f(a + i * h);
    return s * h;
}

static double midpoint_rule(Fn f, double a, double b, int n) {
    double h = (b - a) / n, s = 0;
    for (int i = 0; i < n; i++) s += f(a + (i + 0.5) * h);
    return s * h;
}

static double trapezoid_rule(Fn f, double a, double b, int n) {
    double h = (b - a) / n;
    double s = 0.5 * (f(a) + f(b));
    for (int i = 1; i < n; i++) s += f(a + i * h);
    return s * h;
}

static double simpson_rule(Fn f, double a, double b, int n) {
    if (n % 2) n++;
    double h = (b - a) / n;
    double s = f(a) + f(b);
    for (int i = 1; i < n; i++) s += (i % 2 ? 4 : 2) * f(a + i * h);
    return s * h / 3;
}

static double romberg(Fn f, double a, double b, int levels, double *table_diag) {
    double R[12][12];
    double h = b - a;
    R[0][0] = 0.5 * h * (f(a) + f(b));
    for (int i = 1; i < levels; i++) {
        h /= 2;
        double sum = 0;
        int pts = 1 << (i - 1);
        for (int k = 1; k <= pts; k++) sum += f(a + (2 * k - 1) * h);
        R[i][0] = 0.5 * R[i - 1][0] + h * sum;
        double p4 = 4;
        for (int j = 1; j <= i; j++) {
            R[i][j] = R[i][j - 1] + (R[i][j - 1] - R[i - 1][j - 1]) / (p4 - 1);
            p4 *= 4;
        }
    }
    for (int i = 0; i < levels; i++) table_diag[i] = R[i][i];
    return R[levels - 1][levels - 1];
}

static double adaptive_rec(Fn f, double a, double b, double fa, double fm, double fb, double whole, double eps,
                           int depth, int *max_depth) {
    double m = (a + b) / 2;
    double lm = (a + m) / 2, rm = (m + b) / 2;
    double flm = f(lm), frm = f(rm);
    double left = (m - a) / 6 * (fa + 4 * flm + fm);
    double right = (b - m) / 6 * (fm + 4 * frm + fb);
    if (depth > *max_depth) *max_depth = depth;
    if (depth >= 40 || fabs(left + right - whole) <= 15 * eps)
        return left + right + (left + right - whole) / 15;
    return adaptive_rec(f, a, m, fa, flm, fm, left, eps / 2, depth + 1, max_depth) +
           adaptive_rec(f, m, b, fm, frm, fb, right, eps / 2, depth + 1, max_depth);
}

static double adaptive_simpson(Fn f, double a, double b, double eps, int *max_depth) {
    double fa = f(a), fb = f(b), fm = f((a + b) / 2);
    double whole = (b - a) / 6 * (fa + 4 * fm + fb);
    *max_depth = 0;
    return adaptive_rec(f, a, b, fa, fm, fb, whole, eps, 1, max_depth);
}

static double gauss_legendre5(Fn f, double a, double b, int panels) {
    static const double node[5] = {0.0, -0.5384693101056831, 0.5384693101056831, -0.9061798459386640,
                                   0.9061798459386640};
    static const double weight[5] = {0.5688888888888889, 0.4786286704993665, 0.4786286704993665,
                                     0.2369268850561891, 0.2369268850561891};
    double h = (b - a) / panels;
    double total = 0;
    for (int p = 0; p < panels; p++) {
        double lo = a + p * h;
        double mid = lo + h / 2;
        double s = 0;
        for (int i = 0; i < 5; i++) s += weight[i] * f(mid + h / 2 * node[i]);
        total += s * h / 2;
    }
    return total;
}

static unsigned long long mc_state = 88172645463325252ULL;

static double uniform01(void) {
    mc_state ^= mc_state << 13;
    mc_state ^= mc_state >> 7;
    mc_state ^= mc_state << 17;
    return (double)(mc_state >> 11) / 9007199254740992.0;
}

static double monte_carlo(Fn f, double a, double b, int n, double *stderr_out) {
    double s = 0, s2 = 0;
    for (int i = 0; i < n; i++) {
        double v = f(a + (b - a) * uniform01());
        s += v;
        s2 += v * v;
    }
    double mean = s / n;
    double var = s2 / n - mean * mean;
    *stderr_out = (b - a) * sqrt(var / n);
    return (b - a) * mean;
}

typedef double (*Rule)(Fn, double, double, int);

static void convergence(const Problem *p) {
    struct {
        const char *name;
        Rule r;
    } rules[] = {{"left", left_rule}, {"midpoint", midpoint_rule}, {"trapezoid", trapezoid_rule},
                 {"simpson", simpson_rule}, {"gauss5", gauss_legendre5}};
    printf("  convergence for %s (error at n=8,16,32,64 and observed order)\n", p->name);
    for (int k = 0; k < 5; k++) {
        double prev = 0;
        printf("    %-10s", rules[k].name);
        double order = 0;
        for (int n = 8; n <= 64; n *= 2) {
            double err = fabs(rules[k].r(p->f, p->a, p->b, n) - p->exact);
            printf(" %10.3e", err);
            if (n > 8 && err > 1e-15 && prev > 1e-15) order = log2(prev / err);
            prev = err;
        }
        if (order > 0) printf("   p=%.2f\n", order);
        else printf("   p=(machine precision)\n");
    }
}


typedef double (*Fn2)(double, double);

static double g_exp_sum(double x, double y) { return exp(x + y); }
static double g_disk(double x, double y) { return x * x + y * y <= 1.0 ? 1.0 : 0.0; }
static double g_saddle(double x, double y) { return x * x - y * y + x * y; }

/* tensor-product composite Simpson on [ax,bx] x [ay,by] */
static double simpson_2d(Fn2 g, double ax, double bx, double ay, double by, int n) {
    if (n % 2) n++;
    double hx = (bx - ax) / n, hy = (by - ay) / n;
    double total = 0;
    for (int i = 0; i <= n; i++) {
        double wx = (i == 0 || i == n) ? 1 : (i % 2 ? 4 : 2);
        for (int j = 0; j <= n; j++) {
            double wy = (j == 0 || j == n) ? 1 : (j % 2 ? 4 : 2);
            total += wx * wy * g(ax + i * hx, ay + j * hy);
        }
    }
    return total * hx * hy / 9;
}

/* integral of 1/sqrt(x) on (0,1]: singular at 0; substitute x = t^2 so dx = 2t dt */
static double f_inv_sqrt_sub(double t) {
    evaluations++;
    double x = t * t;                                 /* original variable */
    return x > 0 ? (1.0 / sqrt(x)) * 2.0 * t : 2.0;  /* f(x) dx/dt, limit 2 at t = 0 */
}

/* integral of x^2 exp(-x) on [0,inf): map x = t/(1-t) onto [0,1) */
static double f_tail_sub(double t) {
    evaluations++;
    if (t >= 1.0) return 0.0;
    double x = t / (1 - t);
    double jac = 1.0 / ((1 - t) * (1 - t));
    return exp(-x) * x * x * jac;     /* exact value: Gamma(3) = 2 */
}

static void special_cases(void) {
    printf("two-dimensional Simpson (n=40 per axis)\n");
    double e1 = exp(1.0) - 1;
    double v = simpson_2d(g_exp_sum, 0, 1, 0, 1, 40);
    printf("  e^(x+y) on unit square   %.12f  exact %.12f  err %.2e\n", v, e1 * e1, fabs(v - e1 * e1));
    v = simpson_2d(g_saddle, -1, 2, 0, 3, 40);
    printf("  x^2-y^2+xy on [-1,2]x[0,3] %.12f  exact %.12f\n", v, 9.0 - 27.0 + 1.5 * 4.5);
    v = simpson_2d(g_disk, -1, 1, -1, 1, 400);
    printf("  indicator of unit disk     %.6f  (pi = %.6f, discontinuity limits accuracy)\n", v,
           3.14159265358979);
    printf("improper integrals via substitution\n");
    double r = simpson_rule(f_inv_sqrt_sub, 0, 1, 10);
    printf("  int_0^1 x^-1/2 dx with x=t^2      %.12f (exact 2)\n", r);
    r = gauss_legendre5(f_tail_sub, 0, 1, 64);
    printf("  int_0^inf x^2 e^-x dx, x=t/(1-t)  %.12f (exact 2)\n", r);
}

int main(void) {
    printf("Numerical integration [%s]\n", NEPTUN);
    const double PI = 3.14159265358979323846;
    Problem probs[] = {
        {"x^3-2x+1 on [0,2]", f_poly, 0, 2, 2.0},
        {"sin x on [0,pi]", f_sin, 0, PI, 2.0},
        {"exp(-x^2) on [0,1]", f_exp, 0, 1, 0.74682413281242702540},
        {"sqrt x on [0,1]", f_sqrt, 0, 1, 2.0 / 3.0},
        {"cos(20x)e^-x on [0,2]", f_osc, 0, 2, 0},
        {"1/(1+x^2) on [0,1]", f_inv, 0, 1, PI / 4},
    };
    /* exact value of the oscillatory integral: Re of int e^{(-1+20i)x} */
    {
        double a = -1, w = 20, x = 2;
        double re = (exp(a * x) * (a * cos(w * x) + w * sin(w * x)) - a) / (a * a + w * w);
        probs[4].exact = re;
    }
    int np = sizeof(probs) / sizeof(probs[0]);
    for (int i = 0; i < np; i++) {
        Problem *p = &probs[i];
        printf("%s, exact %.12f\n", p->name, p->exact);
        evaluations = 0;
        double t = trapezoid_rule(p->f, p->a, p->b, 100);
        printf("  trapezoid n=100   %.12f  err %.2e  evals %ld\n", t, fabs(t - p->exact), evaluations);
        evaluations = 0;
        double s = simpson_rule(p->f, p->a, p->b, 100);
        printf("  simpson n=100     %.12f  err %.2e  evals %ld\n", s, fabs(s - p->exact), evaluations);
        evaluations = 0;
        double diag[12];
        double r = romberg(p->f, p->a, p->b, 8, diag);
        printf("  romberg 8 levels  %.12f  err %.2e  evals %ld\n", r, fabs(r - p->exact), evaluations);
        evaluations = 0;
        int depth;
        double ad = adaptive_simpson(p->f, p->a, p->b, 1e-10, &depth);
        printf("  adaptive 1e-10    %.12f  err %.2e  evals %ld depth %d\n", ad, fabs(ad - p->exact), evaluations,
               depth);
        evaluations = 0;
        double g = gauss_legendre5(p->f, p->a, p->b, 4);
        printf("  gauss5 x4 panels  %.12f  err %.2e  evals %ld\n", g, fabs(g - p->exact), evaluations);
        double se;
        double mc = monte_carlo(p->f, p->a, p->b, 20000, &se);
        printf("  monte carlo 20000 %.12f  err %.2e  (stderr %.2e)\n", mc, fabs(mc - p->exact), se);
    }
    printf("convergence study\n");
    convergence(&probs[1]);
    convergence(&probs[3]);
    double diag[12];
    romberg(f_exp, 0, 1, 6, diag);
    printf("romberg diagonal for exp(-x^2):");
    for (int i = 0; i < 6; i++) printf(" %.10f", diag[i]);
    printf("\n");
    special_cases();
    printf("done [%s]\n", NEPTUN);
    return 0;
}
