/* prog_021 - Sudoku solver with constraint propagation (WYEM7U)
 * Represents candidates as 9-bit masks, applies naked and hidden singles,
 * then backtracks with the minimum-remaining-values heuristic. Validates
 * solutions and counts solutions to check puzzle uniqueness. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    int cell[81];
    unsigned short cand[81];
} Board;

static long long nodes_visited;

static int row_of(int i) { return i / 9; }
static int col_of(int i) { return i % 9; }
static int box_of(int i) { return (row_of(i) / 3) * 3 + col_of(i) / 3; }

static int popcount9(unsigned short m) {
    int c = 0;
    while (m) {
        c += m & 1;
        m >>= 1;
    }
    return c;
}

static int lowest_digit(unsigned short m) {
    for (int d = 1; d <= 9; d++)
        if (m & (1 << (d - 1))) return d;
    return 0;
}

static int peers(int a, int b) {
    return a != b && (row_of(a) == row_of(b) || col_of(a) == col_of(b) || box_of(a) == box_of(b));
}

static void compute_candidates(Board *b) {
    for (int i = 0; i < 81; i++) {
        if (b->cell[i]) {
            b->cand[i] = 0;
            continue;
        }
        unsigned short m = 0x1FF;
        for (int j = 0; j < 81; j++) {
            if (b->cell[j] && peers(i, j)) m &= (unsigned short)~(1 << (b->cell[j] - 1));
        }
        b->cand[i] = m;
    }
}

static void load(Board *b, const char *s) {
    for (int i = 0; i < 81; i++) b->cell[i] = (s[i] >= '1' && s[i] <= '9') ? s[i] - '0' : 0;
    compute_candidates(b);
}

static void print_board(const Board *b) {
    for (int r = 0; r < 9; r++) {
        if (r % 3 == 0) printf("  +-------+-------+-------+\n");
        printf("  ");
        for (int c = 0; c < 9; c++) {
            if (c % 3 == 0) printf("| ");
            int v = b->cell[r * 9 + c];
            printf("%c ", v ? '0' + v : '.');
        }
        printf("|\n");
    }
    printf("  +-------+-------+-------+\n");
}

static int filled(const Board *b) {
    int n = 0;
    for (int i = 0; i < 81; i++) n += b->cell[i] != 0;
    return n;
}

static int place(Board *b, int i, int d) {
    b->cell[i] = d;
    b->cand[i] = 0;
    for (int j = 0; j < 81; j++) {
        if (!b->cell[j] && peers(i, j)) {
            b->cand[j] &= (unsigned short)~(1 << (d - 1));
            if (b->cand[j] == 0) return 0;
        }
    }
    return 1;
}

static int naked_singles(Board *b, int *ok) {
    int placed = 0;
    for (int i = 0; i < 81; i++) {
        if (!b->cell[i] && popcount9(b->cand[i]) == 1) {
            if (!place(b, i, lowest_digit(b->cand[i]))) {
                *ok = 0;
                return placed;
            }
            placed++;
        }
    }
    return placed;
}

static int hidden_singles(Board *b, int *ok) {
    int placed = 0;
    for (int unit = 0; unit < 27; unit++) {
        for (int d = 1; d <= 9; d++) {
            int where = -1;
            int count = 0;
            for (int i = 0; i < 81; i++) {
                int in = (unit < 9 && row_of(i) == unit) || (unit >= 9 && unit < 18 && col_of(i) == unit - 9) ||
                         (unit >= 18 && box_of(i) == unit - 18);
                if (!in || b->cell[i]) continue;
                if (b->cand[i] & (1 << (d - 1))) {
                    where = i;
                    count++;
                }
            }
            if (count == 1) {
                if (!place(b, where, d)) {
                    *ok = 0;
                    return placed;
                }
                placed++;
            }
        }
    }
    return placed;
}

static int propagate(Board *b) {
    int ok = 1;
    for (;;) {
        int n = naked_singles(b, &ok);
        if (!ok) return 0;
        n += hidden_singles(b, &ok);
        if (!ok) return 0;
        if (n == 0) return 1;
    }
}

static int choose_cell(const Board *b) {
    int best = -1;
    int best_count = 10;
    for (int i = 0; i < 81; i++) {
        if (b->cell[i]) continue;
        int c = popcount9(b->cand[i]);
        if (c < best_count) {
            best_count = c;
            best = i;
        }
    }
    return best;
}

static int solve(Board *b, int count_limit, int *solutions, Board *first) {
    nodes_visited++;
    if (!propagate(b)) return 0;
    int i = choose_cell(b);
    if (i < 0) {
        if (*solutions == 0) *first = *b;
        (*solutions)++;
        return *solutions >= count_limit;
    }
    unsigned short m = b->cand[i];
    for (int d = 1; d <= 9; d++) {
        if (!(m & (1 << (d - 1)))) continue;
        Board copy = *b;
        if (place(&copy, i, d) && solve(&copy, count_limit, solutions, first)) return 1;
    }
    return 0;
}

static int valid_solution(const Board *b) {
    for (int unit = 0; unit < 27; unit++) {
        int seen = 0;
        for (int i = 0; i < 81; i++) {
            int in = (unit < 9 && row_of(i) == unit) || (unit >= 9 && unit < 18 && col_of(i) == unit - 9) ||
                     (unit >= 18 && box_of(i) == unit - 18);
            if (!in) continue;
            if (b->cell[i] < 1 || b->cell[i] > 9) return 0;
            seen |= 1 << b->cell[i];
        }
        if (seen != 0x3FE) return 0;
    }
    return 1;
}

static int digest(const Board *b) {
    int h = 0;
    for (int i = 0; i < 81; i++) h = (h * 31 + b->cell[i]) % 1000003;
    return h;
}

static void candidate_heatmap(const Board *b) {
    printf("  candidate counts per empty cell:\n");
    for (int r = 0; r < 9; r++) {
        printf("   ");
        for (int c = 0; c < 9; c++) {
            int i = r * 9 + c;
            if (b->cell[i]) printf(" .");
            else printf(" %d", popcount9(b->cand[i]));
        }
        printf("\n");
    }
}

static int total_candidates(const Board *b) {
    int t = 0;
    for (int i = 0; i < 81; i++) t += popcount9(b->cand[i]);
    return t;
}

static int digit_frequency(const Board *b, int d) {
    int n = 0;
    for (int i = 0; i < 81; i++) n += b->cell[i] == d;
    return n;
}

static void run_puzzle(const char *name, const char *s) {
    Board b;
    Board first;
    load(&b, s);
    printf("== %s: %d givens\n", name, filled(&b));
    print_board(&b);
    candidate_heatmap(&b);
    printf("  total candidates: %d, given frequency:", total_candidates(&b));
    for (int d = 1; d <= 9; d++) printf(" %d:%d", d, digit_frequency(&b, d));
    printf("\n");
    Board p = b;
    int ok = propagate(&p);
    printf("  propagation alone fills %d cells (consistent=%d)\n", filled(&p), ok);
    nodes_visited = 0;
    int sols = 0;
    solve(&b, 2, &sols, &first);
    printf("  solutions found (limit 2): %d, search nodes: %lld\n", sols, nodes_visited);
    if (sols > 0) {
        print_board(&first);
        printf("  valid=%d digest=%d\n", valid_solution(&first), digest(&first));
    }
}

int main(void) {
    printf("Sudoku solver [%s]\n", NEPTUN);
    run_puzzle("easy",
               "530070000600195000098000060800060003400803001700020006060000280000419005000080079");
    run_puzzle("hard",
               "000000010400000000020000000000050407008000300001090000300400200050100000000806000");
    run_puzzle("sparse 17-clue",
               "000000000000003085001020000000507000004000100090000000500000073002010000000040009");
    run_puzzle("underdetermined",
               "123456789000000000000000000000000000000000000000000000000000000000000000000000000");
    printf("done [%s]\n", NEPTUN);
    return 0;
}
