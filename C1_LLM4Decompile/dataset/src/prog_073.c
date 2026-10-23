/* prog_073 - Palindromic substrings (WYEM7U)
 * Longest palindromic substring by brute force O(n^3), centre expansion
 * O(n^2), dynamic programming table O(n^2) and Manacher's algorithm O(n),
 * all cross-checked. Also counts all palindromic substrings, lists the
 * distinct ones via a palindromic tree (eertree), finds the minimum
 * number of cuts for a palindrome partition, and the shortest palindrome
 * obtained by prepending characters (via the KMP failure function). */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXN 512

static long work;

static int is_pal(const char *s, int i, int j) {
    while (i < j) {
        work++;
        if (s[i++] != s[j--]) return 0;
    }
    return 1;
}

static int brute_longest(const char *s, int n, int *start) {
    int best = n ? 1 : 0;
    *start = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + best; j < n; j++)
            if (is_pal(s, i, j)) {
                best = j - i + 1;
                *start = i;
            }
    return best;
}

static int expand(const char *s, int n, int lo, int hi) {
    while (lo >= 0 && hi < n && s[lo] == s[hi]) {
        work++;
        lo--;
        hi++;
    }
    return hi - lo - 1;
}

static int centre_longest(const char *s, int n, int *start) {
    int best = 0;
    *start = 0;
    for (int c = 0; c < n; c++) {
        int odd = expand(s, n, c, c);
        int even = expand(s, n, c, c + 1);
        int len = odd > even ? odd : even;
        if (len > best) {
            best = len;
            *start = c - (len - 1) / 2;
        }
    }
    return best;
}

static unsigned char dp[MAXN][MAXN];

static int dp_longest(const char *s, int n, int *start, long *count) {
    int best = n ? 1 : 0;
    *start = 0;
    *count = 0;
    for (int len = 1; len <= n; len++)
        for (int i = 0; i + len <= n; i++) {
            int j = i + len - 1;
            work++;
            dp[i][j] = s[i] == s[j] && (len <= 2 || dp[i + 1][j - 1]);
            if (dp[i][j]) {
                (*count)++;
                if (len > best) {
                    best = len;
                    *start = i;
                }
            }
        }
    return best;
}

/* Manacher on the transformed string ^#a#b#...#$ ; p[i] = radius in the transformed string */
static int manacher(const char *s, int n, int *start, long *count) {
    static char t[2 * MAXN + 3];
    static int p[2 * MAXN + 3];
    int m = 0;
    t[m++] = '^';
    for (int i = 0; i < n; i++) {
        t[m++] = '#';
        t[m++] = s[i];
    }
    t[m++] = '#';
    t[m++] = '$';
    int centre = 0, right = 0, best = 0, best_c = 0;
    *count = 0;
    for (int i = 1; i < m - 1; i++) {
        int mirror = 2 * centre - i;
        p[i] = i < right ? (right - i < p[mirror] ? right - i : p[mirror]) : 0;
        while (t[i + p[i] + 1] == t[i - p[i] - 1]) {
            work++;
            p[i]++;
        }
        if (i + p[i] > right) {
            centre = i;
            right = i + p[i];
        }
        if (p[i] > best) {
            best = p[i];
            best_c = i;
        }
        *count += (p[i] + 1) / 2;   /* palindromes centred here */
    }
    *start = (best_c - best) / 2;
    return best;
}

/* ---- eertree: one node per distinct palindrome ---- */
typedef struct {
    int len, link;
    int next[26];
    int first_end;
} PNode;

static PNode tree[MAXN + 3];
static int tree_size;

static int eertree_build(const char *s, int n) {
    memset(tree, 0, sizeof(tree));
    for (int i = 0; i < MAXN + 3; i++) memset(tree[i].next, -1, sizeof(tree[i].next));
    tree[0].len = -1;    /* imaginary root */
    tree[0].link = 0;
    tree[1].len = 0;     /* empty string root */
    tree[1].link = 0;
    tree_size = 2;
    int last = 1;
    for (int i = 0; i < n; i++) {
        int c = s[i] - 'a';
        int cur = last;
        while (!(i - tree[cur].len - 1 >= 0 && s[i - tree[cur].len - 1] == s[i])) cur = tree[cur].link;
        if (tree[cur].next[c] >= 0) {
            last = tree[cur].next[c];
            continue;
        }
        int node = tree_size++;
        tree[node].len = tree[cur].len + 2;
        tree[node].first_end = i;
        tree[cur].next[c] = node;
        if (tree[node].len == 1) {
            tree[node].link = 1;
        } else {
            int x = tree[cur].link;
            while (!(i - tree[x].len - 1 >= 0 && s[i - tree[x].len - 1] == s[i])) x = tree[x].link;
            tree[node].link = tree[x].next[c];
        }
        last = node;
    }
    return tree_size - 2;
}

static int min_cuts(const char *s, int n) {
    static int cut[MAXN + 1];
    for (int i = 0; i <= n; i++) cut[i] = i - 1;      /* cut[i] = min cuts for prefix of length i */
    for (int c = 0; c < n; c++) {
        for (int r = 0; c - r >= 0 && c + r < n && s[c - r] == s[c + r]; r++)
            if (cut[c - r] + 1 < cut[c + r + 1]) cut[c + r + 1] = cut[c - r] + 1;
        for (int r = 0; c - r >= 0 && c + r + 1 < n && s[c - r] == s[c + r + 1]; r++)
            if (cut[c - r] + 1 < cut[c + r + 2]) cut[c + r + 2] = cut[c - r] + 1;
    }
    return cut[n];
}

/* longest palindromic prefix from the failure function of s + '#' + reverse(s) */
static int shortest_palindrome(const char *s, int n, char *out) {
    static char buf[2 * MAXN + 2];
    static int fail[2 * MAXN + 2];
    int m = 0;
    for (int i = 0; i < n; i++) buf[m++] = s[i];
    buf[m++] = '#';
    for (int i = n - 1; i >= 0; i--) buf[m++] = s[i];
    fail[0] = 0;
    for (int i = 1; i < m; i++) {
        int k = fail[i - 1];
        while (k > 0 && buf[i] != buf[k]) k = fail[k - 1];
        if (buf[i] == buf[k]) k++;
        fail[i] = k;
    }
    int keep = fail[m - 1];
    int k = 0;
    for (int i = n - 1; i >= keep; i--) out[k++] = s[i];
    memcpy(out + k, s, n);
    out[k + n] = '\0';
    return n - keep;
}

static void analyse(const char *s) {
    int n = (int)strlen(s);
    int a, b, c, d;
    long cnt_dp, cnt_man;
    long w1, w2, w3, w4;
    work = 0;
    int l1 = brute_longest(s, n, &a);
    w1 = work;
    work = 0;
    int l2 = centre_longest(s, n, &b);
    w2 = work;
    work = 0;
    int l3 = dp_longest(s, n, &c, &cnt_dp);
    w3 = work;
    work = 0;
    int l4 = manacher(s, n, &d, &cnt_man);
    w4 = work;
    printf("\"%.*s%s\" (n=%d)\n", n > 48 ? 48 : n, s, n > 48 ? "..." : "", n);
    printf("  longest palindrome length: brute %d, centre %d, dp %d, manacher %d -> \"%.*s\"\n", l1, l2, l3, l4,
           l4 > 40 ? 40 : l4, s + d);
    printf("  work: brute %ld, centre %ld, dp %ld, manacher %ld\n", w1, w2, w3, w4);
    printf("  palindromic substrings: dp %ld, manacher %ld; distinct (eertree) %d\n", cnt_dp, cnt_man,
           eertree_build(s, n));
    printf("  minimum cuts for a palindrome partition: %d\n", min_cuts(s, n));
    printf("  start of the reported palindrome: brute %d, centre %d, dp %d, manacher %d\n", a, b, c, d);
    if (l1 != l4 || l2 != l4 || l3 != l4 || cnt_dp != cnt_man) printf("  INCONSISTENT RESULTS\n");
}

int main(void) {
    printf("Palindromic substrings [%s]\n", NEPTUN);
    analyse("babad");
    analyse("forgeeksskeegfor");
    analyse("abacdfgdcaba");
    analyse("aaaaaaaaaa");
    analyse("abracadabra");
    static char longer[401];
    unsigned s = 99u;
    for (int i = 0; i < 400; i++) {
        s = s * 1103515245u + 12345u;
        longer[i] = "ab"[(s >> 16) & 1];
    }
    longer[400] = '\0';
    analyse(longer);
    const char *words[] = {"level", "abba", "eertree", "abcabba"};
    for (int i = 0; i < 4; i++) {
        int k = eertree_build(words[i], (int)strlen(words[i]));
        printf("distinct palindromes of %-8s (%d):", words[i], k);
        for (int v = 2; v < tree_size; v++)
            printf(" %.*s", tree[v].len, words[i] + tree[v].first_end - tree[v].len + 1);
        printf("\n");
    }
    const char *bases[] = {"aacecaaa", "abcd", "racecar", "WYEM7U"};
    for (int i = 0; i < 4; i++) {
        char out[64];
        int added = shortest_palindrome(bases[i], (int)strlen(bases[i]), out);
        printf("shortest palindrome by prepending to %-9s -> %s (+%d)\n", bases[i], out, added);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
