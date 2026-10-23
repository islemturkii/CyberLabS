/* prog_025 - Interval dynamic programming (WYEM7U)
 * Optimal matrix-chain parenthesisation, optimal binary search tree
 * construction, minimum cost polygon triangulation and the burst-balloons
 * style maximisation, each with reconstruction of the optimal structure. */
#include <stdio.h>
#include <limits.h>
#include <math.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXN 12

static long long cost[MAXN][MAXN];
static int split[MAXN][MAXN];

static long long matrix_chain(const int *dims, int n) {
    for (int i = 1; i <= n; i++) cost[i][i] = 0;
    for (int len = 2; len <= n; len++) {
        for (int i = 1; i + len - 1 <= n; i++) {
            int j = i + len - 1;
            cost[i][j] = LLONG_MAX;
            for (int k = i; k < j; k++) {
                long long c = cost[i][k] + cost[k + 1][j] + (long long)dims[i - 1] * dims[k] * dims[j];
                if (c < cost[i][j]) {
                    cost[i][j] = c;
                    split[i][j] = k;
                }
            }
        }
    }
    return cost[1][n];
}

static void print_parens(int i, int j) {
    if (i == j) {
        printf("A%d", i);
        return;
    }
    printf("(");
    print_parens(i, split[i][j]);
    printf(" x ");
    print_parens(split[i][j] + 1, j);
    printf(")");
}

static long long naive_left_to_right(const int *dims, int n) {
    long long total = 0;
    int rows = dims[0];
    for (int k = 1; k < n; k++) total += (long long)rows * dims[k] * dims[k + 1];
    return total;
}

static double obst_cost[MAXN + 1][MAXN + 1];
static int obst_root[MAXN + 1][MAXN + 1];

static double optimal_bst(const double *p, int n) {
    double w[MAXN + 1][MAXN + 1];
    for (int i = 0; i <= n; i++) {
        obst_cost[i][i] = 0.0;
        w[i][i] = 0.0;
    }
    for (int len = 1; len <= n; len++) {
        for (int i = 0; i + len <= n; i++) {
            int j = i + len;
            w[i][j] = w[i][j - 1] + p[j - 1];
            obst_cost[i][j] = 1e18;
            for (int r = i; r < j; r++) {
                double c = obst_cost[i][r] + obst_cost[r + 1][j] + w[i][j];
                if (c < obst_cost[i][j]) {
                    obst_cost[i][j] = c;
                    obst_root[i][j] = r;
                }
            }
        }
    }
    return obst_cost[0][n];
}

static void print_bst(const char **keys, int i, int j, int depth) {
    if (i >= j) return;
    int r = obst_root[i][j];
    for (int d = 0; d < depth; d++) printf("    ");
    printf("%s\n", keys[r]);
    print_bst(keys, i, r, depth + 1);
    print_bst(keys, r + 1, j, depth + 1);
}

static double tri_cost[MAXN][MAXN];

static double dist(const double *x, const double *y, int a, int b) {
    double dx = x[a] - x[b];
    double dy = y[a] - y[b];
    return sqrt(dx * dx + dy * dy);
}

static double triangulate(const double *x, const double *y, int n) {
    for (int gap = 0; gap < n; gap++) {
        for (int i = 0, j = gap; j < n; i++, j++) {
            if (j < i + 2) {
                tri_cost[i][j] = 0.0;
                continue;
            }
            tri_cost[i][j] = 1e18;
            for (int k = i + 1; k < j; k++) {
                double per = dist(x, y, i, k) + dist(x, y, k, j) + dist(x, y, i, j);
                double c = tri_cost[i][k] + tri_cost[k][j] + per;
                if (c < tri_cost[i][j]) tri_cost[i][j] = c;
            }
        }
    }
    return tri_cost[0][n - 1];
}

static long long balloons(const int *vals, int n) {
    int a[MAXN + 2];
    long long best[MAXN + 2][MAXN + 2] = {{0}};
    a[0] = 1;
    a[n + 1] = 1;
    for (int i = 0; i < n; i++) a[i + 1] = vals[i];
    for (int len = 1; len <= n; len++) {
        for (int left = 1; left + len - 1 <= n; left++) {
            int right = left + len - 1;
            for (int k = left; k <= right; k++) {
                long long c = best[left][k - 1] + best[k + 1][right] + (long long)a[left - 1] * a[k] * a[right + 1];
                if (c > best[left][right]) best[left][right] = c;
            }
        }
    }
    return best[1][n];
}

/* minimum cuts so that every piece of the string is a palindrome */
static int palindrome_min_cuts(const char *s, int n) {
    int pal[32][32] = {{0}};
    int cuts[32];
    for (int j = 0; j < n; j++) {
        cuts[j] = j;
        for (int i = 0; i <= j; i++) {
            if (s[i] == s[j] && (j - i < 2 || pal[i + 1][j - 1])) {
                pal[i][j] = 1;
                if (i == 0) {
                    cuts[j] = 0;
                } else if (cuts[i - 1] + 1 < cuts[j]) {
                    cuts[j] = cuts[i - 1] + 1;
                }
            }
        }
    }
    return cuts[n - 1];
}

/* two players alternately take a coin from either end; best margin for the first */
static int coin_game(const int *coins, int n) {
    int g[MAXN][MAXN];
    for (int i = 0; i < n; i++) g[i][i] = coins[i];
    for (int len = 2; len <= n; len++) {
        for (int i = 0; i + len - 1 < n; i++) {
            int j = i + len - 1;
            int take_left = coins[i] - g[i + 1][j];
            int take_right = coins[j] - g[i][j - 1];
            g[i][j] = take_left > take_right ? take_left : take_right;
        }
    }
    return g[0][n - 1];
}

/* minimum worst-case drops with e eggs and f floors */
static int egg_drop(int eggs, int floors) {
    int t[8][64];
    for (int e = 1; e <= eggs; e++) {
        t[e][0] = 0;
        t[e][1] = 1;
    }
    for (int f = 1; f <= floors; f++) t[1][f] = f;
    for (int e = 2; e <= eggs; e++) {
        for (int f = 2; f <= floors; f++) {
            t[e][f] = INT_MAX;
            for (int x = 1; x <= f; x++) {
                int worst = 1 + (t[e - 1][x - 1] > t[e][f - x] ? t[e - 1][x - 1] : t[e][f - x]);
                if (worst < t[e][f]) t[e][f] = worst;
            }
        }
    }
    return t[eggs][floors];
}

static long long catalan(int n) {
    long long c = 1;
    for (int i = 0; i < n; i++) c = c * 2 * (2 * i + 1) / (i + 2);
    return c;
}

/* count binary tree shapes with n nodes by the recurrence, to cross-check Catalan */
static long long tree_shapes(int n) {
    long long t[MAXN + 8];
    t[0] = 1;
    for (int k = 1; k <= n; k++) {
        t[k] = 0;
        for (int left = 0; left < k; left++) t[k] += t[left] * t[k - 1 - left];
    }
    return t[n];
}

int main(void) {
    printf("Interval dynamic programming [%s]\n", NEPTUN);
    int chains[3][8] = {
        {40, 20, 30, 10, 30, 0, 0, 0},
        {10, 20, 30, 40, 30, 0, 0, 0},
        {30, 35, 15, 5, 10, 20, 25, 0}
    };
    int lens[3] = {4, 4, 6};
    for (int c = 0; c < 3; c++) {
        long long best = matrix_chain(chains[c], lens[c]);
        printf("chain %d: optimal %lld multiplications vs naive %lld; ", c, best,
               naive_left_to_right(chains[c], lens[c]));
        print_parens(1, lens[c]);
        printf("  (%lld possible orders)\n", catalan(lens[c] - 1));
    }

    const char *keys[] = {"and", "for", "if", "int", "return", "while"};
    double freq[] = {0.10, 0.20, 0.15, 0.25, 0.20, 0.10};
    double ec = optimal_bst(freq, 6);
    printf("optimal BST expected search cost %.3f, structure:\n", ec);
    print_bst(keys, 0, 6, 1);

    double px[] = {0, 2, 3, 2, 0, -1};
    double py[] = {0, 0, 2, 4, 4, 2};
    printf("min triangulation cost of hexagon: %.4f\n", triangulate(px, py, 6));
    double sx[] = {0, 1, 1, 0};
    double sy[] = {0, 0, 1, 1};
    printf("min triangulation cost of unit square: %.4f\n", triangulate(sx, sy, 4));

    int vals[] = {3, 1, 5, 8};
    printf("balloon bursting maximum for {3,1,5,8}: %lld\n", balloons(vals, 4));
    int vals2[] = {9, 76, 64, 21, 97, 60};
    printf("balloon bursting maximum for six values: %lld\n", balloons(vals2, 6));

    const char *words[] = {"aab", "racecarannakayak", "banana", "abcde"};
    for (int i = 0; i < 4; i++)
        printf("min palindrome cuts of %-18s %d\n", words[i], palindrome_min_cuts(words[i], (int)strlen(words[i])));
    int coins[] = {8, 15, 3, 7, 10, 22, 4, 9};
    printf("coin game: first player can win by %d\n", coin_game(coins, 8));
    printf("egg drop (eggs, floors -> drops): (1,10)=%d (2,36)=%d (2,63)=%d (3,63)=%d\n",
           egg_drop(1, 10), egg_drop(2, 36), egg_drop(2, 63), egg_drop(3, 63));

    printf("catalan numbers:");
    for (int i = 0; i < 12; i++) printf(" %lld", catalan(i));
    printf("\ntree shapes via recurrence:");
    for (int i = 0; i < 12; i++) printf(" %lld", tree_shapes(i));
    printf("\ndone [%s]\n", NEPTUN);
    return 0;
}
