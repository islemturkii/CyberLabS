/* prog_023 - Knapsack problem family (WYEM7U)
 * 0/1 knapsack with item reconstruction, space-optimised 1-D DP,
 * unbounded and bounded knapsack, branch and bound with a fractional
 * upper bound, and the greedy fractional knapsack for comparison. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXI 16
#define MAXW 128

typedef struct {
    const char *name;
    int weight;
    int value;
    int copies;
} Item;

static Item ITEMS[MAXI] = {
    {"map", 9, 150, 1}, {"compass", 13, 35, 2}, {"water", 153, 200, 1},
    {"sandwich", 50, 160, 2}, {"glucose", 15, 60, 2}, {"tin", 68, 45, 3},
    {"banana", 27, 60, 3}, {"apple", 39, 40, 3}, {"cheese", 23, 30, 1},
    {"beer", 52, 10, 3}, {"suntan", 11, 70, 1}, {"camera", 32, 30, 1},
    {"tshirt", 24, 15, 2}, {"trousers", 48, 10, 2}, {"umbrella", 73, 40, 1},
    {"towel", 18, 12, 2}
};

static int table[MAXI + 1][MAXW + 1];

/* weights are divided by this factor to keep the DP table small */
static int scaled(int w) {
    return (w + 4) / 5;
}

static int knap_2d(int n, int cap) {
    for (int w = 0; w <= cap; w++) table[0][w] = 0;
    for (int i = 1; i <= n; i++) {
        int wi = scaled(ITEMS[i - 1].weight);
        int vi = ITEMS[i - 1].value;
        for (int w = 0; w <= cap; w++) {
            table[i][w] = table[i - 1][w];
            if (wi <= w && table[i - 1][w - wi] + vi > table[i][w]) {
                table[i][w] = table[i - 1][w - wi] + vi;
            }
        }
    }
    return table[n][cap];
}

static int reconstruct(int n, int cap, int *chosen) {
    int k = 0;
    int w = cap;
    for (int i = n; i >= 1; i--) {
        if (table[i][w] != table[i - 1][w]) {
            chosen[k++] = i - 1;
            w -= scaled(ITEMS[i - 1].weight);
        }
    }
    return k;
}

static int knap_1d(int n, int cap) {
    int best[MAXW + 1];
    memset(best, 0, sizeof(best));
    for (int i = 0; i < n; i++) {
        int wi = scaled(ITEMS[i].weight);
        for (int w = cap; w >= wi; w--) {
            if (best[w - wi] + ITEMS[i].value > best[w]) best[w] = best[w - wi] + ITEMS[i].value;
        }
    }
    return best[cap];
}

static int knap_unbounded(int n, int cap) {
    int best[MAXW + 1];
    memset(best, 0, sizeof(best));
    for (int w = 1; w <= cap; w++) {
        for (int i = 0; i < n; i++) {
            int wi = scaled(ITEMS[i].weight);
            if (wi <= w && best[w - wi] + ITEMS[i].value > best[w]) best[w] = best[w - wi] + ITEMS[i].value;
        }
    }
    return best[cap];
}

static int knap_bounded(int n, int cap) {
    int best[MAXW + 1];
    memset(best, 0, sizeof(best));
    for (int i = 0; i < n; i++) {
        int wi = scaled(ITEMS[i].weight);
        int left = ITEMS[i].copies;
        /* binary splitting turns k copies into O(log k) 0/1 items */
        for (int chunk = 1; left > 0; chunk *= 2) {
            int take = chunk < left ? chunk : left;
            left -= take;
            int cw = wi * take;
            int cv = ITEMS[i].value * take;
            for (int w = cap; w >= cw; w--) {
                if (best[w - cw] + cv > best[w]) best[w] = best[w - cw] + cv;
            }
        }
    }
    return best[cap];
}

static int order[MAXI];

static int by_density(const void *a, const void *b) {
    const Item *x = &ITEMS[*(const int *)a];
    const Item *y = &ITEMS[*(const int *)b];
    double dx = (double)x->value / scaled(x->weight);
    double dy = (double)y->value / scaled(y->weight);
    if (dx > dy) return -1;
    if (dx < dy) return 1;
    return 0;
}

static double fractional(int n, int cap) {
    for (int i = 0; i < n; i++) order[i] = i;
    qsort(order, (size_t)n, sizeof(int), by_density);
    double value = 0.0;
    int left = cap;
    for (int k = 0; k < n && left > 0; k++) {
        int i = order[k];
        int wi = scaled(ITEMS[i].weight);
        if (wi <= left) {
            value += ITEMS[i].value;
            left -= wi;
        } else {
            value += (double)ITEMS[i].value * left / wi;
            left = 0;
        }
    }
    return value;
}

static int bb_best;
static long long bb_nodes;

static double bound(int k, int n, int cap_left, int value) {
    double b = value;
    for (int j = k; j < n && cap_left > 0; j++) {
        int i = order[j];
        int wi = scaled(ITEMS[i].weight);
        if (wi <= cap_left) {
            b += ITEMS[i].value;
            cap_left -= wi;
        } else {
            b += (double)ITEMS[i].value * cap_left / wi;
            cap_left = 0;
        }
    }
    return b;
}

static void branch_and_bound(int k, int n, int cap_left, int value) {
    bb_nodes++;
    if (value > bb_best) bb_best = value;
    if (k == n) return;
    if (bound(k, n, cap_left, value) <= bb_best) return;
    int i = order[k];
    int wi = scaled(ITEMS[i].weight);
    if (wi <= cap_left) branch_and_bound(k + 1, n, cap_left - wi, value + ITEMS[i].value);
    branch_and_bound(k + 1, n, cap_left, value);
}

static int greedy_01(int n, int cap) {
    int value = 0;
    int left = cap;
    for (int k = 0; k < n; k++) {
        int i = order[k];
        int wi = scaled(ITEMS[i].weight);
        if (wi <= left) {
            value += ITEMS[i].value;
            left -= wi;
        }
    }
    return value;
}

/* which exact scaled weights can be formed from a subset of items? */
static int subset_sums(int n, int cap, unsigned char *reach) {
    memset(reach, 0, (size_t)cap + 1);
    reach[0] = 1;
    for (int i = 0; i < n; i++) {
        int wi = scaled(ITEMS[i].weight);
        for (int w = cap; w >= wi; w--)
            if (reach[w - wi]) reach[w] = 1;
    }
    int count = 0;
    for (int w = 0; w <= cap; w++) count += reach[w];
    return count;
}

/* fewest items (each used at most once) reaching exactly the target weight */
static int min_items_exact(int n, int target) {
    int best[MAXW + 1];
    for (int w = 0; w <= target; w++) best[w] = 1000;
    best[0] = 0;
    for (int i = 0; i < n; i++) {
        int wi = scaled(ITEMS[i].weight);
        for (int w = target; w >= wi; w--)
            if (best[w - wi] + 1 < best[w]) best[w] = best[w - wi] + 1;
    }
    return best[target] >= 1000 ? -1 : best[target];
}

int main(void) {
    printf("Knapsack problem family [%s]\n", NEPTUN);
    int n = MAXI;
    int caps[] = {40, 60, 80, 100};
    printf("  cap  2D-DP  1D-DP  bounded unbounded greedy fractional  B&B(nodes)\n");
    for (int c = 0; c < 4; c++) {
        int cap = caps[c];
        int v2 = knap_2d(n, cap);
        int v1 = knap_1d(n, cap);
        int vb = knap_bounded(n, cap);
        int vu = knap_unbounded(n, cap);
        double vf = fractional(n, cap);
        int vg = greedy_01(n, cap);
        bb_best = 0;
        bb_nodes = 0;
        branch_and_bound(0, n, cap, 0);
        printf("  %3d %6d %6d %8d %9d %6d %10.2f %6d(%lld)\n", cap, v2, v1, vb, vu, vg, vf, bb_best, bb_nodes);
    }

    int cap = 80;
    knap_2d(n, cap);
    int chosen[MAXI];
    int k = reconstruct(n, cap, chosen);
    int tw = 0;
    int tv = 0;
    printf("optimal 0/1 selection at capacity %d:\n", cap);
    for (int i = k - 1; i >= 0; i--) {
        Item *it = &ITEMS[chosen[i]];
        printf("  %-9s weight %3d (scaled %2d) value %3d\n", it->name, it->weight, scaled(it->weight), it->value);
        tw += scaled(it->weight);
        tv += it->value;
    }
    printf("  total scaled weight %d, value %d\n", tw, tv);

    printf("value by capacity (1D DP):");
    for (int c = 0; c <= 100; c += 10) printf(" %d", knap_1d(n, c));
    printf("\n");
    unsigned char reach[MAXW + 1];
    int formable = subset_sums(n, 100, reach);
    printf("exact scaled weights formable up to 100: %d, unreachable:", formable);
    for (int w = 0; w <= 100; w++) if (!reach[w]) printf(" %d", w);
    printf("\n");
    int targets[] = {13, 27, 50, 77, 99};
    for (int t = 0; t < 5; t++)
        printf("fewest items with exact scaled weight %d: %d\n", targets[t], min_items_exact(n, targets[t]));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
