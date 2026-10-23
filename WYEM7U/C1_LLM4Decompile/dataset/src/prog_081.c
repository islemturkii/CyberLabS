/* prog_081 - Permutations and combinations (WYEM7U)
 * Lexicographic next permutation, Heap's algorithm (one swap per step),
 * permutation ranking/unranking, cycle decomposition with sign and order,
 * inverse and composition, derangement enumeration versus the recurrence
 * D(n) = (n-1)(D(n-1) + D(n-2)), k-combinations in lexicographic order
 * with ranking in the combinatorial number system, combinations with
 * repetition, and distinct permutations of a multiset. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXN 12

static void swap(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

static void print_perm(const int *p, int n) {
    for (int i = 0; i < n; i++) printf("%d", p[i]);
}

/* rearranges into the next lexicographic permutation; returns 0 after the last one */
static int next_permutation(int *p, int n) {
    int i = n - 2;
    while (i >= 0 && p[i] >= p[i + 1]) i--;
    if (i < 0) return 0;
    int j = n - 1;
    while (p[j] <= p[i]) j--;
    swap(&p[i], &p[j]);
    for (int l = i + 1, r = n - 1; l < r; l++, r--) swap(&p[l], &p[r]);
    return 1;
}

static long heap_count;
static int heap_first[6][MAXN];

/* iterative Heap's algorithm: each new permutation differs by a single swap */
static void heaps(int *a, int n) {
    int c[MAXN] = {0};
    heap_count = 1;
    memcpy(heap_first[0], a, n * sizeof(int));
    int i = 0;
    while (i < n) {
        if (c[i] < i) {
            if (i % 2 == 0) swap(&a[0], &a[i]);
            else swap(&a[c[i]], &a[i]);
            if (heap_count < 6) memcpy(heap_first[heap_count], a, n * sizeof(int));
            heap_count++;
            c[i]++;
            i = 0;
        } else {
            c[i] = 0;
            i++;
        }
    }
}

static long factorial(int n) {
    long f = 1;
    for (int i = 2; i <= n; i++) f *= i;
    return f;
}

static long perm_rank(const int *p, int n) {
    long r = 0;
    for (int i = 0; i < n; i++) {
        int smaller = 0;
        for (int j = i + 1; j < n; j++)
            if (p[j] < p[i]) smaller++;
        r += smaller * factorial(n - 1 - i);
    }
    return r;
}

static void perm_unrank(long r, int n, int *p) {
    int avail[MAXN];
    for (int i = 0; i < n; i++) avail[i] = i;
    int m = n;
    for (int i = 0; i < n; i++) {
        long f = factorial(n - 1 - i);
        int idx = (int)(r / f);
        r %= f;
        p[i] = avail[idx];
        for (int k = idx; k < m - 1; k++) avail[k] = avail[k + 1];
        m--;
    }
}

static long gcd(long a, long b) {
    while (b) {
        long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

/* prints cycles, returns the sign (+1/-1) and stores the order (lcm of cycle lengths) */
static int cycles(const int *p, int n, long *order, int print) {
    int seen[MAXN] = {0};
    int transpositions = 0;
    *order = 1;
    for (int s = 0; s < n; s++) {
        if (seen[s]) continue;
        int len = 0, x = s;
        if (print) printf("(");
        while (!seen[x]) {
            seen[x] = 1;
            if (print) printf(len ? " %d" : "%d", x);
            x = p[x];
            len++;
        }
        if (print) printf(")");
        transpositions += len - 1;
        *order = *order / gcd(*order, len) * len;
    }
    return transpositions % 2 ? -1 : 1;
}

static void inverse(const int *p, int n, int *inv) {
    for (int i = 0; i < n; i++) inv[p[i]] = i;
}

static void compose(const int *p, const int *q, int n, int *out) {   /* (p o q)(i) = p[q[i]] */
    for (int i = 0; i < n; i++) out[i] = p[q[i]];
}

static long derangement_formula(int n) {
    if (n == 0) return 1;
    if (n == 1) return 0;
    long a = 1, b = 0;            /* D(0), D(1) */
    for (int k = 2; k <= n; k++) {
        long c = (k - 1) * (a + b);
        a = b;
        b = c;
    }
    return b;
}

static long count_derangements(int n) {
    int p[MAXN];
    for (int i = 0; i < n; i++) p[i] = i;
    long count = 0;
    do {
        int ok = 1;
        for (int i = 0; i < n && ok; i++)
            if (p[i] == i) ok = 0;
        count += ok;
    } while (next_permutation(p, n));
    return count;
}

static long binom(int n, int k) {
    if (k < 0 || k > n) return 0;
    long r = 1;
    for (int i = 1; i <= k; i++) r = r * (n - k + i) / i;
    return r;
}

static int next_combination(int *c, int k, int n) {
    int i = k - 1;
    while (i >= 0 && c[i] == n - k + i) i--;
    if (i < 0) return 0;
    c[i]++;
    for (int j = i + 1; j < k; j++) c[j] = c[j - 1] + 1;
    return 1;
}

/* combinatorial number system: rank = sum C(c_i, i+1) for increasing c (colex order) */
static long comb_rank_colex(const int *c, int k) {
    long r = 0;
    for (int i = 0; i < k; i++) r += binom(c[i], i + 1);
    return r;
}

static long multiset_perms(const char *s) {
    int count[256] = {0}, n = 0;
    for (; *s; s++, n++) count[(unsigned char)*s]++;
    long r = factorial(n);
    for (int c = 0; c < 256; c++) r /= factorial(count[c]);
    return r;
}

static long enumerate_multiset(const char *s, int show) {
    int p[MAXN], n = (int)strlen(s);
    for (int i = 0; i < n; i++) p[i] = (unsigned char)s[i];
    for (int i = 1; i < n; i++)          /* sort to the first permutation */
        for (int j = i; j > 0 && p[j - 1] > p[j]; j--) swap(&p[j], &p[j - 1]);
    long count = 0;
    do {
        if (show && count < 8) {
            printf(" ");
            for (int i = 0; i < n; i++) putchar(p[i]);
        }
        count++;
    } while (next_permutation(p, n));
    return count;
}

int main(void) {
    printf("Permutations and combinations [%s]\n", NEPTUN);
    int p[MAXN] = {0, 1, 2, 3};
    printf("lexicographic permutations of 0123 with ranks:\n ");
    int k = 0;
    do {
        printf(" ");
        print_perm(p, 4);
        printf(":%ld", perm_rank(p, 4));
        if (++k % 8 == 0) printf("\n ");
    } while (next_permutation(p, 4));
    int u[MAXN];
    perm_unrank(1000000 - 1, 10, u);
    printf("the millionth permutation of 0..9 is ");
    print_perm(u, 10);
    printf(" (rank check %ld)\n", perm_rank(u, 10) + 1);

    int a[MAXN] = {1, 2, 3, 4};
    heaps(a, 4);
    printf("Heap's algorithm generated %ld permutations, first six:", heap_count);
    for (int i = 0; i < 6; i++) {
        printf(" ");
        print_perm(heap_first[i], 4);
    }
    printf("\n");

    int q[] = {3, 0, 4, 1, 2, 7, 5, 6, 8};
    long order;
    printf("permutation ");
    print_perm(q, 9);
    printf(" in cycle notation: ");
    int sign = cycles(q, 9, &order, 1);
    printf(", sign %+d, order %ld\n", sign, order);
    int inv[MAXN], comp[MAXN], power[MAXN];
    inverse(q, 9, inv);
    compose(q, inv, 9, comp);
    printf("  inverse ");
    print_perm(inv, 9);
    printf(", q o q^-1 = ");
    print_perm(comp, 9);
    memcpy(power, q, sizeof(q));
    for (long t = 1; t < order; t++) {
        compose(q, power, 9, comp);
        memcpy(power, comp, sizeof(q));
    }
    printf(", q^%ld = ", order);
    print_perm(power, 9);
    printf("\n");

    printf("derangements: n  enumerated  recurrence  n!/e\n");
    for (int n = 1; n <= 9; n++)
        printf("              %d  %10ld  %10ld  %.2f\n", n, count_derangements(n), derangement_formula(n),
               factorial(n) / 2.718281828459045);

    int c[MAXN] = {0, 1, 2};
    printf("3-combinations of 0..5 (lex) with colex ranks:");
    k = 0;
    do {
        printf(" {%d%d%d}:%ld", c[0], c[1], c[2], comb_rank_colex(c, 3));
        k++;
    } while (next_combination(c, 3, 6));
    printf("\n  count %d = C(6,3) = %ld\n", k, binom(6, 3));
    printf("combinations with repetition: choosing 3 scoops from 5 flavours = C(7,3) = %ld\n", binom(7, 3));
    const char *words[] = {"aabb", "banana", "WYEM7U", "mississip"};
    for (int i = 0; i < 4; i++) {
        printf("distinct permutations of %-10s formula %6ld,", words[i], multiset_perms(words[i]));
        long e = enumerate_multiset(words[i], i < 2);
        printf(" enumerated %ld\n", e);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
