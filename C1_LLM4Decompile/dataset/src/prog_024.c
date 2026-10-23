/* prog_024 - String alignment dynamic programming (WYEM7U)
 * Longest common subsequence with reconstruction, Levenshtein edit
 * distance with an edit script, Damerau transpositions, longest common
 * substring, Needleman-Wunsch global alignment and Hamming distance. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXL 64

static int L[MAXL + 1][MAXL + 1];

static int max2(int a, int b) {
    return a > b ? a : b;
}

static int min3(int a, int b, int c) {
    int m = a < b ? a : b;
    return m < c ? m : c;
}

static int lcs_length(const char *a, const char *b) {
    int n = (int)strlen(a);
    int m = (int)strlen(b);
    for (int i = 0; i <= n; i++) {
        for (int j = 0; j <= m; j++) {
            if (i == 0 || j == 0) {
                L[i][j] = 0;
            } else if (a[i - 1] == b[j - 1]) {
                L[i][j] = L[i - 1][j - 1] + 1;
            } else {
                L[i][j] = max2(L[i - 1][j], L[i][j - 1]);
            }
        }
    }
    return L[n][m];
}

static void lcs_string(const char *a, const char *b, char *out) {
    int n = (int)strlen(a);
    int m = (int)strlen(b);
    int len = lcs_length(a, b);
    out[len] = '\0';
    int i = n;
    int j = m;
    while (i > 0 && j > 0) {
        if (a[i - 1] == b[j - 1]) {
            out[--len] = a[i - 1];
            i--;
            j--;
        } else if (L[i - 1][j] >= L[i][j - 1]) {
            i--;
        } else {
            j--;
        }
    }
}

static int edit_distance(const char *a, const char *b, int show_script) {
    int n = (int)strlen(a);
    int m = (int)strlen(b);
    int D[MAXL + 1][MAXL + 1];
    for (int i = 0; i <= n; i++) D[i][0] = i;
    for (int j = 0; j <= m; j++) D[0][j] = j;
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            int cost = a[i - 1] != b[j - 1];
            D[i][j] = min3(D[i - 1][j] + 1, D[i][j - 1] + 1, D[i - 1][j - 1] + cost);
        }
    }
    if (show_script) {
        char ops[2 * MAXL + 1];
        int k = 0;
        int i = n;
        int j = m;
        while (i > 0 || j > 0) {
            if (i > 0 && j > 0 && D[i][j] == D[i - 1][j - 1] + (a[i - 1] != b[j - 1])) {
                ops[k++] = a[i - 1] == b[j - 1] ? '=' : 'S';
                i--;
                j--;
            } else if (i > 0 && D[i][j] == D[i - 1][j] + 1) {
                ops[k++] = 'D';
                i--;
            } else {
                ops[k++] = 'I';
                j--;
            }
        }
        printf("    script: ");
        for (int x = k - 1; x >= 0; x--) putchar(ops[x]);
        printf("\n");
    }
    return D[n][m];
}

static int damerau(const char *a, const char *b) {
    int n = (int)strlen(a);
    int m = (int)strlen(b);
    int D[MAXL + 1][MAXL + 1];
    for (int i = 0; i <= n; i++) D[i][0] = i;
    for (int j = 0; j <= m; j++) D[0][j] = j;
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            int cost = a[i - 1] != b[j - 1];
            D[i][j] = min3(D[i - 1][j] + 1, D[i][j - 1] + 1, D[i - 1][j - 1] + cost);
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) {
                if (D[i - 2][j - 2] + 1 < D[i][j]) D[i][j] = D[i - 2][j - 2] + 1;
            }
        }
    }
    return D[n][m];
}

static int longest_common_substring(const char *a, const char *b, int *end_a) {
    int n = (int)strlen(a);
    int m = (int)strlen(b);
    int best = 0;
    *end_a = 0;
    for (int i = 0; i <= n; i++) {
        for (int j = 0; j <= m; j++) {
            if (i == 0 || j == 0 || a[i - 1] != b[j - 1]) {
                L[i][j] = 0;
            } else {
                L[i][j] = L[i - 1][j - 1] + 1;
                if (L[i][j] > best) {
                    best = L[i][j];
                    *end_a = i;
                }
            }
        }
    }
    return best;
}

static int global_align(const char *a, const char *b, int match, int mismatch, int gap) {
    int n = (int)strlen(a);
    int m = (int)strlen(b);
    int S[MAXL + 1][MAXL + 1];
    for (int i = 0; i <= n; i++) S[i][0] = i * gap;
    for (int j = 0; j <= m; j++) S[0][j] = j * gap;
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            int diag = S[i - 1][j - 1] + (a[i - 1] == b[j - 1] ? match : mismatch);
            int up = S[i - 1][j] + gap;
            int left = S[i][j - 1] + gap;
            int best = diag > up ? diag : up;
            S[i][j] = best > left ? best : left;
        }
    }
    char ra[2 * MAXL + 1];
    char rb[2 * MAXL + 1];
    int k = 0;
    int i = n;
    int j = m;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && S[i][j] == S[i - 1][j - 1] + (a[i - 1] == b[j - 1] ? match : mismatch)) {
            ra[k] = a[i - 1];
            rb[k] = b[j - 1];
            i--;
            j--;
        } else if (i > 0 && S[i][j] == S[i - 1][j] + gap) {
            ra[k] = a[i - 1];
            rb[k] = '-';
            i--;
        } else {
            ra[k] = '-';
            rb[k] = b[j - 1];
            j--;
        }
        k++;
    }
    printf("    ");
    for (int x = k - 1; x >= 0; x--) putchar(ra[x]);
    printf("\n    ");
    for (int x = k - 1; x >= 0; x--) putchar(ra[x] == rb[x] ? '|' : ' ');
    printf("\n    ");
    for (int x = k - 1; x >= 0; x--) putchar(rb[x]);
    printf("\n");
    return S[n][m];
}

static int hamming(const char *a, const char *b) {
    if (strlen(a) != strlen(b)) return -1;
    int d = 0;
    for (int i = 0; a[i]; i++) d += a[i] != b[i];
    return d;
}

static double similarity(const char *a, const char *b) {
    int n = (int)strlen(a);
    int m = (int)strlen(b);
    int longest = n > m ? n : m;
    if (longest == 0) return 1.0;
    return 1.0 - (double)edit_distance(a, b, 0) / longest;
}

static int longest_palindromic_subsequence(const char *s) {
    int n = (int)strlen(s);
    for (int i = n - 1; i >= 0; i--) {
        L[i][i] = 1;
        for (int j = i + 1; j < n; j++) {
            if (s[i] == s[j]) L[i][j] = L[i + 1][j - 1] + 2;
            else L[i][j] = max2(L[i + 1][j], L[i][j - 1]);
        }
    }
    return n ? L[0][n - 1] : 0;
}

static int shortest_supersequence(const char *a, const char *b) {
    return (int)strlen(a) + (int)strlen(b) - lcs_length(a, b);
}

/* number of distinct ways pattern t occurs as a subsequence of s */
static long long count_subsequences(const char *s, const char *t) {
    int n = (int)strlen(s);
    int m = (int)strlen(t);
    long long ways[MAXL + 1];
    for (int j = 0; j <= m; j++) ways[j] = 0;
    ways[0] = 1;
    for (int i = 1; i <= n; i++) {
        for (int j = m; j >= 1; j--) {
            if (s[i - 1] == t[j - 1]) ways[j] += ways[j - 1];
        }
    }
    return ways[m];
}

int main(void) {
    printf("String alignment DP [%s]\n", NEPTUN);
    const char *pairs[][2] = {
        {"kitten", "sitting"}, {"flaw", "lawn"}, {"intention", "execution"},
        {"AGGTAB", "GXTXAYB"}, {"ca", "ac"}, {"algorithm", "altruistic"},
        {"karolin", "kathrin"}, {"WYEM7U", "WYEMU7"}
    };
    int np = (int)(sizeof(pairs) / sizeof(pairs[0]));
    char buf[MAXL + 1];
    for (int p = 0; p < np; p++) {
        const char *a = pairs[p][0];
        const char *b = pairs[p][1];
        lcs_string(a, b, buf);
        int end;
        int sub = longest_common_substring(a, b, &end);
        printf("%s vs %s\n", a, b);
        printf("    lcs=%d (\"%s\") substring=%d (\"%.*s\")\n", (int)strlen(buf), buf, sub, sub, a + end - sub);
        int ed = edit_distance(a, b, 1);
        printf("    levenshtein=%d damerau=%d hamming=%d similarity=%.3f\n",
               ed, damerau(a, b), hamming(a, b), similarity(a, b));
    }
    const char *pals[] = {"bbbab", "character", "agbdba", "WYEM7U7MEYW"};
    for (int i = 0; i < 4; i++)
        printf("longest palindromic subsequence of %-12s %d\n", pals[i], longest_palindromic_subsequence(pals[i]));
    printf("shortest common supersequence(AGGTAB, GXTXAYB) = %d\n", shortest_supersequence("AGGTAB", "GXTXAYB"));
    printf("occurrences of \"rabbit\" in \"rabbbit\" as subsequence: %lld\n", count_subsequences("rabbbit", "rabbit"));
    printf("occurrences of \"bag\" in \"babgbag\" as subsequence: %lld\n", count_subsequences("babgbag", "bag"));
    printf("global alignment (match +2, mismatch -1, gap -2):\n");
    printf("    score %d\n", global_align("GATTACA", "GCATGCU", 2, -1, -2));
    printf("    score %d\n", global_align("SECURITY", "SCRUTINY", 2, -1, -2));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
