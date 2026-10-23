/* prog_088 - Tower of Hanoi and its variants (WYEM7U)
 * Classic three-peg solution recursively and iteratively (smallest disc
 * moves cyclically; the binary counter gives every move directly), with
 * a state validator that rejects illegal moves. Variants: the position
 * after m moves computed without simulation, the optimal solution from an
 * arbitrary legal configuration, cyclic Hanoi (moves only clockwise),
 * and the four-peg Frame-Stewart numbers with the split that achieves
 * them, checked against breadth-first search for small n. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXD 20

typedef struct {
    int disc[3][MAXD];     /* bottom to top */
    int height[3];
    long moves;
    int illegal;
} Towers;

static void towers_init(Towers *t, int n) {
    memset(t, 0, sizeof(*t));
    for (int i = 0; i < n; i++) t->disc[0][i] = n - i;
    t->height[0] = n;
}

static int top(const Towers *t, int p) { return t->height[p] ? t->disc[p][t->height[p] - 1] : 1 << 30; }

static void move(Towers *t, int from, int to) {
    if (t->height[from] == 0 || top(t, from) > top(t, to)) {
        t->illegal++;
        return;
    }
    t->disc[to][t->height[to]++] = t->disc[from][--t->height[from]];
    t->moves++;
}

static void hanoi_rec(Towers *t, int n, int from, int to, int via, int print) {
    if (n == 0) return;
    hanoi_rec(t, n - 1, from, via, to, print);
    move(t, from, to);
    if (print) printf(" %c%c", 'A' + from, 'A' + to);
    hanoi_rec(t, n - 1, via, to, from, print);
}

/* iterative: on odd moves the smallest disc steps one peg in a fixed direction,
 * on even moves the only legal move not involving the smallest disc is made */
static void hanoi_iter(Towers *t, int n) {
    int dir = n % 2 ? 2 : 1;           /* odd n: A->C->B->A, even n: A->B->C->A */
    int small = 0;
    long total = (1L << n) - 1;
    for (long m = 1; m <= total; m++) {
        if (m % 2) {
            int next = (small + dir) % 3;
            move(t, small, next);
            small = next;
        } else {
            int a = (small + 1) % 3, b = (small + 2) % 3;
            if (top(t, a) < top(t, b)) move(t, a, b);
            else move(t, b, a);
        }
    }
}

/* the m-th move (1-based) of the optimal solution for n discs from peg 0 to peg 2 */
static void move_number(long m, int n, int *from, int *to) {
    /* the bit formula moves an odd-sized tower from A to C; for even n pegs B and C swap roles */
    int f = (int)((m & (m - 1)) % 3), tt = (int)(((m | (m - 1)) + 1) % 3);
    static const int swap12[3] = {0, 2, 1};
    if (n % 2) {
        *from = f;
        *to = tt;
    } else {
        *from = swap12[f];
        *to = swap12[tt];
    }
}

/* peg of every disc after m optimal moves, computed directly from the bits of m */
static void position_after(long m, int n, int *peg_of) {
    int from = 0, to = 2, via = 1;
    for (int d = n; d >= 1; d--) {
        long half = 1L << (d - 1);           /* moves needed to transfer the d-1 smaller discs */
        if (m < half) {
            peg_of[d] = from;
            int t = to;
            to = via;
            via = t;
        } else {
            peg_of[d] = to;
            m -= half;
            int f = from;
            from = via;
            via = f;
        }
    }
}

static int peg_of_disc(const Towers *t, int d) {
    for (int p = 0; p < 3; p++)
        for (int i = 0; i < t->height[p]; i++)
            if (t->disc[p][i] == d) return p;
    return -1;
}

/* fewest moves to gather all discs on target from any legal configuration */
static long solve_from(const int *peg_of, int n, int target) {
    long moves = 0;
    for (int d = n; d >= 1; d--) {
        if (peg_of[d] == target) continue;
        int other = 3 - peg_of[d] - target;
        moves += 1L << (d - 1);               /* d-1 smaller discs go to the third peg, then d moves */
        target = other;
    }
    return moves;
}

/* cyclic Hanoi: discs move only 0->1->2->0. Q(n): move one step, R(n): two steps */
static long cyc_q(int n);
static long cyc_r(int n) { return n == 0 ? 0 : 2 * cyc_r(n - 1) + cyc_q(n - 1) + 2; }
static long cyc_q(int n) { return n == 0 ? 0 : 2 * cyc_r(n - 1) + 1; }

/* Frame-Stewart for four pegs: T(n) = min_k 2 T(k) + 2^(n-k) - 1 */
static long frame_stewart(int n, int *best_k) {
    static long memo[64];
    static int split[64];
    if (n == 0) return 0;
    if (memo[n]) {
        *best_k = split[n];
        return memo[n];
    }
    long best = -1;
    for (int k = 0; k < n; k++) {
        int dummy;
        long v = 2 * frame_stewart(k, &dummy) + (1L << (n - k)) - 1;
        if (best < 0 || v < best) {
            best = v;
            split[n] = k;
        }
    }
    memo[n] = best;
    *best_k = split[n];
    return best;
}

/* breadth-first search over 4-peg states (2 bits per disc) to confirm small Frame-Stewart values */
static long bfs_four_pegs(int n) {
    static int dist[1 << 16];
    static int queue[1 << 16];
    int states = 1 << (2 * n);
    for (int i = 0; i < states; i++) dist[i] = -1;
    int start = 0, goal = 0;
    for (int d = 0; d < n; d++) goal |= 3 << (2 * d);
    int head = 0, tail = 0;
    dist[start] = 0;
    queue[tail++] = start;
    while (head < tail) {
        int s = queue[head++];
        if (s == goal) return dist[s];
        int topd[4] = {n, n, n, n};          /* smallest disc on each peg (disc 0 is smallest) */
        for (int d = n - 1; d >= 0; d--) topd[(s >> (2 * d)) & 3] = d;
        for (int from = 0; from < 4; from++) {
            if (topd[from] == n) continue;
            for (int to = 0; to < 4; to++) {
                if (to == from || topd[to] < topd[from]) continue;
                int d = topd[from];
                int ns = (s & ~(3 << (2 * d))) | (to << (2 * d));
                if (dist[ns] < 0) {
                    dist[ns] = dist[s] + 1;
                    queue[tail++] = ns;
                }
            }
        }
    }
    return -1;
}

int main(void) {
    printf("Tower of Hanoi [%s]\n", NEPTUN);
    Towers t;
    towers_init(&t, 4);
    printf("4 discs, recursive:");
    hanoi_rec(&t, 4, 0, 2, 1, 1);
    printf("\n  %ld moves, %d illegal, all on C: %s\n", t.moves, t.illegal, t.height[2] == 4 ? "yes" : "no");
    int ok_all = 1;
    for (int n = 1; n <= 16; n++) {
        Towers a, b;
        towers_init(&a, n);
        towers_init(&b, n);
        hanoi_rec(&a, n, 0, 2, 1, 0);
        hanoi_iter(&b, n);
        if (a.moves != (1L << n) - 1 || b.moves != a.moves || a.illegal || b.illegal || b.height[2] != n) ok_all = 0;
    }
    printf("recursive and iterative solvers for n = 1..16 make 2^n - 1 legal moves: %s\n", ok_all ? "yes" : "no");
    printf("moves from the binary formula (n = 4):");
    for (long m = 1; m <= 15; m++) {
        int f, to;
        move_number(m, 4, &f, &to);
        printf(" %c%c", 'A' + f, 'A' + to);
    }
    printf("\n");
    int n = 10;
    long checkpoints[] = {0, 1, 100, 511, 512, 777, 1023};
    printf("disc positions after m moves (n = %d), direct formula vs simulation:\n", n);
    for (int c = 0; c < 7; c++) {
        int peg_of[MAXD + 1];
        position_after(checkpoints[c], n, peg_of);
        Towers sim;
        towers_init(&sim, n);
        for (long m = 1; m <= checkpoints[c]; m++) {
            int f, to;
            move_number(m, n, &f, &to);
            move(&sim, f, to);
        }
        int agree = sim.illegal == 0;
        printf("  m=%4ld:", checkpoints[c]);
        for (int d = n; d >= 1; d--) {
            printf("%c", 'A' + peg_of[d]);
            if (peg_of_disc(&sim, d) != peg_of[d]) agree = 0;
        }
        printf("  %s\n", agree ? "agrees" : "DIFFERS");
    }
    /* consistency: from the position after m optimal moves, exactly 2^n - 1 - m moves remain */
    int remain_ok = 1;
    for (long m = 0; m < (1L << n); m += 37) {
        int peg_of[MAXD + 1];
        position_after(m, n, peg_of);
        if (solve_from(peg_of, n, 2) != (1L << n) - 1 - m) remain_ok = 0;
    }
    printf("remaining moves from intermediate positions equal 2^n - 1 - m: %s\n", remain_ok ? "yes" : "no");
    int config[MAXD + 1] = {0, 2, 0, 1, 1, 2, 0};      /* disc d on peg config[d] (discs 1..6) */
    printf("from configuration (disc6..disc1) ");
    for (int d = 6; d >= 1; d--) printf("%c", 'A' + config[d]);
    printf(": %ld moves to gather on C, %ld to gather on A\n", solve_from(config, 6, 2), solve_from(config, 6, 0));
    printf("cyclic Hanoi (clockwise moves only): n  Q(n) one step  R(n) two steps\n");
    for (int k = 1; k <= 8; k++) printf("                                     %d  %6ld  %6ld\n", k, cyc_q(k), cyc_r(k));
    printf("four pegs (Frame-Stewart):");
    for (int k = 1; k <= 20; k++) {
        int split;
        long v = frame_stewart(k, &split);
        printf(" %d:%ld", k, v);
    }
    printf("\n  BFS check:");
    for (int k = 1; k <= 7; k++) {
        int split;
        printf(" n=%d %ld/%ld", k, bfs_four_pegs(k), frame_stewart(k, &split));
    }
    printf("\ndone [%s]\n", NEPTUN);
    return 0;
}
