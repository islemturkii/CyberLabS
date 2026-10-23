/* prog_078 - Inside IEEE-754 floating point (WYEM7U)
 * Decomposes binary32 and binary64 values into sign, exponent and
 * fraction fields, classifies them (zero, subnormal, normal, infinity,
 * NaN), shows ULP spacing and nextafter steps, demonstrates rounding
 * effects (0.1 + 0.2, catastrophic cancellation, non-associativity),
 * Kahan compensated summation, exact conversion of a double to decimal
 * text using big-integer digit arithmetic, and a manual float16 encoder. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <float.h>

static const char NEPTUN[] = "WYEM7U";

static uint32_t bits32(float f) {
    uint32_t u;
    memcpy(&u, &f, 4);
    return u;
}

static uint64_t bits64(double d) {
    uint64_t u;
    memcpy(&u, &d, 8);
    return u;
}

static double from_bits64(uint64_t u) {
    double d;
    memcpy(&d, &u, 8);
    return d;
}

static const char *classify64(uint64_t u) {
    uint64_t e = (u >> 52) & 0x7FF, m = u & 0xFFFFFFFFFFFFFULL;
    if (e == 0) return m ? "subnormal" : "zero";
    if (e == 0x7FF) return m ? ((m >> 51) ? "quiet NaN" : "signalling NaN") : "infinity";
    return "normal";
}

static void show64(const char *label, double d) {
    uint64_t u = bits64(d);
    int sign = (int)(u >> 63);
    int exp = (int)((u >> 52) & 0x7FF);
    uint64_t frac = u & 0xFFFFFFFFFFFFFULL;
    printf("  %-14s %016llX  s=%d e=%4d (unbiased %5d) f=%013llX  %s\n", label, (unsigned long long)u, sign, exp,
           exp ? exp - 1023 : (frac ? -1022 : 0), (unsigned long long)frac, classify64(u));
}

static void show32(const char *label, float f) {
    uint32_t u = bits32(f);
    printf("  %-14s %08X          s=%d e=%3d (unbiased %4d) f=%06X\n", label, u, (int)(u >> 31),
           (int)((u >> 23) & 0xFF), (int)((u >> 23) & 0xFF) - 127, u & 0x7FFFFF);
}

static double ulp(double x) {
    double next = nextafter(fabs(x), INFINITY);
    return next - fabs(x);
}

/* exact decimal expansion of a finite double: value = m * 2^e, done with decimal digit arrays */
static void exact_decimal(double d, char *out) {
    uint64_t u = bits64(d);
    int exp = (int)((u >> 52) & 0x7FF);
    uint64_t m = u & 0xFFFFFFFFFFFFFULL;
    if (exp) m |= 1ULL << 52;
    else exp = 1;
    exp -= 1075;                                   /* value = m * 2^exp */
    int digits[1200];
    int nd = 0;
    while (m) {
        digits[nd++] = (int)(m % 10);
        m /= 10;
    }
    if (nd == 0) digits[nd++] = 0;
    int scale = 0;                                 /* number of decimal places */
    for (; exp > 0; exp--) {                       /* multiply by 2 */
        int carry = 0;
        for (int i = 0; i < nd; i++) {
            int v = digits[i] * 2 + carry;
            digits[i] = v % 10;
            carry = v / 10;
        }
        if (carry) digits[nd++] = carry;
    }
    for (; exp < 0; exp++) {                       /* divide by 2 = multiply by 5, shift decimal point */
        int carry = 0;
        for (int i = 0; i < nd; i++) {
            int v = digits[i] * 5 + carry;
            digits[i] = v % 10;
            carry = v / 10;
        }
        while (carry) {
            digits[nd++] = carry % 10;
            carry /= 10;
        }
        scale++;
    }
    while (nd <= scale) digits[nd++] = 0;
    int k = 0;
    if (u >> 63) out[k++] = '-';
    for (int i = nd - 1; i >= scale; i--) out[k++] = (char)('0' + digits[i]);
    if (scale > 0) {
        out[k++] = '.';
        int last = 0;
        for (int i = 0; i < scale; i++)
            if (digits[i]) {
                last = i;
                break;
            }
        for (int i = scale - 1; i >= last; i--) out[k++] = (char)('0' + digits[i]);
    }
    out[k] = '\0';
}

static double naive_sum(const double *v, int n) {
    double s = 0;
    for (int i = 0; i < n; i++) s += v[i];
    return s;
}

static double kahan_sum(const double *v, int n) {
    double s = 0, c = 0;
    for (int i = 0; i < n; i++) {
        double y = v[i] - c;
        double t = s + y;
        c = (t - s) - y;
        s = t;
    }
    return s;
}

/* round-to-nearest-even conversion of a float to IEEE binary16 */
static uint16_t to_half(float f) {
    uint32_t x = bits32(f);
    uint32_t sign = (x >> 16) & 0x8000;
    int exp = (int)((x >> 23) & 0xFF) - 127 + 15;
    uint32_t mant = x & 0x7FFFFF;
    if (((x >> 23) & 0xFF) == 0xFF) return (uint16_t)(sign | 0x7C00 | (mant ? 0x200 : 0));
    if (exp >= 31) return (uint16_t)(sign | 0x7C00);              /* overflow to infinity */
    if (exp <= 0) {
        if (exp < -10) return (uint16_t)sign;                        /* underflow to zero */
        mant |= 0x800000;
        int shift = 14 - exp;
        uint32_t half = mant >> shift;
        uint32_t rem = mant & ((1u << shift) - 1), mid = 1u << (shift - 1);
        if (rem > mid || (rem == mid && (half & 1))) half++;
        return (uint16_t)(sign | half);
    }
    uint32_t half = (uint32_t)(exp << 10) | (mant >> 13);
    uint32_t rem = mant & 0x1FFF;
    if (rem > 0x1000 || (rem == 0x1000 && (half & 1))) half++;   /* may carry into the exponent: fine */
    return (uint16_t)(sign | half);
}

static double from_half(uint16_t h) {
    int exp = (h >> 10) & 0x1F, mant = h & 0x3FF;
    double v;
    if (exp == 0) v = ldexp(mant, -24);
    else if (exp == 31) v = mant ? NAN : INFINITY;
    else v = ldexp(mant | 0x400, exp - 25);
    return (h & 0x8000) ? -v : v;
}


/* maps doubles to integers whose order matches the numeric order (two's complement trick) */
static int64_t ordered(double d) {
    int64_t i;
    memcpy(&i, &d, 8);
    return i < 0 ? INT64_MIN - i : i;
}

static uint64_t ulp_distance(double a, double b) {
    int64_t x = ordered(a), y = ordered(b);
    return x > y ? (uint64_t)(x - y) : (uint64_t)(y - x);
}

static void compare_close(double a, double b) {
    uint64_t d = ulp_distance(a, b);
    double scale = fmax(fabs(a), fabs(b));
    double rel = scale > 0 ? fabs(a - b) / scale : 0.0;
    printf("  %-24.17g vs %-24.17g ulps %-20llu rel %.3g -> %s\n", a, b, (unsigned long long)d, rel,
           d <= 4 ? "equal within 4 ulps" : "different");
}

/* shortest %.*g precision that reads back to the identical double */
static int shortest_digits(double d) {
    char buf[64];
    for (int p = 1; p <= 17; p++) {
        snprintf(buf, sizeof(buf), "%.*g", p, d);
        double back;
        sscanf(buf, "%lf", &back);
        if (back == d) return p;
    }
    return 17;
}

int main(void) {
    printf("IEEE-754 inspection [%s]\n", NEPTUN);
    printf("binary64 fields:\n");
    show64("1.0", 1.0);
    show64("-2.5", -2.5);
    show64("0.1", 0.1);
    show64("DBL_MAX", DBL_MAX);
    show64("DBL_MIN", DBL_MIN);
    show64("min subnormal", from_bits64(1));
    show64("-0.0", -0.0);
    show64("+inf", INFINITY);
    show64("NaN", from_bits64(0x7FF8000000000000ULL));
    printf("binary32 fields:\n");
    show32("1.0f", 1.0f);
    show32("0.1f", 0.1f);
    show32("16777217f", 16777217.0f);
    printf("  16777217 as float rounds to %.1f (24-bit significand)\n", (double)16777217.0f);

    printf("ulp spacing:\n");
    double xs[] = {1.0, 1000.0, 1e16, 1e-300, 5e-324};
    for (int i = 0; i < 5; i++) printf("  ulp(%g) = %.6g\n", xs[i], ulp(xs[i]));
    double d = 1.0;
    printf("  steps above 1.0:");
    for (int i = 0; i < 3; i++) {
        d = nextafter(d, 2.0);
        printf(" %.17g", d);
    }
    printf("\n  DBL_EPSILON = %.17g\n", DBL_EPSILON);

    char buf[1200];
    exact_decimal(0.1, buf);
    printf("exact value of 0.1  = %s\n", buf);
    exact_decimal(0.1 + 0.2, buf);
    printf("exact value of 0.1+0.2 = %s\n", buf);
    exact_decimal(0.3, buf);
    printf("exact value of 0.3  = %s\n", buf);
    printf("  0.1 + 0.2 == 0.3 ? %s\n", 0.1 + 0.2 == 0.3 ? "yes" : "no");
    exact_decimal(1e23, buf);
    printf("exact value of 1e23 = %s\n", buf);

    double a = 1e16, b = -1e16, c = 1.0;
    printf("associativity: (a+b)+c = %.1f, a+(b+c) = %.1f\n", (a + b) + c, a + (b + c));
    double x = 1e-8;
    double bad = (1 - cos(x)) / (x * x), good = 2 * sin(x / 2) * sin(x / 2) / (x * x);
    printf("cancellation: (1-cos x)/x^2 at x=1e-8: naive %.10f, rewritten %.10f (limit 0.5)\n", bad, good);

    static double v[100001];
    v[0] = 1.0;
    for (int i = 1; i <= 100000; i++) v[i] = 1e-16;
    printf("sum of 1 + 100000 x 1e-16: naive %.17g, Kahan %.17g, exact 1.00000000001\n", naive_sum(v, 100001),
           kahan_sum(v, 100001));

    float hs[] = {1.0f, 0.1f, 65504.0f, 65520.0f, 6.1e-5f, 6e-8f, 2.0e-8f, -3.14159f, 2049.0f, 2051.0f};
    printf("binary16 conversion (round to nearest even):\n");
    for (int i = 0; i < 10; i++) {
        uint16_t h = to_half(hs[i]);
        printf("  %-12g -> %04X -> %.10g\n", (double)hs[i], h, from_half(h));
    }
    printf("ULP-based comparison:\n");
    compare_close(0.1 + 0.2, 0.3);
    compare_close(1.0, nextafter(1.0, 0.0));
    compare_close(-0.0, 0.0);
    compare_close(1e-310, -1e-310);
    compare_close(100.0, 100.0000001);
    printf("shortest round-trip digits: 0.1 -> %d, 1/3 -> %d, 2^-30 -> %d, 123456789.0 -> %d\n",
           shortest_digits(0.1), shortest_digits(1.0 / 3), shortest_digits(ldexp(1, -30)),
           shortest_digits(123456789.0));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
