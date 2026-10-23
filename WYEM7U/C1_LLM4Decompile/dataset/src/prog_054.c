/* prog_054 - Convex hull algorithms and rotating calipers (WYEM7U)
 * Integer points; hulls are computed with Andrew's monotone chain, Graham
 * scan, Jarvis march (gift wrapping) and recursive quickhull, then
 * compared as counter-clockwise vertex cycles. Rotating calipers give the
 * diameter (farthest pair) and the minimum width; the closest pair is
 * found by divide and conquer and checked against brute force. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    long x;
    long y;
} Pt;

#define MAXP 512

static long cross(Pt o, Pt a, Pt b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); }

static long dist2(Pt a, Pt b) { return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y); }

static int cmp_xy(const void *p, const void *q) {
    const Pt *a = p, *b = q;
    if (a->x != b->x) return a->x < b->x ? -1 : 1;
    if (a->y != b->y) return a->y < b->y ? -1 : 1;
    return 0;
}

static int monotone_chain(const Pt *in, int n, Pt *hull) {
    Pt p[MAXP];
    memcpy(p, in, n * sizeof(Pt));
    qsort(p, n, sizeof(Pt), cmp_xy);
    int k = 0;
    for (int i = 0; i < n; i++) {
        while (k >= 2 && cross(hull[k - 2], hull[k - 1], p[i]) <= 0) k--;
        hull[k++] = p[i];
    }
    for (int i = n - 2, lower = k + 1; i >= 0; i--) {
        while (k >= lower && cross(hull[k - 2], hull[k - 1], p[i]) <= 0) k--;
        hull[k++] = p[i];
    }
    return k - 1;
}

static Pt pivot;

static int cmp_angle(const void *p, const void *q) {
    const Pt *a = p, *b = q;
    long c = cross(pivot, *a, *b);
    if (c != 0) return c > 0 ? -1 : 1;
    long da = dist2(pivot, *a), db = dist2(pivot, *b);
    return (da > db) - (da < db);
}

static int graham_scan(const Pt *in, int n, Pt *hull) {
    Pt p[MAXP];
    memcpy(p, in, n * sizeof(Pt));
    int low = 0;
    for (int i = 1; i < n; i++)
        if (p[i].y < p[low].y || (p[i].y == p[low].y && p[i].x < p[low].x)) low = i;
    Pt t = p[0];
    p[0] = p[low];
    p[low] = t;
    pivot = p[0];
    qsort(p + 1, n - 1, sizeof(Pt), cmp_angle);
    int k = 0;
    for (int i = 0; i < n; i++) {
        while (k >= 2 && cross(hull[k - 2], hull[k - 1], p[i]) <= 0) k--;
        hull[k++] = p[i];
    }
    return k;
}

static int jarvis_march(const Pt *p, int n, Pt *hull) {
    int start = 0;
    for (int i = 1; i < n; i++)
        if (p[i].x < p[start].x || (p[i].x == p[start].x && p[i].y < p[start].y)) start = i;
    int k = 0;
    int cur = start;
    do {
        hull[k++] = p[cur];
        int cand = (cur + 1) % n;
        for (int i = 0; i < n; i++) {
            long c = cross(p[cur], p[cand], p[i]);
            /* take the most clockwise point; on ties prefer the farther one */
            if (c < 0 || (c == 0 && dist2(p[cur], p[i]) > dist2(p[cur], p[cand]))) cand = i;
        }
        cur = cand;
    } while (cur != start && k < n);
    return k;
}

static int qh_count;
static Pt qh_out[MAXP];

static void quickhull_rec(const Pt *p, int n, Pt a, Pt b) {
    /* points strictly left of a->b; emits hull vertices strictly between a and b */
    int far = -1;
    long best = 0;
    for (int i = 0; i < n; i++) {
        long c = cross(a, b, p[i]);
        if (c > best) {
            best = c;
            far = i;
        }
    }
    if (far < 0) return;
    Pt f = p[far];
    Pt left1[MAXP], left2[MAXP];
    int n1 = 0, n2 = 0;
    for (int i = 0; i < n; i++) {
        if (cross(a, f, p[i]) > 0) left1[n1++] = p[i];
        else if (cross(f, b, p[i]) > 0) left2[n2++] = p[i];
    }
    quickhull_rec(left1, n1, a, f);
    qh_out[qh_count++] = f;
    quickhull_rec(left2, n2, f, b);
}

static int quickhull(const Pt *p, int n, Pt *hull) {
    int lo = 0, hi = 0;
    for (int i = 1; i < n; i++) {
        if (cmp_xy(&p[i], &p[lo]) < 0) lo = i;
        if (cmp_xy(&p[i], &p[hi]) > 0) hi = i;
    }
    /* left of lo->hi is the upper chain (emitted left to right), left of
     * hi->lo is the lower chain (emitted right to left): together a
     * clockwise cycle, which is reversed at the end to make it CCW */
    qh_count = 0;
    qh_out[qh_count++] = p[lo];
    quickhull_rec(p, n, p[lo], p[hi]);
    qh_out[qh_count++] = p[hi];
    quickhull_rec(p, n, p[hi], p[lo]);
    for (int i = 0; i < qh_count; i++) hull[i] = qh_out[qh_count - 1 - i];
    return qh_count;
}

/* rotate a cycle so it starts at its lexicographically smallest point */
static void normalise(Pt *h, int n) {
    int m = 0;
    for (int i = 1; i < n; i++)
        if (cmp_xy(&h[i], &h[m]) < 0) m = i;
    Pt tmp[MAXP];
    for (int i = 0; i < n; i++) tmp[i] = h[(m + i) % n];
    memcpy(h, tmp, n * sizeof(Pt));
}

static int same_hull(Pt *a, int na, Pt *b, int nb) {
    if (na != nb) return 0;
    normalise(a, na);
    normalise(b, nb);
    for (int i = 0; i < na; i++)
        if (a[i].x != b[i].x || a[i].y != b[i].y) return 0;
    return 1;
}

static long twice_area(const Pt *h, int n) {
    long s = 0;
    for (int i = 0; i < n; i++) s += h[i].x * h[(i + 1) % n].y - h[(i + 1) % n].x * h[i].y;
    return s;
}

static long diameter2(const Pt *h, int n, int *ia, int *ib) {
    if (n < 2) return 0;
    long best = 0;
    int j = 1;
    for (int i = 0; i < n; i++) {
        int ni = (i + 1) % n;
        while (labs(cross(h[i], h[ni], h[(j + 1) % n])) > labs(cross(h[i], h[ni], h[j]))) j = (j + 1) % n;
        long d1 = dist2(h[i], h[j]);
        long d2 = dist2(h[ni], h[j]);
        if (d1 > best) {
            best = d1;
            *ia = i;
            *ib = j;
        }
        if (d2 > best) {
            best = d2;
            *ia = ni;
            *ib = j;
        }
    }
    return best;
}

static double min_width(const Pt *h, int n) {
    double best = 1e18;
    int j = 1;
    for (int i = 0; i < n; i++) {
        int ni = (i + 1) % n;
        while (labs(cross(h[i], h[ni], h[(j + 1) % n])) > labs(cross(h[i], h[ni], h[j]))) j = (j + 1) % n;
        double w = labs(cross(h[i], h[ni], h[j])) / sqrt((double)dist2(h[i], h[ni]));
        if (w < best) best = w;
    }
    return best;
}

static int cmp_y(const void *p, const void *q) {
    const Pt *a = p, *b = q;
    return (a->y > b->y) - (a->y < b->y);
}

static long closest_rec(Pt *p, int n) {
    if (n <= 3) {
        long best = -1;
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                if (best < 0 || dist2(p[i], p[j]) < best) best = dist2(p[i], p[j]);
        return best < 0 ? 1L << 60 : best;
    }
    int mid = n / 2;
    long midx = p[mid].x;
    long dl = closest_rec(p, mid);
    long dr = closest_rec(p + mid, n - mid);
    long d = dl < dr ? dl : dr;
    Pt strip[MAXP];
    int m = 0;
    for (int i = 0; i < n; i++)
        if ((p[i].x - midx) * (p[i].x - midx) < d) strip[m++] = p[i];
    qsort(strip, m, sizeof(Pt), cmp_y);
    for (int i = 0; i < m; i++)
        for (int j = i + 1; j < m && (strip[j].y - strip[i].y) * (strip[j].y - strip[i].y) < d; j++)
            if (dist2(strip[i], strip[j]) < d) d = dist2(strip[i], strip[j]);
    return d;
}

static long closest_pair(const Pt *in, int n) {
    Pt p[MAXP];
    memcpy(p, in, n * sizeof(Pt));
    qsort(p, n, sizeof(Pt), cmp_xy);
    return closest_rec(p, n);
}

static long closest_brute(const Pt *p, int n) {
    long best = 1L << 60;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (dist2(p[i], p[j]) < best) best = dist2(p[i], p[j]);
    return best;
}

static void analyse(const char *title, const Pt *p, int n) {
    Pt h1[MAXP], h2[MAXP], h3[MAXP], h4[MAXP];
    int n1 = monotone_chain(p, n, h1);
    int n2 = graham_scan(p, n, h2);
    int n3 = jarvis_march(p, n, h3);
    int n4 = quickhull(p, n, h4);
    printf("%s: %d points, hull has %d vertices\n", title, n, n1);
    printf("  graham %s, jarvis %s, quickhull %s\n", same_hull(h1, n1, h2, n2) ? "same" : "DIFFERENT",
           same_hull(h1, n1, h3, n3) ? "same" : "DIFFERENT", same_hull(h1, n1, h4, n4) ? "same" : "DIFFERENT");
    if (n1 <= 12) {
        printf("  hull:");
        for (int i = 0; i < n1; i++) printf(" (%ld,%ld)", h1[i].x, h1[i].y);
        printf("\n");
    }
    int a = 0, b = 0;
    long d2 = diameter2(h1, n1, &a, &b);
    printf("  area %.1f, diameter %.4f between (%ld,%ld) and (%ld,%ld), width %.4f\n", twice_area(h1, n1) / 2.0,
           sqrt((double)d2), h1[a].x, h1[a].y, h1[b].x, h1[b].y, min_width(h1, n1));
    long cp = closest_pair(p, n);
    long cb = closest_brute(p, n);
    printf("  closest pair distance %.4f (brute force %s)\n", sqrt((double)cp), cp == cb ? "agrees" : "DISAGREES");
}

int main(void) {
    printf("Convex hulls [%s]\n", NEPTUN);
    Pt square[] = {{0, 0}, {4, 0}, {4, 4}, {0, 4}, {2, 2}, {1, 3}, {2, 0}, {4, 2}, {3, 1}};
    analyse("square with interior and edge points", square, 9);
    Pt star[] = {{0, 5}, {1, 1}, {5, 0}, {1, -1}, {0, -5}, {-1, -1}, {-5, 0}, {-1, 1}, {0, 0}};
    analyse("four-pointed star", star, 9);
    static Pt cloud[300];
    unsigned s = 31337u;
    for (int i = 0; i < 300; i++) {
        s = s * 1664525u + 1013904223u;
        cloud[i].x = (long)((s >> 8) % 1000) - 500;
        s = s * 1664525u + 1013904223u;
        cloud[i].y = (long)((s >> 8) % 600) - 300;
    }
    analyse("random cloud", cloud, 300);
    Pt circle[64];
    for (int i = 0; i < 64; i++) {
        double t = 2 * 3.14159265358979 * i / 64;
        circle[i].x = lround(1000 * cos(t));
        circle[i].y = lround(1000 * sin(t));
    }
    analyse("points on a circle", circle, 64);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
