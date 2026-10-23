/* prog_080 - Two-dimensional array traversals and magic squares (WYEM7U)
 * Spiral order reading and spiral filling, in-place 90 degree rotation by
 * layers (and by transpose + reverse, cross-checked), JPEG zig-zag order,
 * anti-diagonal traversal, saddle points, Toeplitz detection, prefix-sum
 * rectangle queries, and magic square construction for odd (Siamese),
 * doubly even and singly even (Strachey's method) orders with verification. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define N 12

typedef int Mat[N][N];

static void print_mat(const char *title, Mat m, int r, int c) {
    printf("%s\n", title);
    for (int i = 0; i < r; i++) {
        printf("   ");
        for (int j = 0; j < c; j++) printf(" %4d", m[i][j]);
        printf("\n");
    }
}

static int spiral_read(Mat m, int rows, int cols, int *out) {
    int top = 0, bottom = rows - 1, left = 0, right = cols - 1, k = 0;
    while (top <= bottom && left <= right) {
        for (int j = left; j <= right; j++) out[k++] = m[top][j];
        top++;
        for (int i = top; i <= bottom; i++) out[k++] = m[i][right];
        right--;
        if (top <= bottom) {
            for (int j = right; j >= left; j--) out[k++] = m[bottom][j];
            bottom--;
        }
        if (left <= right) {
            for (int i = bottom; i >= top; i--) out[k++] = m[i][left];
            left++;
        }
    }
    return k;
}

static void spiral_fill(Mat m, int n) {
    static const int dr[4] = {0, 1, 0, -1}, dc[4] = {1, 0, -1, 0};
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) m[i][j] = 0;
    int r = 0, c = 0, d = 0;
    for (int v = 1; v <= n * n; v++) {
        m[r][c] = v;
        int nr = r + dr[d], nc = c + dc[d];
        if (nr < 0 || nr >= n || nc < 0 || nc >= n || m[nr][nc]) {
            d = (d + 1) % 4;
            nr = r + dr[d];
            nc = c + dc[d];
        }
        r = nr;
        c = nc;
    }
}

/* clockwise rotation: four-way cycle of elements, layer by layer */
static void rotate_layers(Mat m, int n) {
    for (int layer = 0; layer < n / 2; layer++) {
        int first = layer, last = n - 1 - layer;
        for (int i = first; i < last; i++) {
            int off = i - first;
            int top = m[first][i];
            m[first][i] = m[last - off][first];
            m[last - off][first] = m[last][last - off];
            m[last][last - off] = m[i][last];
            m[i][last] = top;
        }
    }
}

static void rotate_transpose(Mat m, int n) {
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            int t = m[i][j];
            m[i][j] = m[j][i];
            m[j][i] = t;
        }
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n / 2; j++) {
            int t = m[i][j];
            m[i][j] = m[i][n - 1 - j];
            m[i][n - 1 - j] = t;
        }
}

static int same(Mat a, Mat b, int n) {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (a[i][j] != b[i][j]) return 0;
    return 1;
}

static int zigzag(int n, int *order_r, int *order_c) {
    int k = 0;
    for (int s = 0; s <= 2 * (n - 1); s++) {
        int lo = s < n ? 0 : s - n + 1, hi = s < n ? s : n - 1;
        if (s % 2 == 0)
            for (int i = hi; i >= lo; i--) {
                order_r[k] = i;
                order_c[k++] = s - i;
            }
        else
            for (int i = lo; i <= hi; i++) {
                order_r[k] = i;
                order_c[k++] = s - i;
            }
    }
    return k;
}

/* saddle point: minimum of its row and maximum of its column */
static int saddle_points(Mat m, int rows, int cols) {
    int count = 0;
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++) {
            int ok = 1;
            for (int k = 0; k < cols && ok; k++)
                if (m[i][k] < m[i][j]) ok = 0;
            for (int k = 0; k < rows && ok; k++)
                if (m[k][j] > m[i][j]) ok = 0;
            if (ok) {
                printf("    saddle at (%d,%d) value %d\n", i, j, m[i][j]);
                count++;
            }
        }
    return count;
}

static int is_toeplitz(Mat m, int rows, int cols) {
    for (int i = 1; i < rows; i++)
        for (int j = 1; j < cols; j++)
            if (m[i][j] != m[i - 1][j - 1]) return 0;
    return 1;
}

static long prefix[N + 1][N + 1];

static void build_prefix(Mat m, int rows, int cols) {
    memset(prefix, 0, sizeof(prefix));
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            prefix[i + 1][j + 1] = m[i][j] + prefix[i][j + 1] + prefix[i + 1][j] - prefix[i][j];
}

static long rect_sum(int r1, int c1, int r2, int c2) {
    return prefix[r2 + 1][c2 + 1] - prefix[r1][c2 + 1] - prefix[r2 + 1][c1] + prefix[r1][c1];
}

static void magic_odd(Mat m, int n, int r0, int c0, int base) {
    int r = 0, c = n / 2;
    for (int v = 1; v <= n * n; v++) {
        m[r0 + r][c0 + c] = v + base;
        int nr = (r - 1 + n) % n, nc = (c + 1) % n;
        if (m[r0 + nr][c0 + nc] > base && m[r0 + nr][c0 + nc] <= base + n * n) nr = (r + 1) % n, nc = c;
        r = nr;
        c = nc;
    }
}

static void magic_doubly_even(Mat m, int n) {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            int v = i * n + j + 1;
            int keep = ((i % 4 == 0 || i % 4 == 3) && (j % 4 == 0 || j % 4 == 3)) ||
                       ((i % 4 == 1 || i % 4 == 2) && (j % 4 == 1 || j % 4 == 2));
            m[i][j] = keep ? n * n + 1 - v : v;
        }
}

/* Strachey's method for n = 4k + 2: four odd magic squares of order n/2 plus a column swap */
static void magic_singly_even(Mat m, int n) {
    int h = n / 2, sub = h * h, k = (n - 2) / 4;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) m[i][j] = 0;
    magic_odd(m, h, 0, 0, 0);
    magic_odd(m, h, h, h, sub);
    magic_odd(m, h, 0, h, 2 * sub);
    magic_odd(m, h, h, 0, 3 * sub);
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < n; j++) {
            int swap = (j < k) || (j >= n - k + 1);
            if (i == h / 2) swap = (j >= 1 && j <= k) || (j >= n - k + 1);   /* shifted middle row */
            if (swap) {
                int t = m[i][j];
                m[i][j] = m[i + h][j];
                m[i + h][j] = t;
            }
        }
    }
}

static int verify_magic(Mat m, int n) {
    long target = (long)n * (n * n + 1) / 2, d1 = 0, d2 = 0;
    int seen[N * N + 1] = {0};
    for (int i = 0; i < n; i++) {
        long rs = 0, cs = 0;
        for (int j = 0; j < n; j++) {
            rs += m[i][j];
            cs += m[j][i];
            if (m[i][j] < 1 || m[i][j] > n * n || seen[m[i][j]]++) return 0;
        }
        if (rs != target || cs != target) return 0;
        d1 += m[i][i];
        d2 += m[i][n - 1 - i];
    }
    return d1 == target && d2 == target;
}

int main(void) {
    printf("2D traversals and magic squares [%s]\n", NEPTUN);
    Mat a;
    int rows = 4, cols = 6;
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++) a[i][j] = i * cols + j + 1;
    print_mat("4x6 matrix", a, rows, cols);
    int out[N * N];
    int k = spiral_read(a, rows, cols, out);
    printf("  spiral order:");
    for (int i = 0; i < k; i++) printf(" %d", out[i]);
    printf("\n");
    Mat s;
    spiral_fill(s, 5);
    print_mat("5x5 spiral fill", s, 5, 5);
    Mat r1, r2;
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++) r1[i][j] = r2[i][j] = i * 5 + j;
    rotate_layers(r1, 5);
    rotate_transpose(r2, 5);
    print_mat("0..24 rotated clockwise by layers", r1, 5, 5);
    printf("  transpose+reverse gives the same: %s\n", same(r1, r2, 5) ? "yes" : "NO");
    for (int t = 0; t < 3; t++) rotate_layers(r1, 5);
    printf("  three more rotations restore the original: %s\n", r1[0][1] == 1 && r1[4][3] == 23 ? "yes" : "NO");
    int zr[64], zc[64];
    int nz = zigzag(8, zr, zc);
    printf("JPEG zig-zag order for 8x8 (first 16 of %d):", nz);
    for (int i = 0; i < 16; i++) printf(" %d", zr[i] * 8 + zc[i]);
    printf("\n");
    Mat sp = {{9, 8, 7, 6}, {5, 3, 2, 4}, {6, 1, 0, 3}};
    printf("saddle points of a 3x4 matrix:\n");
    int ns = saddle_points(sp, 3, 4);
    printf("  found %d\n", ns);
    Mat tp = {{1, 2, 3, 4}, {5, 1, 2, 3}, {9, 5, 1, 2}};
    printf("Toeplitz: %s; spiral matrix Toeplitz: %s\n", is_toeplitz(tp, 3, 4) ? "yes" : "no",
           is_toeplitz(s, 5, 5) ? "yes" : "no");
    build_prefix(s, 5, 5);
    printf("rectangle sums on the spiral: rows 1-3 x cols 1-3 = %ld, whole = %ld (expected %d)\n",
           rect_sum(1, 1, 3, 3), rect_sum(0, 0, 4, 4), 25 * 26 / 2);
    int orders[] = {3, 4, 5, 6, 8, 10};
    for (int i = 0; i < 6; i++) {
        int n = orders[i];
        Mat m;
        memset(m, 0, sizeof(m));
        if (n % 2) magic_odd(m, n, 0, 0, 0);
        else if (n % 4 == 0) magic_doubly_even(m, n);
        else magic_singly_even(m, n);
        char title[64];
        snprintf(title, sizeof(title), "magic square of order %d (constant %d): %s", n, n * (n * n + 1) / 2,
                 verify_magic(m, n) ? "verified" : "INVALID");
        if (n <= 6) print_mat(title, m, n, n);
        else printf("%s\n", title);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
