/* prog_016 - Exact rational arithmetic and continued fractions (WYEM7U)
 * Fractions kept in lowest terms with 64-bit numerators/denominators.
 * Includes arithmetic, comparison, mediants, Farey sequences, continued
 * fraction expansion, convergents, Egyptian fractions and harmonic sums. */
#include <stdio.h>
#include <stdlib.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    long long num;
    long long den;
} Frac;

static long long gcd_ll(long long a, long long b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b) {
        long long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static Frac frac_make(long long n, long long d) {
    Frac f;
    if (d < 0) {
        n = -n;
        d = -d;
    }
    long long g = gcd_ll(n, d);
    if (g == 0) g = 1;
    f.num = n / g;
    f.den = d / g;
    return f;
}

static Frac frac_add(Frac a, Frac b) {
    long long g = gcd_ll(a.den, b.den);
    long long l = a.den / g * b.den;
    return frac_make(a.num * (l / a.den) + b.num * (l / b.den), l);
}

static Frac frac_sub(Frac a, Frac b) {
    b.num = -b.num;
    return frac_add(a, b);
}

static Frac frac_mul(Frac a, Frac b) {
    long long g1 = gcd_ll(a.num, b.den);
    long long g2 = gcd_ll(b.num, a.den);
    if (g1 == 0) g1 = 1;
    if (g2 == 0) g2 = 1;
    return frac_make((a.num / g1) * (b.num / g2), (a.den / g2) * (b.den / g1));
}

static Frac frac_div(Frac a, Frac b) {
    Frac inv = frac_make(b.den, b.num);
    return frac_mul(a, inv);
}

static int frac_cmp(Frac a, Frac b) {
    long long lhs = a.num * b.den;
    long long rhs = b.num * a.den;
    return (lhs > rhs) - (lhs < rhs);
}

static void frac_print(const char *label, Frac f) {
    printf("%s = %lld/%lld (%.10f)\n", label, f.num, f.den, (double)f.num / (double)f.den);
}

static Frac mediant(Frac a, Frac b) {
    return frac_make(a.num + b.num, a.den + b.den);
}

static int farey(int n, Frac *out, int cap) {
    long long a = 0, b = 1, c = 1, d = n;
    int k = 0;
    out[k++] = frac_make(a, b);
    while (c <= n && k < cap) {
        long long m = (n + b) / d;
        long long na = c, nb = d, nc = m * c - a, nd = m * d - b;
        a = na;
        b = nb;
        c = nc;
        d = nd;
        out[k++] = frac_make(a, b);
    }
    return k;
}

static int continued_fraction(Frac f, long long *terms, int cap) {
    long long n = f.num;
    long long d = f.den;
    int k = 0;
    while (d != 0 && k < cap) {
        long long q = n / d;
        if ((n % d != 0) && ((n < 0) != (d < 0))) q--;
        terms[k++] = q;
        long long r = n - q * d;
        n = d;
        d = r;
    }
    return k;
}

static void convergents(const long long *terms, int k) {
    long long hp = 1, hpp = 0, kp = 0, kpp = 1;
    printf("convergents:");
    for (int i = 0; i < k; i++) {
        long long h = terms[i] * hp + hpp;
        long long q = terms[i] * kp + kpp;
        printf(" %lld/%lld", h, q);
        hpp = hp;
        hp = h;
        kpp = kp;
        kp = q;
    }
    printf("\n");
}

static int sqrt_cf(int n, long long *terms, int cap) {
    long long a0 = 0;
    while ((a0 + 1) * (a0 + 1) <= n) a0++;
    if (a0 * a0 == n) {
        terms[0] = a0;
        return 1;
    }
    long long m = 0, d = 1, a = a0;
    int k = 0;
    terms[k++] = a0;
    while (k < cap) {
        m = d * a - m;
        d = (n - m * m) / d;
        a = (a0 + m) / d;
        terms[k++] = a;
        if (a == 2 * a0) break;
    }
    return k;
}

/* greedy expansion; the remainder is computed in 128 bits and the expansion
 * stops (truncated = 1) when the next remainder no longer fits in 64 bits */
static int egyptian(Frac f, long long *dens, int cap, int *truncated) {
    int k = 0;
    *truncated = 0;
    while (f.num > 0 && k < cap) {
        long long c = (f.den + f.num - 1) / f.num;
        dens[k++] = c;
        __int128 n = (__int128)f.num * c - f.den;
        __int128 d = (__int128)f.den * c;
        __int128 x = n, y = d;
        while (y) {
            __int128 t = x % y;
            x = y;
            y = t;
        }
        if (x > 1) {
            n /= x;
            d /= x;
        }
        if (n > 0 && d > (__int128)0x7FFFFFFFFFFFFFFFLL) {
            *truncated = 1;
            break;
        }
        f.num = (long long)n;
        f.den = (long long)d;
    }
    return k;
}

static Frac harmonic(int n) {
    Frac s = frac_make(0, 1);
    for (int i = 1; i <= n; i++) s = frac_add(s, frac_make(1, i));
    return s;
}

static Frac best_approx(double x, long long max_den) {
    Frac best = frac_make((long long)(x + 0.5), 1);
    double err = 1e18;
    for (long long d = 1; d <= max_den; d++) {
        long long n = (long long)(x * d + 0.5);
        double e = x - (double)n / (double)d;
        if (e < 0) e = -e;
        if (e < err - 1e-15) {
            err = e;
            best = frac_make(n, d);
        }
    }
    return best;
}

static Frac frac_pow(Frac f, int e) {
    Frac r = frac_make(1, 1);
    for (int i = 0; i < e; i++) r = frac_mul(r, f);
    return r;
}

static int cmp_qsort(const void *a, const void *b) {
    return frac_cmp(*(const Frac *)a, *(const Frac *)b);
}

int main(void) {
    printf("Exact rational arithmetic [%s]\n", NEPTUN);
    Frac a = frac_make(3, 4);
    Frac b = frac_make(-5, 6);
    Frac c = frac_make(22, 7);
    frac_print("a", a);
    frac_print("b", b);
    frac_print("a + b", frac_add(a, b));
    frac_print("a - b", frac_sub(a, b));
    frac_print("a * b", frac_mul(a, b));
    frac_print("a / b", frac_div(a, b));
    frac_print("mediant(a, c)", mediant(a, c));
    printf("cmp(a,b)=%d cmp(b,a)=%d cmp(a,a)=%d\n", frac_cmp(a, b), frac_cmp(b, a), frac_cmp(a, a));

    Frac fs[64];
    int nf = farey(7, fs, 64);
    printf("Farey F7 (%d terms):", nf);
    for (int i = 0; i < nf; i++) printf(" %lld/%lld", fs[i].num, fs[i].den);
    printf("\n");

    long long terms[32];
    Frac pi_approx = frac_make(355, 113);
    int k = continued_fraction(pi_approx, terms, 32);
    printf("CF of 355/113:");
    for (int i = 0; i < k; i++) printf(" %lld", terms[i]);
    printf("\n");
    convergents(terms, k);

    Frac odd = frac_make(-415, 93);
    k = continued_fraction(odd, terms, 32);
    printf("CF of -415/93:");
    for (int i = 0; i < k; i++) printf(" %lld", terms[i]);
    printf("\n");

    int roots[] = {2, 3, 7, 13, 19};
    for (int r = 0; r < 5; r++) {
        k = sqrt_cf(roots[r], terms, 32);
        printf("sqrt(%d) CF period:", roots[r]);
        for (int i = 0; i < k; i++) printf(" %lld", terms[i]);
        printf("\n");
    }

    long long dens[16];
    Frac targets[] = {frac_make(4, 13), frac_make(5, 121), frac_make(7, 15)};
    for (int t = 0; t < 3; t++) {
        int truncated = 0;
        int n = egyptian(targets[t], dens, 16, &truncated);
        printf("%lld/%lld = ", targets[t].num, targets[t].den);
        for (int i = 0; i < n; i++) printf(i ? " + 1/%lld" : "1/%lld", dens[i]);
        if (truncated) printf(" + ... (next denominator exceeds 64 bits)");
        printf("\n");
    }

    for (int n = 1; n <= 10; n += 3) {
        char label[32];
        snprintf(label, sizeof(label), "H(%d)", n);
        frac_print(label, harmonic(n));
    }

    frac_print("best approx of pi (den<=1000)", best_approx(3.14159265358979, 1000));
    frac_print("best approx of e  (den<=100) ", best_approx(2.71828182845905, 100));

    frac_print("(3/4)^5", frac_pow(a, 5));
    frac_print("(-5/6)^3", frac_pow(b, 3));

    Frac list[] = {frac_make(1, 3), frac_make(-2, 5), frac_make(7, 9), frac_make(1, 2), frac_make(0, 1)};
    qsort(list, 5, sizeof(Frac), cmp_qsort);
    printf("sorted:");
    for (int i = 0; i < 5; i++) printf(" %lld/%lld", list[i].num, list[i].den);
    printf("\ndone [%s]\n", NEPTUN);
    return 0;
}
