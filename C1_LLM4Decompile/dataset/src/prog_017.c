/* prog_017 - Prime number observatory (WYEM7U)
 * Sieve of Eratosthenes, segmented counting, twin and cousin primes,
 * prime gaps, Goldbach decompositions, Euler's totient sieve, trial
 * factorisation and a deterministic Miller-Rabin test for 32-bit values. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define LIMIT 20000

static unsigned char composite[LIMIT + 1];
static int primes[LIMIT];
static int nprimes;
static int phi[LIMIT + 1];

static void sieve(void) {
    memset(composite, 0, sizeof(composite));
    composite[0] = 1;
    composite[1] = 1;
    for (int i = 2; (long)i * i <= LIMIT; i++) {
        if (composite[i]) continue;
        for (int j = i * i; j <= LIMIT; j += i) composite[j] = 1;
    }
    nprimes = 0;
    for (int i = 2; i <= LIMIT; i++)
        if (!composite[i]) primes[nprimes++] = i;
}

static int is_prime_small(int n) {
    return n >= 2 && n <= LIMIT && !composite[n];
}

static void totient_sieve(void) {
    for (int i = 0; i <= LIMIT; i++) phi[i] = i;
    for (int i = 2; i <= LIMIT; i++) {
        if (phi[i] != i) continue;
        for (int j = i; j <= LIMIT; j += i) phi[j] -= phi[j] / i;
    }
}

static unsigned long long mulmod(unsigned long long a, unsigned long long b, unsigned long long m) {
    /* 128-bit intermediate avoids overflow for 64-bit moduli */
    return (unsigned long long)(((unsigned __int128)a * b) % m);
}

static unsigned long long powmod(unsigned long long b, unsigned long long e, unsigned long long m) {
    unsigned long long r = 1;
    b %= m;
    while (e) {
        if (e & 1) r = mulmod(r, b, m);
        b = mulmod(b, b, m);
        e >>= 1;
    }
    return r;
}

static int miller_rabin(unsigned long long n) {
    if (n < 2) return 0;
    /* this base set is deterministic for every 64-bit n */
    static const unsigned long long bases[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
    for (int i = 0; i < 12; i++) {
        if (n == bases[i]) return 1;
        if (n % bases[i] == 0) return 0;
    }
    unsigned long long d = n - 1;
    int s = 0;
    while ((d & 1) == 0) {
        d >>= 1;
        s++;
    }
    for (int i = 0; i < 12; i++) {
        unsigned long long x = powmod(bases[i], d, n);
        if (x == 1 || x == n - 1) continue;
        int witness = 1;
        for (int r = 1; r < s; r++) {
            x = mulmod(x, x, n);
            if (x == n - 1) {
                witness = 0;
                break;
            }
        }
        if (witness) return 0;
    }
    return 1;
}

static int factorise(unsigned long long n, unsigned long long *f, int *e) {
    int k = 0;
    for (int i = 0; i < nprimes && (unsigned long long)primes[i] * primes[i] <= n; i++) {
        unsigned long long p = (unsigned long long)primes[i];
        if (n % p) continue;
        f[k] = p;
        e[k] = 0;
        while (n % p == 0) {
            n /= p;
            e[k]++;
        }
        k++;
    }
    if (n > 1) {
        f[k] = n;
        e[k] = 1;
        k++;
    }
    return k;
}

static void print_factorisation(unsigned long long n) {
    unsigned long long f[32];
    int e[32];
    int k = factorise(n, f, e);
    printf("%llu =", n);
    for (int i = 0; i < k; i++) {
        printf(i ? " * %llu" : " %llu", f[i]);
        if (e[i] > 1) printf("^%d", e[i]);
    }
    printf("\n");
}

static int count_pairs(int gap, int upto) {
    int c = 0;
    for (int i = 0; i + 1 < nprimes && primes[i] <= upto; i++)
        if (is_prime_small(primes[i] + gap) && primes[i] + gap <= upto) c++;
    return c;
}

static void largest_gaps(int upto) {
    int best = 0, where = 0;
    for (int i = 1; i < nprimes && primes[i] <= upto; i++) {
        int g = primes[i] - primes[i - 1];
        if (g > best) {
            best = g;
            where = primes[i - 1];
        }
    }
    printf("largest gap below %d: %d after %d\n", upto, best, where);
}

static int goldbach(int even, int *p, int *q) {
    for (int i = 0; i < nprimes && primes[i] <= even / 2; i++) {
        if (is_prime_small(even - primes[i])) {
            *p = primes[i];
            *q = even - primes[i];
            return 1;
        }
    }
    return 0;
}

static int goldbach_ways(int even) {
    int c = 0;
    for (int i = 0; i < nprimes && primes[i] <= even / 2; i++)
        if (is_prime_small(even - primes[i])) c++;
    return c;
}

static int count_upto(int x) {
    int lo = 0, hi = nprimes;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (primes[mid] <= x) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

static long long sum_phi(int n) {
    long long s = 0;
    for (int i = 1; i <= n; i++) s += phi[i];
    return s;
}

/* Lucas-Lehmer test for Mersenne numbers 2^p - 1 with p < 62 */
static int lucas_lehmer(int p) {
    if (p == 2) return 1;
    unsigned long long m = (1ULL << p) - 1;
    unsigned long long s = 4;
    for (int i = 0; i < p - 2; i++) {
        s = mulmod(s, s, m);
        s = (s + m - 2) % m;
    }
    return s == 0;
}

static int reverse_digits(int n) {
    int r = 0;
    while (n > 0) {
        r = r * 10 + n % 10;
        n /= 10;
    }
    return r;
}

static int palindromic_primes(int upto, int show) {
    int c = 0;
    printf("palindromic primes:");
    for (int i = 0; i < nprimes && primes[i] <= upto; i++) {
        if (reverse_digits(primes[i]) == primes[i]) {
            if (c < show) printf(" %d", primes[i]);
            c++;
        }
    }
    printf("  (%d below %d)\n", c, upto);
    return c;
}

static int emirps(int upto) {
    int c = 0;
    for (int i = 0; i < nprimes && primes[i] <= upto; i++) {
        int r = reverse_digits(primes[i]);
        if (r != primes[i] && is_prime_small(r)) c++;
    }
    return c;
}

int main(void) {
    printf("Prime number observatory [%s]\n", NEPTUN);
    sieve();
    totient_sieve();
    printf("primes up to %d: %d\n", LIMIT, nprimes);
    printf("first 15:");
    for (int i = 0; i < 15; i++) printf(" %d", primes[i]);
    printf("\nlast 5:");
    for (int i = nprimes - 5; i < nprimes; i++) printf(" %d", primes[i]);
    printf("\n");

    int checkpoints[] = {10, 100, 1000, 10000, 20000};
    for (int i = 0; i < 5; i++) printf("pi(%d) = %d\n", checkpoints[i], count_upto(checkpoints[i]));

    printf("twin pairs below 10000: %d\n", count_pairs(2, 10000));
    printf("cousin pairs below 10000: %d\n", count_pairs(4, 10000));
    printf("sexy pairs below 10000: %d\n", count_pairs(6, 10000));
    largest_gaps(1000);
    largest_gaps(20000);

    int evens[] = {28, 100, 998, 4096, 19998};
    for (int i = 0; i < 5; i++) {
        int p, q;
        if (goldbach(evens[i], &p, &q))
            printf("%d = %d + %d  (%d ways)\n", evens[i], p, q, goldbach_ways(evens[i]));
    }

    printf("phi:");
    for (int n = 1; n <= 12; n++) printf(" %d", phi[n]);
    printf("\nsum of phi(1..1000) = %lld\n", sum_phi(1000));

    unsigned long long tests[] = {97ULL, 561ULL, 7919ULL, 1000003ULL, 2147483647ULL,
                                  4294967291ULL, 3215031751ULL, 999999999989ULL};
    for (int i = 0; i < 8; i++)
        printf("miller-rabin(%llu) = %d\n", tests[i], miller_rabin(tests[i]));

    unsigned long long facs[] = {360ULL, 9999991ULL, 600851475143ULL, 1234567890ULL, 65536ULL};
    for (int i = 0; i < 5; i++) print_factorisation(facs[i]);
    printf("Mersenne exponents p < 62 with 2^p-1 prime:");
    for (int p = 2; p < 62; p++)
        if (is_prime_small(p) && lucas_lehmer(p)) printf(" %d", p);
    printf("\n");
    palindromic_primes(20000, 12);
    printf("emirps below 10000: %d\n", emirps(10000));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
