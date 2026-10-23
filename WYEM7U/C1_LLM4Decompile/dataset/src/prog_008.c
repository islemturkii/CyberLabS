/* prog_008 - Union-find and minimum spanning trees (WYEM7U)
 * Disjoint-set forest with path compression and union by rank, used for
 * Kruskal's MST, connected components, cycle detection and clustering.
 * Prim's algorithm on an adjacency matrix cross-checks the MST weight. */
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXV 16
#define MAXE 64

typedef struct {
    int parent[MAXV];
    int rank[MAXV];
    int size[MAXV];
    int sets;
} DSU;

typedef struct {
    int u;
    int v;
    int w;
} Edge;

static void dsu_init(DSU *d, int n) {
    for (int i = 0; i < n; i++) {
        d->parent[i] = i;
        d->rank[i] = 0;
        d->size[i] = 1;
    }
    d->sets = n;
}

static int dsu_find(DSU *d, int x) {
    int root = x;
    while (d->parent[root] != root) root = d->parent[root];
    while (d->parent[x] != root) {
        int next = d->parent[x];
        d->parent[x] = root;
        x = next;
    }
    return root;
}

static int dsu_union(DSU *d, int a, int b) {
    int ra = dsu_find(d, a);
    int rb = dsu_find(d, b);
    if (ra == rb) return 0;
    if (d->rank[ra] < d->rank[rb]) {
        int t = ra;
        ra = rb;
        rb = t;
    }
    d->parent[rb] = ra;
    d->size[ra] += d->size[rb];
    if (d->rank[ra] == d->rank[rb]) d->rank[ra]++;
    d->sets--;
    return 1;
}

static int edge_cmp(const void *a, const void *b) {
    const Edge *x = (const Edge *)a;
    const Edge *y = (const Edge *)b;
    if (x->w != y->w) return x->w - y->w;
    if (x->u != y->u) return x->u - y->u;
    return x->v - y->v;
}

static int kruskal(int n, Edge *edges, int m, Edge *chosen, int *count) {
    Edge sorted[MAXE];
    for (int i = 0; i < m; i++) sorted[i] = edges[i];
    qsort(sorted, (size_t)m, sizeof(Edge), edge_cmp);
    DSU d;
    dsu_init(&d, n);
    int total = 0;
    *count = 0;
    for (int i = 0; i < m && *count < n - 1; i++) {
        if (dsu_union(&d, sorted[i].u, sorted[i].v)) {
            chosen[(*count)++] = sorted[i];
            total += sorted[i].w;
        }
    }
    return total;
}

static int prim(int n, Edge *edges, int m) {
    int adj[MAXV][MAXV];
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) adj[i][j] = 0;
    for (int i = 0; i < m; i++) {
        int u = edges[i].u, v = edges[i].v, w = edges[i].w;
        if (adj[u][v] == 0 || w < adj[u][v]) {
            adj[u][v] = w;
            adj[v][u] = w;
        }
    }
    int in_tree[MAXV] = {0};
    int key[MAXV];
    for (int i = 0; i < n; i++) key[i] = INT_MAX;
    key[0] = 0;
    int total = 0;
    for (int step = 0; step < n; step++) {
        int best = -1;
        for (int i = 0; i < n; i++)
            if (!in_tree[i] && (best < 0 || key[i] < key[best])) best = i;
        if (best < 0 || key[best] == INT_MAX) return -1;
        in_tree[best] = 1;
        total += key[best];
        for (int j = 0; j < n; j++)
            if (adj[best][j] && !in_tree[j] && adj[best][j] < key[j]) key[j] = adj[best][j];
    }
    return total;
}

static int has_cycle(int n, Edge *edges, int m, int *first_u, int *first_v) {
    DSU d;
    dsu_init(&d, n);
    for (int i = 0; i < m; i++) {
        if (!dsu_union(&d, edges[i].u, edges[i].v)) {
            *first_u = edges[i].u;
            *first_v = edges[i].v;
            return 1;
        }
    }
    return 0;
}

static void components(int n, Edge *edges, int m) {
    DSU d;
    dsu_init(&d, n);
    for (int i = 0; i < m; i++) dsu_union(&d, edges[i].u, edges[i].v);
    printf("components=%d:", d.sets);
    int printed[MAXV] = {0};
    for (int i = 0; i < n; i++) {
        int r = dsu_find(&d, i);
        if (printed[r]) continue;
        printed[r] = 1;
        printf(" {");
        int first = 1;
        for (int j = 0; j < n; j++) {
            if (dsu_find(&d, j) == r) {
                printf(first ? "%d" : ",%d", j);
                first = 0;
            }
        }
        printf("}");
    }
    printf("\n");
}

/* single-linkage clustering: stop Kruskal when k clusters remain */
static int cluster(int n, Edge *edges, int m, int k) {
    Edge sorted[MAXE];
    for (int i = 0; i < m; i++) sorted[i] = edges[i];
    qsort(sorted, (size_t)m, sizeof(Edge), edge_cmp);
    DSU d;
    dsu_init(&d, n);
    int i = 0;
    while (d.sets > k && i < m) {
        dsu_union(&d, sorted[i].u, sorted[i].v);
        i++;
    }
    for (; i < m; i++)
        if (dsu_find(&d, sorted[i].u) != dsu_find(&d, sorted[i].v)) return sorted[i].w;
    return -1;
}

static int largest_set(int n, Edge *edges, int m, int limit_w) {
    DSU d;
    dsu_init(&d, n);
    for (int i = 0; i < m; i++)
        if (edges[i].w <= limit_w) dsu_union(&d, edges[i].u, edges[i].v);
    int best = 0;
    for (int i = 0; i < n; i++)
        if (dsu_find(&d, i) == i && d.size[i] > best) best = d.size[i];
    return best;
}

static int edge_cmp_desc(const void *a, const void *b) {
    return edge_cmp(b, a);
}

/* maximum spanning tree: Kruskal with edges in descending order */
static int max_spanning(int n, Edge *edges, int m) {
    Edge sorted[MAXE];
    for (int i = 0; i < m; i++) sorted[i] = edges[i];
    qsort(sorted, (size_t)m, sizeof(Edge), edge_cmp_desc);
    DSU d;
    dsu_init(&d, n);
    int total = 0, used = 0;
    for (int i = 0; i < m && used < n - 1; i++) {
        if (dsu_union(&d, sorted[i].u, sorted[i].v)) {
            total += sorted[i].w;
            used++;
        }
    }
    return used == n - 1 ? total : -1;
}

/* edges whose removal leaves the MST weight unchanged are redundant */
static int count_redundant(int n, Edge *edges, int m, int base) {
    int redundant = 0;
    Edge rest[MAXE], tmp[MAXV];
    for (int skip = 0; skip < m; skip++) {
        int k = 0, c;
        for (int i = 0; i < m; i++) if (i != skip) rest[k++] = edges[i];
        int w = kruskal(n, rest, k, tmp, &c);
        if (c == n - 1 && w == base) redundant++;
    }
    return redundant;
}

static void print_edges(const char *label, Edge *e, int m) {
    printf("%s:", label);
    for (int i = 0; i < m; i++) printf(" (%d-%d:%d)", e[i].u, e[i].v, e[i].w);
    printf("\n");
}

int main(void) {
    printf("Union-find and spanning trees [%s]\n", NEPTUN);
    Edge edges[] = {
        {0, 1, 7}, {0, 3, 5}, {1, 2, 8}, {1, 3, 9}, {1, 4, 7}, {2, 4, 5},
        {3, 4, 15}, {3, 5, 6}, {4, 5, 8}, {4, 6, 9}, {5, 6, 11}, {7, 8, 3},
        {8, 9, 4}, {7, 9, 6}, {6, 7, 14}, {2, 9, 12}
    };
    int m = (int)(sizeof(edges) / sizeof(edges[0]));
    int n = 10;

    Edge mst[MAXV];
    int cnt;
    int kw = kruskal(n, edges, m, mst, &cnt);
    print_edges("kruskal MST", mst, cnt);
    printf("kruskal weight=%d edges=%d\n", kw, cnt);
    printf("prim weight=%d (cross-check %s)\n", prim(n, edges, m),
           prim(n, edges, m) == kw ? "OK" : "MISMATCH");

    printf("maximum spanning tree weight=%d\n", max_spanning(n, edges, m));
    printf("edges removable without changing MST weight: %d of %d\n",
           count_redundant(n, edges, m, kw), m);

    int cu, cv;
    if (has_cycle(n, edges, m, &cu, &cv)) printf("first cycle closed by edge %d-%d\n", cu, cv);
    printf("MST itself has cycle: %d\n", has_cycle(n, mst, cnt, &cu, &cv));

    Edge sparse[] = {{0, 1, 1}, {2, 3, 1}, {3, 4, 1}, {6, 7, 1}, {8, 9, 1}};
    components(n, sparse, 5);
    components(n, edges, m);

    for (int k = 2; k <= 4; k++)
        printf("spacing of %d-clustering = %d\n", k, cluster(n, edges, m, k));
    for (int lim = 4; lim <= 9; lim += 1)
        printf("largest group using edges <= %d: %d\n", lim, largest_set(n, edges, m, lim));

    DSU d;
    dsu_init(&d, 8);
    int ops[][2] = {{0, 1}, {2, 3}, {1, 3}, {4, 5}, {5, 6}, {0, 2}, {6, 7}};
    for (int i = 0; i < 7; i++) {
        int merged = dsu_union(&d, ops[i][0], ops[i][1]);
        printf("union(%d,%d) merged=%d sets=%d\n", ops[i][0], ops[i][1], merged, d.sets);
    }
    printf("same(0,3)=%d same(3,4)=%d\n",
           dsu_find(&d, 0) == dsu_find(&d, 3), dsu_find(&d, 3) == dsu_find(&d, 4));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
