/* prog_094 - Graph colouring and bipartiteness (WYEM7U)
 * Bipartite testing by BFS 2-colouring that returns an odd cycle as a
 * certificate when it fails; greedy colouring in natural, largest-first
 * (Welsh-Powell) and smallest-last orders; DSatur; exact chromatic number
 * by backtracking with pruning; and a timetable application where exams
 * sharing a student must get different slots. Graphs include cycles,
 * the Petersen graph, a crown graph that defeats naive greedy, a wheel,
 * and the queen's graph on a 5x5 board. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXV 32

typedef struct {
    int n;
    unsigned char adj[MAXV][MAXV];
    int deg[MAXV];
} Graph;

static void g_init(Graph *g, int n) {
    memset(g, 0, sizeof(*g));
    g->n = n;
}

static void g_edge(Graph *g, int u, int v) {
    if (u == v || g->adj[u][v]) return;
    g->adj[u][v] = g->adj[v][u] = 1;
    g->deg[u]++;
    g->deg[v]++;
}

static int edges(const Graph *g) {
    int e = 0;
    for (int v = 0; v < g->n; v++) e += g->deg[v];
    return e / 2;
}

/* returns 1 if bipartite; otherwise writes an odd cycle into cyc */
static int bipartite(const Graph *g, int *side, int *cyc, int *clen) {
    int parent[MAXV], depth[MAXV], queue[MAXV];
    for (int v = 0; v < g->n; v++) side[v] = -1;
    for (int s = 0; s < g->n; s++) {
        if (side[s] >= 0) continue;
        int head = 0, tail = 0;
        side[s] = 0;
        parent[s] = -1;
        depth[s] = 0;
        queue[tail++] = s;
        while (head < tail) {
            int u = queue[head++];
            for (int v = 0; v < g->n; v++) {
                if (!g->adj[u][v]) continue;
                if (side[v] < 0) {
                    side[v] = 1 - side[u];
                    parent[v] = u;
                    depth[v] = depth[u] + 1;
                    queue[tail++] = v;
                } else if (side[v] == side[u]) {
                    /* climb from u and v to their lowest common ancestor */
                    int a = u, b = v, left[MAXV], right[MAXV], nl = 0, nr = 0;
                    while (depth[a] > depth[b]) {
                        left[nl++] = a;
                        a = parent[a];
                    }
                    while (depth[b] > depth[a]) {
                        right[nr++] = b;
                        b = parent[b];
                    }
                    while (a != b) {
                        left[nl++] = a;
                        a = parent[a];
                        right[nr++] = b;
                        b = parent[b];
                    }
                    int k = 0;
                    for (int i = 0; i < nl; i++) cyc[k++] = left[i];
                    cyc[k++] = a;
                    for (int i = nr - 1; i >= 0; i--) cyc[k++] = right[i];
                    *clen = k;
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int greedy(const Graph *g, const int *order, int *color) {
    int used = 0;
    for (int v = 0; v < g->n; v++) color[v] = -1;
    for (int i = 0; i < g->n; i++) {
        int v = order[i];
        unsigned char taken[MAXV] = {0};
        for (int u = 0; u < g->n; u++)
            if (g->adj[v][u] && color[u] >= 0) taken[color[u]] = 1;
        int c = 0;
        while (taken[c]) c++;
        color[v] = c;
        if (c + 1 > used) used = c + 1;
    }
    return used;
}

static void order_natural(const Graph *g, int *order) {
    for (int v = 0; v < g->n; v++) order[v] = v;
}

static void order_largest_first(const Graph *g, int *order) {
    order_natural(g, order);
    for (int i = 1; i < g->n; i++)
        for (int j = i; j > 0 && g->deg[order[j]] > g->deg[order[j - 1]]; j--) {
            int t = order[j];
            order[j] = order[j - 1];
            order[j - 1] = t;
        }
}

/* repeatedly remove a minimum-degree vertex; colour in reverse removal order */
static void order_smallest_last(const Graph *g, int *order) {
    int deg[MAXV], removed[MAXV] = {0};
    memcpy(deg, g->deg, sizeof(deg));
    for (int k = g->n - 1; k >= 0; k--) {
        int best = -1;
        for (int v = 0; v < g->n; v++)
            if (!removed[v] && (best < 0 || deg[v] < deg[best])) best = v;
        order[k] = best;
        removed[best] = 1;
        for (int u = 0; u < g->n; u++)
            if (g->adj[best][u]) deg[u]--;
    }
}

static int dsatur(const Graph *g, int *color) {
    int used = 0;
    for (int v = 0; v < g->n; v++) color[v] = -1;
    for (int step = 0; step < g->n; step++) {
        int best = -1, best_sat = -1;
        for (int v = 0; v < g->n; v++) {
            if (color[v] >= 0) continue;
            unsigned char seen[MAXV] = {0};
            int sat = 0;
            for (int u = 0; u < g->n; u++)
                if (g->adj[v][u] && color[u] >= 0 && !seen[color[u]]) {
                    seen[color[u]] = 1;
                    sat++;
                }
            if (sat > best_sat || (sat == best_sat && g->deg[v] > g->deg[best])) {
                best = v;
                best_sat = sat;
            }
        }
        unsigned char taken[MAXV] = {0};
        for (int u = 0; u < g->n; u++)
            if (g->adj[best][u] && color[u] >= 0) taken[color[u]] = 1;
        int c = 0;
        while (taken[c]) c++;
        color[best] = c;
        if (c + 1 > used) used = c + 1;
    }
    return used;
}

static long bt_nodes;

static int try_color(const Graph *g, int v, int k, int *color) {
    bt_nodes++;
    if (v == g->n) return 1;
    for (int c = 0; c < k; c++) {
        int ok = 1;
        for (int u = 0; u < v && ok; u++)
            if (g->adj[v][u] && color[u] == c) ok = 0;
        if (!ok) continue;
        color[v] = c;
        if (try_color(g, v + 1, k, color)) return 1;
        if (c >= v) break;          /* symmetry: vertex v never needs a colour above v */
    }
    return 0;
}

static int chromatic_number(const Graph *g, int upper, int *color) {
    bt_nodes = 0;
    for (int k = 1; k <= upper; k++)
        if (try_color(g, 0, k, color)) return k;
    return upper;
}

static int valid(const Graph *g, const int *color) {
    for (int u = 0; u < g->n; u++)
        for (int v = u + 1; v < g->n; v++)
            if (g->adj[u][v] && color[u] == color[v]) return 0;
    return 1;
}

static void analyse(const char *name, const Graph *g) {
    int side[MAXV], cyc[MAXV], clen = 0, color[MAXV], order[MAXV];
    printf("%s: %d vertices, %d edges\n", name, g->n, edges(g));
    if (bipartite(g, side, cyc, &clen)) printf("  bipartite\n");
    else {
        printf("  not bipartite, odd cycle of length %d:", clen);
        for (int i = 0; i < clen; i++) printf(" %d", cyc[i]);
        printf("\n");
    }
    order_natural(g, order);
    int a = greedy(g, order, color);
    order_largest_first(g, order);
    int b = greedy(g, order, color);
    order_smallest_last(g, order);
    int c = greedy(g, order, color);
    int d = dsatur(g, color);
    int best = a < b ? a : b;
    if (c < best) best = c;
    if (d < best) best = d;
    int chi = chromatic_number(g, best, color);
    printf("  colours: greedy %d, largest-first %d, smallest-last %d, DSatur %d; chromatic number %d (%ld search "
           "nodes, %s)\n", a, b, c, d, chi, bt_nodes, valid(g, color) ? "valid" : "INVALID");
}

int main(void) {
    printf("Graph colouring [%s]\n", NEPTUN);
    Graph g;
    for (int n = 6; n <= 7; n++) {
        g_init(&g, n);
        for (int i = 0; i < n; i++) g_edge(&g, i, (i + 1) % n);
        char name[24];
        snprintf(name, sizeof(name), "cycle C%d", n);
        analyse(name, &g);
    }
    g_init(&g, 10);
    for (int i = 0; i < 5; i++) {
        g_edge(&g, i, (i + 1) % 5);              /* outer pentagon */
        g_edge(&g, i, i + 5);                    /* spokes */
        g_edge(&g, 5 + i, 5 + (i + 2) % 5);      /* inner pentagram */
    }
    analyse("Petersen graph", &g);
    /* crown graph: u_i ~ v_j for i != j; interleaved numbering makes natural greedy use n colours */
    g_init(&g, 12);
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 6; j++)
            if (i != j) g_edge(&g, 2 * i, 2 * j + 1);
    analyse("crown graph S6 (interleaved order)", &g);
    g_init(&g, 8);
    for (int i = 1; i < 8; i++) {
        g_edge(&g, 0, i);
        g_edge(&g, i, i == 7 ? 1 : i + 1);
    }
    analyse("wheel W8 (hub + 7-cycle)", &g);
    g_init(&g, 25);
    for (int a = 0; a < 25; a++)
        for (int b = a + 1; b < 25; b++) {
            int r1 = a / 5, c1 = a % 5, r2 = b / 5, c2 = b % 5;
            if (r1 == r2 || c1 == c2 || r1 - c1 == r2 - c2 || r1 + c1 == r2 + c2) g_edge(&g, a, b);
        }
    analyse("queen graph 5x5", &g);

    const char *exams[] = {"Crypto", "Networks", "Forensics", "Malware", "Law", "Math", "Web", "OS"};
    int students[][3] = {{0, 1, 5}, {0, 3, 7}, {1, 2, 6}, {2, 3, 4}, {4, 5, 6}, {0, 6, 7}, {3, 5, 1}, {2, 7, 4}};
    g_init(&g, 8);
    for (int s = 0; s < 8; s++)
        for (int i = 0; i < 3; i++)
            for (int j = i + 1; j < 3; j++) g_edge(&g, students[s][i], students[s][j]);
    int color[MAXV];
    int slots = dsatur(&g, color);
    int chi = chromatic_number(&g, slots, color);
    printf("exam timetable: %d conflicts, DSatur %d slots, optimum %d slots\n", edges(&g), slots, chi);
    for (int sl = 0; sl < chi; sl++) {
        printf("  slot %d:", sl + 1);
        for (int e = 0; e < 8; e++)
            if (color[e] == sl) printf(" %s", exams[e]);
        printf("\n");
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
