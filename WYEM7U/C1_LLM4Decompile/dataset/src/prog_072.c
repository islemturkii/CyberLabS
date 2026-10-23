/* prog_072 - Exact string matching algorithms (WYEM7U)
 * Naive search, Knuth-Morris-Pratt (prefix function), Rabin-Karp rolling
 * hash (with spurious-hit counting), Boyer-Moore-Horspool, the Z
 * algorithm, and Aho-Corasick for many patterns at once. All report the
 * same match positions and are compared by character comparisons on
 * natural text, a periodic worst case and a DNA-like alphabet. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXM 64
#define MAXHITS 4096

static long compares;

static int eq(char a, char b) {
    compares++;
    return a == b;
}

static int naive(const char *t, int n, const char *p, int m, int *hits) {
    int k = 0;
    for (int i = 0; i + m <= n; i++) {
        int j = 0;
        while (j < m && eq(t[i + j], p[j])) j++;
        if (j == m && k < MAXHITS) hits[k++] = i;
    }
    return k;
}

static void prefix_function(const char *p, int m, int *pi) {
    pi[0] = 0;
    for (int i = 1; i < m; i++) {
        int k = pi[i - 1];
        while (k > 0 && !eq(p[i], p[k])) k = pi[k - 1];
        if (eq(p[i], p[k])) k++;
        pi[i] = k;
    }
}

static int kmp(const char *t, int n, const char *p, int m, int *hits) {
    int pi[MAXM];
    prefix_function(p, m, pi);
    int k = 0, q = 0;
    for (int i = 0; i < n; i++) {
        while (q > 0 && !eq(t[i], p[q])) q = pi[q - 1];
        if (eq(t[i], p[q])) q++;
        if (q == m) {
            if (k < MAXHITS) hits[k++] = i - m + 1;
            q = pi[q - 1];
        }
    }
    return k;
}

static long spurious;

static int rabin_karp(const char *t, int n, const char *p, int m, int *hits) {
    const unsigned long long B = 257, MOD = 1000000007ULL;
    unsigned long long hp = 0, ht = 0, power = 1;
    if (m > n) return 0;
    for (int i = 0; i < m; i++) {
        hp = (hp * B + (unsigned char)p[i]) % MOD;
        ht = (ht * B + (unsigned char)t[i]) % MOD;
        if (i) power = power * B % MOD;
    }
    int k = 0;
    for (int i = 0;; i++) {
        if (hp == ht) {
            int j = 0;
            while (j < m && eq(t[i + j], p[j])) j++;
            if (j == m) {
                if (k < MAXHITS) hits[k++] = i;
            } else {
                spurious++;
            }
        }
        if (i + m >= n) break;
        ht = (ht + MOD - (unsigned char)t[i] * power % MOD) % MOD;
        ht = (ht * B + (unsigned char)t[i + m]) % MOD;
    }
    return k;
}

static int horspool(const char *t, int n, const char *p, int m, int *hits) {
    int shift[256];
    for (int c = 0; c < 256; c++) shift[c] = m;
    for (int i = 0; i < m - 1; i++) shift[(unsigned char)p[i]] = m - 1 - i;
    int k = 0, i = 0;
    while (i + m <= n) {
        int j = m - 1;
        while (j >= 0 && eq(t[i + j], p[j])) j--;
        if (j < 0 && k < MAXHITS) hits[k++] = i;
        i += shift[(unsigned char)t[i + m - 1]];
    }
    return k;
}

/* Z-array of pattern + '\x01' + text; z[i] = longest common prefix with the whole string */
static int z_search(const char *t, int n, const char *p, int m, int *hits) {
    static char s[20000];
    static int z[20000];
    int len = m + 1 + n;
    memcpy(s, p, m);
    s[m] = '\x01';
    memcpy(s + m + 1, t, n);
    z[0] = len;
    int l = 0, r = 0, k = 0;
    for (int i = 1; i < len; i++) {
        z[i] = 0;
        if (i < r) z[i] = r - i < z[i - l] ? r - i : z[i - l];
        while (i + z[i] < len && eq(s[z[i]], s[i + z[i]])) z[i]++;
        if (i + z[i] > r) {
            l = i;
            r = i + z[i];
        }
        if (i > m && z[i] >= m && k < MAXHITS) hits[k++] = i - m - 1;
    }
    return k;
}

/* ---- Aho-Corasick automaton over lowercase letters ---- */
#define AC_NODES 512

static int ac_goto[AC_NODES][26];
static int ac_fail[AC_NODES];
static int ac_out[AC_NODES];      /* bitmask of patterns ending here (via output links) */
static int ac_count;

static void ac_build(const char **pats, int np) {
    memset(ac_goto, -1, sizeof(ac_goto));
    memset(ac_out, 0, sizeof(ac_out));
    ac_count = 1;
    for (int p = 0; p < np; p++) {
        int v = 0;
        for (const char *c = pats[p]; *c; c++) {
            int ch = *c - 'a';
            if (ac_goto[v][ch] < 0) ac_goto[v][ch] = ac_count++;
            v = ac_goto[v][ch];
        }
        ac_out[v] |= 1 << p;
    }
    int queue[AC_NODES], head = 0, tail = 0;
    for (int ch = 0; ch < 26; ch++) {
        if (ac_goto[0][ch] < 0) ac_goto[0][ch] = 0;
        else {
            ac_fail[ac_goto[0][ch]] = 0;
            queue[tail++] = ac_goto[0][ch];
        }
    }
    while (head < tail) {
        int v = queue[head++];
        ac_out[v] |= ac_out[ac_fail[v]];
        for (int ch = 0; ch < 26; ch++) {
            int u = ac_goto[v][ch];
            if (u < 0) ac_goto[v][ch] = ac_goto[ac_fail[v]][ch];
            else {
                ac_fail[u] = ac_goto[ac_fail[v]][ch];
                queue[tail++] = u;
            }
        }
    }
}

static void ac_search(const char *t, const char **pats, int np, int *counts, int *first) {
    for (int p = 0; p < np; p++) {
        counts[p] = 0;
        first[p] = -1;
    }
    int v = 0;
    for (int i = 0; t[i]; i++) {
        char c = t[i];
        if (c < 'a' || c > 'z') {
            v = 0;
            continue;
        }
        v = ac_goto[v][c - 'a'];
        for (int p = 0; p < np; p++)
            if (ac_out[v] & (1 << p)) {
                counts[p]++;
                if (first[p] < 0) first[p] = i - (int)strlen(pats[p]) + 1;
            }
    }
}

typedef int (*Matcher)(const char *, int, const char *, int, int *);

static void compare_all(const char *title, const char *t, const char *p) {
    struct {
        const char *name;
        Matcher f;
    } algs[] = {{"naive", naive}, {"kmp", kmp}, {"rabin-karp", rabin_karp}, {"horspool", horspool},
                {"z-algorithm", z_search}};
    int n = (int)strlen(t), m = (int)strlen(p);
    static int ref[MAXHITS], hits[MAXHITS];
    int nref = 0;
    printf("%s: text %d chars, pattern \"%s\"\n", title, n, p);
    for (int a = 0; a < 5; a++) {
        compares = 0;
        spurious = 0;
        int k = algs[a].f(t, n, p, m, hits);
        if (a == 0) {
            nref = k;
            memcpy(ref, hits, k * sizeof(int));
        }
        int same = k == nref && memcmp(ref, hits, k * sizeof(int)) == 0;
        printf("  %-12s matches %4d  comparisons %7ld  (%.2f per text char)%s", algs[a].name, k, compares,
               (double)compares / n, same ? "" : "  MISMATCH");
        if (algs[a].f == rabin_karp) printf("  spurious hash hits %ld", spurious);
        printf("\n");
    }
    printf("  first positions:");
    for (int i = 0; i < nref && i < 8; i++) printf(" %d", ref[i]);
    printf("\n");
}

int main(void) {
    printf("String matching [%s]\n", NEPTUN);
    const char *prose =
        "it was the best of times it was the worst of times it was the age of wisdom it was the age of "
        "foolishness it was the epoch of belief it was the epoch of incredulity it was the season of light it "
        "was the season of darkness it was the spring of hope it was the winter of despair";
    compare_all("prose", prose, "the season");
    compare_all("prose", prose, "it was");
    static char periodic[4001];
    for (int i = 0; i < 4000; i++) periodic[i] = 'a';
    periodic[4000] = '\0';
    compare_all("all a's (worst case for naive)", periodic, "aaaaaaaaab");
    compare_all("all a's, matching everywhere", periodic, "aaaaa");
    static char dna[8001];
    unsigned s = 2026u;
    for (int i = 0; i < 8000; i++) {
        s = s * 1664525u + 1013904223u;
        dna[i] = "ACGT"[(s >> 24) & 3];
    }
    dna[8000] = '\0';
    memcpy(dna + 5000, "GATTACAGATTACA", 14);
    compare_all("random DNA", dna, "GATTACA");
    compare_all("random DNA", dna, "ACGTACGTAC");
    printf("(rabin-karp comparisons are verification only; every text character also costs one\n"
           " rolling-hash update, so its total work is still linear in the text length)\n");

    int pi[MAXM];
    const char *pp = "abacabadabacaba";
    prefix_function(pp, (int)strlen(pp), pi);
    printf("prefix function of %s:", pp);
    for (int i = 0; pp[i]; i++) printf(" %d", pi[i]);
    printf("\n");

    const char *pats[] = {"he", "she", "his", "hers", "was", "age", "season", "it"};
    int np = 8, counts[8], first[8];
    ac_build(pats, np);
    ac_search(prose, pats, np, counts, first);
    printf("Aho-Corasick with %d patterns (%d trie states):\n", np, ac_count);
    for (int p = 0; p < np; p++) printf("  %-7s occurrences %2d first at %d\n", pats[p], counts[p], first[p]);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
