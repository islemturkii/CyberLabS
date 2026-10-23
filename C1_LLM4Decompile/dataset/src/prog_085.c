/* prog_085 - Fibonacci numbers by many methods (WYEM7U)
 * Naive recursion (call counting), memoisation, iteration, 2x2 matrix
 * exponentiation by squaring, fast doubling, Binet's formula (and where
 * double precision breaks), Fibonacci modulo m with the Pisano period,
 * the last digits of huge indices, Cassini's and d'Ocagne's identities,
 * gcd(F_m, F_n) = F_gcd(m,n), and general linear recurrences (Tribonacci,
 * Pell) via a k x k companion matrix. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

typedef unsigned __int128 u128;

static long calls;

static uint64_t fib_naive(int n) {
    calls++;
    return n < 2 ? (uint64_t)n : fib_naive(n - 1) + fib_naive(n - 2);
}

static uint64_t memo[94];

static uint64_t fib_memo(int n) {
    calls++;
    if (n < 2) return (uint64_t)n;
    if (memo[n]) return memo[n];
    return memo[n] = fib_memo(n - 1) + fib_memo(n - 2);
}

static uint64_t fib_iter(int n) {
    uint64_t a = 0, b = 1;
    for (int i = 0; i < n; i++) {
        uint64_t t = a + b;
        a = b;
        b = t;
    }
    return a;
}

typedef struct {
    uint64_t a, b, c, d;     /* [[a b] [c d]] */
} M2;

static uint64_t mulmod(uint64_t x, uint64_t y, uint64_t m) { return m ? (uint64_t)((u128)x * y % m) : x * y; }

static M2 m2_mul(M2 x, M2 y, uint64_t m) {
    M2 r;
    r.a = mulmod(x.a, y.a, m) + mulmod(x.b, y.c, m);
    r.b = mulmod(x.a, y.b, m) + mulmod(x.b, y.d, m);
    r.c = mulmod(x.c, y.a, m) + mulmod(x.d, y.c, m);
    r.d = mulmod(x.c, y.b, m) + mulmod(x.d, y.d, m);
    if (m) {
        r.a %= m;
        r.b %= m;
        r.c %= m;
        r.d %= m;
    }
    return r;
}

/* [[1 1][1 0]]^n = [[F(n+1) F(n)][F(n) F(n-1)]]; modulus 0 means plain 64-bit arithmetic */
static uint64_t fib_matrix(uint64_t n, uint64_t m, int *mults) {
    M2 result = {1, 0, 0, 1}, base = {1, 1, 1, 0};
    *mults = 0;
    while (n) {
        if (n & 1) {
            result = m2_mul(result, base, m);
            (*mults)++;
        }
        base = m2_mul(base, base, m);
        (*mults)++;
        n >>= 1;
    }
    return result.b;
}

/* fast doubling: F(2k) = F(k)(2F(k+1) - F(k)), F(2k+1) = F(k)^2 + F(k+1)^2 (mod m) */
static void fib_doubling(uint64_t n, uint64_t m, uint64_t *fn, uint64_t *fn1) {
    if (n == 0) {
        *fn = 0;
        *fn1 = 1 % m;
        return;
    }
    uint64_t a, b;
    fib_doubling(n >> 1, m, &a, &b);
    uint64_t c = mulmod(a, (2 * b % m + m - a) % m, m);
    uint64_t d = (mulmod(a, a, m) + mulmod(b, b, m)) % m;
    if (n & 1) {
        *fn = d;
        *fn1 = (c + d) % m;
    } else {
        *fn = c;
        *fn1 = d;
    }
}

static double binet(int n) {
    double phi = (1 + sqrt(5.0)) / 2, psi = (1 - sqrt(5.0)) / 2;
    return (pow(phi, n) - pow(psi, n)) / sqrt(5.0);
}

static uint64_t pisano(uint64_t m) {
    uint64_t a = 0, b = 1;
    for (uint64_t i = 1; i <= 6 * m + 2; i++) {
        uint64_t t = (a + b) % m;
        a = b;
        b = t;
        if (a == 0 && b == 1) return i;
    }
    return 0;
}

static uint64_t gcd_u(uint64_t a, uint64_t b) {
    while (b) {
        uint64_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

/* k-term linear recurrence x(n) = c0 x(n-1) + ... via companion matrix power (mod m) */
#define K 4
static void mat_mul_k(uint64_t A[K][K], uint64_t B[K][K], uint64_t C[K][K], int k, uint64_t m) {
    uint64_t T[K][K];
    for (int i = 0; i < k; i++)
        for (int j = 0; j < k; j++) {
            uint64_t s = 0;
            for (int t = 0; t < k; t++) s = (s + mulmod(A[i][t], B[t][j], m)) % m;
            T[i][j] = s;
        }
    memcpy(C, T, sizeof(T));
}

static uint64_t linear_recurrence(const uint64_t *coef, const uint64_t *init, int k, uint64_t n, uint64_t m) {
    if (n < (uint64_t)k) return init[n] % m;
    uint64_t C[K][K] = {{0}}, R[K][K] = {{0}};
    for (int j = 0; j < k; j++) C[0][j] = coef[j] % m;
    for (int i = 1; i < k; i++) C[i][i - 1] = 1;
    for (int i = 0; i < k; i++) R[i][i] = 1;
    uint64_t e = n - (k - 1);
    while (e) {
        if (e & 1) mat_mul_k(R, C, R, k, m);
        mat_mul_k(C, C, C, k, m);
        e >>= 1;
    }
    uint64_t s = 0;      /* state vector is (x(k-1), ..., x(0)) */
    for (int j = 0; j < k; j++) s = (s + mulmod(R[0][j], init[k - 1 - j], m)) % m;
    return s;
}


static uint64_t lucas(int n) { return n == 0 ? 2 : fib_iter(n - 1) + fib_iter(n + 1); }

/* ratios F(n+1)/F(n) approach phi with error alternating in sign and shrinking by phi^2 */
static void golden_ratio(void) {
    double phi = (1 + sqrt(5.0)) / 2;
    printf("F(n+1)/F(n) - phi:");
    for (int n = 1; n <= 31; n += 5) printf(" n=%d:%+.2e", n, (double)fib_iter(n + 1) / fib_iter(n) - phi);
    printf("\nLucas L(0..10):");
    for (int n = 0; n <= 10; n++) printf(" %llu", (unsigned long long)lucas(n));
    int ok = 1;
    for (int n = 1; n <= 45; n++)
        if (fib_iter(2 * n) != fib_iter(n) * lucas(n)) ok = 0;
    printf("\n  F(2n) = F(n) L(n) for n <= 45: %s\n", ok ? "holds" : "FAILS");
}

int main(void) {
    printf("Fibonacci methods [%s]\n", NEPTUN);
    printf("F(0..19):");
    for (int n = 0; n < 20; n++) printf(" %llu", (unsigned long long)fib_iter(n));
    printf("\n");
    /* naive recursion makes 2 F(n+1) - 1 calls, which itself grows like phi^n */
    printf("  n   naive        calls     memo calls  iterative\n");
    for (int n = 10; n <= 30; n += 10) {
        calls = 0;
        uint64_t v = fib_naive(n);
        long naive_calls = calls;
        memset(memo, 0, sizeof(memo));
        calls = 0;
        uint64_t w = fib_memo(n);
        printf("  %2d  %-10llu %9ld  %10ld  %llu %s\n", n, (unsigned long long)v, naive_calls, calls,
               (unsigned long long)fib_iter(n), v == w ? "" : "MISMATCH");
    }
    int mults;
    uint64_t f93 = fib_matrix(93, 0, &mults);
    printf("F(93) = %llu by matrix power (%d 2x2 products), iterative %llu\n", (unsigned long long)f93, mults,
           (unsigned long long)fib_iter(93));
    printf("F(94) overflows 64 bits: iterative wraps to %llu\n", (unsigned long long)fib_iter(94));
    printf("Binet in double precision:\n");
    int first_bad = -1;
    for (int n = 0; n <= 93; n++) {
        double b = binet(n);
        uint64_t exact = fib_iter(n);
        if (first_bad < 0 && (uint64_t)llround(b) != exact) first_bad = n;
    }
    printf("  exact through n = %d, first wrong at n = %d: Binet %.0f vs %llu\n", first_bad - 1, first_bad,
           binet(first_bad), (unsigned long long)fib_iter(first_bad));
    const uint64_t MOD = 1000000007ULL;
    uint64_t big[] = {1000ULL, 1000000ULL, 1000000000000ULL, 1000000000000000000ULL};
    for (int i = 0; i < 4; i++) {
        uint64_t fn, fn1;
        fib_doubling(big[i], MOD, &fn, &fn1);
        uint64_t mm = fib_matrix(big[i], MOD, &mults);
        printf("F(%llu) mod 1e9+7 = %llu (doubling) %llu (matrix, %d products)\n", (unsigned long long)big[i],
               (unsigned long long)fn, (unsigned long long)mm, mults);
    }
    printf("Pisano periods:");
    uint64_t mods[] = {2, 3, 5, 7, 10, 11, 100, 1000, 2026};
    for (int i = 0; i < 9; i++) printf(" pi(%llu)=%llu", (unsigned long long)mods[i], (unsigned long long)pisano(mods[i]));
    printf("\n");
    uint64_t p10 = pisano(10);
    uint64_t huge = 1000000000000000000ULL;
    uint64_t last;
    uint64_t dummy;
    fib_doubling(huge % p10, 10, &last, &dummy);
    printf("last digit of F(10^18) via the period 60: %llu\n", (unsigned long long)last);
    int ok_cassini = 1, ok_gcd = 1;
    for (int n = 1; n < 60; n++) {
        __int128 lhs = (__int128)fib_iter(n + 1) * fib_iter(n - 1) - (__int128)fib_iter(n) * fib_iter(n);
        if (lhs != (n % 2 ? -1 : 1)) ok_cassini = 0;
    }
    for (int m = 1; m < 60; m++)
        for (int n = 1; n < 60; n++)
            if (gcd_u(fib_iter(m), fib_iter(n)) != fib_iter((int)gcd_u(m, n))) ok_gcd = 0;
    printf("Cassini F(n+1)F(n-1) - F(n)^2 = (-1)^n for n < 60: %s\n", ok_cassini ? "holds" : "FAILS");
    printf("gcd(F(m), F(n)) = F(gcd(m, n)) for m, n < 60: %s\n", ok_gcd ? "holds" : "FAILS");
    int ok_ocagne = 1;
    for (int m = 1; m < 40; m++)
        for (int n = 1; n < 40; n++) {
            __int128 l = (__int128)fib_iter(m) * fib_iter(n + 1) - (__int128)fib_iter(m + 1) * fib_iter(n);
            __int128 r = ((n % 2) ? -1 : 1) * (__int128)(m >= n ? fib_iter(m - n) : fib_iter(n - m)) *
                         ((m < n && (n - m) % 2 == 0) ? -1 : 1);
            if (l != r) ok_ocagne = 0;
        }
    printf("d'Ocagne F(m)F(n+1) - F(m+1)F(n) = (-1)^n F(m-n): %s\n", ok_ocagne ? "holds" : "FAILS");
    golden_ratio();
    uint64_t trib_c[] = {1, 1, 1}, trib_i[] = {0, 0, 1};
    uint64_t pell_c[] = {2, 1}, pell_i[] = {0, 1};
    printf("Tribonacci T(0..12):");
    for (uint64_t n = 0; n <= 12; n++) printf(" %llu", (unsigned long long)linear_recurrence(trib_c, trib_i, 3, n, MOD));
    printf("\nPell P(0..12):");
    for (uint64_t n = 0; n <= 12; n++) printf(" %llu", (unsigned long long)linear_recurrence(pell_c, pell_i, 2, n, MOD));
    printf("\nT(10^15) mod 1e9+7 = %llu, P(10^15) mod 1e9+7 = %llu\n",
           (unsigned long long)linear_recurrence(trib_c, trib_i, 3, 1000000000000000ULL, MOD),
           (unsigned long long)linear_recurrence(pell_c, pell_i, 2, 1000000000000000ULL, MOD));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
