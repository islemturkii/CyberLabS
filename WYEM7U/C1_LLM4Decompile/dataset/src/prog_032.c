/* prog_032 - Dynamic bitset library (WYEM7U)
 * A word-packed bitset with set/clear/test, population count, union,
 * intersection, difference, symmetric difference, subset tests, shifting,
 * iteration over set bits, and applications: a bit sieve, set algebra
 * on student course enrolments and a reachability closure. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    uint64_t *words;
    int nbits;
    int nwords;
} Bitset;

static Bitset bs_new(int nbits) {
    Bitset b;
    b.nbits = nbits;
    b.nwords = (nbits + 63) / 64;
    b.words = (uint64_t *)calloc((size_t)b.nwords, sizeof(uint64_t));
    return b;
}

static void bs_free(Bitset *b) {
    free(b->words);
    b->words = NULL;
}

static void bs_set(Bitset *b, int i) {
    b->words[i / 64] |= (uint64_t)1 << (i % 64);
}

static void bs_clear(Bitset *b, int i) {
    b->words[i / 64] &= ~((uint64_t)1 << (i % 64));
}

static int bs_test(const Bitset *b, int i) {
    return (int)((b->words[i / 64] >> (i % 64)) & 1);
}

static void bs_flip(Bitset *b, int i) {
    b->words[i / 64] ^= (uint64_t)1 << (i % 64);
}

static int popcount64(uint64_t x) {
    int c = 0;
    while (x) {
        x &= x - 1;
        c++;
    }
    return c;
}

static int bs_count(const Bitset *b) {
    int c = 0;
    for (int w = 0; w < b->nwords; w++) c += popcount64(b->words[w]);
    return c;
}

static void bs_fill(Bitset *b) {
    for (int w = 0; w < b->nwords; w++) b->words[w] = ~(uint64_t)0;
    int extra = b->nwords * 64 - b->nbits;
    if (extra > 0) b->words[b->nwords - 1] >>= extra;
}

static void bs_and(Bitset *dst, const Bitset *a, const Bitset *b) {
    for (int w = 0; w < dst->nwords; w++) dst->words[w] = a->words[w] & b->words[w];
}

static void bs_or(Bitset *dst, const Bitset *a, const Bitset *b) {
    for (int w = 0; w < dst->nwords; w++) dst->words[w] = a->words[w] | b->words[w];
}

static void bs_andnot(Bitset *dst, const Bitset *a, const Bitset *b) {
    for (int w = 0; w < dst->nwords; w++) dst->words[w] = a->words[w] & ~b->words[w];
}

static void bs_xor(Bitset *dst, const Bitset *a, const Bitset *b) {
    for (int w = 0; w < dst->nwords; w++) dst->words[w] = a->words[w] ^ b->words[w];
}

static int bs_subset(const Bitset *a, const Bitset *b) {
    for (int w = 0; w < a->nwords; w++)
        if (a->words[w] & ~b->words[w]) return 0;
    return 1;
}

static int bs_equal(const Bitset *a, const Bitset *b) {
    return memcmp(a->words, b->words, sizeof(uint64_t) * (size_t)a->nwords) == 0;
}

static void bs_shift_left(Bitset *b, int k) {
    for (int i = b->nbits - 1; i >= 0; i--) {
        if (i - k >= 0 && bs_test(b, i - k)) bs_set(b, i);
        else bs_clear(b, i);
    }
}

static int bs_next(const Bitset *b, int from) {
    for (int i = from; i < b->nbits; i++) {
        int w = i / 64;
        uint64_t word = b->words[w] >> (i % 64);
        if (word == 0) {
            i = (w + 1) * 64 - 1;
            continue;
        }
        while (!(word & 1)) {
            word >>= 1;
            i++;
        }
        return i < b->nbits ? i : -1;
    }
    return -1;
}

/* rank(i): number of set bits strictly below position i */
static int bs_rank(const Bitset *b, int i) {
    int r = 0;
    int full = i / 64;
    for (int w = 0; w < full; w++) r += popcount64(b->words[w]);
    if (i % 64) r += popcount64(b->words[full] & (((uint64_t)1 << (i % 64)) - 1));
    return r;
}

/* select(k): position of the k-th set bit (0-based), or -1 */
static int bs_select(const Bitset *b, int k) {
    for (int w = 0; w < b->nwords; w++) {
        int c = popcount64(b->words[w]);
        if (k >= c) {
            k -= c;
            continue;
        }
        uint64_t word = b->words[w];
        for (int bit = 0; bit < 64; bit++) {
            if ((word >> bit) & 1) {
                if (k == 0) return w * 64 + bit;
                k--;
            }
        }
    }
    return -1;
}

static double bs_jaccard(const Bitset *a, const Bitset *b) {
    int inter = 0;
    int uni = 0;
    for (int w = 0; w < a->nwords; w++) {
        inter += popcount64(a->words[w] & b->words[w]);
        uni += popcount64(a->words[w] | b->words[w]);
    }
    return uni ? (double)inter / uni : 1.0;
}

static void bs_print(const char *label, const Bitset *b, int limit) {
    printf("%-12s {", label);
    int shown = 0;
    for (int i = bs_next(b, 0); i >= 0 && shown < limit; i = bs_next(b, i + 1)) {
        printf(shown ? ", %d" : "%d", i);
        shown++;
    }
    if (bs_count(b) > limit) printf(", ...");
    printf("} |%d|\n", bs_count(b));
}

static Bitset bit_sieve(int n) {
    Bitset p = bs_new(n + 1);
    bs_fill(&p);
    bs_clear(&p, 0);
    bs_clear(&p, 1);
    for (int i = 2; i * i <= n; i++) {
        if (!bs_test(&p, i)) continue;
        for (int j = i * i; j <= n; j += i) bs_clear(&p, j);
    }
    return p;
}

static void reachability(int n, int edges[][2], int m) {
    Bitset reach[16];
    for (int i = 0; i < n; i++) {
        reach[i] = bs_new(n);
        bs_set(&reach[i], i);
    }
    for (int e = 0; e < m; e++) bs_set(&reach[edges[e][0]], edges[e][1]);
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++)
            if (bs_test(&reach[i], k)) bs_or(&reach[i], &reach[i], &reach[k]);
    for (int i = 0; i < n; i++) {
        char label[16];
        snprintf(label, sizeof(label), "reach(%d)", i);
        bs_print(label, &reach[i], 16);
        bs_free(&reach[i]);
    }
}

int main(void) {
    printf("Dynamic bitset library [%s]\n", NEPTUN);
    Bitset primes = bit_sieve(1000);
    bs_print("primes<=1000", &primes, 15);
    Bitset twins = bs_new(1001);
    for (int i = bs_next(&primes, 0); i >= 0; i = bs_next(&primes, i + 1))
        if (i + 2 <= 1000 && bs_test(&primes, i + 2)) bs_set(&twins, i);
    bs_print("twin starts", &twins, 12);

    Bitset shifted = bs_new(1001);
    memcpy(shifted.words, primes.words, sizeof(uint64_t) * (size_t)primes.nwords);
    bs_shift_left(&shifted, 2);
    Bitset check = bs_new(1001);
    bs_and(&check, &shifted, &primes);
    printf("twin pairs via shift-and: %d (direct count %d)\n", bs_count(&check), bs_count(&twins));

    printf("pi(100) via rank = %d, pi(500) = %d, pi(1000) = %d\n",
           bs_rank(&primes, 101), bs_rank(&primes, 501), bs_rank(&primes, 1001));
    printf("100th prime via select = %d, 168th = %d\n", bs_select(&primes, 99), bs_select(&primes, 167));

    const int N = 40;
    Bitset crypto = bs_new(N);
    Bitset netsec = bs_new(N);
    Bitset lab = bs_new(N);
    for (int s = 0; s < N; s++) {
        if (s % 3 == 0 || s % 7 == 1) bs_set(&crypto, s);
        if (s % 4 == 2 || s % 5 == 0) bs_set(&netsec, s);
        if (s % 2 == 0 && s < 30) bs_set(&lab, s);
    }
    bs_print("crypto", &crypto, 20);
    bs_print("netsec", &netsec, 20);
    bs_print("lab", &lab, 20);
    Bitset tmp = bs_new(N);
    bs_and(&tmp, &crypto, &netsec);
    bs_print("both", &tmp, 20);
    bs_or(&tmp, &crypto, &netsec);
    bs_print("either", &tmp, 20);
    bs_andnot(&tmp, &crypto, &netsec);
    bs_print("crypto only", &tmp, 20);
    bs_xor(&tmp, &crypto, &netsec);
    bs_print("exactly one", &tmp, 20);
    bs_and(&tmp, &crypto, &lab);
    printf("crypto&lab subset of lab: %d, equals crypto: %d\n", bs_subset(&tmp, &lab), bs_equal(&tmp, &crypto));
    printf("jaccard(crypto, netsec) = %.3f, jaccard(crypto, lab) = %.3f\n",
           bs_jaccard(&crypto, &netsec), bs_jaccard(&crypto, &lab));
    bs_flip(&tmp, 39);
    printf("after flipping 39: count %d, test(39)=%d\n", bs_count(&tmp), bs_test(&tmp, 39));

    int edges[][2] = {{0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {5, 4}, {6, 5}, {4, 7}};
    reachability(8, edges, 8);

    bs_free(&primes);
    bs_free(&twins);
    bs_free(&shifted);
    bs_free(&check);
    bs_free(&crypto);
    bs_free(&netsec);
    bs_free(&lab);
    bs_free(&tmp);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
