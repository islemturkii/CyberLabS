/* prog_086 - Pascal's triangle and binomial coefficients (WYEM7U)
 * Builds Pascal's triangle row by row, prints it centred, draws the
 * Sierpinski pattern of odd entries, computes C(n,k) by the
 * multiplicative formula without overflow, modulo a prime with Fermat
 * inverses and with Lucas' theorem for huge n, finds the exponent of a
 * prime in C(n,k) via Kummer's theorem (carries in base p), checks
 * hockey-stick and Vandermonde identities, and prints Catalan numbers
 * and central binomial coefficients. */
#include <stdio.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

#define ROWS 68

static uint64_t tri[ROWS][ROWS];

static void build_triangle(void) {
    for (int n = 0; n < ROWS; n++) {
        tri[n][0] = tri[n][n] = 1;
        for (int k = 1; k < n; k++) tri[n][k] = tri[n - 1][k - 1] + tri[n - 1][k];
    }
}

static void print_centered(int rows) {
    for (int n = 0; n < rows; n++) {
        int width = 0;
        char line[256];
        for (int k = 0; k <= n; k++) width += snprintf(line + width, sizeof(line) - width, k ? " %llu" : "%llu",
                                                       (unsigned long long)tri[n][k]);
        int pad = (60 - width) / 2;
        printf("  %*s%s\n", pad > 0 ? pad : 0, "", line);
    }
}

static void sierpinski(int rows) {
    for (int n = 0; n < rows; n++) {
        printf("  %*s", rows - n, "");
        for (int k = 0; k <= n; k++) printf("%c ", (n & k) == k ? '*' : ' ');   /* C(n,k) odd iff k subset of n */
        printf("\n");
    }
}

/* C(n,k) = prod (n-k+i)/i, dividing by the gcd first so intermediate values stay small */
static uint64_t gcd64(uint64_t a, uint64_t b) {
    while (b) {
        uint64_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static int binom_safe(uint64_t n, uint64_t k, uint64_t *out) {
    if (k > n) {
        *out = 0;
        return 1;
    }
    if (k > n - k) k = n - k;
    uint64_t r = 1;
    for (uint64_t i = 1; i <= k; i++) {
        uint64_t num = n - k + i, den = i;
        uint64_t g = gcd64(r, den);
        r /= g;
        den /= g;
        num /= den;                     /* den now divides num, because r * num / den is an integer */
        if (r > UINT64_MAX / num) return 0;
        r *= num;
    }
    *out = r;
    return 1;
}

static uint64_t powmod(uint64_t b, uint64_t e, uint64_t m) {
    uint64_t r = 1;
    b %= m;
    while (e) {
        if (e & 1) r = (unsigned __int128)r * b % m;
        b = (unsigned __int128)b * b % m;
        e >>= 1;
    }
    return r;
}

#define FMAX 200001
static uint64_t fact[FMAX], inv_fact[FMAX];

static void factorials_mod(uint64_t p, int n) {
    fact[0] = 1;
    for (int i = 1; i <= n; i++) fact[i] = fact[i - 1] * i % p;
    inv_fact[n] = powmod(fact[n], p - 2, p);           /* Fermat: a^(p-2) = a^-1 mod p */
    for (int i = n; i > 0; i--) inv_fact[i - 1] = inv_fact[i] * i % p;
}

static uint64_t binom_mod(int n, int k, uint64_t p) {
    if (k < 0 || k > n) return 0;
    return fact[n] * inv_fact[k] % p * inv_fact[n - k] % p;
}

/* small prime p: C(n,k) mod p = prod C(n_i, k_i) over base-p digits */
static uint64_t binom_small_mod(uint64_t n, uint64_t k, uint64_t p) {
    uint64_t r = 1;
    while (n || k) {
        uint64_t ni = n % p, ki = k % p;
        if (ki > ni) return 0;
        uint64_t c = 1;
        for (uint64_t i = 0; i < ki; i++) c = c * ((ni - i) % p) % p * powmod(i + 1, p - 2, p) % p;
        r = r * c % p;
        n /= p;
        k /= p;
    }
    return r;
}

/* Kummer: the exponent of p in C(n,k) is the number of carries when adding k and n-k in base p */
static int kummer(uint64_t n, uint64_t k, uint64_t p) {
    uint64_t a = k, b = n - k;
    int carries = 0, carry = 0;
    while (a || b || carry) {
        uint64_t s = a % p + b % p + carry;
        carry = s >= p;
        carries += carry;
        a /= p;
        b /= p;
    }
    return carries;
}

static int legendre_exponent(uint64_t n, uint64_t p) {   /* exponent of p in n! */
    int e = 0;
    while (n) {
        n /= p;
        e += (int)n;
    }
    return e;
}


/* Singmaster's problem: how often can a number occur in Pascal's triangle? (entries 1 < x <= LIM) */
#define LIM 1000000
static unsigned char occurrences[LIM + 1];

static void singmaster(void) {
    for (uint64_t x = 2; x <= LIM; x++) occurrences[x] = 2;       /* C(x,1) and C(x,x-1) */
    occurrences[2] = 1;                                             /* C(2,1) is the same entry twice */
    for (uint64_t k = 2;; k++) {
        uint64_t c;
        if (!binom_safe(2 * k, k, &c) || c > LIM) break;
        for (uint64_t n = 2 * k;; n++) {
            if (!binom_safe(n, k, &c) || c > LIM) break;
            if (n - k == 1) continue;                               /* already counted as C(n,1) */
            occurrences[c] += (n == 2 * k) ? 1 : 2;
        }
    }
    printf("numbers up to %d occurring at least 6 times in Pascal's triangle:\n", LIM);
    for (uint64_t x = 2; x <= LIM; x++)
        if (occurrences[x] >= 6) printf("  %llu occurs %d times\n", (unsigned long long)x, occurrences[x]);
}

/* the number of odd entries in row n is 2^(number of 1 bits of n) (a corollary of Lucas' theorem) */
static void odd_counts(void) {
    int ok = 1;
    for (int n = 0; n < ROWS; n++) {
        int odd = 0;
        for (int k = 0; k <= n; k++) odd += (int)(tri[n][k] & 1);
        if (odd != 1 << __builtin_popcount((unsigned)n)) ok = 0;
    }
    printf("odd entries in row n equal 2^popcount(n) for all %d rows: %s\n", ROWS, ok ? "yes" : "no");
}

int main(void) {
    printf("Pascal's triangle and binomials [%s]\n", NEPTUN);
    build_triangle();
    print_centered(11);
    /* a single row without the rest of the triangle: C(n,k+1) = C(n,k) * (n-k) / (k+1) */
    printf("row 20 by the multiplicative recurrence:");
    uint64_t c = 1;
    int row_ok = 1;
    for (int k = 0; k <= 20; k++) {
        printf(" %llu", (unsigned long long)c);
        if (c != tri[20][k]) row_ok = 0;
        c = c * (20 - k) / (k + 1);
    }
    printf("  (%s)\n", row_ok ? "matches" : "MISMATCH");
    printf("odd entries (Sierpinski triangle), 32 rows:\n");
    sierpinski(32);
    printf("row sums are powers of two:");
    for (int n = 0; n <= 10; n++) {
        uint64_t s = 0;
        for (int k = 0; k <= n; k++) s += tri[n][k];
        printf(" %llu", (unsigned long long)s);
    }
    printf("\nlargest exact row in 64 bits: C(67,33) = %llu\n", (unsigned long long)tri[67][33]);
    uint64_t v;
    int ok = binom_safe(67, 33, &v);
    printf("  multiplicative formula agrees: %s; C(68,34) %s\n", ok && v == tri[67][33] ? "yes" : "no",
           binom_safe(68, 34, &v) ? "fits" : "overflows");
    binom_safe(1000000, 3, &v);
    printf("  C(10^6, 3) = %llu\n", (unsigned long long)v);
    binom_safe(100, 10, &v);
    printf("  C(100, 10) = %llu\n", (unsigned long long)v);

    const uint64_t P = 1000000007ULL;
    factorials_mod(P, 200000);
    printf("C(200000, 100000) mod 1e9+7 = %llu\n", (unsigned long long)binom_mod(200000, 100000, P));
    uint64_t p7 = 1, p13 = 1;
    for (int i = 0; i < 20; i++) p7 *= 7;
    for (int i = 0; i < 15; i++) p13 *= 13;
    /* 7^20 - 1 has every base-7 digit equal to 6, so no C(n, k) with that n is divisible by 7 */
    uint64_t ln[] = {1000000000000000000ULL, p7 - 1, p13 - 1, 1000000000000000000ULL};
    uint64_t lk[] = {1000000000ULL, 123456789ULL, 987654321ULL, 999999999999999999ULL};
    for (int i = 0; i < 4; i++)
        printf("C(%llu, %llu) by Lucas: mod 7 = %llu, mod 13 = %llu\n", (unsigned long long)ln[i],
               (unsigned long long)lk[i], (unsigned long long)binom_small_mod(ln[i], lk[i], 7),
               (unsigned long long)binom_small_mod(ln[i], lk[i], 13));
    int lucas_ok = 1;
    for (int n = 0; n < 60; n++)
        for (int k = 0; k <= n; k++)
            if (binom_small_mod(n, k, 5) != tri[n][k] % 5) lucas_ok = 0;
    printf("Lucas' theorem matches the triangle mod 5 for n < 60: %s\n", lucas_ok ? "yes" : "no");
    int kummer_ok = 1;
    for (int n = 1; n < 60; n++)
        for (int k = 0; k <= n; k++) {
            int expected = legendre_exponent(n, 3) - legendre_exponent(k, 3) - legendre_exponent(n - k, 3);
            if (kummer(n, k, 3) != expected) kummer_ok = 0;
        }
    printf("Kummer carries equal Legendre exponents (p = 3, n < 60): %s\n", kummer_ok ? "yes" : "no");
    printf("  power of 2 dividing C(100,50): 2^%d; of 5: 5^%d\n", kummer(100, 50, 2), kummer(100, 50, 5));
    int hockey = 1, vander = 1;
    for (int n = 0; n < 40; n++)
        for (int r = 0; r <= n; r++) {
            uint64_t s = 0;
            for (int i = r; i <= n; i++) s += tri[i][r];
            if (s != tri[n + 1][r + 1]) hockey = 0;
        }
    for (int m = 0; m < 25; m++)
        for (int n = 0; n < 25; n++)
            for (int r = 0; r <= m + n; r++) {
                uint64_t s = 0;
                for (int k = 0; k <= r; k++)
                    if (k <= m && r - k <= n) s += tri[m][k] * tri[n][r - k];
                if (s != tri[m + n][r]) vander = 0;
            }
    printf("hockey-stick sum_{i=r..n} C(i,r) = C(n+1,r+1): %s; Vandermonde: %s\n", hockey ? "holds" : "fails",
           vander ? "holds" : "fails");
    odd_counts();
    singmaster();
    printf("Catalan numbers C(2n,n)/(n+1):");
    for (int n = 0; n <= 15; n++) printf(" %llu", (unsigned long long)(tri[2 * n][n] / (n + 1)));
    printf("\ncentral binomials C(2n,n):");
    for (int n = 0; n <= 12; n++) printf(" %llu", (unsigned long long)tri[2 * n][n]);
    printf("\ndone [%s]\n", NEPTUN);
    return 0;
}
