/* prog_022 - N-queens and chessboard combinatorics (WYEM7U)
 * Counts N-queens solutions with array backtracking and with bitmasks,
 * enumerates fundamental solutions under board symmetry, solves the
 * knight's tour with Warnsdorff's rule and counts non-attacking rooks. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXN 12

static int queen_col[MAXN];
static long long backtrack_nodes;

static int safe(int row, int col) {
    for (int r = 0; r < row; r++) {
        int c = queen_col[r];
        if (c == col) return 0;
        if (c - col == r - row) return 0;
        if (c - col == row - r) return 0;
    }
    return 1;
}

static long long solve_array(int n, int row) {
    backtrack_nodes++;
    if (row == n) return 1;
    long long count = 0;
    for (int col = 0; col < n; col++) {
        if (!safe(row, col)) continue;
        queen_col[row] = col;
        count += solve_array(n, row + 1);
    }
    return count;
}

static long long solve_bits(int n, unsigned cols, unsigned d1, unsigned d2) {
    unsigned full = (1u << n) - 1;
    if (cols == full) return 1;
    long long count = 0;
    unsigned avail = full & ~(cols | d1 | d2);
    while (avail) {
        unsigned bit = avail & (0u - avail);
        avail ^= bit;
        count += solve_bits(n, cols | bit, ((d1 | bit) << 1) & full, (d2 | bit) >> 1);
    }
    return count;
}

static void transform(const int *in, int *out, int n, int kind) {
    for (int r = 0; r < n; r++) {
        int c = in[r];
        int nr = r;
        int nc = c;
        switch (kind) {
            case 0: nr = r; nc = c; break;
            case 1: nr = c; nc = n - 1 - r; break;
            case 2: nr = n - 1 - r; nc = n - 1 - c; break;
            case 3: nr = n - 1 - c; nc = r; break;
            case 4: nr = r; nc = n - 1 - c; break;
            case 5: nr = n - 1 - r; nc = c; break;
            case 6: nr = c; nc = r; break;
            case 7: nr = n - 1 - c; nc = n - 1 - r; break;
        }
        out[nr] = nc;
    }
}

static int lex_less(const int *a, const int *b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) return a[i] < b[i];
    }
    return 0;
}

static int is_canonical(const int *sol, int n) {
    int t[MAXN];
    for (int k = 1; k < 8; k++) {
        transform(sol, t, n, k);
        if (lex_less(t, sol, n)) return 0;
    }
    return 1;
}

static int fundamental_count;
static int first_fundamental[MAXN];

static void enumerate(int n, int row) {
    if (row == n) {
        if (is_canonical(queen_col, n)) {
            if (fundamental_count == 0) memcpy(first_fundamental, queen_col, sizeof(int) * n);
            fundamental_count++;
        }
        return;
    }
    for (int col = 0; col < n; col++) {
        if (!safe(row, col)) continue;
        queen_col[row] = col;
        enumerate(n, row + 1);
    }
}

static void print_solution(const int *sol, int n) {
    for (int r = 0; r < n; r++) {
        printf("  ");
        for (int c = 0; c < n; c++) printf("%c ", sol[r] == c ? 'Q' : '.');
        printf("\n");
    }
}

/* knight's tour by Warnsdorff: always move to the square with fewest onward moves */
static const int KDX[8] = {2, 1, -1, -2, -2, -1, 1, 2};
static const int KDY[8] = {1, 2, 2, 1, -1, -2, -2, -1};

static int on_board(int x, int y, int n) {
    return x >= 0 && x < n && y >= 0 && y < n;
}

static int onward(int board[MAXN][MAXN], int n, int x, int y) {
    int c = 0;
    for (int k = 0; k < 8; k++) {
        int nx = x + KDX[k];
        int ny = y + KDY[k];
        if (on_board(nx, ny, n) && board[ny][nx] == 0) c++;
    }
    return c;
}

static int knights_tour(int n, int sx, int sy, int board[MAXN][MAXN]) {
    memset(board, 0, sizeof(int) * MAXN * MAXN);
    int x = sx;
    int y = sy;
    board[y][x] = 1;
    for (int step = 2; step <= n * n; step++) {
        int best = -1;
        int best_deg = 9;
        for (int k = 0; k < 8; k++) {
            int nx = x + KDX[k];
            int ny = y + KDY[k];
            if (!on_board(nx, ny, n) || board[ny][nx]) continue;
            int d = onward(board, n, nx, ny);
            if (d < best_deg) {
                best_deg = d;
                best = k;
            }
        }
        if (best < 0) return step - 1;
        x += KDX[best];
        y += KDY[best];
        board[y][x] = step;
    }
    return n * n;
}

static long long factorial(int n) {
    long long f = 1;
    for (int i = 2; i <= n; i++) f *= i;
    return f;
}

static long long binom(int n, int k) {
    if (k < 0 || k > n) return 0;
    long long r = 1;
    for (int i = 1; i <= k; i++) r = r * (n - k + i) / i;
    return r;
}

/* ways to place k non-attacking rooks on an n x n board */
static long long rooks(int n, int k) {
    return binom(n, k) * binom(n, k) * factorial(k);
}

static int verify(const int *sol, int n) {
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++) {
            if (sol[a] == sol[b]) return 0;
            if (sol[a] - sol[b] == a - b || sol[a] - sol[b] == b - a) return 0;
        }
    return 1;
}

/* modular (toroidal) queens: diagonals wrap around the board edges */
static long long torus_queens(int n, int row, int *cols) {
    if (row == n) return 1;
    long long count = 0;
    for (int c = 0; c < n; c++) {
        int ok = 1;
        for (int r = 0; r < row && ok; r++) {
            if (cols[r] == c) ok = 0;
            else if ((cols[r] - r + n) % n == (c - row + n) % n) ok = 0;
            else if ((cols[r] + r) % n == (c + row) % n) ok = 0;
        }
        if (!ok) continue;
        cols[row] = c;
        count += torus_queens(n, row + 1, cols);
    }
    return count;
}

/* complete a board whose first rows are fixed; returns 1 if possible */
static int complete_from(int n, int row) {
    if (row == n) return 1;
    for (int col = 0; col < n; col++) {
        if (!safe(row, col)) continue;
        queen_col[row] = col;
        if (complete_from(n, row + 1)) return 1;
    }
    return 0;
}

static int max_bishops(int n) {
    return n == 1 ? 1 : 2 * n - 2;
}

int main(void) {
    printf("N-queens and chessboard combinatorics [%s]\n", NEPTUN);
    printf("  n  array    bits     nodes    fundamental\n");
    for (int n = 4; n <= 10; n++) {
        backtrack_nodes = 0;
        long long a = solve_array(n, 0);
        long long b = solve_bits(n, 0, 0, 0);
        fundamental_count = 0;
        enumerate(n, 0);
        printf("  %2d %6lld %6lld %9lld %8d\n", n, a, b, backtrack_nodes, fundamental_count);
    }
    fundamental_count = 0;
    enumerate(8, 0);
    printf("first fundamental 8-queens solution (valid=%d):\n", verify(first_fundamental, 8));
    print_solution(first_fundamental, 8);
    printf("bitmask count for n=11: %lld, n=12: %lld\n", solve_bits(11, 0, 0, 0), solve_bits(12, 0, 0, 0));

    int board[MAXN][MAXN];
    int sizes[] = {5, 6, 8};
    for (int i = 0; i < 3; i++) {
        int n = sizes[i];
        int reached = knights_tour(n, 0, 0, board);
        printf("knight's tour %dx%d from corner: %d of %d squares\n", n, n, reached, n * n);
        if (n == 8) {
            for (int y = 0; y < n; y++) {
                printf("  ");
                for (int x = 0; x < n; x++) printf("%3d", board[y][x]);
                printf("\n");
            }
        }
    }
    int tc[MAXN];
    printf("toroidal queens:");
    for (int n = 4; n <= 11; n++) printf(" n%d=%lld", n, torus_queens(n, 0, tc));
    printf("\n");
    queen_col[0] = 0;
    queen_col[1] = 2;
    printf("8x8 with queens fixed at (0,0),(1,2) completable: %d", complete_from(8, 2));
    printf(" -> row cols:");
    for (int r = 0; r < 8; r++) printf(" %d", queen_col[r]);
    printf("\nmax non-attacking bishops: 8x8=%d 5x5=%d\n", max_bishops(8), max_bishops(5));
    printf("non-attacking rooks on 8x8: k=1 %lld, k=4 %lld, k=8 %lld\n", rooks(8, 1), rooks(8, 4), rooks(8, 8));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
