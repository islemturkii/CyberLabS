/* prog_089 - Non-comparison sorting (WYEM7U)
 * Counting sort (stable, with prefix sums), LSD radix sort on 32-bit keys
 * with 8-bit digits, MSD radix sort for strings with an insertion-sort
 * cutoff, bucket sort for uniformly distributed reals, pigeonhole sort,
 * and sorting signed integers and IEEE floats by bit-twiddling them into
 * order-preserving unsigned keys. Stability is verified with record tags
 * and all results are compared against qsort. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    uint32_t key;
    int tag;
} Rec;

static uint32_t lcg = 20261110u;

static uint32_t rnd32(void) {
    lcg = lcg * 1664525u + 1013904223u;
    uint32_t hi = lcg >> 16;
    lcg = lcg * 1664525u + 1013904223u;
    return (hi << 16) | (lcg >> 16);
}

static void counting_sort(const Rec *in, Rec *out, int n, int range, long *ops) {
    int *count = calloc(range + 1, sizeof(int));
    for (int i = 0; i < n; i++) count[in[i].key + 1]++;
    for (int v = 0; v < range; v++) count[v + 1] += count[v];   /* count[v] = first slot of value v */
    for (int i = 0; i < n; i++) out[count[in[i].key]++] = in[i];
    *ops += 2L * n + range;
    free(count);
}

static void radix_lsd(Rec *a, int n, long *ops) {
    Rec *tmp = malloc(n * sizeof(Rec));
    for (int shift = 0; shift < 32; shift += 8) {
        int count[257] = {0};
        for (int i = 0; i < n; i++) count[((a[i].key >> shift) & 0xFF) + 1]++;
        for (int d = 0; d < 256; d++) count[d + 1] += count[d];
        for (int i = 0; i < n; i++) tmp[count[(a[i].key >> shift) & 0xFF]++] = a[i];
        memcpy(a, tmp, n * sizeof(Rec));
        *ops += 2L * n + 256;
    }
    free(tmp);
}

/* ---- MSD radix sort for strings ---- */
static int char_at(const char *s, int d) { return (unsigned char)s[d]; }   /* 0 marks the end */

static void insertion_strings(const char **a, int lo, int hi, int d) {
    for (int i = lo + 1; i <= hi; i++)
        for (int j = i; j > lo && strcmp(a[j] + d, a[j - 1] + d) < 0; j--) {
            const char *t = a[j];
            a[j] = a[j - 1];
            a[j - 1] = t;
        }
}

static void msd_rec(const char **a, const char **aux, int lo, int hi, int d, int *passes) {
    if (hi - lo < 8) {
        insertion_strings(a, lo, hi, d);
        return;
    }
    (*passes)++;
    int count[258] = {0};
    for (int i = lo; i <= hi; i++) count[char_at(a[i], d) + 2]++;
    for (int r = 0; r < 257; r++) count[r + 1] += count[r];
    for (int i = lo; i <= hi; i++) aux[count[char_at(a[i], d) + 1]++] = a[i];
    for (int i = lo; i <= hi; i++) a[i] = aux[i - lo];
    for (int r = 1; r < 256; r++)      /* bucket 0 (end of string) is already sorted */
        msd_rec(a, aux, lo + count[r], lo + count[r + 1] - 1, d + 1, passes);
}

static void msd_sort(const char **a, int n, int *passes) {
    const char **aux = malloc(n * sizeof(char *));
    *passes = 0;
    msd_rec(a, aux, 0, n - 1, 0, passes);
    free(aux);
}

static int cmp_double(const void *x, const void *y) {
    double a = *(const double *)x, b = *(const double *)y;
    return (a > b) - (a < b);
}

/* n buckets over [0,1); each bucket is insertion-sorted */
static void bucket_sort(double *a, int n, int *max_bucket) {
    int *size = calloc(n, sizeof(int));
    double **bucket = malloc(n * sizeof(double *));
    for (int b = 0; b < n; b++) bucket[b] = malloc(16 * sizeof(double));
    int *cap = malloc(n * sizeof(int));
    for (int b = 0; b < n; b++) cap[b] = 16;
    for (int i = 0; i < n; i++) {
        int b = (int)(a[i] * n);
        if (size[b] == cap[b]) {
            cap[b] *= 2;
            bucket[b] = realloc(bucket[b], cap[b] * sizeof(double));
        }
        bucket[b][size[b]++] = a[i];
    }
    int k = 0;
    *max_bucket = 0;
    for (int b = 0; b < n; b++) {
        if (size[b] > *max_bucket) *max_bucket = size[b];
        for (int i = 1; i < size[b]; i++)
            for (int j = i; j > 0 && bucket[b][j] < bucket[b][j - 1]; j--) {
                double t = bucket[b][j];
                bucket[b][j] = bucket[b][j - 1];
                bucket[b][j - 1] = t;
            }
        for (int i = 0; i < size[b]; i++) a[k++] = bucket[b][i];
        free(bucket[b]);
    }
    free(bucket);
    free(size);
    free(cap);
}

/* order-preserving maps: flip the sign bit for ints, flip all bits of negative floats */
static uint32_t key_of_int(int32_t v) { return (uint32_t)v ^ 0x80000000u; }

static uint32_t key_of_float(float f) {
    uint32_t u;
    memcpy(&u, &f, 4);
    return (u & 0x80000000u) ? ~u : u | 0x80000000u;
}

static int cmp_rec(const void *x, const void *y) {
    const Rec *a = x, *b = y;
    if (a->key != b->key) return a->key < b->key ? -1 : 1;
    return a->tag - b->tag;
}

static int stable_sorted(const Rec *a, int n) {
    for (int i = 1; i < n; i++)
        if (a[i].key < a[i - 1].key || (a[i].key == a[i - 1].key && a[i].tag < a[i - 1].tag)) return 0;
    return 1;
}

static int cmp_str(const void *x, const void *y) { return strcmp(*(const char *const *)x, *(const char *const *)y); }


/* multi-key sort with two stable counting passes: first by the secondary key, then by the primary */
static void multikey_demo(void) {
    struct Student {
        const char *name;
        int group;      /* primary key, ascending */
        int grade;      /* secondary key, descending */
    } st[] = {{"Ada", 2, 5}, {"Bela", 1, 3}, {"Csilla", 2, 4}, {"Dani", 3, 5}, {"Erik", 1, 5}, {"Fanni", 3, 2},
              {"Gabor", 2, 5}, {"Hanna", 1, 4}, {"Imre", 3, 4}, {"Judit", 1, 3}};
    int n = 10;
    Rec r[10], tmp[10];
    long ops = 0;
    for (int i = 0; i < n; i++) {
        r[i].key = (uint32_t)(5 - st[i].grade);      /* descending grade as an ascending key */
        r[i].tag = i;
    }
    counting_sort(r, tmp, n, 6, &ops);
    for (int i = 0; i < n; i++) r[i] = (Rec){(uint32_t)st[tmp[i].tag].group, tmp[i].tag};
    counting_sort(r, tmp, n, 4, &ops);
    printf("students by group, then by grade (best first), ties in input order:\n ");
    for (int i = 0; i < n; i++) printf(" %s(g%d,%d)", st[tmp[i].tag].name, st[tmp[i].tag].group, st[tmp[i].tag].grade);
    printf("\n");
}

int main(void) {
    printf("Non-comparison sorting [%s]\n", NEPTUN);
    enum { N = 50000 };
    static Rec in[N], out[N], ref[N];
    for (int i = 0; i < N; i++) {
        in[i].key = rnd32() % 1000;
        in[i].tag = i;
    }
    long ops = 0;
    counting_sort(in, out, N, 1000, &ops);
    memcpy(ref, in, sizeof(in));
    qsort(ref, N, sizeof(Rec), cmp_rec);
    printf("counting sort, %d records with keys < 1000: stable %s, equals qsort %s, %ld basic steps\n", N,
           stable_sorted(out, N) ? "yes" : "no", memcmp(out, ref, sizeof(out)) == 0 ? "yes" : "no", ops);
    for (int i = 0; i < N; i++) {
        in[i].key = rnd32();
        in[i].tag = i;
    }
    memcpy(out, in, sizeof(in));
    ops = 0;
    radix_lsd(out, N, &ops);
    memcpy(ref, in, sizeof(in));
    qsort(ref, N, sizeof(Rec), cmp_rec);
    printf("LSD radix sort, %d full 32-bit keys, 4 passes: stable %s, equals qsort %s, %ld basic steps\n", N,
           stable_sorted(out, N) ? "yes" : "no", memcmp(out, ref, sizeof(out)) == 0 ? "yes" : "no", ops);

    static const char *words[] = {"she", "sells", "seashells", "by", "the", "sea", "shore", "the", "shells",
                                  "she", "sells", "are", "surely", "seashells", "neptun", "WYEM7U", "radix",
                                  "sort", "strings", "suffix", "s", "", "sea", "seas", "seasons", "zebra", "a",
                                  "aa", "aaa", "ab", "abc", "b"};
    int nw = sizeof(words) / sizeof(words[0]);
    const char *a[64], *b[64];
    memcpy(a, words, nw * sizeof(char *));
    memcpy(b, words, nw * sizeof(char *));
    int passes;
    msd_sort(a, nw, &passes);
    qsort(b, nw, sizeof(char *), cmp_str);
    int same = 1;
    for (int i = 0; i < nw; i++)
        if (strcmp(a[i], b[i]) != 0) same = 0;
    printf("MSD string radix sort of %d words (%d counting passes): %s\n ", nw, passes, same ? "matches qsort" : "DIFFERS");
    for (int i = 0; i < nw; i++) printf(" \"%s\"", a[i]);
    printf("\n");

    static double reals[N], reals_ref[N];
    for (int i = 0; i < N; i++) reals[i] = reals_ref[i] = (rnd32() >> 8) / 16777216.0;
    int max_bucket;
    bucket_sort(reals, N, &max_bucket);
    qsort(reals_ref, N, sizeof(double), cmp_double);
    printf("bucket sort of %d uniform reals: %s, fullest bucket holds %d\n", N,
           memcmp(reals, reals_ref, sizeof(reals)) == 0 ? "matches qsort" : "DIFFERS", max_bucket);

    int32_t ints[] = {5, -3, 2147483647, -2147483647 - 1, 0, -1, 42, -42, 7};
    Rec ir[9];
    for (int i = 0; i < 9; i++) {
        ir[i].key = key_of_int(ints[i]);
        ir[i].tag = i;
    }
    ops = 0;
    radix_lsd(ir, 9, &ops);
    printf("signed ints via sign-bit flip:");
    for (int i = 0; i < 9; i++) printf(" %d", ints[ir[i].tag]);
    float fl[] = {3.5f, -0.0f, -2.25f, 1e-30f, -1e30f, 0.0f, 100.0f, -0.5f, 2.0f};
    Rec fr[9];
    for (int i = 0; i < 9; i++) {
        fr[i].key = key_of_float(fl[i]);
        fr[i].tag = i;
    }
    radix_lsd(fr, 9, &ops);
    printf("\nfloats via bit transform:");
    for (int i = 0; i < 9; i++) printf(" %g", (double)fl[fr[i].tag]);
    printf("\n");

    multikey_demo();
    /* pigeonhole: exam scores 0..100 for 500 students, then the median from the counts */
    int hist[101] = {0};
    for (int i = 0; i < 500; i++) {
        int sc = (int)(rnd32() % 61) + (int)(rnd32() % 41);
        hist[sc]++;
    }
    int cum = 0, median = -1, mode = 0;
    for (int v = 0; v <= 100; v++) {
        cum += hist[v];
        if (median < 0 && cum >= 250) median = v;
        if (hist[v] > hist[mode]) mode = v;
    }
    printf("pigeonhole over 101 score values: median %d, mode %d (%d students)\n", median, mode, hist[mode]);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
