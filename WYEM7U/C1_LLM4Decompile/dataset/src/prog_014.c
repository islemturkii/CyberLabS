/* prog_014 - Polynomial algebra over the integers and reals (WYEM7U)
 * Dense coefficient polynomials: addition, multiplication, long division,
 * evaluation by Horner's rule, derivatives, integrals, composition,
 * Euclidean GCD, and Newton root finding on real coefficients. */
#include <stdio.h>
#include <math.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXDEG 24

typedef struct {
    double c[MAXDEG + 1];
    int deg;
} Poly;

static void poly_zero(Poly *p) {
    memset(p->c, 0, sizeof(p->c));
    p->deg = 0;
}

static void poly_normalise(Poly *p) {
    while (p->deg > 0 && fabs(p->c[p->deg]) < 1e-12) p->deg--;
}

static Poly poly_from(const double *coef, int deg) {
    Poly p;
    poly_zero(&p);
    for (int i = 0; i <= deg; i++) p.c[i] = coef[i];
    p.deg = deg;
    poly_normalise(&p);
    return p;
}

static void poly_print(const char *label, const Poly *p) {
    printf("%s =", label);
    int first = 1;
    for (int i = p->deg; i >= 0; i--) {
        double a = p->c[i];
        if (fabs(a) < 1e-12 && p->deg > 0) continue;
        if (!first) printf(a < 0 ? " - " : " + ");
        else if (a < 0) printf(" -");
        else printf(" ");
        double m = fabs(a);
        if (i == 0) printf("%g", m);
        else if (fabs(m - 1.0) > 1e-12) printf("%g", m);
        if (i >= 1) printf("x");
        if (i >= 2) printf("^%d", i);
        first = 0;
    }
    printf("\n");
}

static Poly poly_add(const Poly *a, const Poly *b) {
    Poly r;
    poly_zero(&r);
    r.deg = a->deg > b->deg ? a->deg : b->deg;
    for (int i = 0; i <= r.deg; i++) {
        double x = i <= a->deg ? a->c[i] : 0.0;
        double y = i <= b->deg ? b->c[i] : 0.0;
        r.c[i] = x + y;
    }
    poly_normalise(&r);
    return r;
}

static Poly poly_scale(const Poly *a, double k) {
    Poly r = *a;
    for (int i = 0; i <= r.deg; i++) r.c[i] *= k;
    poly_normalise(&r);
    return r;
}

static Poly poly_mul(const Poly *a, const Poly *b) {
    Poly r;
    poly_zero(&r);
    r.deg = a->deg + b->deg;
    if (r.deg > MAXDEG) r.deg = MAXDEG;
    for (int i = 0; i <= a->deg; i++)
        for (int j = 0; j <= b->deg; j++)
            if (i + j <= MAXDEG) r.c[i + j] += a->c[i] * b->c[j];
    poly_normalise(&r);
    return r;
}

static void poly_divmod(const Poly *num, const Poly *den, Poly *q, Poly *rem) {
    poly_zero(q);
    *rem = *num;
    if (den->deg > num->deg) return;
    q->deg = num->deg - den->deg;
    for (int k = num->deg - den->deg; k >= 0; k--) {
        double coef = rem->c[k + den->deg] / den->c[den->deg];
        q->c[k] = coef;
        for (int j = 0; j <= den->deg; j++) rem->c[k + j] -= coef * den->c[j];
    }
    rem->deg = den->deg > 0 ? den->deg - 1 : 0;
    poly_normalise(rem);
    poly_normalise(q);
}

static double horner(const Poly *p, double x) {
    double r = 0.0;
    for (int i = p->deg; i >= 0; i--) r = r * x + p->c[i];
    return r;
}

static Poly derivative(const Poly *p) {
    Poly d;
    poly_zero(&d);
    if (p->deg == 0) return d;
    d.deg = p->deg - 1;
    for (int i = 1; i <= p->deg; i++) d.c[i - 1] = p->c[i] * i;
    return d;
}

static Poly integral(const Poly *p) {
    Poly r;
    poly_zero(&r);
    r.deg = p->deg + 1;
    for (int i = 0; i <= p->deg; i++) r.c[i + 1] = p->c[i] / (i + 1);
    return r;
}

static double definite(const Poly *p, double a, double b) {
    Poly F = integral(p);
    return horner(&F, b) - horner(&F, a);
}

static Poly compose(const Poly *f, const Poly *g) {
    Poly result;
    poly_zero(&result);
    for (int i = f->deg; i >= 0; i--) {
        result = poly_mul(&result, g);
        result.c[0] += f->c[i];
    }
    poly_normalise(&result);
    return result;
}

static Poly poly_gcd(Poly a, Poly b) {
    while (!(b.deg == 0 && fabs(b.c[0]) < 1e-9)) {
        Poly q, r;
        poly_divmod(&a, &b, &q, &r);
        a = b;
        b = r;
    }
    if (fabs(a.c[a.deg]) > 1e-12) a = poly_scale(&a, 1.0 / a.c[a.deg]);
    return a;
}

static int newton_root(const Poly *p, double guess, double *root) {
    Poly d = derivative(p);
    double x = guess;
    for (int it = 0; it < 100; it++) {
        double fx = horner(p, x);
        double dx = horner(&d, x);
        if (fabs(dx) < 1e-14) return 0;
        double nx = x - fx / dx;
        if (fabs(nx - x) < 1e-12) {
            *root = nx;
            return it + 1;
        }
        x = nx;
    }
    *root = x;
    return 100;
}

static int sign_changes(const Poly *p) {
    int changes = 0;
    double last = 0.0;
    for (int i = p->deg; i >= 0; i--) {
        if (fabs(p->c[i]) < 1e-12) continue;
        if (last != 0.0 && (last < 0) != (p->c[i] < 0)) changes++;
        last = p->c[i];
    }
    return changes;
}

/* Lagrange interpolation through n points, returned as a coefficient polynomial */
static Poly lagrange(const double *xs, const double *ys, int n) {
    Poly result;
    poly_zero(&result);
    for (int i = 0; i < n; i++) {
        Poly term;
        poly_zero(&term);
        term.c[0] = 1.0;
        double denom = 1.0;
        for (int j = 0; j < n; j++) {
            if (j == i) continue;
            double lin[2] = {-xs[j], 1.0};
            Poly L = poly_from(lin, 1);
            term = poly_mul(&term, &L);
            denom *= xs[i] - xs[j];
        }
        term = poly_scale(&term, ys[i] / denom);
        result = poly_add(&result, &term);
    }
    return result;
}

int main(void) {
    printf("Polynomial algebra [%s]\n", NEPTUN);
    double ca[] = {-6, 11, -6, 1};
    double cb[] = {1, 1};
    double cc[] = {2, 0, 1};
    Poly A = poly_from(ca, 3);
    Poly B = poly_from(cb, 1);
    Poly C = poly_from(cc, 2);
    poly_print("A", &A);
    poly_print("B", &B);
    poly_print("C", &C);

    Poly S = poly_add(&A, &C);
    poly_print("A + C", &S);
    Poly M = poly_mul(&B, &C);
    poly_print("B * C", &M);
    Poly M2 = poly_mul(&A, &A);
    poly_print("A^2", &M2);

    Poly q, r;
    poly_divmod(&A, &C, &q, &r);
    poly_print("A div C", &q);
    poly_print("A mod C", &r);

    for (int x = -1; x <= 4; x++) printf("A(%d) = %g\n", x, horner(&A, (double)x));

    Poly dA = derivative(&A);
    poly_print("A'", &dA);
    Poly iA = integral(&A);
    poly_print("integral A", &iA);
    printf("integral of A from 0 to 3 = %.6f\n", definite(&A, 0.0, 3.0));

    Poly comp = compose(&C, &B);
    poly_print("C(B(x))", &comp);

    double cg[] = {-2, 1};
    Poly G1 = poly_from(cg, 1);
    Poly P = poly_mul(&A, &G1);
    Poly Q = poly_mul(&B, &G1);
    Poly g = poly_gcd(P, Q);
    poly_print("gcd(A*(x-2), B*(x-2))", &g);

    double xs[] = {0, 1, 2, 3};
    double ys[] = {1, 3, 11, 31};
    Poly L = lagrange(xs, ys, 4);
    poly_print("interpolant through (0,1),(1,3),(2,11),(3,31)", &L);
    printf("interpolant at 4 = %g\n", horner(&L, 4.0));

    printf("Descartes sign changes of A: %d\n", sign_changes(&A));
    double guesses[] = {0.0, 1.8, 5.0};
    for (int i = 0; i < 3; i++) {
        double root;
        int it = newton_root(&A, guesses[i], &root);
        printf("newton from %.1f -> root %.9f in %d iterations\n", guesses[i], root, it);
    }
    double cw[] = {-2, 0, 1};
    Poly W = poly_from(cw, 2);
    double sq;
    newton_root(&W, 1.0, &sq);
    printf("sqrt(2) via x^2-2: %.12f\n", sq);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
