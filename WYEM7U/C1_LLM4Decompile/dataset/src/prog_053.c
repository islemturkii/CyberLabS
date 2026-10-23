/* prog_053 - Skyline problem and sweep-line geometry (WYEM7U)
 * Buildings are (left, right, height) rectangles on a common ground line.
 * The skyline is computed three ways and cross-checked: divide and
 * conquer merge, a sweep with a max-heap of active heights (lazy
 * deletion), and a brute-force column scan. The program also computes the
 * covered area of the union of axis-aligned rectangles with a sweep over
 * x and coordinate compression in y, and draws an ASCII silhouette. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    int left;
    int right;
    int height;
} Building;

typedef struct {
    int x;
    int h;
} KeyPoint;

#define MAXB 64
#define MAXK 256

/* ---------- divide and conquer ---------- */

static int append_point(KeyPoint *out, int n, int x, int h) {
    if (n > 0 && out[n - 1].h == h) return n;           /* no height change */
    if (n > 0 && out[n - 1].x == x) {                    /* same x: keep the latest height */
        out[n - 1].h = h;
        if (n > 1 && out[n - 2].h == h) return n - 1;
        return n;
    }
    out[n].x = x;
    out[n].h = h;
    return n + 1;
}

static int merge_skylines(const KeyPoint *a, int na, const KeyPoint *b, int nb, KeyPoint *out) {
    int i = 0, j = 0, n = 0;
    int ha = 0, hb = 0;
    while (i < na || j < nb) {
        int x;
        if (j >= nb || (i < na && a[i].x < b[j].x)) {
            x = a[i].x;
            ha = a[i++].h;
        } else if (i >= na || b[j].x < a[i].x) {
            x = b[j].x;
            hb = b[j++].h;
        } else {
            x = a[i].x;
            ha = a[i++].h;
            hb = b[j++].h;
        }
        n = append_point(out, n, x, ha > hb ? ha : hb);
    }
    return n;
}

static int skyline_dc(const Building *b, int lo, int hi, KeyPoint *out) {
    if (hi - lo == 1) {
        out[0].x = b[lo].left;
        out[0].h = b[lo].height;
        out[1].x = b[lo].right;
        out[1].h = 0;
        return 2;
    }
    int mid = (lo + hi) / 2;
    KeyPoint left[MAXK], right[MAXK];
    int nl = skyline_dc(b, lo, mid, left);
    int nr = skyline_dc(b, mid, hi, right);
    return merge_skylines(left, nl, right, nr, out);
}

/* ---------- sweep with a max-heap ---------- */

typedef struct {
    int h;
    int end;
} HeapEntry;

static HeapEntry heap[MAXK];
static int heap_size;

static void heap_push(int h, int end) {
    int i = heap_size++;
    heap[i].h = h;
    heap[i].end = end;
    while (i > 0 && heap[(i - 1) / 2].h < heap[i].h) {
        HeapEntry t = heap[i];
        heap[i] = heap[(i - 1) / 2];
        heap[(i - 1) / 2] = t;
        i = (i - 1) / 2;
    }
}

static void heap_pop(void) {
    heap[0] = heap[--heap_size];
    int i = 0;
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < heap_size && heap[l].h > heap[m].h) m = l;
        if (r < heap_size && heap[r].h > heap[m].h) m = r;
        if (m == i) return;
        HeapEntry t = heap[i];
        heap[i] = heap[m];
        heap[m] = t;
        i = m;
    }
}

static int cmp_int(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static int skyline_sweep(const Building *b, int n, KeyPoint *out) {
    /* buildings must be sorted by left edge */
    int xs[2 * MAXB];
    for (int i = 0; i < n; i++) {
        xs[2 * i] = b[i].left;
        xs[2 * i + 1] = b[i].right;
    }
    qsort(xs, 2 * n, sizeof(int), cmp_int);
    heap_size = 0;
    int next = 0;
    int k = 0;
    for (int t = 0; t < 2 * n; t++) {
        int x = xs[t];
        if (t > 0 && xs[t - 1] == x) continue;
        while (next < n && b[next].left <= x) {
            heap_push(b[next].height, b[next].right);
            next++;
        }
        while (heap_size > 0 && heap[0].end <= x) heap_pop();   /* lazy deletion */
        int h = heap_size > 0 ? heap[0].h : 0;
        k = append_point(out, k, x, h);
    }
    return k;
}

/* ---------- brute force over unit columns ---------- */

static int skyline_brute(const Building *b, int n, KeyPoint *out) {
    int maxx = 0;
    for (int i = 0; i < n; i++)
        if (b[i].right > maxx) maxx = b[i].right;
    int k = 0;
    for (int x = 0; x <= maxx; x++) {
        int h = 0;
        for (int i = 0; i < n; i++)
            if (b[i].left <= x && x < b[i].right && b[i].height > h) h = b[i].height;
        k = append_point(out, k, x, h);
    }
    if (k > 0 && out[0].h == 0) {
        memmove(out, out + 1, (k - 1) * sizeof(KeyPoint));
        k--;
    }
    return k;
}

static int same_skyline(const KeyPoint *a, int na, const KeyPoint *b, int nb) {
    if (na != nb) return 0;
    for (int i = 0; i < na; i++)
        if (a[i].x != b[i].x || a[i].h != b[i].h) return 0;
    return 1;
}

static long skyline_area(const KeyPoint *k, int n) {
    long area = 0;
    for (int i = 0; i + 1 < n; i++) area += (long)(k[i + 1].x - k[i].x) * k[i].h;
    return area;
}

static void print_skyline(const char *name, const KeyPoint *k, int n) {
    printf("  %-6s (%2d points):", name, n);
    for (int i = 0; i < n; i++) printf(" (%d,%d)", k[i].x, k[i].h);
    printf("\n");
}

static void draw(const KeyPoint *k, int n, int width, int maxh) {
    for (int row = maxh; row >= 1; row--) {
        printf("  |");
        int seg = 0;
        for (int x = 0; x < width; x++) {
            while (seg + 1 < n && k[seg + 1].x <= x) seg++;
            int h = (n > 0 && x >= k[0].x) ? k[seg].h : 0;
            putchar(h >= row ? '#' : ' ');
        }
        printf("\n");
    }
    printf("  +");
    for (int x = 0; x < width; x++) putchar(x % 5 == 0 ? '+' : '-');
    printf("\n");
}

/* ---------- union area of general rectangles ---------- */

typedef struct {
    int x1, y1, x2, y2;
} Rect;

static long union_area(const Rect *r, int n) {
    int ys[2 * MAXB];
    for (int i = 0; i < n; i++) {
        ys[2 * i] = r[i].y1;
        ys[2 * i + 1] = r[i].y2;
    }
    qsort(ys, 2 * n, sizeof(int), cmp_int);
    int ny = 0;
    for (int i = 0; i < 2 * n; i++)
        if (ny == 0 || ys[ny - 1] != ys[i]) ys[ny++] = ys[i];
    int xs[2 * MAXB];
    for (int i = 0; i < n; i++) {
        xs[2 * i] = r[i].x1;
        xs[2 * i + 1] = r[i].x2;
    }
    qsort(xs, 2 * n, sizeof(int), cmp_int);
    long area = 0;
    for (int i = 0; i + 1 < 2 * n; i++) {
        int xa = xs[i], xb = xs[i + 1];
        if (xa == xb) continue;
        long covered = 0;
        for (int j = 0; j + 1 < ny; j++) {
            int ya = ys[j], yb = ys[j + 1];
            for (int q = 0; q < n; q++) {
                if (r[q].x1 <= xa && r[q].x2 >= xb && r[q].y1 <= ya && r[q].y2 >= yb) {
                    covered += yb - ya;
                    break;
                }
            }
        }
        area += covered * (xb - xa);
    }
    return area;
}

static long brute_union(const Rect *r, int n, int size) {
    long a = 0;
    for (int x = 0; x < size; x++)
        for (int y = 0; y < size; y++)
            for (int q = 0; q < n; q++)
                if (x >= r[q].x1 && x < r[q].x2 && y >= r[q].y1 && y < r[q].y2) {
                    a++;
                    break;
                }
    return a;
}

static void run_city(const char *title, Building *b, int n, int draw_width) {
    KeyPoint dc[MAXK], sw[MAXK], br[MAXK];
    int nd = skyline_dc(b, 0, n, dc);
    int ns = skyline_sweep(b, n, sw);
    int nb = skyline_brute(b, n, br);
    int maxh = 0;
    for (int i = 0; i < n; i++)
        if (b[i].height > maxh) maxh = b[i].height;
    printf("%s: %d buildings\n", title, n);
    print_skyline("d&c", dc, nd);
    printf("  sweep %s, brute force %s; silhouette area %ld\n", same_skyline(dc, nd, sw, ns) ? "agrees" : "DIFFERS",
           same_skyline(dc, nd, br, nb) ? "agrees" : "DIFFERS", skyline_area(dc, nd));
    if (draw_width > 0) draw(dc, nd, draw_width, maxh);
}

int main(void) {
    printf("Skyline and sweep line [%s]\n", NEPTUN);
    Building city[] = {{2, 9, 10}, {3, 7, 15}, {5, 12, 12}, {15, 20, 10}, {19, 24, 8}, {26, 30, 4}, {27, 29, 6}};
    run_city("classic city", city, 7, 32);
    Building touching[] = {{1, 4, 5}, {4, 8, 5}, {8, 10, 3}, {10, 12, 7}};
    run_city("touching edges", touching, 4, 14);
    Building nested[] = {{0, 20, 3}, {2, 18, 6}, {4, 16, 9}, {6, 14, 12}, {8, 12, 9}};
    run_city("nested towers", nested, 5, 22);
    Building random_city[24];
    unsigned s = 4242u;
    int left = 0;
    for (int i = 0; i < 24; i++) {
        s = s * 1103515245u + 12345u;
        left += (int)((s >> 16) % 4);
        random_city[i].left = left;
        random_city[i].right = left + 2 + (int)((s >> 20) % 7);
        random_city[i].height = 1 + (int)((s >> 24) % 9);
    }
    run_city("random city", random_city, 24, 0);

    Rect rects[] = {{1, 1, 6, 5}, {3, 2, 9, 7}, {5, 0, 7, 9}, {10, 10, 12, 12}, {2, 3, 4, 4}};
    printf("union of %d rectangles: sweep area %ld, cell count %ld\n", 5, union_area(rects, 5),
           brute_union(rects, 5, 16));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
