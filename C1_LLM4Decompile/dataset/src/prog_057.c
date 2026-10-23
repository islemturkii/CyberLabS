/* prog_057 - Root finding and polynomial zeros (WYEM7U)
 * Bisection, regula falsi (Illinois variant), secant, Newton-Raphson,
 * Halley, Brent's method and fixed-point iteration are run on the same
 * equations; iteration counts and convergence traces are printed. All
 * complex roots of a polynomial are found with Durand-Kerner, and Newton's
 * basins of attraction for z^3 - 1 are drawn as ASCII. */
#include <stdio.h>
#include <math.h>
#include <complex.h>

static const char NEPTUN[] = "WYEM7U";

typedef double (*Fn)(double);

static double f1(double x) { return x * x * x - 2 * x - 5; }           /* Wallis' example */
static double d1(double x) { return 3 * x * x - 2; }
static double dd1(double x) { return 6 * x; }
static double f2(double x) { return cos(x) - x; }
static double d2(double x) { return -sin(x) - 1; }
static double dd2(double x) { return -cos(x); }
static double f3(double x) { return exp(x) - 3 * x * x; }
static double d3(double x) { return exp(x) - 6 * x; }
static double dd3(double x) { return exp(x) - 6; }
static double f4(double x) { return (x - 1) * (x - 1) * (x - 1); }   /* triple root */
static double d4(double x) { return 3 * (x - 1) * (x - 1); }
static double dd4(double x) { return 6 * (x - 1); }

typedef struct {
    double root;
    int iters;
    int ok;
} Result;

static Result bisection(Fn f, double a, double b, double tol) {
    Result r = {0, 0, 0};
    double fa = f(a);
    if (fa * f(b) > 0) return r;
    while (b - a > tol && r.iters < 200) {
        double m = 0.5 * (a + b);
        double fm = f(m);
        r.iters++;
        if (fm == 0) {
            a = b = m;
            break;
        }
        if ((fm < 0) == (fa < 0)) {
            a = m;
            fa = fm;
        } else {
            b = m;
        }
    }
    r.root = 0.5 * (a + b);
    r.ok = 1;
    return r;
}

static Result illinois(Fn f, double a, double b, double tol) {
    Result r = {0, 0, 0};
    double fa = f(a), fb = f(b);
    if (fa * fb > 0) return r;
    int side = 0;
    double c = a;
    while (r.iters < 200) {
        c = (a * fb - b * fa) / (fb - fa);
        double fc = f(c);
        r.iters++;
        if (fabs(fc) < tol || fabs(b - a) < tol) break;
        if (fc * fb > 0) {
            b = c;
            fb = fc;
            if (side == -1) fa /= 2;   /* Illinois modification: halve the stale end */
            side = -1;
        } else {
            a = c;
            fa = fc;
            if (side == 1) fb /= 2;
            side = 1;
        }
    }
    r.root = c;
    r.ok = 1;
    return r;
}

static Result secant(Fn f, double x0, double x1, double tol) {
    Result r = {x1, 0, 0};
    double f0 = f(x0), f1v = f(x1);
    while (r.iters < 100) {
        if (f1v == f0) break;
        double x2 = x1 - f1v * (x1 - x0) / (f1v - f0);
        r.iters++;
        x0 = x1;
        f0 = f1v;
        x1 = x2;
        f1v = f(x1);
        if (fabs(x1 - x0) < tol) {
            r.ok = 1;
            break;
        }
    }
    r.root = x1;
    return r;
}

static Result newton(Fn f, Fn df, double x, double tol, int verbose) {
    Result r = {x, 0, 0};
    while (r.iters < 100) {
        double d = df(x);
        if (d == 0) break;
        double nx = x - f(x) / d;
        r.iters++;
        if (verbose) printf("      newton %2d: x=%.15f  |dx|=%.2e\n", r.iters, nx, fabs(nx - x));
        if (fabs(nx - x) < tol) {
            x = nx;
            r.ok = 1;
            break;
        }
        x = nx;
    }
    r.root = x;
    return r;
}

static Result halley(Fn f, Fn df, Fn ddf, double x, double tol) {
    Result r = {x, 0, 0};
    while (r.iters < 100) {
        double fx = f(x), d = df(x), dd = ddf(x);
        double denom = 2 * d * d - fx * dd;
        if (denom == 0) break;
        double nx = x - 2 * fx * d / denom;
        r.iters++;
        if (fabs(nx - x) < tol) {
            x = nx;
            r.ok = 1;
            break;
        }
        x = nx;
    }
    r.root = x;
    return r;
}

static Result brent(Fn f, double a, double b, double tol) {
    Result r = {0, 0, 0};
    double fa = f(a), fb = f(b);
    if (fa * fb > 0) return r;
    if (fabs(fa) < fabs(fb)) {
        double t = a; a = b; b = t;
        t = fa; fa = fb; fb = t;
    }
    double c = a, fc = fa, d = 0;
    int mflag = 1;
    while (fabs(b - a) > tol && fb != 0 && r.iters < 200) {
        double s;
        if (fa != fc && fb != fc)
            s = a * fb * fc / ((fa - fb) * (fa - fc)) + b * fa * fc / ((fb - fa) * (fb - fc)) +
                c * fa * fb / ((fc - fa) * (fc - fb));
        else
            s = b - fb * (b - a) / (fb - fa);
        double lo = (3 * a + b) / 4;
        int cond1 = !((s > lo && s < b) || (s < lo && s > b));
        int cond2 = mflag && fabs(s - b) >= fabs(b - c) / 2;
        int cond3 = !mflag && fabs(s - b) >= fabs(c - d) / 2;
        if (cond1 || cond2 || cond3) {
            s = (a + b) / 2;
            mflag = 1;
        } else {
            mflag = 0;
        }
        double fs = f(s);
        d = c;
        c = b;
        fc = fb;
        if (fa * fs < 0) {
            b = s;
            fb = fs;
        } else {
            a = s;
            fa = fs;
        }
        if (fabs(fa) < fabs(fb)) {
            double t = a; a = b; b = t;
            t = fa; fa = fb; fb = t;
        }
        r.iters++;
    }
    r.root = b;
    r.ok = 1;
    return r;
}

static double g_cos(double x) { return cos(x); }

static Result fixed_point(Fn g, double x, double tol) {
    Result r = {x, 0, 0};
    while (r.iters < 500) {
        double nx = g(x);
        r.iters++;
        if (fabs(nx - x) < tol) {
            x = nx;
            r.ok = 1;
            break;
        }
        x = nx;
    }
    r.root = x;
    return r;
}

static void print_result(const char *method, Result r, Fn f) {
    if (!r.ok) printf("    %-12s failed after %d iterations\n", method, r.iters);
    else printf("    %-12s root %.15f  f=% .2e  iterations %3d\n", method, r.root, f(r.root), r.iters);
}

static void solve(const char *title, Fn f, Fn df, Fn ddf, double a, double b) {
    printf("  %s on [%g, %g]\n", title, a, b);
    double tol = 1e-13;
    print_result("bisection", bisection(f, a, b, tol), f);
    print_result("illinois", illinois(f, a, b, tol), f);
    print_result("secant", secant(f, a, b, tol), f);
    print_result("newton", newton(f, df, b, tol, 0), f);
    print_result("halley", halley(f, df, ddf, b, tol), f);
    print_result("brent", brent(f, a, b, tol), f);
}

/* all roots of a monic polynomial, coefficients c[0..n-1] of x^0..x^(n-1) */
static int durand_kerner(const double *c, int n, double complex *z) {
    for (int i = 0; i < n; i++) z[i] = cpow(0.4 + 0.9 * I, i);
    for (int it = 1; it <= 500; it++) {
        double change = 0;
        for (int i = 0; i < n; i++) {
            double complex p = 1;          /* leading coefficient */
            for (int k = n - 1; k >= 0; k--) p = p * z[i] + c[k];
            double complex q = 1;
            for (int j = 0; j < n; j++)
                if (j != i) q *= z[i] - z[j];
            double complex step = p / q;
            z[i] -= step;
            change += cabs(step);
        }
        if (change < 1e-10) return it;
    }
    return 500;
}

/* snaps round-off noise (including negative zero) to +0.0 so output is stable */
static double clean(double v) { return fabs(v) < 1e-12 ? 0.0 : v; }

static void basins(void) {
    const char glyph[] = {'A', 'B', 'C'};
    double complex roots[3] = {1, -0.5 + 0.8660254037844386 * I, -0.5 - 0.8660254037844386 * I};
    printf("Newton basins for z^3 = 1 on [-1.5,1.5]^2 (lowercase = slow convergence)\n");
    for (int row = 0; row < 15; row++) {
        printf("    ");
        for (int col = 0; col < 48; col++) {
            double complex z = (-1.5 + 3.0 * col / 47) + (1.5 - 3.0 * row / 14) * I;
            int it = 0, which = -1;
            while (it < 40 && which < 0) {
                if (cabs(z) < 1e-12) break;
                z = z - (z * z * z - 1) / (3 * z * z);
                it++;
                for (int k = 0; k < 3; k++)
                    if (cabs(z - roots[k]) < 1e-6) which = k;
            }
            putchar(which < 0 ? '.' : (it > 8 ? glyph[which] + 32 : glyph[which]));
        }
        printf("\n");
    }
}

int main(void) {
    printf("Root finding [%s]\n", NEPTUN);
    solve("x^3 - 2x - 5", f1, d1, dd1, 2, 3);
    solve("cos x - x", f2, d2, dd2, 0, 1);
    solve("e^x - 3x^2", f3, d3, dd3, 3, 4);
    solve("(x-1)^3 (triple root)", f4, d4, dd4, 0, 2.5);
    printf("  quadratic convergence trace for x^3 - 2x - 5 from x0 = 3:\n");
    newton(f1, d1, 3.0, 1e-15, 1);
    print_result("fixed point", fixed_point(g_cos, 1.0, 1e-13), f2);

    double c4[4] = {24, -50, 35, -10};        /* (x-1)(x-2)(x-3)(x-4), leading 1 implied */
    double complex z[4];
    int it = durand_kerner(c4, 4, z);
    printf("Durand-Kerner on x^4-10x^3+35x^2-50x+24 (%d iterations):", it);
    for (int i = 0; i < 4; i++) printf(" %.10f%+.10fi", clean(creal(z[i])), clean(cimag(z[i])));
    printf("\n");
    double c5[5] = {-1, 0, 0, 0, 0};          /* x^5 - 1 */
    double complex w[5];
    it = durand_kerner(c5, 5, w);
    printf("fifth roots of unity (%d iterations):\n", it);
    for (int i = 0; i < 5; i++)
    {
        double re = clean(creal(w[i]));
        double im = clean(cimag(w[i]));
        printf("    %+.10f %+.10fi  |z|=%.12f arg=%.2f deg\n", re, im, cabs(w[i]),
               atan2(im, re) * 180 / 3.14159265358979);
    }
    basins();
    printf("done [%s]\n", NEPTUN);
    return 0;
}
