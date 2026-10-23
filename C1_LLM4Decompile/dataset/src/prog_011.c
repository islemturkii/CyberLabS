/* prog_011 - All-pairs shortest paths and reachability (WYEM7U)
 * Floyd-Warshall with path reconstruction on a directed weighted graph,
 * negative-cycle detection, Warshall transitive closure, graph centre,
 * and strongly connected groups derived from mutual reachability. */
#include <stdio.h>

static const char NEPTUN[] = "WYEM7U";

#define N 8
#define BIG 1000000

static int W[N][N];
static int D[N][N];
static int NEXT[N][N];

static void clear_graph(void) {
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) W[i][j] = (i == j) ? 0 : BIG;
}

static void add_arc(int u, int v, int w) {
    W[u][v] = w;
}

static void floyd_warshall(void) {
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            D[i][j] = W[i][j];
            NEXT[i][j] = (W[i][j] < BIG && i != j) ? j : -1;
        }
    for (int k = 0; k < N; k++)
        for (int i = 0; i < N; i++) {
            if (D[i][k] >= BIG) continue;
            for (int j = 0; j < N; j++) {
                if (D[k][j] >= BIG) continue;
                if (D[i][k] + D[k][j] < D[i][j]) {
                    D[i][j] = D[i][k] + D[k][j];
                    NEXT[i][j] = NEXT[i][k];
                }
            }
        }
}

static int has_negative_cycle(void) {
    for (int i = 0; i < N; i++) if (D[i][i] < 0) return 1;
    return 0;
}

static void print_matrix(const char *title, int m[N][N]) {
    printf("%s\n     ", title);
    for (int j = 0; j < N; j++) printf("%5d", j);
    printf("\n");
    for (int i = 0; i < N; i++) {
        printf("%3d |", i);
        for (int j = 0; j < N; j++) {
            if (m[i][j] >= BIG) printf("%5s", "inf");
            else printf("%5d", m[i][j]);
        }
        printf("\n");
    }
}

static void print_path(int u, int v) {
    if (NEXT[u][v] < 0) {
        printf("  %d -> %d : unreachable\n", u, v);
        return;
    }
    printf("  %d -> %d (%d):", u, v, D[u][v]);
    int cur = u;
    printf(" %d", cur);
    int guard = 0;
    while (cur != v && guard++ < N) {
        cur = NEXT[cur][v];
        printf(" %d", cur);
    }
    printf("\n");
}

static void transitive_closure(int reach[N][N]) {
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) reach[i][j] = (i == j) || (W[i][j] < BIG);
    for (int k = 0; k < N; k++)
        for (int i = 0; i < N; i++)
            if (reach[i][k])
                for (int j = 0; j < N; j++)
                    if (reach[k][j]) reach[i][j] = 1;
}

static void mutual_groups(int reach[N][N]) {
    int assigned[N] = {0}, group = 0;
    for (int i = 0; i < N; i++) {
        if (assigned[i]) continue;
        printf("  group %d:", group);
        for (int j = 0; j < N; j++) {
            if (!assigned[j] && reach[i][j] && reach[j][i]) {
                assigned[j] = 1;
                printf(" %d", j);
            }
        }
        printf("\n");
        group++;
    }
    printf("  strongly connected groups: %d\n", group);
}

static int centre(int *radius) {
    int best = -1;
    *radius = BIG;
    for (int i = 0; i < N; i++) {
        int ecc = 0;
        for (int j = 0; j < N; j++) if (D[i][j] > ecc) ecc = D[i][j];
        if (ecc < *radius) {
            *radius = ecc;
            best = i;
        }
    }
    return best;
}

static int count_reachable(int reach[N][N], int v) {
    int c = 0;
    for (int j = 0; j < N; j++) c += reach[v][j];
    return c - 1;
}

static long long sum_finite(void) {
    long long s = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) if (D[i][j] < BIG) s += D[i][j];
    return s;
}

static int via_count(int k) {
    /* how many shortest paths pass through k as an intermediate vertex */
    int c = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            if (i == j || i == k || j == k) continue;
            if (D[i][k] < BIG && D[k][j] < BIG && D[i][k] + D[k][j] == D[i][j]) c++;
        }
    return c;
}

/* widest (bottleneck) path: maximise the minimum arc capacity on a route */
static void widest_paths(int cap[N][N], int best[N][N]) {
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) best[i][j] = cap[i][j];
    for (int k = 0; k < N; k++)
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++) {
                int through = best[i][k] < best[k][j] ? best[i][k] : best[k][j];
                if (through > best[i][j]) best[i][j] = through;
            }
}

static void capacity_demo(void) {
    int cap[N][N] = {{0}};
    int best[N][N];
    int links[][3] = {
        {0, 1, 7}, {0, 2, 9}, {1, 3, 4}, {2, 3, 6}, {3, 4, 8},
        {2, 5, 2}, {5, 6, 9}, {4, 6, 5}, {6, 7, 10}, {1, 7, 1}
    };
    for (int i = 0; i < 10; i++) {
        cap[links[i][0]][links[i][1]] = links[i][2];
        cap[links[i][1]][links[i][0]] = links[i][2];
    }
    widest_paths(cap, best);
    printf("widest path capacities from 0:");
    for (int j = 1; j < N; j++) printf(" %d:%d", j, best[0][j]);
    printf("\nwidest path capacities from 7:");
    for (int j = 0; j < N - 1; j++) printf(" %d:%d", j, best[7][j]);
    printf("\n");
}

/* classify each reachable pair: is the direct arc already the shortest? */
static void direct_vs_indirect(void) {
    int direct = 0, improved = 0, indirect_only = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            if (i == j || D[i][j] >= BIG) continue;
            if (W[i][j] >= BIG) indirect_only++;
            else if (W[i][j] == D[i][j]) direct++;
            else improved++;
        }
    printf("pairs: direct arc optimal=%d, beaten by detour=%d, reachable only via others=%d\n",
           direct, improved, indirect_only);
}

static int count_arcs(void) {
    int c = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (i != j && W[i][j] < BIG) c++;
    return c;
}

static int count_negative_arcs(void) {
    int c = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (i != j && W[i][j] < 0) c++;
    return c;
}

static void build_main_graph(void) {
    clear_graph();
    add_arc(0, 1, 3); add_arc(0, 2, 8); add_arc(0, 4, -4);
    add_arc(1, 3, 1); add_arc(1, 4, 7); add_arc(2, 1, 4);
    add_arc(3, 0, 2); add_arc(3, 2, -5); add_arc(4, 3, 6);
    add_arc(5, 6, 2); add_arc(6, 7, 3); add_arc(7, 5, 1);
    add_arc(4, 5, 10);
}

int main(void) {
    printf("All-pairs shortest paths [%s]\n", NEPTUN);
    build_main_graph();
    print_matrix("weights:", W);
    printf("arcs=%d negative arcs=%d\n", count_arcs(), count_negative_arcs());
    floyd_warshall();
    print_matrix("shortest distances:", D);
    printf("negative cycle: %s\n", has_negative_cycle() ? "yes" : "no");

    printf("sample routes:\n");
    print_path(0, 2);
    print_path(1, 0);
    print_path(2, 4);
    print_path(4, 7);
    print_path(7, 0);

    int reach[N][N];
    transitive_closure(reach);
    print_matrix("reachability (1 = reachable):", reach);
    mutual_groups(reach);
    for (int v = 0; v < N; v++) printf("  vertex %d reaches %d others\n", v, count_reachable(reach, v));

    printf("intermediate usage:");
    for (int k = 0; k < N; k++) printf(" %d:%d", k, via_count(k));
    printf("\n");

    int radius;
    int c = centre(&radius);
    if (radius >= BIG) printf("no centre: graph not strongly connected\n");
    else printf("centre %d radius %d\n", c, radius);
    printf("sum of finite distances = %lld\n", sum_finite());
    direct_vs_indirect();
    capacity_demo();

    clear_graph();
    add_arc(0, 1, 1); add_arc(1, 2, -1); add_arc(2, 0, -1);
    floyd_warshall();
    printf("second graph negative cycle: %s\n", has_negative_cycle() ? "yes" : "no");

    clear_graph();
    for (int i = 0; i < N; i++) add_arc(i, (i + 1) % N, i + 1);
    floyd_warshall();
    printf("ring graph: 0->7 = %d, 7->0 = %d\n", D[0][7], D[7][0]);
    c = centre(&radius);
    printf("ring centre %d radius %d\n", c, radius);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
