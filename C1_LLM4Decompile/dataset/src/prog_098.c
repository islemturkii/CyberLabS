/* prog_098 - Bloom filters and probabilistic counting (WYEM7U)
 * A Bloom filter over a bit array uses k hash functions derived from two
 * base hashes (Kirsch-Mitzenmacher double hashing). For several sizes the
 * measured false-positive rate is compared with (1 - e^(-kn/m))^k and the
 * optimal k = (m/n) ln 2. A counting Bloom filter supports deletion, a
 * filter union is formed by OR-ing bit arrays, the number of inserted
 * items is estimated from the fill ratio, and a HyperLogLog sketch
 * estimates the number of distinct elements in a stream. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

static uint64_t fnv1a(const char *s) {
    uint64_t h = 1469598103934665603ULL;
    for (; *s; s++) {
        h ^= (unsigned char)*s;
        h *= 1099511628211ULL;
    }
    return h;
}

/* splitmix64 finaliser: a second, independent-looking hash of the first */
static uint64_t mix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

typedef struct {
    uint8_t *bits;
    size_t m;          /* number of bits */
    int k;
    long inserted;
} Bloom;

static void bloom_init(Bloom *b, size_t m, int k) {
    b->m = m;
    b->k = k;
    b->inserted = 0;
    b->bits = calloc((m + 7) / 8, 1);
}

static void bloom_free(Bloom *b) { free(b->bits); }

static size_t probe(uint64_t h1, uint64_t h2, int i, size_t m) { return (size_t)((h1 + (uint64_t)i * h2) % m); }

/* FNV-1a alone has weak low bits for keys that differ only in their last characters,
 * so both base hashes are passed through the finaliser before use */
static void base_hashes(const char *s, uint64_t *h1, uint64_t *h2) {
    *h1 = mix64(fnv1a(s));
    *h2 = mix64(*h1 ^ 0xA5A5A5A5A5A5A5A5ULL) | 1;
}

static void bloom_add(Bloom *b, const char *s) {
    uint64_t h1, h2;
    base_hashes(s, &h1, &h2);
    for (int i = 0; i < b->k; i++) {
        size_t bit = probe(h1, h2, i, b->m);
        b->bits[bit >> 3] |= (uint8_t)(1u << (bit & 7));
    }
    b->inserted++;
}

static int bloom_query(const Bloom *b, const char *s) {
    uint64_t h1, h2;
    base_hashes(s, &h1, &h2);
    for (int i = 0; i < b->k; i++) {
        size_t bit = probe(h1, h2, i, b->m);
        if (!(b->bits[bit >> 3] & (1u << (bit & 7)))) return 0;
    }
    return 1;
}

static size_t bloom_popcount(const Bloom *b) {
    size_t c = 0;
    for (size_t i = 0; i < (b->m + 7) / 8; i++) c += (size_t)__builtin_popcount(b->bits[i]);
    return c;
}

/* n is about -(m/k) ln(1 - X/m) where X is the number of set bits */
static double estimate_count(const Bloom *b) {
    double x = (double)bloom_popcount(b);
    return -(double)b->m / b->k * log(1 - x / b->m);
}

static void make_key(char *buf, const char *prefix, long i) { snprintf(buf, 32, "%s-%06ld", prefix, i); }

static void fp_experiment(size_t m, int k, long n) {
    Bloom b;
    bloom_init(&b, m, k);
    char key[32];
    for (long i = 0; i < n; i++) {
        make_key(key, "user", i);
        bloom_add(&b, key);
    }
    long fp = 0, trials = 50000, missing = 0;
    for (long i = 0; i < trials; i++) {
        make_key(key, "guest", i);
        fp += bloom_query(&b, key);
    }
    for (long i = 0; i < n; i++) {
        make_key(key, "user", i);
        missing += !bloom_query(&b, key);
    }
    double theory = pow(1 - exp(-(double)k * n / m), k);
    printf("  m=%7zu k=%2d n=%6ld  bits/item %5.1f  fill %.3f  FP measured %.5f theory %.5f  false negatives %ld  "
           "n estimate %.0f\n", m, k, n, (double)m / n, (double)bloom_popcount(&b) / m, (double)fp / trials, theory,
           missing, estimate_count(&b));
    bloom_free(&b);
}

/* counting Bloom filter: 4-bit counters (stored in bytes for simplicity) allow deletion */
typedef struct {
    uint8_t *count;
    size_t m;
    int k;
    long saturated;
} CountingBloom;

static void cb_init(CountingBloom *c, size_t m, int k) {
    c->m = m;
    c->k = k;
    c->saturated = 0;
    c->count = calloc(m, 1);
}

static void cb_add(CountingBloom *c, const char *s) {
    uint64_t h1, h2;
    base_hashes(s, &h1, &h2);
    for (int i = 0; i < c->k; i++) {
        size_t j = probe(h1, h2, i, c->m);
        if (c->count[j] < 15) c->count[j]++;
        else c->saturated++;
    }
}

static void cb_remove(CountingBloom *c, const char *s) {
    uint64_t h1, h2;
    base_hashes(s, &h1, &h2);
    for (int i = 0; i < c->k; i++) {
        size_t j = probe(h1, h2, i, c->m);
        if (c->count[j] > 0 && c->count[j] < 15) c->count[j]--;   /* saturated counters stay put */
    }
}

static int cb_query(const CountingBloom *c, const char *s) {
    uint64_t h1, h2;
    base_hashes(s, &h1, &h2);
    for (int i = 0; i < c->k; i++)
        if (!c->count[probe(h1, h2, i, c->m)]) return 0;
    return 1;
}

/* ---- HyperLogLog with 2^p registers ---- */
#define P 12
#define REG (1 << P)

static double hll_estimate(const uint8_t *reg, int *linear_counting) {
    double sum = 0;
    int zeros = 0;
    for (int i = 0; i < REG; i++) {
        sum += ldexp(1.0, -reg[i]);
        zeros += reg[i] == 0;
    }
    double alpha = 0.7213 / (1 + 1.079 / REG);
    double e = alpha * REG * (double)REG / sum;
    *linear_counting = 0;
    if (e <= 2.5 * REG && zeros) {                                     /* small-range correction */
        e = REG * log((double)REG / zeros);
        *linear_counting = 1;
    }
    return e;
}

static void hll_add(uint8_t *reg, const char *s) {
    uint64_t h = mix64(mix64(fnv1a(s)) + 0x1234567ULL);
    int idx = (int)(h >> (64 - P));
    uint64_t rest = h << P;
    int rank = rest ? __builtin_clzll(rest) + 1 : 64 - P + 1;
    if (rank > reg[idx]) reg[idx] = (uint8_t)rank;
}

int main(void) {
    printf("Bloom filters [%s]\n", NEPTUN);
    long n = 10000;
    printf("false-positive rates for n = %ld items:\n", n);
    size_t sizes[] = {40000, 80000, 100000, 160000};
    for (int s = 0; s < 4; s++) {
        int kopt = (int)lround((double)sizes[s] / n * log(2.0));
        if (kopt < 1) kopt = 1;
        fp_experiment(sizes[s], 1, n);
        fp_experiment(sizes[s], kopt, n);
    }
    printf("effect of k at 8 bits per item:\n");
    for (int k = 1; k <= 10; k += 3) fp_experiment(80000, k, n);

    Bloom a, b, u;
    bloom_init(&a, 20000, 5);
    bloom_init(&b, 20000, 5);
    bloom_init(&u, 20000, 5);
    char key[32];
    for (long i = 0; i < 1000; i++) {
        make_key(key, "lab", i);
        bloom_add(&a, key);
        bloom_add(&u, key);
        make_key(key, "exam", i);
        bloom_add(&b, key);
        bloom_add(&u, key);
    }
    int same = 1;
    for (size_t i = 0; i < 20000 / 8; i++)
        if ((uint8_t)(a.bits[i] | b.bits[i]) != u.bits[i]) same = 0;
    printf("union by OR equals the filter built from both sets: %s; estimated size %.0f (true 2000)\n",
           same ? "yes" : "no", estimate_count(&u));
    bloom_free(&a);
    bloom_free(&b);
    bloom_free(&u);

    CountingBloom c;
    cb_init(&c, 50000, 4);
    for (long i = 0; i < 5000; i++) {
        make_key(key, "file", i);
        cb_add(&c, key);
    }
    for (long i = 0; i < 5000; i += 2) {
        make_key(key, "file", i);
        cb_remove(&c, key);
    }
    long still_even = 0, still_odd = 0;
    for (long i = 0; i < 5000; i++) {
        make_key(key, "file", i);
        if (cb_query(&c, key)) {
            if (i % 2) still_odd++;
            else still_even++;
        }
    }
    printf("counting filter: after deleting the 2500 even keys, %ld odd keys remain (expect 2500), %ld deleted keys "
           "still match (false positives), saturated increments %ld\n", still_odd, still_even, c.saturated);
    free(c.count);

    static uint8_t reg[REG];
    long checkpoints[] = {100, 1000, 10000, 100000, 500000};
    int next = 0;
    memset(reg, 0, sizeof(reg));
    printf("HyperLogLog with %d registers (%d bytes), stream with repeats:\n", REG, REG);
    unsigned s = 12345u;
    long distinct_target = 500000, emitted = 0;
    for (long i = 0; i < distinct_target && next < 5;) {
        s = s * 1103515245u + 12345u;
        long id = ((s >> 8) % 4 == 0 && i > 0) ? (long)((s >> 4) % (unsigned)i) : i++;   /* 25% repeats */
        snprintf(key, sizeof(key), "visitor%ld", id);
        hll_add(reg, key);
        emitted++;
        if (i == checkpoints[next]) {
            int lc;
            double e = hll_estimate(reg, &lc);
            printf("  %7ld distinct (%7ld events): estimate %9.0f, error %+.2f%% (standard error %.2f%%)%s\n", i,
                   emitted, e, 100 * (e - i) / i, 104.0 / sqrt(REG), lc ? "  [linear counting]" : "");
            next++;
        }
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
