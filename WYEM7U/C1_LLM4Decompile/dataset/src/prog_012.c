/* prog_012 - Course prerequisite planner (WYEM7U)
 * Models a curriculum as a directed acyclic graph. Uses Kahn's algorithm
 * and DFS-based topological sorting, detects cycles, computes the minimum
 * number of semesters, the critical path by credits and course depths. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXC 14

typedef struct {
    const char *code;
    int credits;
} Course;

static Course COURSES[MAXC] = {
    {"MATH1", 5}, {"PROG1", 6}, {"MATH2", 5}, {"PROG2", 6}, {"ALGO", 6},
    {"NET", 4}, {"OS", 5}, {"CRYPTO", 5}, {"DB", 4}, {"SECLAB1", 6},
    {"SECLAB2", 6}, {"FORENS", 4}, {"THESIS1", 10}, {"THESIS2", 15}
};

static int adj[MAXC][MAXC];
static int nc = MAXC;

static void require(int before, int after) {
    adj[before][after] = 1;
}

static int indegree(int v) {
    int d = 0;
    for (int u = 0; u < nc; u++) d += adj[u][v];
    return d;
}

static int outdegree(int v) {
    int d = 0;
    for (int w = 0; w < nc; w++) d += adj[v][w];
    return d;
}

static int kahn(int *order) {
    int indeg[MAXC];
    int queue[MAXC];
    int head = 0;
    int tail = 0;
    int count = 0;
    for (int v = 0; v < nc; v++) {
        indeg[v] = indegree(v);
        if (indeg[v] == 0) queue[tail++] = v;
    }
    while (head < tail) {
        int u = queue[head++];
        order[count++] = u;
        for (int w = 0; w < nc; w++) {
            if (!adj[u][w]) continue;
            indeg[w]--;
            if (indeg[w] == 0) queue[tail++] = w;
        }
    }
    return count;
}

static int dfs_state[MAXC];
static int dfs_stack[MAXC];
static int dfs_top;
static int cycle_found;

static void dfs_topo(int u) {
    dfs_state[u] = 1;
    for (int w = 0; w < nc; w++) {
        if (!adj[u][w]) continue;
        if (dfs_state[w] == 1) {
            cycle_found = 1;
        } else if (dfs_state[w] == 0) {
            dfs_topo(w);
        }
    }
    dfs_state[u] = 2;
    dfs_stack[dfs_top++] = u;
}

static int dfs_order(int *order) {
    memset(dfs_state, 0, sizeof(dfs_state));
    dfs_top = 0;
    cycle_found = 0;
    for (int v = 0; v < nc; v++)
        if (dfs_state[v] == 0) dfs_topo(v);
    for (int i = 0; i < dfs_top; i++) order[i] = dfs_stack[dfs_top - 1 - i];
    return !cycle_found;
}

static void print_order(const char *label, const int *order, int n) {
    printf("%s:", label);
    for (int i = 0; i < n; i++) printf(" %s", COURSES[order[i]].code);
    printf("\n");
}

static int is_valid_order(const int *order, int n) {
    int pos[MAXC];
    for (int i = 0; i < n; i++) pos[order[i]] = i;
    for (int u = 0; u < nc; u++)
        for (int w = 0; w < nc; w++)
            if (adj[u][w] && pos[u] > pos[w]) return 0;
    return 1;
}

static int semesters(int *level) {
    int order[MAXC];
    int n = kahn(order);
    if (n < nc) return -1;
    int maxlvl = 0;
    for (int i = 0; i < nc; i++) level[i] = 1;
    for (int i = 0; i < n; i++) {
        int u = order[i];
        for (int w = 0; w < nc; w++) {
            if (adj[u][w] && level[u] + 1 > level[w]) level[w] = level[u] + 1;
        }
        if (level[u] > maxlvl) maxlvl = level[u];
    }
    return maxlvl;
}

static void print_plan(const int *level, int total) {
    for (int s = 1; s <= total; s++) {
        int credits = 0;
        printf("  semester %d:", s);
        for (int v = 0; v < nc; v++) {
            if (level[v] == s) {
                printf(" %s", COURSES[v].code);
                credits += COURSES[v].credits;
            }
        }
        printf("  (%d credits)\n", credits);
    }
}

static int critical_path(int *path, int *len) {
    int order[MAXC];
    int best[MAXC];
    int prev[MAXC];
    kahn(order);
    for (int v = 0; v < nc; v++) {
        best[v] = COURSES[v].credits;
        prev[v] = -1;
    }
    for (int i = 0; i < nc; i++) {
        int u = order[i];
        for (int w = 0; w < nc; w++) {
            if (adj[u][w] && best[u] + COURSES[w].credits > best[w]) {
                best[w] = best[u] + COURSES[w].credits;
                prev[w] = u;
            }
        }
    }
    int end = 0;
    for (int v = 1; v < nc; v++)
        if (best[v] > best[end]) end = v;
    int tmp[MAXC];
    int n = 0;
    for (int v = end; v != -1; v = prev[v]) tmp[n++] = v;
    for (int i = 0; i < n; i++) path[i] = tmp[n - 1 - i];
    *len = n;
    return best[end];
}

static int count_prereqs_transitive(int v) {
    int seen[MAXC] = {0};
    int stack[MAXC];
    int top = 0;
    int count = 0;
    stack[top++] = v;
    while (top) {
        int x = stack[--top];
        for (int u = 0; u < nc; u++) {
            if (adj[u][x] && !seen[u]) {
                seen[u] = 1;
                count++;
                stack[top++] = u;
            }
        }
    }
    return count;
}

static void show_roots_and_leaves(void) {
    printf("entry courses:");
    for (int v = 0; v < nc; v++) if (indegree(v) == 0) printf(" %s", COURSES[v].code);
    printf("\nfinal courses:");
    for (int v = 0; v < nc; v++) if (outdegree(v) == 0) printf(" %s", COURSES[v].code);
    printf("\n");
}

static void build_curriculum(void) {
    memset(adj, 0, sizeof(adj));
    require(0, 2);
    require(1, 3);
    require(2, 4);
    require(3, 4);
    require(3, 5);
    require(3, 6);
    require(2, 7);
    require(4, 7);
    require(3, 8);
    require(5, 9);
    require(6, 9);
    require(7, 10);
    require(9, 10);
    require(6, 11);
    require(8, 11);
    require(10, 12);
    require(11, 12);
    require(12, 13);
}

int main(void) {
    printf("Course prerequisite planner [%s]\n", NEPTUN);
    build_curriculum();
    show_roots_and_leaves();

    int order[MAXC];
    int n = kahn(order);
    print_order("kahn order", order, n);
    printf("kahn order valid: %d\n", is_valid_order(order, n));

    int dorder[MAXC];
    int acyclic = dfs_order(dorder);
    print_order("dfs order ", dorder, nc);
    printf("acyclic: %d, dfs order valid: %d\n", acyclic, is_valid_order(dorder, nc));

    int level[MAXC];
    int total = semesters(level);
    printf("minimum semesters: %d\n", total);
    print_plan(level, total);

    int path[MAXC];
    int plen;
    int heavy = critical_path(path, &plen);
    printf("heaviest prerequisite chain (%d credits):", heavy);
    for (int i = 0; i < plen; i++) printf(" %s", COURSES[path[i]].code);
    printf("\n");

    printf("transitive prerequisites:\n");
    for (int v = 0; v < nc; v++)
        printf("  %-8s %2d (direct %d)\n", COURSES[v].code, count_prereqs_transitive(v), indegree(v));

    printf("introducing cycle THESIS2 -> MATH1\n");
    require(13, 0);
    n = kahn(order);
    printf("kahn scheduled %d of %d courses\n", n, nc);
    acyclic = dfs_order(dorder);
    printf("acyclic: %d, semesters: %d\n", acyclic, semesters(level));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
