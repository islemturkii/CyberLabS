/* prog_055 - Simple polygon toolkit (WYEM7U)
 * Shoelace area and orientation, centroid, perimeter, convexity test,
 * point-in-polygon by ray casting and by winding number, boundary
 * lattice points and Pick's theorem, Sutherland-Hodgman clipping against
 * a convex window, ear-clipping triangulation and segment intersection
 * tests including collinear overlaps. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    double x;
    double y;
} V2;

#define MAXV 64

static double cross3(V2 o, V2 a, V2 b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); }

static double signed_area(const V2 *p, int n) {
    double s = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        s += p[i].x * p[j].y - p[j].x * p[i].y;
    }
    return s / 2.0;
}

static double perimeter(const V2 *p, int n) {
    double s = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        s += hypot(p[j].x - p[i].x, p[j].y - p[i].y);
    }
    return s;
}

static V2 centroid(const V2 *p, int n) {
    double a = signed_area(p, n);
    V2 c = {0, 0};
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        double f = p[i].x * p[j].y - p[j].x * p[i].y;
        c.x += (p[i].x + p[j].x) * f;
        c.y += (p[i].y + p[j].y) * f;
    }
    c.x /= 6 * a;
    c.y /= 6 * a;
    return c;
}

static int is_convex(const V2 *p, int n) {
    int sign = 0;
    for (int i = 0; i < n; i++) {
        double c = cross3(p[i], p[(i + 1) % n], p[(i + 2) % n]);
        if (c == 0) continue;
        int s = c > 0 ? 1 : -1;
        if (sign == 0) sign = s;
        else if (s != sign) return 0;
    }
    return 1;
}

static int on_segment(V2 a, V2 b, V2 q) {
    if (fabs(cross3(a, b, q)) > 1e-12) return 0;
    return q.x >= fmin(a.x, b.x) - 1e-12 && q.x <= fmax(a.x, b.x) + 1e-12 && q.y >= fmin(a.y, b.y) - 1e-12 &&
           q.y <= fmax(a.y, b.y) + 1e-12;
}

/* 1 inside, 0 outside, 2 on the boundary */
static int ray_casting(const V2 *p, int n, V2 q) {
    int inside = 0;
    for (int i = 0, j = n - 1; i < n; j = i++) {
        if (on_segment(p[j], p[i], q)) return 2;
        if ((p[i].y > q.y) != (p[j].y > q.y)) {
            double xcross = p[j].x + (q.y - p[j].y) * (p[i].x - p[j].x) / (p[i].y - p[j].y);
            if (q.x < xcross) inside = !inside;
        }
    }
    return inside;
}

static int winding_number(const V2 *p, int n, V2 q) {
    int wn = 0;
    for (int i = 0; i < n; i++) {
        V2 a = p[i], b = p[(i + 1) % n];
        if (a.y <= q.y) {
            if (b.y > q.y && cross3(a, b, q) > 0) wn++;
        } else {
            if (b.y <= q.y && cross3(a, b, q) < 0) wn--;
        }
    }
    return wn;
}

static long gcd_l(long a, long b) {
    a = labs(a);
    b = labs(b);
    while (b) {
        long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static long boundary_points(const V2 *p, int n) {
    long b = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        b += gcd_l((long)(p[j].x - p[i].x), (long)(p[j].y - p[i].y));
    }
    return b;
}

static long interior_brute(const V2 *p, int n) {
    double minx = 1e9, maxx = -1e9, miny = 1e9, maxy = -1e9;
    for (int i = 0; i < n; i++) {
        minx = fmin(minx, p[i].x);
        maxx = fmax(maxx, p[i].x);
        miny = fmin(miny, p[i].y);
        maxy = fmax(maxy, p[i].y);
    }
    long count = 0;
    for (long x = (long)minx; x <= (long)maxx; x++)
        for (long y = (long)miny; y <= (long)maxy; y++) {
            V2 q = {(double)x, (double)y};
            if (ray_casting(p, n, q) == 1) count++;
        }
    return count;
}

static V2 intersect_lines(V2 a, V2 b, V2 c, V2 d) {
    double a1 = b.y - a.y, b1 = a.x - b.x, c1 = a1 * a.x + b1 * a.y;
    double a2 = d.y - c.y, b2 = c.x - d.x, c2 = a2 * c.x + b2 * c.y;
    double det = a1 * b2 - a2 * b1;
    V2 r = {(b2 * c1 - b1 * c2) / det, (a1 * c2 - a2 * c1) / det};
    return r;
}

/* clips subject polygon against a convex CCW clip polygon */
static int clip_polygon(const V2 *subj, int ns, const V2 *clip, int nc, V2 *out) {
    V2 buf[MAXV], cur[MAXV];
    int n = ns;
    for (int i = 0; i < ns; i++) cur[i] = subj[i];
    for (int e = 0; e < nc && n > 0; e++) {
        V2 a = clip[e], b = clip[(e + 1) % nc];
        int m = 0;
        for (int i = 0; i < n; i++) {
            V2 p = cur[i], q = cur[(i + 1) % n];
            int pin = cross3(a, b, p) >= 0;
            int qin = cross3(a, b, q) >= 0;
            if (pin && qin) buf[m++] = q;
            else if (pin && !qin) buf[m++] = intersect_lines(a, b, p, q);
            else if (!pin && qin) {
                buf[m++] = intersect_lines(a, b, p, q);
                buf[m++] = q;
            }
        }
        n = m;
        for (int i = 0; i < n; i++) cur[i] = buf[i];
    }
    for (int i = 0; i < n; i++) out[i] = cur[i];
    return n;
}

static int point_in_triangle(V2 p, V2 a, V2 b, V2 c) {
    return cross3(a, b, p) >= 0 && cross3(b, c, p) >= 0 && cross3(c, a, p) >= 0;
}

/* ear clipping for a CCW simple polygon; writes index triples */
static int triangulate(const V2 *p, int n, int tri[][3]) {
    int idx[MAXV];
    for (int i = 0; i < n; i++) idx[i] = i;
    int m = n, t = 0, guard = 0;
    while (m > 3 && guard < 1000) {
        guard++;
        int found = 0;
        for (int i = 0; i < m; i++) {
            int a = idx[(i + m - 1) % m], b = idx[i], c = idx[(i + 1) % m];
            if (cross3(p[a], p[b], p[c]) <= 0) continue;   /* reflex vertex */
            int ear = 1;
            for (int k = 0; k < m; k++) {
                int v = idx[k];
                if (v == a || v == b || v == c) continue;
                if (point_in_triangle(p[v], p[a], p[b], p[c])) {
                    ear = 0;
                    break;
                }
            }
            if (!ear) continue;
            tri[t][0] = a;
            tri[t][1] = b;
            tri[t][2] = c;
            t++;
            for (int k = i; k < m - 1; k++) idx[k] = idx[k + 1];
            m--;
            found = 1;
            break;
        }
        if (!found) break;
    }
    if (m == 3) {
        tri[t][0] = idx[0];
        tri[t][1] = idx[1];
        tri[t][2] = idx[2];
        t++;
    }
    return t;
}

static int segments_intersect(V2 a, V2 b, V2 c, V2 d) {
    double d1 = cross3(c, d, a), d2 = cross3(c, d, b), d3 = cross3(a, b, c), d4 = cross3(a, b, d);
    if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0))) return 1;
    if (on_segment(c, d, a) || on_segment(c, d, b) || on_segment(a, b, c) || on_segment(a, b, d)) return 1;
    return 0;
}

static void report(const char *name, const V2 *p, int n) {
    double a = signed_area(p, n);
    V2 c = centroid(p, n);
    printf("%s (%d vertices)\n", name, n);
    printf("  signed area %.2f (%s), perimeter %.4f, centroid (%.4f, %.4f), %s\n", a, a > 0 ? "CCW" : "CW",
           perimeter(p, n), c.x, c.y, is_convex(p, n) ? "convex" : "concave");
    long b = boundary_points(p, n);
    double interior = fabs(a) - b / 2.0 + 1;
    printf("  lattice: boundary %ld, interior by Pick %.0f, by counting %ld\n", b, interior, interior_brute(p, n));
}

int main(void) {
    printf("Polygon toolkit [%s]\n", NEPTUN);
    V2 square[] = {{0, 0}, {6, 0}, {6, 6}, {0, 6}};
    V2 arrow[] = {{0, 2}, {6, 2}, {6, 0}, {10, 4}, {6, 8}, {6, 6}, {0, 6}};
    V2 comb[] = {{0, 0}, {10, 0}, {10, 8}, {8, 8}, {8, 3}, {6, 3}, {6, 8}, {4, 8}, {4, 3}, {2, 3}, {2, 8}, {0, 8}};
    V2 cw_tri[] = {{0, 0}, {0, 9}, {12, 0}};
    report("square", square, 4);
    report("arrow", arrow, 7);
    report("comb", comb, 12);
    report("clockwise triangle", cw_tri, 3);

    V2 queries[] = {{3, 4}, {8, 4}, {5, 5}, {3, 3}, {6, 1}, {10, 4}, {1, 7}, {-1, 4}};
    printf("point queries against the comb (ray / winding):\n");
    const char *ray_name[] = {"outside", "inside", "boundary"};
    for (int i = 0; i < 8; i++) {
        int r = ray_casting(comb, 12, queries[i]);
        int w = winding_number(comb, 12, queries[i]);
        printf("  (%g,%g): %-8s winding %d\n", queries[i].x, queries[i].y, ray_name[r], w);
    }

    V2 window[] = {{2, 1}, {9, 1}, {9, 5}, {2, 5}};
    V2 clipped[MAXV];
    int nc = clip_polygon(comb, 12, window, 4, clipped);
    printf("comb clipped to [2,9]x[1,5]: %d vertices, area %.2f\n  ", nc, signed_area(clipped, nc));
    for (int i = 0; i < nc; i++) printf("(%g,%g) ", clipped[i].x, clipped[i].y);
    printf("\n");
    nc = clip_polygon(arrow, 7, window, 4, clipped);
    printf("arrow clipped to the same window: %d vertices, area %.2f\n", nc, signed_area(clipped, nc));

    int tri[MAXV][3];
    int nt = triangulate(comb, 12, tri);
    double total = 0;
    printf("comb triangulated into %d triangles:", nt);
    for (int i = 0; i < nt; i++) {
        V2 t3[3] = {comb[tri[i][0]], comb[tri[i][1]], comb[tri[i][2]]};
        total += signed_area(t3, 3);
        printf(" [%d %d %d]", tri[i][0], tri[i][1], tri[i][2]);
    }
    printf("\n  sum of triangle areas %.2f vs polygon %.2f\n", total, signed_area(comb, 12));
    nt = triangulate(arrow, 7, tri);
    printf("arrow triangulated into %d triangles (n-2 = %d)\n", nt, 7 - 2);

    V2 seg[][4] = {
        {{0, 0}, {4, 4}, {0, 4}, {4, 0}},
        {{0, 0}, {2, 2}, {3, 3}, {5, 5}},
        {{0, 0}, {3, 3}, {2, 2}, {5, 5}},
        {{0, 0}, {4, 0}, {2, 0}, {2, 3}},
        {{0, 0}, {1, 1}, {1, 0}, {2, -1}},
    };
    for (int i = 0; i < 5; i++)
        printf("segments %d: %s\n", i + 1, segments_intersect(seg[i][0], seg[i][1], seg[i][2], seg[i][3]) ?
               "intersect" : "disjoint");
    printf("done [%s]\n", NEPTUN);
    return 0;
}
