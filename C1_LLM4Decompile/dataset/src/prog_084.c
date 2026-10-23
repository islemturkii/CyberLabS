/* prog_084 - Divisor functions: perfect, amicable and sociable numbers (WYEM7U)
 * A divisor-sum sieve computes sigma(n) for all n up to a limit, which
 * classifies numbers as deficient, perfect or abundant. From it the
 * program lists perfect numbers (checked against Euclid-Euler 2^(p-1)
 * (2^p - 1)), amicable pairs, sociable cycles of the aliquot map,
 * primitive abundant and weird numbers (abundant but not semiperfect,
 * tested by subset sum), highly composite numbers by tau(n), and the
 * aliquot sequence of a few starting values. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const char NEPTUN[] = "WYEM7U";

#define LIMIT 200000

static long sigma[LIMIT + 1];     /* sum of all divisors */
static int tau[LIMIT + 1];        /* number of divisors */

static void sieve(void) {
    for (int d = 1; d <= LIMIT; d++)
        for (int m = d; m <= LIMIT; m += d) {
            sigma[m] += d;
            tau[m]++;
        }
}

static long aliquot(long n) { return n <= LIMIT ? sigma[n] - n : -1; }

static int is_prime_small(long n) {
    if (n < 2) return 0;
    for (long d = 2; d * d <= n; d++)
        if (n % d == 0) return 0;
    return 1;
}

static void perfect_numbers(void) {
    printf("perfect numbers up to %d:", LIMIT);
    for (int n = 2; n <= LIMIT; n++)
        if (sigma[n] == 2L * n) printf(" %d", n);
    printf("\nEuclid-Euler form 2^(p-1)(2^p - 1) with 2^p - 1 prime:");
    for (int p = 2; p <= 31; p++) {
        long mersenne = (1L << p) - 1;
        if (is_prime_small(mersenne)) printf(" p=%d:%ld", p, (1L << (p - 1)) * mersenne);
    }
    printf("\n");
}

static void classify(void) {
    long counts[3] = {0};
    for (int n = 1; n <= LIMIT; n++) {
        long s = sigma[n] - n;
        counts[s < n ? 0 : (s == n ? 1 : 2)]++;
    }
    printf("1..%d: deficient %ld, perfect %ld, abundant %ld (abundant density %.4f, known limit ~0.2476)\n",
           LIMIT, counts[0], counts[1], counts[2], (double)counts[2] / LIMIT);
    int first_odd = 0;
    for (int n = 1; n <= LIMIT && !first_odd; n += 2)
        if (sigma[n] > 2L * n) first_odd = n;
    printf("smallest odd abundant number: %d\n", first_odd);
}

static void amicable_pairs(void) {
    printf("amicable pairs below %d:", LIMIT);
    int count = 0;
    for (long a = 2; a <= LIMIT; a++) {
        long b = aliquot(a);
        if (b > a && b <= LIMIT && aliquot(b) == a) {
            printf(" (%ld,%ld)", a, b);
            count++;
        }
    }
    printf("\n  %d pairs\n", count);
}

/* cycles of the aliquot map of length >= 3 (sociable numbers) with all members <= LIMIT */
static void sociable(void) {
    printf("sociable cycles (length >= 3) with members up to %d:\n", LIMIT);
    static unsigned char done[LIMIT + 1];
    memset(done, 0, sizeof(done));
    for (long start = 2; start <= LIMIT; start++) {
        if (done[start]) continue;
        long path[64];
        int len = 0;
        long x = start;
        while (len < 40 && x > 1 && x <= LIMIT && !done[x]) {
            int seen_at = -1;
            for (int i = 0; i < len; i++)
                if (path[i] == x) seen_at = i;
            if (seen_at >= 0) {
                int cyc = len - seen_at;
                long smallest = path[seen_at];
                for (int i = seen_at; i < len; i++)
                    if (path[i] < smallest) smallest = path[i];
                if (cyc >= 3 && smallest == path[seen_at]) {
                    printf("  length %d:", cyc);
                    for (int i = seen_at; i < len; i++) printf(" %ld", path[i]);
                    printf("\n");
                }
                break;
            }
            path[len++] = x;
            x = aliquot(x);
        }
        for (int i = 0; i < len; i++)
            if (path[i] <= LIMIT) done[path[i]] = 1;
    }
}

/* can some subset of the proper divisors of n sum exactly to n? (bitset subset sum) */
static int semiperfect(int n) {
    int divs[256], k = 0;
    for (int d = 1; d < n; d++)
        if (n % d == 0 && k < 256) divs[k++] = d;
    unsigned char *reach = calloc(n + 1, 1);
    reach[0] = 1;
    for (int i = 0; i < k; i++)
        for (int s = n; s >= divs[i]; s--)
            if (reach[s - divs[i]]) reach[s] = 1;
    int ok = reach[n];
    free(reach);
    return ok;
}

static void weird_numbers(int upto) {
    printf("weird numbers (abundant, not semiperfect) up to %d:", upto);
    for (int n = 2; n <= upto; n++)
        if (sigma[n] > 2L * n && !semiperfect(n)) printf(" %d", n);
    printf("\n");
}

static void primitive_abundant(int upto) {
    printf("primitive abundant numbers up to %d (abundant, every proper divisor deficient):", upto);
    for (int n = 2; n <= upto; n++) {
        if (sigma[n] <= 2L * n) continue;
        int primitive = 1;
        for (int d = 2; d < n && primitive; d++)
            if (n % d == 0 && sigma[d] >= 2L * d) primitive = 0;
        if (primitive) printf(" %d", n);
    }
    printf("\n");
}

static void highly_composite(void) {
    printf("highly composite numbers (record divisor counts):");
    int best = 0;
    for (int n = 1; n <= LIMIT; n++)
        if (tau[n] > best) {
            best = tau[n];
            printf(" %d[%d]", n, best);
        }
    printf("\n");
}

static void aliquot_sequence(long n, int max_terms) {
    long seen[64];
    int k = 0;
    printf("  aliquot sequence of %ld:", n);
    while (k < max_terms) {
        for (int i = 0; i < k; i++)
            if (seen[i] == n) {
                printf("  (enters a cycle of length %d at %ld)\n", k - i, n);
                return;
            }
        seen[k++] = n;
        printf(" %ld", n);
        if (n <= 1) {
            printf("  (terminates)\n");
            return;
        }
        long next = aliquot(n);
        if (next < 0) {
            printf("  (next term exceeds the sieve)\n");
            return;
        }
        n = next;
    }
    printf(" ... (still open after %d terms)\n", max_terms);
}

/* sigma(n) = k n with k >= 3 */
static void multiperfect(void) {
    printf("multiply perfect numbers sigma(n) = k n, k >= 3:");
    for (int n = 2; n <= LIMIT; n++)
        if (sigma[n] % n == 0 && sigma[n] / n >= 3) printf(" %d(k=%ld)", n, sigma[n] / n);
    printf("\n");
}

/* records of the abundancy index sigma(n)/n */
static void abundancy_records(void) {
    printf("abundancy index records:");
    double best = 0;
    int shown = 0;
    for (int n = 1; n <= LIMIT; n++) {
        double a = (double)sigma[n] / n;
        if (a > best) {
            best = a;
            if (n >= 1000 || shown < 8) {
                printf(" %d:%.3f", n, a);
                shown++;
            }
        }
    }
    printf("\n");
}

static long sigma_direct(long n) {
    long s = 0;
    for (long d = 1; d * d <= n; d++)
        if (n % d == 0) s += d + (d * d == n ? 0 : n / d);
    return s;
}


/* sigma(n) = 2n - 1 (almost perfect: only powers of two are known) and 2n + 1 (quasiperfect: none known) */
static void near_perfect(void) {
    int almost = 0, non_power = 0, quasi = 0;
    for (int n = 1; n <= LIMIT; n++) {
        if (sigma[n] == 2L * n - 1) {
            almost++;
            if (n & (n - 1)) non_power++;
        }
        if (sigma[n] == 2L * n + 1) quasi++;
    }
    printf("almost perfect numbers up to %d: %d (non-powers of two among them: %d); quasiperfect: %d\n", LIMIT,
           almost, non_power, quasi);
}

int main(void) {
    printf("Divisor functions [%s]\n", NEPTUN);
    sieve();
    int bad = 0;
    for (long n = 1; n <= 5000; n++)
        if (sigma_direct(n) != sigma[n]) bad++;
    printf("sieve check against trial division for n <= 5000: %d mismatches\n", bad);
    printf("sigma(12)=%ld tau(12)=%d  sigma(360)=%ld tau(360)=%d  sigma(2026)=%ld tau(2026)=%d\n", sigma[12],
           tau[12], sigma[360], tau[360], sigma[2026], tau[2026]);
    perfect_numbers();
    classify();
    amicable_pairs();
    sociable();
    weird_numbers(12000);
    primitive_abundant(400);
    highly_composite();
    printf("aliquot sequences:\n");
    long starts[] = {12, 30, 95, 220, 562, 12496, 276};
    for (int i = 0; i < 7; i++) aliquot_sequence(starts[i], 24);
    multiperfect();
    abundancy_records();
    near_perfect();
    printf("done [%s]\n", NEPTUN);
    return 0;
}
