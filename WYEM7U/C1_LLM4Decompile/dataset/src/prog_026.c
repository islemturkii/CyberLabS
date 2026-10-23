/* prog_026 - Coin change and integer partitions (WYEM7U)
 * Counts ways to make change, finds minimum-coin representations, checks
 * when greedy change is optimal, computes the Frobenius number for two
 * coins, and enumerates integer partitions including distinct and odd
 * part partitions (Euler's theorem check) and Ferrers diagrams. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXV 200
#define INF 1000000

static long long ways_table[MAXV + 1];
static int min_table[MAXV + 1];
static int last_coin[MAXV + 1];

static long long count_ways(const int *coins, int k, int amount) {
    memset(ways_table, 0, sizeof(ways_table));
    ways_table[0] = 1;
    for (int c = 0; c < k; c++) {
        for (int v = coins[c]; v <= amount; v++) {
            ways_table[v] += ways_table[v - coins[c]];
        }
    }
    return ways_table[amount];
}

static int min_coins(const int *coins, int k, int amount) {
    min_table[0] = 0;
    last_coin[0] = -1;
    for (int v = 1; v <= amount; v++) {
        min_table[v] = INF;
        last_coin[v] = -1;
        for (int c = 0; c < k; c++) {
            if (coins[c] <= v && min_table[v - coins[c]] + 1 < min_table[v]) {
                min_table[v] = min_table[v - coins[c]] + 1;
                last_coin[v] = coins[c];
            }
        }
    }
    return min_table[amount] >= INF ? -1 : min_table[amount];
}

static void print_change(int amount) {
    if (min_table[amount] >= INF) {
        printf("impossible");
        return;
    }
    int v = amount;
    int first = 1;
    while (v > 0) {
        printf(first ? "%d" : "+%d", last_coin[v]);
        first = 0;
        v -= last_coin[v];
    }
}

static int greedy_coins(const int *coins, int k, int amount) {
    /* coins must be sorted in descending order */
    int used = 0;
    for (int c = 0; c < k && amount > 0; c++) {
        used += amount / coins[c];
        amount %= coins[c];
    }
    return amount == 0 ? used : -1;
}

static int first_greedy_failure(const int *desc, const int *asc, int k, int limit) {
    for (int v = 1; v <= limit; v++) {
        int g = greedy_coins(desc, k, v);
        int m = min_coins(asc, k, v);
        if (g != m) return v;
    }
    return 0;
}

static int gcd(int a, int b) {
    while (b) {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static int frobenius_two(int a, int b) {
    if (gcd(a, b) != 1) return -1;
    return a * b - a - b;
}

static int frobenius_brute(const int *coins, int k, int limit) {
    int last = -1;
    int asc[8];
    for (int i = 0; i < k; i++) asc[i] = coins[i];
    for (int v = 1; v <= limit; v++) {
        if (count_ways(asc, k, v) == 0) last = v;
    }
    return last;
}

static long long partitions_table[MAXV + 1][MAXV + 1];

/* p(n, m): partitions of n into parts no larger than m */
static long long partitions_bounded(int n, int m) {
    for (int i = 0; i <= n; i++) {
        for (int j = 0; j <= m; j++) {
            if (i == 0) {
                partitions_table[i][j] = 1;
            } else if (j == 0) {
                partitions_table[i][j] = 0;
            } else if (j > i) {
                partitions_table[i][j] = partitions_table[i][i];
            } else {
                partitions_table[i][j] = partitions_table[i][j - 1] + partitions_table[i - j][j];
            }
        }
    }
    return partitions_table[n][m];
}

static long long distinct_parts(int n) {
    long long d[MAXV + 1];
    memset(d, 0, sizeof(d));
    d[0] = 1;
    for (int part = 1; part <= n; part++) {
        for (int v = n; v >= part; v--) d[v] += d[v - part];
    }
    return d[n];
}

static long long odd_parts(int n) {
    long long d[MAXV + 1];
    memset(d, 0, sizeof(d));
    d[0] = 1;
    for (int part = 1; part <= n; part += 2) {
        for (int v = part; v <= n; v++) d[v] += d[v - part];
    }
    return d[n];
}

static int part_buf[64];
static int listed;

static void list_partitions(int n, int max_part, int depth, int limit) {
    if (listed >= limit) return;
    if (n == 0) {
        printf("  ");
        for (int i = 0; i < depth; i++) printf(i ? "+%d" : "%d", part_buf[i]);
        printf("\n");
        listed++;
        return;
    }
    for (int p = (n < max_part ? n : max_part); p >= 1; p--) {
        part_buf[depth] = p;
        list_partitions(n - p, p, depth + 1, limit);
    }
}

static void ferrers(const int *parts, int k) {
    for (int i = 0; i < k; i++) {
        printf("  ");
        for (int j = 0; j < parts[i]; j++) printf("* ");
        printf("\n");
    }
}

static void conjugate(const int *parts, int k, int *out, int *klen) {
    int largest = parts[0];
    for (int c = 1; c <= largest; c++) {
        int count = 0;
        for (int i = 0; i < k; i++) count += parts[i] >= c;
        out[c - 1] = count;
    }
    *klen = largest;
}

/* ordered compositions of n using parts from the coin set */
static long long compositions(const int *parts, int k, int n) {
    long long c[MAXV + 1];
    memset(c, 0, sizeof(c));
    c[0] = 1;
    for (int v = 1; v <= n; v++)
        for (int p = 0; p < k; p++)
            if (parts[p] <= v) c[v] += c[v - parts[p]];
    return c[n];
}

/* minimum coins when each denomination has a limited supply */
static int limited_change(const int *coins, const int *supply, int k, int amount) {
    int best[MAXV + 1];
    for (int v = 0; v <= amount; v++) best[v] = INF;
    best[0] = 0;
    for (int c = 0; c < k; c++) {
        for (int copy = 0; copy < supply[c]; copy++) {
            for (int v = amount; v >= coins[c]; v--) {
                if (best[v - coins[c]] + 1 < best[v]) best[v] = best[v - coins[c]] + 1;
            }
        }
    }
    return best[amount] >= INF ? -1 : best[amount];
}

int main(void) {
    printf("Coin change and partitions [%s]\n", NEPTUN);
    int euro[] = {1, 2, 5, 10, 20, 50};
    int euro_desc[] = {50, 20, 10, 5, 2, 1};
    int odd_sys[] = {1, 3, 4};
    int odd_desc[] = {4, 3, 1};
    int amounts[] = {7, 63, 99, 150};

    for (int i = 0; i < 4; i++) {
        int a = amounts[i];
        int m = min_coins(euro, 6, a);
        printf("euro %3d: %lld ways, min %d coins = ", a, count_ways(euro, 6, a), m);
        min_coins(euro, 6, a);
        print_change(a);
        printf(", greedy %d\n", greedy_coins(euro_desc, 6, a));
    }
    printf("greedy optimal for euro coins up to 200: %s\n",
           first_greedy_failure(euro_desc, euro, 6, 200) ? "no" : "yes");
    int fail = first_greedy_failure(odd_desc, odd_sys, 3, 50);
    printf("system {1,3,4}: first greedy failure at %d (greedy %d vs optimal %d)\n",
           fail, greedy_coins(odd_desc, 3, fail), min_coins(odd_sys, 3, fail));

    int pairs[][2] = {{3, 5}, {4, 7}, {6, 9}, {11, 13}};
    for (int i = 0; i < 4; i++) {
        int coins[2] = {pairs[i][0], pairs[i][1]};
        int f = frobenius_two(coins[0], coins[1]);
        if (f < 0) printf("frobenius(%d,%d): none, gcd %d > 1 leaves infinitely many gaps\n",
                          coins[0], coins[1], gcd(coins[0], coins[1]));
        else printf("frobenius(%d,%d) formula %d brute %d\n", coins[0], coins[1], f, frobenius_brute(coins, 2, 200));
    }
    int mc[] = {6, 9, 20};
    printf("largest non-representable with {6,9,20}: %d\n", frobenius_brute(mc, 3, 200));

    printf("p(n) for n=1..15:");
    for (int n = 1; n <= 15; n++) printf(" %lld", partitions_bounded(n, n));
    printf("\np(100) = %lld\n", partitions_bounded(100, 100));
    for (int n = 5; n <= 30; n += 5)
        printf("n=%2d distinct-part %5lld odd-part %5lld (equal: %s)\n", n,
               distinct_parts(n), odd_parts(n), distinct_parts(n) == odd_parts(n) ? "yes" : "no");

    int steps12[] = {1, 2};
    printf("compositions of 10 with parts {1,2}: %lld (Fibonacci)\n", compositions(steps12, 2, 10));
    int supply[] = {3, 2, 1, 2, 1, 1};
    printf("change for 87 with limited supply {1x3,2x2,5x1,10x2,20x1,50x1}: %d coins\n",
           limited_change(euro, supply, 6, 87));
    printf("change for 99 with that supply: %d coins\n", limited_change(euro, supply, 6, 99));
    printf("partitions of 7:\n");
    listed = 0;
    list_partitions(7, 7, 0, 20);
    int shape[] = {5, 3, 3, 1};
    int conj[16];
    int clen;
    printf("Ferrers diagram of 5+3+3+1:\n");
    ferrers(shape, 4);
    conjugate(shape, 4, conj, &clen);
    printf("conjugate partition:");
    for (int i = 0; i < clen; i++) printf(" %d", conj[i]);
    printf("\n");
    ferrers(conj, clen);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
