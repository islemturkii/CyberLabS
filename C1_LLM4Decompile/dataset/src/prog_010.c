/* prog_010 - Dijkstra route planner on a weighted city network (WYEM7U)
 * Uses an indexed binary min-heap for Dijkstra, reconstructs routes,
 * compares with Bellman-Ford, and computes all-sources route statistics. */
#include <stdio.h>
#include <string.h>
#include <limits.h>

static const char NEPTUN[] = "WYEM7U";

#define NV 10
#define INF INT_MAX

static const char *CITY[NV] = {
    "Arad", "Buda", "Csepel", "Debrecen", "Eger",
    "Fonyod", "Gyor", "Hatvan", "Igal", "Jaszbereny"
};

typedef struct {
    int to;
    int w;
} Arc;

typedef struct {
    Arc arcs[NV][NV];
    int deg[NV];
} Network;

typedef struct {
    int heap[NV];
    int pos[NV];
    int key[NV];
    int size;
} IndexedHeap;

static void net_add(Network *g, int u, int v, int w) {
    g->arcs[u][g->deg[u]].to = v;
    g->arcs[u][g->deg[u]].w = w;
    g->deg[u]++;
    g->arcs[v][g->deg[v]].to = u;
    g->arcs[v][g->deg[v]].w = w;
    g->deg[v]++;
}

static void ih_swap(IndexedHeap *h, int i, int j) {
    int a = h->heap[i], b = h->heap[j];
    h->heap[i] = b;
    h->heap[j] = a;
    h->pos[b] = i;
    h->pos[a] = j;
}

static void ih_up(IndexedHeap *h, int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->key[h->heap[p]] <= h->key[h->heap[i]]) break;
        ih_swap(h, i, p);
        i = p;
    }
}

static void ih_down(IndexedHeap *h, int i) {
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < h->size && h->key[h->heap[l]] < h->key[h->heap[m]]) m = l;
        if (r < h->size && h->key[h->heap[r]] < h->key[h->heap[m]]) m = r;
        if (m == i) break;
        ih_swap(h, i, m);
        i = m;
    }
}

static void ih_init(IndexedHeap *h, int n) {
    h->size = n;
    for (int i = 0; i < n; i++) {
        h->heap[i] = i;
        h->pos[i] = i;
        h->key[i] = INF;
    }
}

static int ih_pop(IndexedHeap *h) {
    int top = h->heap[0];
    ih_swap(h, 0, h->size - 1);
    h->size--;
    h->pos[top] = -1;
    ih_down(h, 0);
    return top;
}

static void ih_decrease(IndexedHeap *h, int v, int k) {
    h->key[v] = k;
    ih_up(h, h->pos[v]);
}

static int dijkstra(Network *g, int src, int *dist, int *prev) {
    IndexedHeap h;
    ih_init(&h, NV);
    for (int i = 0; i < NV; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }
    dist[src] = 0;
    ih_decrease(&h, src, 0);
    int relaxations = 0;
    while (h.size > 0) {
        int u = ih_pop(&h);
        if (dist[u] == INF) break;
        for (int k = 0; k < g->deg[u]; k++) {
            int v = g->arcs[u][k].to;
            int nd = dist[u] + g->arcs[u][k].w;
            if (h.pos[v] >= 0 && nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                ih_decrease(&h, v, nd);
                relaxations++;
            }
        }
    }
    return relaxations;
}

static void bellman_ford(Network *g, int src, int *dist) {
    for (int i = 0; i < NV; i++) dist[i] = INF;
    dist[src] = 0;
    for (int round = 0; round < NV - 1; round++) {
        int changed = 0;
        for (int u = 0; u < NV; u++) {
            if (dist[u] == INF) continue;
            for (int k = 0; k < g->deg[u]; k++) {
                int v = g->arcs[u][k].to;
                if (dist[u] + g->arcs[u][k].w < dist[v]) {
                    dist[v] = dist[u] + g->arcs[u][k].w;
                    changed = 1;
                }
            }
        }
        if (!changed) break;
    }
}

static int route(int *prev, int target, int *out) {
    int tmp[NV], n = 0;
    for (int v = target; v != -1; v = prev[v]) tmp[n++] = v;
    for (int i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
    return n;
}

static void print_route(int *prev, int *dist, int src, int target) {
    int path[NV];
    int n = route(prev, target, path);
    printf("%-10s -> %-10s %4d km :", CITY[src], CITY[target], dist[target]);
    for (int i = 0; i < n; i++) printf(i ? " > %s" : " %s", CITY[path[i]]);
    printf("\n");
}

static int hub_city(Network *g) {
    int best = -1, best_sum = INF;
    int dist[NV], prev[NV];
    for (int s = 0; s < NV; s++) {
        dijkstra(g, s, dist, prev);
        int sum = 0;
        for (int i = 0; i < NV; i++) sum += dist[i];
        if (sum < best_sum) {
            best_sum = sum;
            best = s;
        }
    }
    return best;
}

static int diameter(Network *g, int *a, int *b) {
    int best = 0;
    int dist[NV], prev[NV];
    for (int s = 0; s < NV; s++) {
        dijkstra(g, s, dist, prev);
        for (int t = 0; t < NV; t++)
            if (dist[t] != INF && dist[t] > best) {
                best = dist[t];
                *a = s;
                *b = t;
            }
    }
    return best;
}

static int count_shortest_paths(Network *g, int src, int dst) {
    int dist[NV], prev[NV], ways[NV] = {0}, order[NV];
    dijkstra(g, src, dist, prev);
    for (int i = 0; i < NV; i++) order[i] = i;
    for (int i = 1; i < NV; i++) {
        int k = order[i], j = i - 1;
        while (j >= 0 && dist[order[j]] > dist[k]) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = k;
    }
    ways[src] = 1;
    for (int idx = 0; idx < NV; idx++) {
        int u = order[idx];
        for (int k = 0; k < g->deg[u]; k++) {
            int v = g->arcs[u][k].to;
            if (dist[u] != INF && dist[u] + g->arcs[u][k].w == dist[v]) ways[v] += ways[u];
        }
    }
    return ways[dst];
}

static int total_road_length(Network *g) {
    int sum = 0;
    for (int u = 0; u < NV; u++)
        for (int k = 0; k < g->deg[u]; k++) sum += g->arcs[u][k].w;
    return sum / 2;
}

int main(void) {
    printf("Dijkstra route planner [%s]\n", NEPTUN);
    Network g;
    memset(&g, 0, sizeof(g));
    int roads[][3] = {
        {0, 1, 85}, {0, 2, 217}, {0, 4, 173}, {1, 5, 80}, {2, 6, 186},
        {2, 7, 103}, {3, 7, 183}, {4, 9, 502}, {5, 8, 250}, {7, 9, 167},
        {8, 9, 84}, {1, 2, 120}, {6, 3, 90}, {4, 7, 100}, {5, 6, 140}
    };
    int nr = (int)(sizeof(roads) / sizeof(roads[0]));
    for (int i = 0; i < nr; i++) net_add(&g, roads[i][0], roads[i][1], roads[i][2]);

    int dist[NV], prev[NV], bf[NV];
    int rel = dijkstra(&g, 0, dist, prev);
    printf("relaxations from %s: %d\n", CITY[0], rel);
    for (int t = 1; t < NV; t++) print_route(prev, dist, 0, t);

    bellman_ford(&g, 0, bf);
    int agree = 1;
    for (int i = 0; i < NV; i++) if (bf[i] != dist[i]) agree = 0;
    printf("bellman-ford agrees with dijkstra: %s\n", agree ? "yes" : "no");

    dijkstra(&g, 3, dist, prev);
    print_route(prev, dist, 3, 5);
    print_route(prev, dist, 3, 0);

    int h = hub_city(&g);
    printf("best hub (min total distance): %s\n", CITY[h]);
    int a = 0, b = 0;
    int dmt = diameter(&g, &a, &b);
    printf("network diameter %d km between %s and %s\n", dmt, CITY[a], CITY[b]);
    printf("number of shortest routes %s->%s: %d\n", CITY[0], CITY[9], count_shortest_paths(&g, 0, 9));
    printf("number of shortest routes %s->%s: %d\n", CITY[1], CITY[3], count_shortest_paths(&g, 1, 3));

    printf("degrees:");
    for (int i = 0; i < NV; i++) printf(" %s=%d", CITY[i], g.deg[i]);
    printf("\ntotal road length: %d km\n", total_road_length(&g));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
