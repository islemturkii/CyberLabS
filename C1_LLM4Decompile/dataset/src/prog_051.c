/* prog_051 - Searching algorithms compared by probe count (WYEM7U)
 * Linear search with sentinel, binary search (lower/upper bound),
 * interpolation search, exponential search, jump search, ternary search
 * for the maximum of a unimodal array, a fractional-cascading free
 * 2D staircase search in a row/column sorted matrix, and binary search
 * on the answer (integer square root, minimum feasible capacity). */
#include <stdio.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

static long probes;

static int at(const int *a, int i) {
    probes++;
    return a[i];
}

static int linear_search(int *a, int n, int key) {
    int last = a[n - 1];
    a[n - 1] = key;                 /* sentinel removes the bounds test */
    int i = 0;
    while (at(a, i) != key) i++;
    a[n - 1] = last;
    if (i < n - 1 || last == key) return i;
    return -1;
}

static int lower_bound(const int *a, int n, int key) {
    int lo = 0, hi = n;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (at(a, mid) < key) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

static int upper_bound(const int *a, int n, int key) {
    int lo = 0, hi = n;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (at(a, mid) <= key) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

static int binary_search(const int *a, int n, int key) {
    int i = lower_bound(a, n, key);
    return (i < n && a[i] == key) ? i : -1;
}

static int interpolation_search(const int *a, int n, int key) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int vlo = at(a, lo);
        int vhi = at(a, hi);
        if (key < vlo || key > vhi) return -1;
        if (vhi == vlo) return vlo == key ? lo : -1;
        long pos = lo + (long)(key - vlo) * (hi - lo) / (vhi - vlo);
        int v = at(a, (int)pos);
        if (v == key) return (int)pos;
        if (v < key) lo = (int)pos + 1;
        else hi = (int)pos - 1;
    }
    return -1;
}

static int exponential_search(const int *a, int n, int key) {
    if (at(a, 0) == key) return 0;
    int bound = 1;
    while (bound < n && at(a, bound) < key) bound *= 2;
    int lo = bound / 2;
    int hi = bound < n ? bound + 1 : n;
    int i = lo + lower_bound(a + lo, hi - lo, key);
    return (i < n && a[i] == key) ? i : -1;
}

static int jump_search(const int *a, int n, int key) {
    int step = (int)sqrt((double)n);
    int prev = 0;
    int cur = step;
    while (cur < n && at(a, cur - 1) < key) {
        prev = cur;
        cur += step;
    }
    if (cur > n) cur = n;
    for (int i = prev; i < cur; i++)
        if (at(a, i) == key) return i;
    return -1;
}

/* index of the maximum of a strictly increasing-then-decreasing array */
static int ternary_peak(const int *a, int n) {
    int lo = 0, hi = n - 1;
    while (hi - lo > 2) {
        int m1 = lo + (hi - lo) / 3;
        int m2 = hi - (hi - lo) / 3;
        if (at(a, m1) < at(a, m2)) lo = m1 + 1;
        else hi = m2;
    }
    int best = lo;
    for (int i = lo + 1; i <= hi; i++)
        if (at(a, i) > at(a, best)) best = i;
    return best;
}

#define R 8
#define C 10

/* start in the top-right corner: move left if too big, down if too small */
static int staircase(int m[R][C], int key, int *row, int *col) {
    int r = 0, c = C - 1;
    int steps = 0;
    while (r < R && c >= 0) {
        steps++;
        if (m[r][c] == key) {
            *row = r;
            *col = c;
            return steps;
        }
        if (m[r][c] > key) c--;
        else r++;
    }
    *row = *col = -1;
    return steps;
}

static long isqrt(long x) {
    long lo = 0, hi = x < 2 ? x : x / 2 + 1;
    while (lo < hi) {
        long mid = lo + (hi - lo + 1) / 2;
        if (mid <= x / mid) lo = mid;
        else hi = mid - 1;
    }
    return lo;
}

/* smallest ship capacity that moves all packages (in order) within the given days */
static int days_needed(const int *w, int n, int cap) {
    int days = 1, load = 0;
    for (int i = 0; i < n; i++) {
        if (load + w[i] > cap) {
            days++;
            load = 0;
        }
        load += w[i];
    }
    return days;
}

static int min_capacity(const int *w, int n, int days) {
    int lo = 0, hi = 0;
    for (int i = 0; i < n; i++) {
        if (w[i] > lo) lo = w[i];
        hi += w[i];
    }
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (days_needed(w, n, mid) <= days) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

typedef int (*SearchFn)(const int *, int, int);

static int linear_wrapper(const int *a, int n, int key) { return linear_search((int *)a, n, key); }

static void compare_all(const char *title, int *a, int n, const int *keys, int nk) {
    struct {
        const char *name;
        SearchFn fn;
    } algs[] = {{"linear", linear_wrapper}, {"binary", binary_search}, {"interpolation", interpolation_search},
                {"exponential", exponential_search}, {"jump", jump_search}};
    printf("%s (n=%d, %d keys)\n", title, n, nk);
    for (int k = 0; k < 5; k++) {
        probes = 0;
        int found = 0;
        int agree = 1;
        for (int i = 0; i < nk; i++) {
            int r = algs[k].fn(a, n, keys[i]);
            int expect = binary_search(a, n, keys[i]) >= 0;
            if (r >= 0) found++;
            if ((r >= 0) != expect || (r >= 0 && a[r] != keys[i])) agree = 0;
        }
        /* subtract the probes of the reference calls */
        long ref = 0;
        long saved = probes;
        probes = 0;
        for (int i = 0; i < nk; i++) binary_search(a, n, keys[i]);
        ref = probes;
        probes = saved - ref;
        printf("  %-14s found %3d  probes %7ld  avg %7.2f  %s\n", algs[k].name, found, probes,
               (double)probes / nk, agree ? "correct" : "WRONG");
    }
}

int main(void) {
    printf("Searching algorithms [%s]\n", NEPTUN);
    static int uniform[4096];
    static int skewed[4096];
    int n = 4096;
    unsigned s = 2026u;
    for (int i = 0; i < n; i++) {
        uniform[i] = 3 * i + 1;
        skewed[i] = i * i / 16 + i;
    }
    int keys[200];
    for (int i = 0; i < 200; i++) {
        s = s * 1664525u + 1013904223u;
        keys[i] = (int)((s >> 8) % (3u * n));
    }
    compare_all("uniform keys 3i+1", uniform, n, keys, 200);
    for (int i = 0; i < 200; i++) keys[i] = skewed[(i * 37) % n] + (i % 3 == 0);
    compare_all("quadratic keys", skewed, n, keys, 200);

    int dup[] = {1, 2, 2, 2, 3, 5, 5, 8, 8, 8, 8, 9};
    int nd = 12;
    int qs[] = {0, 2, 4, 5, 8, 10};
    for (int i = 0; i < 6; i++) {
        int lb = lower_bound(dup, nd, qs[i]);
        int ub = upper_bound(dup, nd, qs[i]);
        printf("key %2d: lower_bound=%2d upper_bound=%2d count=%d\n", qs[i], lb, ub, ub - lb);
    }

    int mountain[101];
    for (int i = 0; i < 101; i++) mountain[i] = i < 63 ? 2 * i : 2 * 63 - 3 * (i - 63);
    probes = 0;
    int peak = ternary_peak(mountain, 101);
    printf("ternary peak: index %d value %d (%ld probes)\n", peak, mountain[peak], probes);

    int m[R][C];
    for (int r = 0; r < R; r++)
        for (int c = 0; c < C; c++) m[r][c] = 10 * r + 3 * c + (r * c) % 4;
    int targets[] = {0, 27, 50, 93, 51, 120};
    for (int i = 0; i < 6; i++) {
        int row, col;
        int steps = staircase(m, targets[i], &row, &col);
        if (row >= 0) printf("matrix search %3d: at (%d,%d) in %d steps\n", targets[i], row, col, steps);
        else printf("matrix search %3d: absent after %d steps\n", targets[i], steps);
    }

    long sq[] = {0, 1, 15, 16, 17, 99980001L, 2147395600L, 9223372030926249001L};
    for (int i = 0; i < 8; i++) printf("isqrt(%ld) = %ld\n", sq[i], isqrt(sq[i]));

    int weights[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    for (int d = 1; d <= 5; d++) printf("ship within %d day(s): capacity %d\n", d, min_capacity(weights, 10, d));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
