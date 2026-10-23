/* prog_079 - Fixed-point arithmetic in Q16.16 (WYEM7U)
 * Signed 32-bit Q16.16 numbers with saturating add/sub, rounding
 * multiply and divide through 64-bit intermediates, conversion to and
 * from text, square root by integer Newton iteration, sine/cosine with
 * CORDIC in rotation mode, atan2 and vector magnitude with CORDIC in
 * vectoring mode, exp via range reduction, and an IIR low-pass filter
 * running purely in integers. Each result is compared with libm. */
#include <stdio.h>
#include <stdint.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

typedef int32_t fix;

#define FRAC 16
#define ONE (1 << FRAC)
#define FIX_MAX INT32_MAX
#define FIX_MIN INT32_MIN

static fix from_double(double d) { return (fix)lround(d * ONE); }
static double to_double(fix f) { return (double)f / ONE; }
static fix from_int(int i) { return (fix)(i * ONE); }

static fix sat(int64_t v) {
    if (v > FIX_MAX) return FIX_MAX;
    if (v < FIX_MIN) return FIX_MIN;
    return (fix)v;
}

static fix fadd(fix a, fix b) { return sat((int64_t)a + b); }
static fix fsub(fix a, fix b) { return sat((int64_t)a - b); }

/* rounds to nearest by adding half an LSB before the shift (arithmetic on the 64-bit product) */
static fix fmul(fix a, fix b) {
    int64_t p = (int64_t)a * b;
    p += (p >= 0) ? (1 << (FRAC - 1)) : -(1 << (FRAC - 1));
    return sat(p / ONE);
}

static fix fdiv(fix a, fix b) {
    if (b == 0) return a >= 0 ? FIX_MAX : FIX_MIN;
    int64_t n = (int64_t)a * ONE;
    int64_t q = (n + ((n >= 0) == (b >= 0) ? b / 2 : -b / 2)) / b;
    return sat(q);
}

/* prints with 5 decimals, rounded to nearest (2^-16 is about 1.5e-5) */
static void fix_to_text(fix f, char *out) {
    int64_t v = f;
    int neg = v < 0;
    if (neg) v = -v;
    int64_t scaled = (v * 100000 + ONE / 2) >> FRAC;      /* value * 10^5, rounded */
    snprintf(out, 32, "%s%lld.%05lld", neg ? "-" : "", (long long)(scaled / 100000),
             (long long)(scaled % 100000));
}

static fix text_to_fix(const char *s) {
    int neg = 0;
    if (*s == '-') {
        neg = 1;
        s++;
    }
    int64_t ip = 0, num = 0, den = 1;
    while (*s >= '0' && *s <= '9') ip = ip * 10 + (*s++ - '0');
    if (*s == '.') {
        s++;
        while (*s >= '0' && *s <= '9' && den < 1000000000) {
            num = num * 10 + (*s++ - '0');
            den *= 10;
        }
    }
    int64_t v = ip * ONE + (num * ONE + den / 2) / den;
    return sat(neg ? -v : v);
}

/* integer Newton iteration for sqrt of a Q16.16 value.
 * The raw integer x represents x / 2^16, so sqrt(x / 2^16) * 2^16 = sqrt(x * 2^16):
 * the result is the integer square root of x << 16. Starting above the root, the
 * iteration r = (r + n / r) / 2 decreases monotonically and stops at floor(sqrt(n)). */
static fix fsqrt(fix x) {
    if (x <= 0) return 0;
    uint64_t n = (uint64_t)x << FRAC;
    uint64_t r = n, prev;
    if (r > 1ULL << 32) r = 1ULL << 32;
    do {
        prev = r;
        r = (r + n / r) / 2;
    } while (r < prev);
    return (fix)prev;
}

/* CORDIC tables: atan(2^-i) in Q16.16 and the gain K = prod 1/sqrt(1 + 2^-2i) */
#define ITER 16
static fix atan_table[ITER];
static fix cordic_k;

static void cordic_init(void) {
    double k = 1;
    for (int i = 0; i < ITER; i++) {
        atan_table[i] = from_double(atan(ldexp(1, -i)));
        k /= sqrt(1 + ldexp(1, -2 * i));
    }
    cordic_k = from_double(k);
}

static const double PI = 3.14159265358979323846;

/* rotation mode: rotate (K, 0) by angle; valid for |angle| <= pi/2, reduced beforehand */
static void cordic_sincos(fix angle, fix *s, fix *c) {
    fix half_pi = from_double(PI / 2), pi = from_double(PI);
    int flip = 0;
    while (angle > pi) angle -= 2 * pi;
    while (angle < -pi) angle += 2 * pi;
    if (angle > half_pi) {
        angle -= pi;
        flip = 1;
    } else if (angle < -half_pi) {
        angle += pi;
        flip = 1;
    }
    fix x = cordic_k, y = 0, z = angle;
    for (int i = 0; i < ITER; i++) {
        fix dx = y >> i, dy = x >> i;
        if (z >= 0) {
            x -= dx;
            y += dy;
            z -= atan_table[i];
        } else {
            x += dx;
            y -= dy;
            z += atan_table[i];
        }
    }
    *c = flip ? -x : x;
    *s = flip ? -y : y;
}

/* vectoring mode: drive y to zero; the accumulated angle is atan2(y, x), x becomes K^-1 * |v| */
static fix cordic_atan2(fix y, fix x, fix *magnitude) {
    fix z = 0;
    fix offset = 0;
    if (x < 0) {                       /* rotate into the right half plane first */
        offset = y >= 0 ? from_double(PI) : -from_double(PI);
        x = -x;
        y = -y;
    }
    for (int i = 0; i < ITER; i++) {
        fix dx = y >> i, dy = x >> i;
        if (y > 0) {
            x += dx;
            y -= dy;
            z += atan_table[i];
        } else {
            x -= dx;
            y += dy;
            z -= atan_table[i];
        }
    }
    *magnitude = fmul(x, cordic_k);
    return z + offset;
}

/* exp(x) = 2^k * exp(r), r in [-ln2/2, ln2/2], exp(r) from a 6-term Taylor series in fixed point */
static fix fexp(fix x) {
    fix ln2 = from_double(0.69314718055994530942);
    int k = (int)lround(to_double(x) / 0.69314718055994530942);
    fix r = fsub(x, (fix)((int64_t)k * ln2));
    fix term = ONE, sum = ONE;
    for (int n = 1; n <= 6; n++) {
        term = fdiv(fmul(term, r), from_int(n));
        sum = fadd(sum, term);
    }
    if (k >= 0) return k >= 15 ? FIX_MAX : sat((int64_t)sum << k);
    return sum >> (-k);
}

static void report(const char *name, fix got, double want) {
    char t[32];
    fix_to_text(got, t);
    double err = fabs(to_double(got) - want);
    printf("  %-22s %12s  libm %12.6f  error %.2e (%.1f LSB)\n", name, t, want, err, err * ONE);
}

int main(void) {
    printf("Fixed-point Q16.16 [%s]\n", NEPTUN);
    cordic_init();
    fix a = text_to_fix("3.14159"), b = text_to_fix("-2.5"), c = text_to_fix("0.0001");
    char ta[32], tb[32], tc[32];
    fix_to_text(a, ta);
    fix_to_text(b, tb);
    fix_to_text(c, tc);
    printf("format: %d integer bits (incl. sign), %d fraction bits\n", 32 - FRAC, FRAC);
    printf("  resolution 2^-%d = %.10f, range [%.5f, %.5f], about %.1f decimal digits after the point\n", FRAC,
           1.0 / ONE, to_double(FIX_MIN), to_double(FIX_MAX), FRAC * log10(2.0));
    for (int bits = 8; bits <= 24; bits += 8)
        printf("  Q%d.%d would give resolution %.3g and max %.6g\n", 32 - bits, bits, ldexp(1, -bits),
               ldexp(1, 31 - bits));
    printf("parsed: %s (raw 0x%08X), %s (raw 0x%08X), %s (raw %d)\n", ta, (unsigned)a, tb, (unsigned)b, tc, c);
    report("a + b", fadd(a, b), 3.14159 - 2.5);
    report("a * b", fmul(a, b), 3.14159 * -2.5);
    report("a / b", fdiv(a, b), 3.14159 / -2.5);
    report("1 / 3", fdiv(ONE, from_int(3)), 1.0 / 3);
    fix big = from_int(30000);
    char tbig[32];
    fix_to_text(fmul(big, big), tbig);
    printf("  saturation: 30000 * 30000 -> %s (max is %.5f)\n", tbig, to_double(FIX_MAX));
    fix_to_text(fadd(FIX_MAX, ONE), tbig);
    printf("  saturation: MAX + 1 -> %s\n", tbig);
    report("sqrt(2)", fsqrt(from_int(2)), sqrt(2.0));
    report("sqrt(12345.678)", fsqrt(from_double(12345.678)), sqrt(12345.678));
    report("sqrt(0.0001)", fsqrt(c), sqrt(to_double(c)));
    printf("  (0.0001 is stored as %d/65536 = %.7f, so the reference uses that quantised input)\n", c,
           to_double(c));
    double angles[] = {0.0, 0.5, 1.0, PI / 2, 2.5, -2.0, 4.0};
    printf("CORDIC sin/cos (%d iterations, K = %.6f):\n", ITER, to_double(cordic_k));
    for (int i = 0; i < 7; i++) {
        fix s, co;
        cordic_sincos(from_double(angles[i]), &s, &co);
        printf("  angle %8.5f: sin %9.5f (libm %9.5f)  cos %9.5f (libm %9.5f)\n", angles[i], to_double(s),
               sin(angles[i]), to_double(co), cos(angles[i]));
    }
    double vecs[][2] = {{3, 4}, {-1, 1}, {-5, -12}, {0.5, -0.25}};
    printf("CORDIC vectoring:\n");
    for (int i = 0; i < 4; i++) {
        fix mag;
        fix ang = cordic_atan2(from_double(vecs[i][1]), from_double(vecs[i][0]), &mag);
        printf("  (%5.2f, %5.2f): atan2 %9.5f (libm %9.5f)  |v| %9.5f (libm %9.5f)\n", vecs[i][0], vecs[i][1],
               to_double(ang), atan2(vecs[i][1], vecs[i][0]), to_double(mag), hypot(vecs[i][0], vecs[i][1]));
    }
    double ex[] = {-3.0, -0.5, 0.0, 1.0, 2.5, 7.0};
    for (int i = 0; i < 6; i++) {
        char name[24];
        snprintf(name, sizeof(name), "exp(%.1f)", ex[i]);
        report(name, fexp(from_double(ex[i])), exp(ex[i]));
    }
    printf("  (exp(7) is built as 2^10 * exp(r): the shift multiplies the series error by 1024,\n"
           "   so the relative error, %.1e, is what stays near the Q16.16 resolution)\n",
           fabs(to_double(fexp(from_int(7))) - exp(7.0)) / exp(7.0));
    /* first-order IIR low-pass y += alpha (x - y) on a noisy step, integers only */
    fix alpha = from_double(0.1), y = 0;
    unsigned seed = 7;
    printf("integer IIR low-pass on a noisy step (alpha 0.1):");
    for (int n = 0; n < 60; n++) {
        seed = seed * 1103515245u + 12345u;
        fix noise = (fix)((int)((seed >> 16) % 2001) - 1000) * (ONE / 5000);
        fix x = (n >= 10 ? from_int(1) : 0) + noise;
        y = fadd(y, fmul(alpha, fsub(x, y)));
        if (n % 10 == 9) printf(" n=%d:%.4f", n + 1, to_double(y));
    }
    printf("\ndone [%s]\n", NEPTUN);
    return 0;
}
