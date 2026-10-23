/* prog_068 - Skip list ordered map (WYEM7U)
 * A probabilistic skip list with geometric level distribution (p = 1/2,
 * deterministic generator). Supports insert/update, search, delete,
 * floor/ceiling, rank and select via span widths, and range iteration.
 * Statistics: level histogram, average search path length versus log2 n,
 * and a consistency check against a sorted array after random
 * operations. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define MAX_LEVEL 20
#define CAP 20000

typedef struct SkipNode {
    int key;
    int value;
    int level;
    struct SkipNode *next[MAX_LEVEL];
    int width[MAX_LEVEL];     /* number of bottom-level steps the link skips */
} SkipNode;

typedef struct {
    SkipNode head;
    int level;
    int size;
    long steps;               /* links followed, for statistics */
} SkipList;

static SkipNode node_pool[CAP];
static int pool_used;
static SkipNode *free_nodes;
static unsigned int rng = 0xC0FFEEu;

static int random_level(void) {
    int lvl = 1;
    for (;;) {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        if ((rng & 1u) || lvl == MAX_LEVEL) return lvl;
        lvl++;
    }
}

static SkipNode *new_node(int key, int value, int level) {
    SkipNode *n;
    if (free_nodes) {
        n = free_nodes;
        free_nodes = n->next[0];
    } else {
        n = &node_pool[pool_used++];
    }
    memset(n, 0, sizeof(*n));
    n->key = key;
    n->value = value;
    n->level = level;
    return n;
}

static void sl_init(SkipList *s) {
    memset(s, 0, sizeof(*s));
    s->level = 1;
    s->head.level = MAX_LEVEL;
    for (int i = 0; i < MAX_LEVEL; i++) s->head.width[i] = 1;
}

/* walks down from the top level; update[i] = last node before key on level i, rank[i] its position */
static void locate(SkipList *s, int key, SkipNode **update, int *rank) {
    SkipNode *x = &s->head;
    int pos = 0;
    for (int i = s->level - 1; i >= 0; i--) {
        while (x->next[i] && x->next[i]->key < key) {
            pos += x->width[i];
            x = x->next[i];
            s->steps++;
        }
        update[i] = x;
        rank[i] = pos;
    }
}

static int sl_insert(SkipList *s, int key, int value) {
    SkipNode *update[MAX_LEVEL];
    int rank[MAX_LEVEL];
    locate(s, key, update, rank);
    SkipNode *x = update[0]->next[0];
    if (x && x->key == key) {
        x->value = value;
        return 0;
    }
    int lvl = random_level();
    if (lvl > s->level) {
        for (int i = s->level; i < lvl; i++) {
            update[i] = &s->head;
            rank[i] = 0;
            s->head.width[i] = s->size + 1;
        }
        s->level = lvl;
    }
    x = new_node(key, value, lvl);
    for (int i = 0; i < lvl; i++) {
        x->next[i] = update[i]->next[i];
        update[i]->next[i] = x;
        int skipped = rank[0] - rank[i];
        x->width[i] = update[i]->width[i] - skipped;
        update[i]->width[i] = skipped + 1;
    }
    for (int i = lvl; i < s->level; i++) update[i]->width[i]++;
    s->size++;
    return 1;
}

static int sl_delete(SkipList *s, int key) {
    SkipNode *update[MAX_LEVEL];
    int rank[MAX_LEVEL];
    locate(s, key, update, rank);
    SkipNode *x = update[0]->next[0];
    if (!x || x->key != key) return 0;
    for (int i = 0; i < s->level; i++) {
        if (update[i]->next[i] == x) {
            update[i]->width[i] += x->width[i] - 1;
            update[i]->next[i] = x->next[i];
        } else {
            update[i]->width[i]--;
        }
    }
    while (s->level > 1 && !s->head.next[s->level - 1]) s->level--;
    x->next[0] = free_nodes;
    free_nodes = x;
    s->size--;
    return 1;
}

static SkipNode *sl_find(SkipList *s, int key) {
    SkipNode *update[MAX_LEVEL];
    int rank[MAX_LEVEL];
    locate(s, key, update, rank);
    SkipNode *x = update[0]->next[0];
    return (x && x->key == key) ? x : NULL;
}

/* smallest key >= k */
static SkipNode *sl_ceiling(SkipList *s, int key) {
    SkipNode *update[MAX_LEVEL];
    int rank[MAX_LEVEL];
    locate(s, key, update, rank);
    return update[0]->next[0];
}

/* largest key <= k */
static SkipNode *sl_floor(SkipList *s, int key) {
    SkipNode *c = sl_ceiling(s, key);
    if (c && c->key == key) return c;
    SkipNode *update[MAX_LEVEL];
    int rank[MAX_LEVEL];
    locate(s, key, update, rank);
    return update[0] == &s->head ? NULL : update[0];
}

/* number of keys strictly less than key */
static int sl_rank(SkipList *s, int key) {
    SkipNode *update[MAX_LEVEL];
    int rank[MAX_LEVEL];
    locate(s, key, update, rank);
    return rank[0];
}

/* the element at 0-based position idx, following widths */
static SkipNode *sl_select(SkipList *s, int idx) {
    SkipNode *x = &s->head;
    int pos = -1;
    for (int i = s->level - 1; i >= 0; i--)
        while (x->next[i] && pos + x->width[i] <= idx) {
            pos += x->width[i];
            x = x->next[i];
        }
    return pos == idx ? x : NULL;
}

static void level_histogram(const SkipList *s) {
    int hist[MAX_LEVEL + 1] = {0};
    for (SkipNode *x = s->head.next[0]; x; x = x->next[0]) hist[x->level]++;
    printf("  node levels:");
    for (int l = 1; l <= s->level; l++)
        if (hist[l]) printf(" L%d=%d", l, hist[l]);
    printf("\n");
}

static void print_range(SkipList *s, int lo, int hi) {
    printf("  keys in [%d, %d]:", lo, hi);
    for (SkipNode *x = sl_ceiling(s, lo); x && x->key <= hi; x = x->next[0]) printf(" %d:%d", x->key, x->value);
    printf("\n");
}

static void print_levels(const SkipList *s) {
    for (int i = s->level - 1; i >= 0; i--) {
        printf("  L%-2d head", i + 1);
        for (SkipNode *x = s->head.next[i]; x; x = x->next[i]) printf(" -> %d", x->key);
        printf("\n");
    }
}

static int cmp_int(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

int main(void) {
    printf("Skip list [%s]\n", NEPTUN);
    static SkipList s;
    sl_init(&s);
    int keys[] = {30, 10, 50, 20, 40, 70, 60, 5, 45, 25};
    for (int i = 0; i < 10; i++) sl_insert(&s, keys[i], keys[i] * 3);
    print_levels(&s);
    sl_insert(&s, 40, -1);
    printf("  update 40 -> value %d, size %d\n", sl_find(&s, 40)->value, s.size);
    print_range(&s, 18, 52);
    int probes[] = {4, 5, 26, 70, 99};
    for (int i = 0; i < 5; i++) {
        SkipNode *fl = sl_floor(&s, probes[i]);
        SkipNode *ce = sl_ceiling(&s, probes[i]);
        char fs[8], cs[8];
        if (fl) snprintf(fs, sizeof(fs), "%d", fl->key);
        else snprintf(fs, sizeof(fs), "none");
        if (ce) snprintf(cs, sizeof(cs), "%d", ce->key);
        else snprintf(cs, sizeof(cs), "none");
        printf("  key %2d: floor %-4s ceiling %-4s rank %d\n", probes[i], fs, cs, sl_rank(&s, probes[i]));
    }
    printf("  select: idx0=%d idx4=%d idx9=%d\n", sl_select(&s, 0)->key, sl_select(&s, 4)->key,
           sl_select(&s, 9)->key);
    sl_delete(&s, 30);
    sl_delete(&s, 5);
    printf("  after deleting 30 and 5: size %d, select idx0=%d idx3=%d, rank(50)=%d\n", s.size,
           sl_select(&s, 0)->key, sl_select(&s, 3)->key, sl_rank(&s, 50));

    /* random workload checked against a sorted array */
    static SkipList big;
    sl_init(&big);
    static int present[CAP];
    memset(present, 0, sizeof(present));
    unsigned x = 777u;
    int inserts = 0, deletes = 0;
    for (int op = 0; op < 30000; op++) {
        x = x * 1664525u + 1013904223u;
        int k = (int)((x >> 8) % 12000);
        if ((x >> 28) < 11) {
            if (sl_insert(&big, k, k)) {
                present[k] = 1;
                inserts++;
            }
        } else if (sl_delete(&big, k)) {
            present[k] = 0;
            deletes++;
        }
    }
    static int sorted[CAP];
    int m = 0;
    for (int k = 0; k < 12000; k++)
        if (present[k]) sorted[m++] = k;
    qsort(sorted, m, sizeof(int), cmp_int);
    int bad = 0;
    for (int i = 0; i < m; i++)
        if (sl_select(&big, i)->key != sorted[i] || sl_rank(&big, sorted[i]) != i) bad++;
    printf("random workload: %d inserts, %d deletes, size %d (array %d), mismatches %d\n", inserts, deletes,
           big.size, m, bad);
    level_histogram(&big);
    big.steps = 0;
    for (int i = 0; i < m; i++) sl_find(&big, sorted[i]);
    printf("  average links followed per search %.2f, log2(n) = %.2f, top level %d\n",
           (double)big.steps / m, log2((double)m), big.level);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
