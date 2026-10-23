/* prog_043 - Tic-tac-toe game tree analysis (WYEM7U)
 * Plain minimax and alpha-beta search with node counting, a transposition
 * table keyed by base-3 board encoding, full game-tree statistics, the
 * perfect-play value of every opening move, and self-play matches
 * between perfect, greedy and first-free-square strategies. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define EMPTY 0
#define XP 1
#define OP 2
#define TT_SIZE 19683

static const int LINES[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}
};

static long long nodes;
static signed char tt_value[TT_SIZE];
static unsigned char tt_known[TT_SIZE];
static long long tt_hits;

static int winner(const int *b) {
    for (int i = 0; i < 8; i++) {
        int a = b[LINES[i][0]];
        if (a != EMPTY && a == b[LINES[i][1]] && a == b[LINES[i][2]]) return a;
    }
    return EMPTY;
}

static int full(const int *b) {
    for (int i = 0; i < 9; i++)
        if (b[i] == EMPTY) return 0;
    return 1;
}

static int other(int p) {
    return p == XP ? OP : XP;
}

static int encode(const int *b) {
    int code = 0;
    for (int i = 0; i < 9; i++) code = code * 3 + b[i];
    return code;
}

/* score from X's point of view: +10 - depth for X win, depth - 10 for O win */
static int minimax(int *b, int player, int depth) {
    nodes++;
    int w = winner(b);
    if (w == XP) return 10 - depth;
    if (w == OP) return depth - 10;
    if (full(b)) return 0;
    int best = player == XP ? -100 : 100;
    for (int i = 0; i < 9; i++) {
        if (b[i] != EMPTY) continue;
        b[i] = player;
        int v = minimax(b, other(player), depth + 1);
        b[i] = EMPTY;
        if (player == XP && v > best) best = v;
        if (player == OP && v < best) best = v;
    }
    return best;
}

static int alphabeta(int *b, int player, int depth, int alpha, int beta) {
    nodes++;
    int w = winner(b);
    if (w == XP) return 10 - depth;
    if (w == OP) return depth - 10;
    if (full(b)) return 0;
    for (int i = 0; i < 9; i++) {
        if (b[i] != EMPTY) continue;
        b[i] = player;
        int v = alphabeta(b, other(player), depth + 1, alpha, beta);
        b[i] = EMPTY;
        if (player == XP) {
            if (v > alpha) alpha = v;
        } else {
            if (v < beta) beta = v;
        }
        if (alpha >= beta) break;
    }
    return player == XP ? alpha : beta;
}

/* game-theoretic value (+1, 0, -1) with memoisation on the board code */
static int solve_tt(int *b, int player) {
    int code = encode(b);
    if (tt_known[code]) {
        tt_hits++;
        return tt_value[code];
    }
    nodes++;
    int w = winner(b);
    int result;
    if (w != EMPTY) {
        result = w == XP ? 1 : -1;
    } else if (full(b)) {
        result = 0;
    } else {
        result = player == XP ? -2 : 2;
        for (int i = 0; i < 9; i++) {
            if (b[i] != EMPTY) continue;
            b[i] = player;
            int v = solve_tt(b, other(player));
            b[i] = EMPTY;
            if (player == XP && v > result) result = v;
            if (player == OP && v < result) result = v;
        }
    }
    tt_known[code] = 1;
    tt_value[code] = (signed char)result;
    return result;
}

/* the 8 symmetries of the square as index permutations */
static const int SYM[8][9] = {
    {0, 1, 2, 3, 4, 5, 6, 7, 8}, {6, 3, 0, 7, 4, 1, 8, 5, 2}, {8, 7, 6, 5, 4, 3, 2, 1, 0},
    {2, 5, 8, 1, 4, 7, 0, 3, 6}, {2, 1, 0, 5, 4, 3, 8, 7, 6}, {6, 7, 8, 3, 4, 5, 0, 1, 2},
    {0, 3, 6, 1, 4, 7, 2, 5, 8}, {8, 5, 2, 7, 4, 1, 6, 3, 0}
};

static int canonical_code(const int *b) {
    int best = -1;
    for (int s = 0; s < 8; s++) {
        int t[9];
        for (int i = 0; i < 9; i++) t[i] = b[SYM[s][i]];
        int c = encode(t);
        if (best < 0 || c < best) best = c;
    }
    return best;
}

static int count_canonical(void) {
    static unsigned char seen[TT_SIZE];
    int count = 0;
    for (int code = 0; code < TT_SIZE; code++) {
        if (!tt_known[code]) continue;
        int b[9];
        int c = code;
        for (int i = 8; i >= 0; i--) {
            b[i] = c % 3;
            c /= 3;
        }
        int canon = canonical_code(b);
        if (!seen[canon]) {
            seen[canon] = 1;
            count++;
        }
    }
    return count;
}

static long long games;
static long long x_wins;
static long long o_wins;
static long long draws;

static void count_games(int *b, int player) {
    int w = winner(b);
    if (w != EMPTY || full(b)) {
        games++;
        if (w == XP) x_wins++;
        else if (w == OP) o_wins++;
        else draws++;
        return;
    }
    for (int i = 0; i < 9; i++) {
        if (b[i] != EMPTY) continue;
        b[i] = player;
        count_games(b, other(player));
        b[i] = EMPTY;
    }
}

static int perfect_move(int *b, int player) {
    int best_move = -1;
    int best = player == XP ? -1000 : 1000;
    for (int i = 0; i < 9; i++) {
        if (b[i] != EMPTY) continue;
        b[i] = player;
        int v = alphabeta(b, other(player), 1, -1000, 1000);
        b[i] = EMPTY;
        if ((player == XP && v > best) || (player == OP && v < best)) {
            best = v;
            best_move = i;
        }
    }
    return best_move;
}

/* win now if possible, otherwise block, otherwise centre, corner, edge */
static int greedy_move(int *b, int player) {
    for (int pass = 0; pass < 2; pass++) {
        int who = pass == 0 ? player : other(player);
        for (int i = 0; i < 9; i++) {
            if (b[i] != EMPTY) continue;
            b[i] = who;
            int w = winner(b);
            b[i] = EMPTY;
            if (w == who) return i;
        }
    }
    static const int pref[9] = {4, 0, 2, 6, 8, 1, 3, 5, 7};
    for (int k = 0; k < 9; k++)
        if (b[pref[k]] == EMPTY) return pref[k];
    return -1;
}

static int first_free(int *b, int player) {
    (void)player;
    for (int i = 0; i < 9; i++)
        if (b[i] == EMPTY) return i;
    return -1;
}

typedef int (*Strategy)(int *, int);

static int play(Strategy sx, Strategy so, int show) {
    int b[9] = {0};
    int player = XP;
    while (!winner(b) && !full(b)) {
        int m = player == XP ? sx(b, player) : so(b, player);
        b[m] = player;
        player = other(player);
    }
    if (show) {
        for (int r = 0; r < 3; r++) {
            printf("    ");
            for (int c = 0; c < 3; c++) printf("%c", ".XO"[b[r * 3 + c]]);
            printf("\n");
        }
    }
    return winner(b);
}

int main(void) {
    printf("Tic-tac-toe game tree [%s]\n", NEPTUN);
    int b[9] = {0};
    count_games(b, XP);
    printf("complete games: %lld (X wins %lld, O wins %lld, draws %lld)\n", games, x_wins, o_wins, draws);

    nodes = 0;
    int v1 = minimax(b, XP, 0);
    long long n1 = nodes;
    nodes = 0;
    int v2 = alphabeta(b, XP, 0, -1000, 1000);
    long long n2 = nodes;
    printf("minimax value %d with %lld nodes; alpha-beta value %d with %lld nodes (%.1fx fewer)\n", v1, n1, v2, n2,
           (double)n1 / n2);

    nodes = 0;
    int v3 = solve_tt(b, XP);
    int stored = 0;
    for (int i = 0; i < TT_SIZE; i++) stored += tt_known[i];
    printf("memoised value %d: %lld expansions, %lld table hits, %d distinct reachable positions\n", v3, nodes,
           tt_hits, stored);

    printf("positions up to rotation and reflection: %d\n", count_canonical());
    printf("value of each opening move for X (+1 win, 0 draw):\n");
    for (int i = 0; i < 9; i++) {
        b[i] = XP;
        printf("  square %d -> %+d\n", i, solve_tt(b, OP));
        b[i] = EMPTY;
    }

    Strategy strategies[3] = {perfect_move, greedy_move, first_free};
    const char *names[3] = {"perfect", "greedy", "first-free"};
    printf("self-play results (X vs O -> winner):\n");
    for (int x = 0; x < 3; x++) {
        for (int o = 0; o < 3; o++) {
            int w = play(strategies[x], strategies[o], 0);
            printf("  %-10s vs %-10s -> %s\n", names[x], names[o], w == XP ? "X" : (w == OP ? "O" : "draw"));
        }
    }
    printf("final board of greedy vs first-free:\n");
    play(greedy_move, first_free, 1);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
