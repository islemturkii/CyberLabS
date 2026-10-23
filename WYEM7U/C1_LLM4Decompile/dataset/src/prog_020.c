/* prog_020 - Maze generation and path finding (WYEM7U)
 * Generates perfect mazes with an iterative depth-first backtracker and
 * with randomised Prim, renders them in ASCII, solves them by BFS, by
 * wall following and by dead-end filling, and compares statistics. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MW 15
#define MH 9
#define GW (2 * MW + 1)
#define GH (2 * MH + 1)

static char grid[GH][GW + 1];
static unsigned int rng_state;

static unsigned int rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill_walls(void) {
    for (int y = 0; y < GH; y++) {
        for (int x = 0; x < GW; x++) {
            grid[y][x] = '#';
        }
        grid[y][GW] = '\0';
    }
}

static void carve_cell(int cx, int cy) {
    grid[2 * cy + 1][2 * cx + 1] = ' ';
}

static void carve_between(int ax, int ay, int bx, int by) {
    grid[ay + by + 1][ax + bx + 1] = ' ';
}

static void generate_backtracker(unsigned int seed) {
    int visited[MH][MW];
    int stack_x[MW * MH];
    int stack_y[MW * MH];
    int top = 0;
    memset(visited, 0, sizeof(visited));
    rng_state = seed;
    fill_walls();
    stack_x[top] = 0;
    stack_y[top] = 0;
    top++;
    visited[0][0] = 1;
    carve_cell(0, 0);
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    while (top > 0) {
        int x = stack_x[top - 1];
        int y = stack_y[top - 1];
        int options[4];
        int n = 0;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            if (nx >= 0 && nx < MW && ny >= 0 && ny < MH && !visited[ny][nx]) options[n++] = d;
        }
        if (n == 0) {
            top--;
            continue;
        }
        int d = options[rng() % (unsigned)n];
        int nx = x + dx[d];
        int ny = y + dy[d];
        visited[ny][nx] = 1;
        carve_cell(nx, ny);
        carve_between(x, y, nx, ny);
        stack_x[top] = nx;
        stack_y[top] = ny;
        top++;
    }
}

static void generate_prim(unsigned int seed) {
    int in_maze[MH][MW];
    int frontier_x[MW * MH * 4];
    int frontier_y[MW * MH * 4];
    int nf = 0;
    memset(in_maze, 0, sizeof(in_maze));
    rng_state = seed;
    fill_walls();
    in_maze[MH / 2][MW / 2] = 1;
    carve_cell(MW / 2, MH / 2);
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; d++) {
        frontier_x[nf] = MW / 2 + dx[d];
        frontier_y[nf] = MH / 2 + dy[d];
        nf++;
    }
    while (nf > 0) {
        int pick = (int)(rng() % (unsigned)nf);
        int x = frontier_x[pick];
        int y = frontier_y[pick];
        frontier_x[pick] = frontier_x[nf - 1];
        frontier_y[pick] = frontier_y[nf - 1];
        nf--;
        if (x < 0 || x >= MW || y < 0 || y >= MH || in_maze[y][x]) continue;
        int nbr[4];
        int nn = 0;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            if (nx >= 0 && nx < MW && ny >= 0 && ny < MH && in_maze[ny][nx]) nbr[nn++] = d;
        }
        if (nn == 0) continue;
        int d = nbr[rng() % (unsigned)nn];
        in_maze[y][x] = 1;
        carve_cell(x, y);
        carve_between(x, y, x + dx[d], y + dy[d]);
        for (int k = 0; k < 4; k++) {
            frontier_x[nf] = x + dx[k];
            frontier_y[nf] = y + dy[k];
            nf++;
        }
    }
}

static void render(void) {
    for (int y = 0; y < GH; y++) printf("  %s\n", grid[y]);
}

static int bfs_solve(int mark) {
    int dist[GH][GW];
    int prev[GH][GW];
    int qx[GH * GW];
    int qy[GH * GW];
    int head = 0;
    int tail = 0;
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) dist[y][x] = -1;
    int sx = 1, sy = 1, tx = GW - 2, ty = GH - 2;
    dist[sy][sx] = 0;
    prev[sy][sx] = -1;
    qx[tail] = sx;
    qy[tail] = sy;
    tail++;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    int explored = 0;
    while (head < tail) {
        int x = qx[head];
        int y = qy[head];
        head++;
        explored++;
        if (x == tx && y == ty) break;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            if (grid[ny][nx] == '#' || dist[ny][nx] >= 0) continue;
            dist[ny][nx] = dist[y][x] + 1;
            prev[ny][nx] = y * GW + x;
            qx[tail] = nx;
            qy[tail] = ny;
            tail++;
        }
    }
    if (mark && dist[ty][tx] >= 0) {
        int cur = ty * GW + tx;
        while (cur != -1) {
            int x = cur % GW;
            int y = cur / GW;
            grid[y][x] = '.';
            cur = prev[y][x];
        }
    }
    printf("  bfs explored %d cells\n", explored);
    return dist[ty][tx];
}

static int wall_follower(void) {
    /* right-hand rule, direction 0=east 1=south 2=west 3=north */
    const int dx[4] = {1, 0, -1, 0};
    const int dy[4] = {0, 1, 0, -1};
    int x = 1, y = 1, dir = 0, steps = 0;
    while (!(x == GW - 2 && y == GH - 2) && steps < 20000) {
        int right = (dir + 1) % 4;
        if (grid[y + dy[right]][x + dx[right]] != '#') {
            dir = right;
        } else if (grid[y + dy[dir]][x + dx[dir]] == '#') {
            dir = (dir + 3) % 4;
            continue;
        }
        x += dx[dir];
        y += dy[dir];
        steps++;
    }
    return steps;
}

static int count_open_neighbours(int x, int y) {
    int c = 0;
    if (grid[y][x + 1] != '#') c++;
    if (grid[y][x - 1] != '#') c++;
    if (grid[y + 1][x] != '#') c++;
    if (grid[y - 1][x] != '#') c++;
    return c;
}

static int dead_end_fill(void) {
    int filled = 0;
    int changed = 1;
    while (changed) {
        changed = 0;
        for (int y = 1; y < GH - 1; y++) {
            for (int x = 1; x < GW - 1; x++) {
                if (grid[y][x] == '#') continue;
                if ((x == 1 && y == 1) || (x == GW - 2 && y == GH - 2)) continue;
                if (count_open_neighbours(x, y) <= 1) {
                    grid[y][x] = '#';
                    filled++;
                    changed = 1;
                }
            }
        }
    }
    return filled;
}

static int count_dead_ends(void) {
    int c = 0;
    for (int y = 1; y < GH - 1; y += 2)
        for (int x = 1; x < GW - 1; x += 2)
            if (count_open_neighbours(x, y) == 1) c++;
    return c;
}

static int count_open(void) {
    int c = 0;
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) c += grid[y][x] != '#';
    return c;
}

int main(void) {
    printf("Maze generation and solving [%s]\n", NEPTUN);
    generate_backtracker(12345u);
    printf("depth-first backtracker maze:\n");
    render();
    printf("  open cells %d, dead ends %d\n", count_open(), count_dead_ends());
    printf("  wall follower steps: %d\n", wall_follower());
    int len = bfs_solve(1);
    printf("  shortest path length: %d\n", len);
    render();

    generate_backtracker(12345u);
    int filled = dead_end_fill();
    printf("  dead-end filling removed %d cells, %d remain (the solution)\n", filled, count_open());

    generate_prim(777u);
    printf("randomised Prim maze:\n");
    render();
    printf("  open cells %d, dead ends %d\n", count_open(), count_dead_ends());
    printf("  wall follower steps: %d\n", wall_follower());
    printf("  shortest path length: %d\n", bfs_solve(0));

    printf("seed sweep (backtracker vs prim dead ends, path length):\n");
    for (unsigned int s = 1; s <= 5; s++) {
        generate_backtracker(s * 101u);
        int de1 = count_dead_ends();
        int p1 = bfs_solve(0);
        generate_prim(s * 101u);
        int de2 = count_dead_ends();
        int p2 = bfs_solve(0);
        printf("  seed %3u: backtracker %2d dead ends, path %3d | prim %2d dead ends, path %3d\n",
               s * 101u, de1, p1, de2, p2);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
