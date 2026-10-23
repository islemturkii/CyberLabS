/* prog_065 - Flood fill and connected-component labelling (WYEM7U)
 * An ASCII map is filled from seed points with three algorithms
 * (recursive DFS, explicit-queue BFS and the span/scanline method) whose
 * results and work counts are compared. Two-pass union-find labelling
 * finds 4- and 8-connected components with area, bounding box and
 * centroid; holes are counted by filling the background from the border;
 * and the islands problem is solved on a generated grid. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define ROWS 16
#define COLS 40

static const char *MAP[ROWS] = {
    "########################################",
    "#......#...........#...................#",
    "#......#...........#....#######........#",
    "#......#####.......#....#.....#........#",
    "#..........#.......#....#..o..#........#",
    "#..........#.......#....#.....#........#",
    "#######....#.......#....###.###........#",
    "#.....#....#########...................#",
    "#.....#................................#",
    "#.....######....##########.....####....#",
    "#...............#........#.....#..#....#",
    "#...............#..####..#.....####....#",
    "#...............#..#..#..#.............#",
    "#...............#..####..#.............#",
    "#...............##########.............#",
    "########################################",
};

typedef char Grid[ROWS][COLS + 1];

static long work;

static void load(Grid g) {
    for (int r = 0; r < ROWS; r++) {
        memcpy(g[r], MAP[r], COLS);
        g[r][COLS] = '\0';
    }
}

static int fillable(Grid g, int r, int c, char target) {
    work++;
    return r >= 0 && r < ROWS && c >= 0 && c < COLS && g[r][c] == target;
}

static int fill_dfs(Grid g, int r, int c, char target, char paint) {
    if (!fillable(g, r, c, target)) return 0;
    g[r][c] = paint;
    return 1 + fill_dfs(g, r + 1, c, target, paint) + fill_dfs(g, r - 1, c, target, paint) +
           fill_dfs(g, r, c + 1, target, paint) + fill_dfs(g, r, c - 1, target, paint);
}

static int fill_bfs(Grid g, int r0, int c0, char target, char paint, int *max_queue) {
    static int qr[ROWS * COLS], qc[ROWS * COLS];
    int head = 0, tail = 0, count = 0;
    *max_queue = 0;
    if (!fillable(g, r0, c0, target)) return 0;
    g[r0][c0] = paint;
    qr[tail] = r0;
    qc[tail++] = c0;
    static const int dr[4] = {1, -1, 0, 0}, dc[4] = {0, 0, 1, -1};
    while (head < tail) {
        int r = qr[head], c = qc[head++];
        count++;
        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k], nc = c + dc[k];
            if (fillable(g, nr, nc, target)) {
                g[nr][nc] = paint;
                qr[tail] = nr;
                qc[tail++] = nc;
            }
        }
        if (tail - head > *max_queue) *max_queue = tail - head;
    }
    return count;
}

/* span fill: paint whole horizontal runs, push one seed per run above and below */
static int fill_scanline(Grid g, int r0, int c0, char target, char paint, int *spans) {
    static int sr[ROWS * COLS], sc[ROWS * COLS];
    int top = 0, count = 0;
    *spans = 0;
    if (!fillable(g, r0, c0, target)) return 0;
    sr[top] = r0;
    sc[top++] = c0;
    while (top > 0) {
        int r = sr[--top], c = sc[top];
        if (!fillable(g, r, c, target)) continue;
        int left = c, right = c;
        while (fillable(g, r, left - 1, target)) left--;
        while (fillable(g, r, right + 1, target)) right++;
        (*spans)++;
        for (int x = left; x <= right; x++) {
            g[r][x] = paint;
            count++;
        }
        for (int dir = -1; dir <= 1; dir += 2) {
            int nr = r + dir;
            int in_run = 0;
            for (int x = left; x <= right; x++) {
                if (fillable(g, nr, x, target)) {
                    if (!in_run) {
                        sr[top] = nr;
                        sc[top++] = x;
                        in_run = 1;
                    }
                } else {
                    in_run = 0;
                }
            }
        }
    }
    return count;
}

static void print_grid(Grid g) {
    for (int r = 0; r < ROWS; r++) printf("  %s\n", g[r]);
}

static int same_grid(Grid a, Grid b) {
    for (int r = 0; r < ROWS; r++)
        if (memcmp(a[r], b[r], COLS) != 0) return 0;
    return 1;
}

/* ---- union-find connected component labelling ---- */
static int parent[ROWS * COLS];

static int find(int x) {
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

static void unite(int a, int b) {
    a = find(a);
    b = find(b);
    if (a < b) parent[b] = a;
    else if (b < a) parent[a] = b;
}

typedef struct {
    int area, rmin, rmax, cmin, cmax;
    long rsum, csum;
} Blob;

static int label_components(Grid g, char fg, int eight, Blob *blobs, int max_blobs) {
    int label[ROWS][COLS];
    for (int i = 0; i < ROWS * COLS; i++) parent[i] = i;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            label[r][c] = -1;
            if (g[r][c] != fg) continue;
            int id = r * COLS + c;
            label[r][c] = id;
            if (c > 0 && g[r][c - 1] == fg) unite(id, id - 1);
            if (r > 0 && g[r - 1][c] == fg) unite(id, id - COLS);
            if (eight && r > 0 && c > 0 && g[r - 1][c - 1] == fg) unite(id, id - COLS - 1);
            if (eight && r > 0 && c < COLS - 1 && g[r - 1][c + 1] == fg) unite(id, id - COLS + 1);
        }
    int root_to_blob[ROWS * COLS];
    for (int i = 0; i < ROWS * COLS; i++) root_to_blob[i] = -1;
    int nb = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            if (label[r][c] < 0) continue;
            int root = find(label[r][c]);
            if (root_to_blob[root] < 0 && nb < max_blobs) {
                root_to_blob[root] = nb;
                Blob *b = &blobs[nb++];
                b->area = 0;
                b->rmin = b->cmin = 1 << 20;
                b->rmax = b->cmax = -1;
                b->rsum = b->csum = 0;
            }
            int bi = root_to_blob[root];
            if (bi < 0) continue;
            Blob *b = &blobs[bi];
            b->area++;
            b->rsum += r;
            b->csum += c;
            if (r < b->rmin) b->rmin = r;
            if (r > b->rmax) b->rmax = r;
            if (c < b->cmin) b->cmin = c;
            if (c > b->cmax) b->cmax = c;
        }
    return nb;
}

static void list_blobs(const char *title, Blob *b, int n) {
    printf("%s: %d components\n", title, n);
    for (int i = 0; i < n; i++)
        printf("  #%d area %3d  rows %2d-%2d cols %2d-%2d  centroid (%.2f, %.2f)\n", i, b[i].area, b[i].rmin,
               b[i].rmax, b[i].cmin, b[i].cmax, (double)b[i].rsum / b[i].area, (double)b[i].csum / b[i].area);
}

/* islands on a random grid: land with probability p, counted with BFS fills */
static void islands(int percent) {
    static Grid g;
    unsigned s = 97531u;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            s = s * 1664525u + 1013904223u;
            g[r][c] = (int)((s >> 10) % 100) < percent ? 'L' : '~';
        }
        g[r][COLS] = '\0';
    }
    int count = 0, largest = 0, mq;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (g[r][c] == 'L') {
                int a = fill_bfs(g, r, c, 'L', 'x', &mq);
                count++;
                if (a > largest) largest = a;
            }
    printf("random grid with %d%% land: %d islands, largest has %d cells\n", percent, count, largest);
}

int main(void) {
    printf("Flood fill [%s]\n", NEPTUN);
    static Grid a, b, c;
    load(a);
    load(b);
    load(c);
    work = 0;
    int n1 = fill_dfs(a, 1, 1, '.', '1');
    long w1 = work;
    work = 0;
    int mq;
    int n2 = fill_bfs(b, 1, 1, '.', '1', &mq);
    long w2 = work;
    work = 0;
    int spans;
    int n3 = fill_scanline(c, 1, 1, '.', '1', &spans);
    long w3 = work;
    printf("fill from (1,1): dfs %d cells (%ld tests), bfs %d cells (%ld tests, max queue %d), scanline %d cells "
           "(%ld tests, %d spans)\n", n1, w1, n2, w2, mq, n3, w3, spans);
    printf("all three agree: %s\n", same_grid(a, b) && same_grid(b, c) ? "yes" : "NO");
    int n4 = fill_scanline(a, 4, 27, '.', '2', &spans);
    int n5 = fill_scanline(a, 12, 21, '.', '3', &spans);
    printf("room around 'o': %d new cells (its door at row 6 joined it to the first fill); sealed box: %d cells\n", n4,
           n5);
    print_grid(a);

    static Grid g;
    load(g);
    Blob blobs[32];
    int nb = label_components(g, '.', 0, blobs, 32);
    list_blobs("floor regions (4-connected)", blobs, nb);
    nb = label_components(g, '#', 1, blobs, 32);
    list_blobs("wall pieces (8-connected)", blobs, nb);

    /* holes: floor cells not reachable from any border floor cell (there are none here, so
     * we flood from the outer room instead and count what remains) */
    load(g);
    fill_scanline(g, 1, 1, '.', ' ', &spans);
    int holes = 0;
    for (int r = 0; r < ROWS; r++)
        for (int col = 0; col < COLS; col++)
            if (g[r][col] == '.') {
                fill_scanline(g, r, col, '.', '?', &spans);
                holes++;
            }
    printf("enclosed floor pockets not reachable from (1,1): %d\n", holes);
    for (int p = 30; p <= 70; p += 10) islands(p);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
