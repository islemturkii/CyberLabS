/* prog_095 - Maximum flow and its applications (WYEM7U)
 * Edmonds-Karp (BFS augmenting paths) on an adjacency-list residual graph
 * with paired reverse edges, Dinic's algorithm (level graph + blocking
 * flow) for comparison, extraction of a minimum s-t cut and verification
 * that its capacity equals the flow (max-flow min-cut), maximum bipartite
 * matching of students to lab machines, edge-disjoint paths, and a
 * project-selection problem solved as a min cut. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXN 64
#define MAXE 1024
#define INF 1000000000

typedef struct {
    int to, cap, flow, next;
} Edge;

typedef struct {
    int n;
    int head[MAXN];
    Edge e[MAXE];
    int ne;
} Net;

static void net_init(Net *g, int n) {
    g->n = n;
    g->ne = 0;
    for (int i = 0; i < n; i++) g->head[i] = -1;
}

/* edge i and its reverse i^1 are stored next to each other */
static int add_edge(Net *g, int u, int v, int cap) {
    g->e[g->ne] = (Edge){v, cap, 0, g->head[u]};
    g->head[u] = g->ne++;
    g->e[g->ne] = (Edge){u, 0, 0, g->head[v]};
    g->head[v] = g->ne++;
    return g->ne - 2;
}

static void reset_flow(Net *g) {
    for (int i = 0; i < g->ne; i++) g->e[i].flow = 0;
}

static int residual(const Edge *e) { return e->cap - e->flow; }

static int edmonds_karp(Net *g, int s, int t, int *augmentations) {
    int total = 0;
    *augmentations = 0;
    for (;;) {
        int via[MAXN], queue[MAXN], head = 0, tail = 0;
        for (int i = 0; i < g->n; i++) via[i] = -1;
        via[s] = -2;
        queue[tail++] = s;
        while (head < tail && via[t] == -1) {
            int u = queue[head++];
            for (int i = g->head[u]; i >= 0; i = g->e[i].next)
                if (via[g->e[i].to] == -1 && residual(&g->e[i]) > 0) {
                    via[g->e[i].to] = i;
                    queue[tail++] = g->e[i].to;
                }
        }
        if (via[t] == -1) return total;
        int push = INF;
        for (int v = t; v != s; v = g->e[via[v] ^ 1].to)
            if (residual(&g->e[via[v]]) < push) push = residual(&g->e[via[v]]);
        for (int v = t; v != s; v = g->e[via[v] ^ 1].to) {
            g->e[via[v]].flow += push;
            g->e[via[v] ^ 1].flow -= push;
        }
        total += push;
        (*augmentations)++;
    }
}

/* ---- Dinic ---- */
static int level[MAXN], iter_edge[MAXN];

static int dinic_bfs(Net *g, int s, int t) {
    int queue[MAXN], head = 0, tail = 0;
    for (int i = 0; i < g->n; i++) level[i] = -1;
    level[s] = 0;
    queue[tail++] = s;
    while (head < tail) {
        int u = queue[head++];
        for (int i = g->head[u]; i >= 0; i = g->e[i].next)
            if (level[g->e[i].to] < 0 && residual(&g->e[i]) > 0) {
                level[g->e[i].to] = level[u] + 1;
                queue[tail++] = g->e[i].to;
            }
    }
    return level[t] >= 0;
}

static int dinic_dfs(Net *g, int u, int t, int limit) {
    if (u == t) return limit;
    for (int *i = &iter_edge[u]; *i >= 0; *i = g->e[*i].next) {
        Edge *e = &g->e[*i];
        if (level[e->to] == level[u] + 1 && residual(e) > 0) {
            int got = dinic_dfs(g, e->to, t, limit < residual(e) ? limit : residual(e));
            if (got > 0) {
                e->flow += got;
                g->e[*i ^ 1].flow -= got;
                return got;
            }
        }
    }
    return 0;
}

static int dinic(Net *g, int s, int t, int *phases) {
    int total = 0;
    *phases = 0;
    while (dinic_bfs(g, s, t)) {
        (*phases)++;
        for (int i = 0; i < g->n; i++) iter_edge[i] = g->head[i];
        int f;
        while ((f = dinic_dfs(g, s, t, INF)) > 0) total += f;
    }
    return total;
}

/* vertices reachable from s in the residual graph form the source side of a minimum cut */
static int min_cut(Net *g, int s, int *side) {
    int queue[MAXN], head = 0, tail = 0;
    for (int i = 0; i < g->n; i++) side[i] = 0;
    side[s] = 1;
    queue[tail++] = s;
    while (head < tail) {
        int u = queue[head++];
        for (int i = g->head[u]; i >= 0; i = g->e[i].next)
            if (!side[g->e[i].to] && residual(&g->e[i]) > 0) {
                side[g->e[i].to] = 1;
                queue[tail++] = g->e[i].to;
            }
    }
    int cap = 0;
    for (int u = 0; u < g->n; u++)
        for (int i = g->head[u]; i >= 0; i = g->e[i].next)
            if ((i & 1) == 0 && side[u] && !side[g->e[i].to]) cap += g->e[i].cap;
    return cap;
}

static int conservation_ok(const Net *g, int s, int t) {
    for (int v = 0; v < g->n; v++) {
        if (v == s || v == t) continue;
        int net = 0;
        for (int i = g->head[v]; i >= 0; i = g->e[i].next) net += g->e[i].flow;
        if (net != 0) return 0;
    }
    return 1;
}

int main(void) {
    printf("Maximum flow [%s]\n", NEPTUN);
    /* the classic CLRS network: s=0, v1..v4, t=5 */
    Net g;
    net_init(&g, 6);
    add_edge(&g, 0, 1, 16);
    add_edge(&g, 0, 2, 13);
    add_edge(&g, 2, 1, 4);
    add_edge(&g, 1, 3, 12);
    add_edge(&g, 3, 2, 9);
    add_edge(&g, 2, 4, 14);
    add_edge(&g, 4, 3, 7);
    add_edge(&g, 3, 5, 20);
    add_edge(&g, 4, 5, 4);
    int aug, phases, side[MAXN];
    int f1 = edmonds_karp(&g, 0, 5, &aug);
    int cut = min_cut(&g, 0, side);
    printf("CLRS network: Edmonds-Karp flow %d in %d augmentations, conservation %s\n", f1, aug,
           conservation_ok(&g, 0, 5) ? "ok" : "BROKEN");
    printf("  minimum cut capacity %d, source side {", cut);
    for (int v = 0; v < 6; v++)
        if (side[v]) printf(" %d", v);
    printf(" }\n  edge flows:");
    for (int i = 0; i < g.ne; i += 2) printf(" %d->%d:%d/%d", g.e[i ^ 1].to, g.e[i].to, g.e[i].flow, g.e[i].cap);
    printf("\n");
    reset_flow(&g);
    int f2 = dinic(&g, 0, 5, &phases);
    printf("  Dinic flow %d in %d phases\n", f2, phases);

    /* layered random network: compare both algorithms and the cut */
    unsigned seed = 77u;
    net_init(&g, 42);
    for (int layer = 0; layer < 4; layer++)
        for (int a = 0; a < 10; a++)
            for (int b = 0; b < 10; b++) {
                seed = seed * 1103515245u + 12345u;
                if ((seed >> 16) % 100 < 30) add_edge(&g, 1 + layer * 10 + a, 1 + (layer + 1) * 10 + b, 1 + (seed >> 8) % 20);
            }
    for (int a = 0; a < 10; a++) {
        add_edge(&g, 0, 1 + a, 40);
        add_edge(&g, 31 + a, 41, 40);
    }
    f1 = edmonds_karp(&g, 0, 41, &aug);
    cut = min_cut(&g, 0, side);
    reset_flow(&g);
    f2 = dinic(&g, 0, 41, &phases);
    printf("layered network (42 nodes, %d edges): Edmonds-Karp %d (%d augmentations), Dinic %d (%d phases), "
           "min cut %d\n", g.ne / 2, f1, aug, f2, phases, cut);

    /* bipartite matching: 6 students, 5 lab machines with compatibility */
    const char *students[] = {"Anna", "Bence", "Csaba", "Dora", "Eszter", "Feri"};
    const char *machines[] = {"kali-1", "kali-2", "win11", "gpu-box", "mac"};
    int ok[6][5] = {{1, 1, 0, 0, 0}, {1, 0, 1, 0, 0}, {0, 0, 1, 1, 0}, {0, 1, 0, 0, 0}, {0, 0, 0, 1, 1},
                    {0, 1, 0, 0, 0}};
    net_init(&g, 13);
    for (int s = 0; s < 6; s++) add_edge(&g, 0, 1 + s, 1);
    for (int m = 0; m < 5; m++) add_edge(&g, 7 + m, 12, 1);
    for (int s = 0; s < 6; s++)
        for (int m = 0; m < 5; m++)
            if (ok[s][m]) add_edge(&g, 1 + s, 7 + m, 1);
    int matched = edmonds_karp(&g, 0, 12, &aug);
    printf("lab assignment: %d of 6 students get a machine\n", matched);
    for (int s = 0; s < 6; s++) {
        const char *got = "(none)";
        for (int i = g.head[1 + s]; i >= 0; i = g.e[i].next)
            if (g.e[i].to >= 7 && g.e[i].to <= 11 && g.e[i].flow == 1) got = machines[g.e[i].to - 7];
        printf("  %-7s -> %s\n", students[s], got);
    }

    /* edge-disjoint paths = max flow with unit capacities */
    net_init(&g, 8);
    int ed[][2] = {{0, 1}, {0, 2}, {0, 3}, {1, 4}, {2, 4}, {2, 5}, {3, 5}, {4, 7}, {5, 6}, {6, 7}, {5, 7}, {1, 6}};
    for (int i = 0; i < 12; i++) add_edge(&g, ed[i][0], ed[i][1], 1);
    printf("edge-disjoint paths from 0 to 7: %d\n", edmonds_karp(&g, 0, 7, &aug));

    /* project selection: profits p_i > 0 from source, costs to sink, prerequisites infinite */
    const char *proj[] = {"web shop (+18)", "mobile app (+12)", "api (-9)", "database (-7)", "cloud (-10)"};
    int value[] = {18, 12, -9, -7, -10};
    int requires[][2] = {{0, 2}, {0, 3}, {1, 2}, {1, 4}};
    net_init(&g, 7);
    int positive = 0;
    for (int i = 0; i < 5; i++) {
        if (value[i] > 0) {
            add_edge(&g, 0, 1 + i, value[i]);
            positive += value[i];
        } else {
            add_edge(&g, 1 + i, 6, -value[i]);
        }
    }
    for (int r = 0; r < 4; r++) add_edge(&g, 1 + requires[r][0], 1 + requires[r][1], INF);
    int cutv = edmonds_karp(&g, 0, 6, &aug);
    min_cut(&g, 0, side);
    printf("project selection: best profit %d = %d - %d; choose:", positive - cutv, positive, cutv);
    for (int i = 0; i < 5; i++)
        if (side[1 + i]) printf(" [%s]", proj[i]);
    printf("\ndone [%s]\n", NEPTUN);
    return 0;
}
