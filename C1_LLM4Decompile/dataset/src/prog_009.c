/* prog_009 - Graph traversal toolkit on adjacency lists (WYEM7U)
 * Breadth-first and depth-first search, shortest hop counts, connected
 * components, bipartite colouring, articulation points and path recovery. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXN 20

typedef struct AdjNode {
    int to;
    struct AdjNode *next;
} AdjNode;

typedef struct {
    int n;
    AdjNode *adj[MAXN];
    int degree[MAXN];
} Graph;

static void graph_init(Graph *g, int n) {
    g->n = n;
    for (int i = 0; i < n; i++) {
        g->adj[i] = NULL;
        g->degree[i] = 0;
    }
}

static void add_arc(Graph *g, int u, int v) {
    AdjNode *a = (AdjNode *)malloc(sizeof(AdjNode));
    a->to = v;
    a->next = NULL;
    /* append to keep neighbour order deterministic */
    if (!g->adj[u]) {
        g->adj[u] = a;
    } else {
        AdjNode *c = g->adj[u];
        while (c->next) c = c->next;
        c->next = a;
    }
    g->degree[u]++;
}

static void add_edge(Graph *g, int u, int v) {
    add_arc(g, u, v);
    add_arc(g, v, u);
}

static void bfs(Graph *g, int src, int *dist, int *parent) {
    int queue[MAXN], head = 0, tail = 0;
    for (int i = 0; i < g->n; i++) {
        dist[i] = -1;
        parent[i] = -1;
    }
    dist[src] = 0;
    queue[tail++] = src;
    while (head < tail) {
        int u = queue[head++];
        for (AdjNode *a = g->adj[u]; a; a = a->next) {
            if (dist[a->to] < 0) {
                dist[a->to] = dist[u] + 1;
                parent[a->to] = u;
                queue[tail++] = a->to;
            }
        }
    }
}

static void print_path(int *parent, int target) {
    int stack[MAXN], top = 0;
    for (int v = target; v != -1; v = parent[v]) stack[top++] = v;
    for (int i = top - 1; i >= 0; i--) printf(i == top - 1 ? "%d" : " -> %d", stack[i]);
    printf("\n");
}

static void dfs_visit(Graph *g, int u, int *seen, int *order, int *len) {
    seen[u] = 1;
    order[(*len)++] = u;
    for (AdjNode *a = g->adj[u]; a; a = a->next)
        if (!seen[a->to]) dfs_visit(g, a->to, seen, order, len);
}

static void dfs_iterative(Graph *g, int src) {
    int stack[MAXN * MAXN], top = 0, seen[MAXN] = {0};
    stack[top++] = src;
    printf("iterative dfs from %d:", src);
    while (top) {
        int u = stack[--top];
        if (seen[u]) continue;
        seen[u] = 1;
        printf(" %d", u);
        int tmp[MAXN], k = 0;
        for (AdjNode *a = g->adj[u]; a; a = a->next) tmp[k++] = a->to;
        for (int i = k - 1; i >= 0; i--) if (!seen[tmp[i]]) stack[top++] = tmp[i];
    }
    printf("\n");
}

static int count_components(Graph *g) {
    int seen[MAXN] = {0}, comps = 0;
    for (int i = 0; i < g->n; i++) {
        if (seen[i]) continue;
        int order[MAXN], len = 0;
        dfs_visit(g, i, seen, order, &len);
        printf("  component %d:", comps);
        for (int k = 0; k < len; k++) printf(" %d", order[k]);
        printf("\n");
        comps++;
    }
    return comps;
}

static int is_bipartite(Graph *g, int *colour) {
    for (int i = 0; i < g->n; i++) colour[i] = -1;
    int queue[MAXN];
    for (int s = 0; s < g->n; s++) {
        if (colour[s] >= 0) continue;
        int head = 0, tail = 0;
        colour[s] = 0;
        queue[tail++] = s;
        while (head < tail) {
            int u = queue[head++];
            for (AdjNode *a = g->adj[u]; a; a = a->next) {
                if (colour[a->to] < 0) {
                    colour[a->to] = 1 - colour[u];
                    queue[tail++] = a->to;
                } else if (colour[a->to] == colour[u]) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int timer_g;

static void ap_dfs(Graph *g, int u, int parent, int *disc, int *low, int *is_ap) {
    int children = 0;
    disc[u] = low[u] = ++timer_g;
    for (AdjNode *a = g->adj[u]; a; a = a->next) {
        int v = a->to;
        if (!disc[v]) {
            children++;
            ap_dfs(g, v, u, disc, low, is_ap);
            if (low[v] < low[u]) low[u] = low[v];
            if (parent != -1 && low[v] >= disc[u]) is_ap[u] = 1;
        } else if (v != parent && disc[v] < low[u]) {
            low[u] = disc[v];
        }
    }
    if (parent == -1 && children > 1) is_ap[u] = 1;
}

static void articulation_points(Graph *g) {
    int disc[MAXN] = {0}, low[MAXN] = {0}, is_ap[MAXN] = {0};
    timer_g = 0;
    for (int i = 0; i < g->n; i++) if (!disc[i]) ap_dfs(g, i, -1, disc, low, is_ap);
    printf("articulation points:");
    for (int i = 0; i < g->n; i++) if (is_ap[i]) printf(" %d", i);
    printf("\n");
}

static int eccentricity(Graph *g, int v) {
    int dist[MAXN], parent[MAXN], best = 0;
    bfs(g, v, dist, parent);
    for (int i = 0; i < g->n; i++) if (dist[i] > best) best = dist[i];
    return best;
}

static void bridge_dfs(Graph *g, int u, int parent, int *disc, int *low, int *count) {
    disc[u] = low[u] = ++timer_g;
    for (AdjNode *a = g->adj[u]; a; a = a->next) {
        int v = a->to;
        if (!disc[v]) {
            bridge_dfs(g, v, u, disc, low, count);
            if (low[v] < low[u]) low[u] = low[v];
            if (low[v] > disc[u]) {
                printf(" %d-%d", u, v);
                (*count)++;
            }
        } else if (v != parent && disc[v] < low[u]) {
            low[u] = disc[v];
        }
    }
}

static int bridges(Graph *g) {
    int disc[MAXN] = {0}, low[MAXN] = {0}, count = 0;
    timer_g = 0;
    printf("bridges:");
    for (int i = 0; i < g->n; i++) if (!disc[i]) bridge_dfs(g, i, -1, disc, low, &count);
    printf("  (%d)\n", count);
    return count;
}

static int verify_colouring(Graph *g, const int *colour) {
    for (int u = 0; u < g->n; u++)
        for (AdjNode *a = g->adj[u]; a; a = a->next)
            if (colour[u] == colour[a->to]) return 0;
    return 1;
}

static void graph_free(Graph *g) {
    for (int i = 0; i < g->n; i++) {
        AdjNode *a = g->adj[i];
        while (a) {
            AdjNode *nx = a->next;
            free(a);
            a = nx;
        }
    }
}

int main(void) {
    printf("Graph traversal toolkit [%s]\n", NEPTUN);
    Graph g;
    graph_init(&g, 12);
    int e[][2] = {{0,1},{0,2},{1,3},{2,3},{3,4},{4,5},{5,6},{4,6},{6,7},{8,9},{9,10},{10,8},{7,11}};
    for (int i = 0; i < 13; i++) add_edge(&g, e[i][0], e[i][1]);

    int dist[MAXN], parent[MAXN];
    bfs(&g, 0, dist, parent);
    printf("bfs hop distances from 0:");
    for (int i = 0; i < g.n; i++) printf(" %d", dist[i]);
    printf("\nshortest path 0 -> 11: ");
    print_path(parent, 11);

    int seen[MAXN] = {0}, order[MAXN], len = 0;
    dfs_visit(&g, 0, seen, order, &len);
    printf("recursive dfs from 0:");
    for (int i = 0; i < len; i++) printf(" %d", order[i]);
    printf("\n");
    dfs_iterative(&g, 0);

    printf("components=%d\n", count_components(&g));
    int colour[MAXN];
    printf("bipartite=%d\n", is_bipartite(&g, colour));
    articulation_points(&g);

    printf("degrees:");
    for (int i = 0; i < g.n; i++) printf(" %d", g.degree[i]);
    printf("\neccentricity:");
    for (int i = 0; i < 8; i++) printf(" %d", eccentricity(&g, i));
    printf("\n");

    Graph grid;
    graph_init(&grid, 9);
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) {
            int id = r * 3 + c;
            if (c < 2) add_edge(&grid, id, id + 1);
            if (r < 2) add_edge(&grid, id, id + 3);
        }
    printf("3x3 grid bipartite=%d, colours:", is_bipartite(&grid, colour));
    for (int i = 0; i < 9; i++) printf(" %d", colour[i]);
    printf("\n");
    articulation_points(&grid);
    printf("grid colouring valid=%d\n", verify_colouring(&grid, colour));
    bridges(&g);
    bridges(&grid);

    graph_free(&g);
    graph_free(&grid);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
