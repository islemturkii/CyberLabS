/* prog_067 - Double-ended queue on a doubly linked list (WYEM7U)
 * A deque with push/pop at both ends, peek, iteration in both directions,
 * reversal, rotation and splitting, built on a node pool with a free list.
 * Applications: sliding-window maximum and minimum (monotonic deque),
 * palindrome checking, 0-1 BFS shortest paths on a grid with free and
 * paid moves, and an undo/redo editor history with a bounded size. */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

#define POOL 4096

typedef struct DNode {
    int value;
    int prev, next;      /* indices into the pool, -1 for none */
} DNode;

static DNode pool[POOL];
static int free_head = -1;
static int pool_top = 0;

static int node_alloc(int value) {
    int i;
    if (free_head >= 0) {
        i = free_head;
        free_head = pool[i].next;
    } else {
        if (pool_top >= POOL) return -1;
        i = pool_top++;
    }
    pool[i].value = value;
    pool[i].prev = pool[i].next = -1;
    return i;
}

static void node_free(int i) {
    pool[i].next = free_head;
    free_head = i;
}

typedef struct {
    int head, tail, size;
} Deque;

static void dq_init(Deque *d) {
    d->head = d->tail = -1;
    d->size = 0;
}

static int dq_empty(const Deque *d) { return d->size == 0; }

static void push_front(Deque *d, int v) {
    int n = node_alloc(v);
    pool[n].next = d->head;
    if (d->head >= 0) pool[d->head].prev = n;
    else d->tail = n;
    d->head = n;
    d->size++;
}

static void push_back(Deque *d, int v) {
    int n = node_alloc(v);
    pool[n].prev = d->tail;
    if (d->tail >= 0) pool[d->tail].next = n;
    else d->head = n;
    d->tail = n;
    d->size++;
}

static int pop_front(Deque *d) {
    int n = d->head;
    int v = pool[n].value;
    d->head = pool[n].next;
    if (d->head >= 0) pool[d->head].prev = -1;
    else d->tail = -1;
    d->size--;
    node_free(n);
    return v;
}

static int pop_back(Deque *d) {
    int n = d->tail;
    int v = pool[n].value;
    d->tail = pool[n].prev;
    if (d->tail >= 0) pool[d->tail].next = -1;
    else d->head = -1;
    d->size--;
    node_free(n);
    return v;
}

static int peek_front(const Deque *d) { return pool[d->head].value; }
static int peek_back(const Deque *d) { return pool[d->tail].value; }

static void dq_clear(Deque *d) {
    while (!dq_empty(d)) pop_front(d);
}

static void dq_print(const char *label, const Deque *d, int backwards) {
    printf("  %-22s [", label);
    int i = backwards ? d->tail : d->head;
    int first = 1;
    while (i >= 0) {
        printf(first ? "%d" : " %d", pool[i].value);
        first = 0;
        i = backwards ? pool[i].prev : pool[i].next;
    }
    printf("] size %d\n", d->size);
}

/* reverses in place by swapping each node's links */
static void dq_reverse(Deque *d) {
    int i = d->head;
    while (i >= 0) {
        int nxt = pool[i].next;
        pool[i].next = pool[i].prev;
        pool[i].prev = nxt;
        i = nxt;
    }
    int t = d->head;
    d->head = d->tail;
    d->tail = t;
}

/* rotates left by k (front elements move to the back) using link surgery */
static void dq_rotate(Deque *d, int k) {
    if (d->size < 2) return;
    k %= d->size;
    if (k < 0) k += d->size;
    for (int s = 0; s < k; s++) {
        int n = d->head;
        d->head = pool[n].next;
        pool[d->head].prev = -1;
        pool[n].prev = d->tail;
        pool[n].next = -1;
        pool[d->tail].next = n;
        d->tail = n;
    }
}

/* moves the second half of src into dst */
static void dq_split(Deque *src, Deque *dst) {
    dq_init(dst);
    int keep = (src->size + 1) / 2;
    int i = src->head;
    for (int s = 1; s < keep; s++) i = pool[i].next;
    if (i < 0 || pool[i].next < 0) return;
    dst->head = pool[i].next;
    dst->tail = src->tail;
    dst->size = src->size - keep;
    pool[dst->head].prev = -1;
    pool[i].next = -1;
    src->tail = i;
    src->size = keep;
}

static void sliding_window(const int *a, int n, int k, int want_max, int *out) {
    Deque d;
    dq_init(&d);         /* holds indices, values monotonic from front to back */
    int m = 0;
    for (int i = 0; i < n; i++) {
        while (!dq_empty(&d) && (want_max ? a[peek_back(&d)] <= a[i] : a[peek_back(&d)] >= a[i])) pop_back(&d);
        push_back(&d, i);
        if (peek_front(&d) <= i - k) pop_front(&d);
        if (i >= k - 1) out[m++] = a[peek_front(&d)];
    }
    dq_clear(&d);
}

static int is_palindrome(const char *s) {
    Deque d;
    dq_init(&d);
    for (; *s; s++)
        if (isalnum((unsigned char)*s)) push_back(&d, tolower((unsigned char)*s));
    int ok = 1;
    while (d.size > 1 && ok)
        if (pop_front(&d) != pop_back(&d)) ok = 0;
    dq_clear(&d);
    return ok;
}

#define GR 7
#define GC 12

/* moving onto '.' costs 0, onto '+' costs 1, '#' is blocked */
static int zero_one_bfs(const char grid[GR][GC + 1], int sr, int sc, int tr, int tc, int *pops) {
    int dist[GR][GC];
    for (int r = 0; r < GR; r++)
        for (int c = 0; c < GC; c++) dist[r][c] = 1 << 29;
    Deque d;
    dq_init(&d);
    dist[sr][sc] = 0;
    push_front(&d, sr * GC + sc);
    *pops = 0;
    static const int dr[4] = {1, -1, 0, 0}, dc[4] = {0, 0, 1, -1};
    while (!dq_empty(&d)) {
        int cell = pop_front(&d);
        (*pops)++;
        int r = cell / GC, c = cell % GC;
        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k], nc = c + dc[k];
            if (nr < 0 || nr >= GR || nc < 0 || nc >= GC || grid[nr][nc] == '#') continue;
            int w = grid[nr][nc] == '+' ? 1 : 0;
            if (dist[r][c] + w < dist[nr][nc]) {
                dist[nr][nc] = dist[r][c] + w;
                if (w == 0) push_front(&d, nr * GC + nc);
                else push_back(&d, nr * GC + nc);
            }
        }
    }
    return dist[tr][tc];
}

/* bounded undo history: the oldest entry is dropped from the front when full */
typedef struct {
    Deque undo, redo;
    int limit;
    int value;
} History;

static void apply(History *h, int delta) {
    push_back(&h->undo, delta);
    if (h->undo.size > h->limit) pop_front(&h->undo);
    dq_clear(&h->redo);
    h->value += delta;
}

static int undo(History *h) {
    if (dq_empty(&h->undo)) return 0;
    int delta = pop_back(&h->undo);
    h->value -= delta;
    push_back(&h->redo, delta);
    return 1;
}

static int redo(History *h) {
    if (dq_empty(&h->redo)) return 0;
    int delta = pop_back(&h->redo);
    h->value += delta;
    push_back(&h->undo, delta);
    return 1;
}

int main(void) {
    printf("Deque on a linked list [%s]\n", NEPTUN);
    Deque d, e;
    dq_init(&d);
    for (int i = 1; i <= 5; i++) push_back(&d, i * 10);
    for (int i = 1; i <= 3; i++) push_front(&d, -i);
    dq_print("after pushes", &d, 0);
    dq_print("backwards", &d, 1);
    int f = pop_front(&d);
    int b = pop_back(&d);
    printf("  popped front %d and back %d\n", f, b);
    dq_reverse(&d);
    dq_print("reversed", &d, 0);
    dq_rotate(&d, 2);
    dq_print("rotated left by 2", &d, 0);
    dq_rotate(&d, -1);
    dq_print("rotated right by 1", &d, 0);
    dq_split(&d, &e);
    dq_print("split: first half", &d, 0);
    dq_print("split: second half", &e, 0);
    dq_clear(&d);
    dq_clear(&e);
    printf("  pool nodes allocated so far: %d (freed nodes are reused)\n", pool_top);

    int a[] = {4, 2, 12, 11, -5, 7, 3, 9, 9, 1, 8, 6, 15, 0};
    int n = 14, k = 4, out[16];
    printf("window size %d over:", k);
    for (int i = 0; i < n; i++) printf(" %d", a[i]);
    sliding_window(a, n, k, 1, out);
    printf("\n  maxima:");
    for (int i = 0; i <= n - k; i++) printf(" %d", out[i]);
    sliding_window(a, n, k, 0, out);
    printf("\n  minima:");
    for (int i = 0; i <= n - k; i++) printf(" %d", out[i]);
    printf("\n");

    const char *phrases[] = {"A man, a plan, a canal: Panama", "Was it a car or a cat I saw?", "WYEM7U",
                             "No lemon, no melon", "palindrome"};
    for (int i = 0; i < 5; i++) printf("  \"%s\" -> %s\n", phrases[i], is_palindrome(phrases[i]) ? "palindrome" : "not");

    const char grid[GR][GC + 1] = {
        "S...#++++...", "+#..#+##+.#.", "+#.++.#..+#.", "+#.#..#.#+..", "..+#.+..#.#+", "#..+..#..+..",
        "++...+#++..T",
    };
    int pops;
    int cost = zero_one_bfs(grid, 0, 0, 6, 11, &pops);
    printf("0-1 BFS from S to T: minimum paid cells %d (%d deque pops)\n", cost, pops);

    History h;
    dq_init(&h.undo);
    dq_init(&h.redo);
    h.limit = 4;
    h.value = 0;
    int edits[] = {5, 3, -2, 10, 7, 1};
    for (int i = 0; i < 6; i++) apply(&h, edits[i]);
    printf("history: value %d after 6 edits (only the last %d can be undone)\n", h.value, h.limit);
    int undone = 0;
    while (undo(&h)) undone++;
    printf("  undid %d edits -> value %d\n", undone, h.value);
    redo(&h);
    redo(&h);
    printf("  redo twice -> value %d\n", h.value);
    apply(&h, 100);
    int value_after_edit = h.value;
    int redo_possible = redo(&h);      /* sequenced first: redo() may change h.value */
    printf("  new edit clears redo: value %d, redo possible: %s\n", value_after_edit, redo_possible ? "yes" : "no");
    printf("done [%s]\n", NEPTUN);
    return 0;
}
