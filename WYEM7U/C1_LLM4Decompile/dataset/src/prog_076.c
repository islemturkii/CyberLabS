/* prog_076 - Spelling suggestions with a BK-tree (WYEM7U)
 * A dictionary is indexed in a Burkhard-Keller tree keyed by Levenshtein
 * distance, so fuzzy lookups prune subtrees with the triangle inequality.
 * Distances use a two-row DP with an early-exit band limit. Candidates
 * are re-ranked with a keyboard-aware substitution cost (neighbouring
 * keys are cheaper), word frequency and a Soundex match bonus. The
 * number of distance evaluations is compared against a linear scan. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    const char *word;
    int freq;
} Entry;

static const Entry DICT[] = {
    {"the", 1000}, {"there", 300}, {"their", 280}, {"they", 400}, {"then", 350}, {"than", 260}, {"that", 900},
    {"this", 700}, {"these", 220}, {"those", 180}, {"through", 160}, {"thought", 150}, {"though", 140},
    {"tough", 60}, {"rough", 40}, {"cough", 20}, {"enough", 120}, {"receive", 90}, {"believe", 110},
    {"achieve", 70}, {"separate", 80}, {"definitely", 75}, {"necessary", 85}, {"occurred", 50},
    {"embarrass", 25}, {"accommodate", 30}, {"calendar", 45}, {"argument", 65}, {"library", 70},
    {"government", 120}, {"february", 40}, {"wednesday", 55}, {"weird", 35}, {"friend", 140},
    {"science", 130}, {"security", 150}, {"secure", 90}, {"laboratory", 60}, {"binary", 70},
    {"compile", 80}, {"compiler", 75}, {"computer", 160}, {"program", 170}, {"programme", 30},
    {"assembly", 55}, {"function", 140}, {"variable", 90}, {"pointer", 70}, {"printer", 40},
    {"painter", 30}, {"pointed", 25}, {"neptun", 10}, {"student", 150}, {"university", 120},
    {"professor", 80}, {"exam", 90}, {"example", 160}, {"sample", 70}, {"simple", 150}, {"dimple", 5},
};
#define NDICT (int)(sizeof(DICT) / sizeof(DICT[0]))

static long distance_calls;

/* Levenshtein with two rows; returns limit + 1 as soon as every cell in a row exceeds limit */
static int levenshtein(const char *a, const char *b, int limit) {
    distance_calls++;
    int la = (int)strlen(a), lb = (int)strlen(b);
    if (abs(la - lb) > limit) return limit + 1;
    int prev[64], cur[64];
    for (int j = 0; j <= lb; j++) prev[j] = j;
    for (int i = 1; i <= la; i++) {
        cur[0] = i;
        int row_min = cur[0];
        for (int j = 1; j <= lb; j++) {
            int sub = prev[j - 1] + (a[i - 1] != b[j - 1]);
            int del = prev[j] + 1, ins = cur[j - 1] + 1;
            int v = sub < del ? sub : del;
            cur[j] = v < ins ? v : ins;
            if (cur[j] < row_min) row_min = cur[j];
        }
        if (row_min > limit) return limit + 1;
        memcpy(prev, cur, (lb + 1) * sizeof(int));
    }
    return prev[lb];
}

/* ---- BK-tree ---- */
#define MAXD 24

typedef struct BkNode {
    int entry;
    int child[MAXD];          /* child[d] = node at distance d, or -1 */
} BkNode;

static BkNode nodes[NDICT];
static int nnodes;

static void bk_insert(int entry) {
    if (nnodes == 0) {
        nodes[0].entry = entry;
        memset(nodes[0].child, -1, sizeof(nodes[0].child));
        nnodes = 1;
        return;
    }
    int cur = 0;
    for (;;) {
        int d = levenshtein(DICT[entry].word, DICT[nodes[cur].entry].word, 100);
        if (d == 0) return;
        if (nodes[cur].child[d] < 0) {
            int n = nnodes++;
            nodes[n].entry = entry;
            memset(nodes[n].child, -1, sizeof(nodes[n].child));
            nodes[cur].child[d] = n;
            return;
        }
        cur = nodes[cur].child[d];
    }
}

typedef struct {
    int entry;
    int dist;
    double score;
} Candidate;

static int bk_query(const char *q, int tol, Candidate *out, int max_out) {
    int stack[NDICT], top = 0, n = 0;
    stack[top++] = 0;
    while (top > 0) {
        int cur = stack[--top];
        const char *w = DICT[nodes[cur].entry].word;
        int d = levenshtein(q, w, 100);
        if (d <= tol && n < max_out) {
            out[n].entry = nodes[cur].entry;
            out[n].dist = d;
            n++;
        }
        /* triangle inequality: only children with |k - d| <= tol can contain matches */
        for (int k = d - tol; k <= d + tol; k++)
            if (k > 0 && k < MAXD && nodes[cur].child[k] >= 0) stack[top++] = nodes[cur].child[k];
    }
    return n;
}

static int tree_depth(int node) {
    int best = 0;
    for (int k = 0; k < MAXD; k++)
        if (nodes[node].child[k] >= 0) {
            int d = tree_depth(nodes[node].child[k]);
            if (d > best) best = d;
        }
    return best + 1;
}

/* ---- keyboard-aware cost ---- */
static const char *ROWS[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};

static int key_pos(char c, int *row, int *col) {
    for (int r = 0; r < 3; r++) {
        const char *p = strchr(ROWS[r], c);
        if (p) {
            *row = r;
            *col = (int)(p - ROWS[r]);
            return 1;
        }
    }
    return 0;
}

static double sub_cost(char a, char b) {
    if (a == b) return 0;
    int ra, ca, rb, cb;
    if (key_pos(a, &ra, &ca) && key_pos(b, &rb, &cb) && abs(ra - rb) <= 1 && abs(ca - cb) <= 1) return 0.5;
    return 1.0;
}

static double weighted_distance(const char *a, const char *b) {
    int la = (int)strlen(a), lb = (int)strlen(b);
    double d[64][64];
    for (int i = 0; i <= la; i++) d[i][0] = i;
    for (int j = 0; j <= lb; j++) d[0][j] = j;
    for (int i = 1; i <= la; i++)
        for (int j = 1; j <= lb; j++) {
            double v = d[i - 1][j - 1] + sub_cost(a[i - 1], b[j - 1]);
            if (d[i - 1][j] + 1 < v) v = d[i - 1][j] + 1;
            if (d[i][j - 1] + 1 < v) v = d[i][j - 1] + 1;
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] && d[i - 2][j - 2] + 0.7 < v)
                v = d[i - 2][j - 2] + 0.7;           /* transposition */
            d[i][j] = v;
        }
    return d[la][lb];
}

static void soundex(const char *w, char *out) {
    static const char code[26] = {'0', '1', '2', '3', '0', '1', '2', '0', '0', '2', '2', '4', '5',
                                  '5', '0', '1', '2', '6', '2', '3', '0', '1', '0', '2', '0', '2'};
    out[0] = (char)toupper((unsigned char)w[0]);
    int k = 1;
    char last = code[tolower((unsigned char)w[0]) - 'a'];
    for (int i = 1; w[i] && k < 4; i++) {
        char c = (char)tolower((unsigned char)w[i]);
        char cd = code[c - 'a'];
        if (cd != '0' && cd != last) out[k++] = cd;
        if (c != 'h' && c != 'w') last = cd;
    }
    while (k < 4) out[k++] = '0';
    out[4] = '\0';
}

static int cmp_candidate(const void *x, const void *y) {
    const Candidate *a = x, *b = y;
    if (a->score != b->score) return a->score < b->score ? -1 : 1;
    return strcmp(DICT[a->entry].word, DICT[b->entry].word);
}

static void suggest(const char *typo) {
    Candidate c[NDICT];
    distance_calls = 0;
    int n = bk_query(typo, 2, c, NDICT);
    long bk_calls = distance_calls;
    char sx[5], sw[5];
    soundex(typo, sx);
    for (int i = 0; i < n; i++) {
        const Entry *e = &DICT[c[i].entry];
        soundex(e->word, sw);
        c[i].score = weighted_distance(typo, e->word) - 0.002 * e->freq - (strcmp(sx, sw) == 0 ? 0.3 : 0);
    }
    qsort(c, n, sizeof(Candidate), cmp_candidate);
    printf("  %-11s soundex %s, %2d candidates within 2 (%2ld distance calls vs %d linear):", typo, sx, n,
           bk_calls, NDICT);
    for (int i = 0; i < n && i < 4; i++) printf(" %s(%d)", DICT[c[i].entry].word, c[i].dist);
    printf("\n");
}


static int in_dictionary(const char *w) {
    for (int i = 0; i < NDICT; i++)
        if (strcmp(DICT[i].word, w) == 0) return 1;
    return 0;
}

/* best-ranked dictionary word within distance 2, or -1 */
static int best_suggestion(const char *w) {
    Candidate c[NDICT];
    int n = bk_query(w, 2, c, NDICT);
    if (n == 0) return -1;
    char sx[5], sw[5];
    soundex(w, sx);
    for (int i = 0; i < n; i++) {
        soundex(DICT[c[i].entry].word, sw);
        c[i].score = weighted_distance(w, DICT[c[i].entry].word) - 0.002 * DICT[c[i].entry].freq -
                     (strcmp(sx, sw) == 0 ? 0.3 : 0);
    }
    qsort(c, n, sizeof(Candidate), cmp_candidate);
    return c[0].score < 1.6 ? c[0].entry : -1;
}

static void correct_sentence(const char *sentence) {
    char word[64], out[512];
    int k = 0, o = 0, fixes = 0;
    for (const char *p = sentence;; p++) {
        if (isalpha((unsigned char)*p) && k < 63) {
            word[k++] = (char)tolower((unsigned char)*p);
            continue;
        }
        if (k > 0) {
            word[k] = '\0';
            const char *use = word;
            if (!in_dictionary(word)) {
                int b = best_suggestion(word);
                if (b >= 0) {
                    use = DICT[b].word;
                    fixes++;
                }
            }
            o += snprintf(out + o, sizeof(out) - o, "%s", use);
            k = 0;
        }
        if (!*p) break;
        if (o < (int)sizeof(out) - 1) out[o++] = *p;
        out[o] = '\0';
    }
    printf("  in : %s\n  out: %s  (%d corrections)\n", sentence, out, fixes);
}

int main(void) {
    printf("Spelling suggestions [%s]\n", NEPTUN);
    for (int i = 0; i < NDICT; i++) bk_insert(i);
    printf("BK-tree over %d words, depth %d, %ld distance calls to build\n", nnodes, tree_depth(0), distance_calls);
    const char *checks[][2] = {{"kitten", "sitting"}, {"flaw", "lawn"}, {"secure", "security"}, {"abc", "abc"}};
    for (int i = 0; i < 4; i++)
    {
        int full = levenshtein(checks[i][0], checks[i][1], 100);
        int bounded = levenshtein(checks[i][0], checks[i][1], 1);
        printf("  lev(%s, %s) = %d; with limit 1 the banded version reports %s\n", checks[i][0], checks[i][1],
               full, bounded > 1 ? "\"more than 1\" early" : (bounded == 0 ? "0" : "1"));
    }
    printf("keyboard-aware distances: thr->the %.2f, thw->the %.2f (w is next to e), teh->the %.2f\n",
           weighted_distance("thr", "the"), weighted_distance("thw", "the"), weighted_distance("teh", "the"));
    char a[5], b[5], c[5];
    soundex("robert", a);
    soundex("rupert", b);
    soundex("ashcraft", c);
    printf("soundex: robert %s, rupert %s, ashcraft %s\n", a, b, c);
    printf("suggestions:\n");
    const char *typos[] = {"teh", "recieve", "seperate", "definately", "neccessary", "freind", "pointr",
                           "compuetr", "secruity", "univercity", "simpel", "wierd", "thru", "xyzzy"};
    for (int i = 0; i < 14; i++) suggest(typos[i]);
    printf("sentence correction:\n");
    correct_sentence("teh studnet will recieve their exma resluts thru the universty");
    correct_sentence("a simpel compiler turns teh progam into assembley");
    printf("done [%s]\n", NEPTUN);
    return 0;
}
