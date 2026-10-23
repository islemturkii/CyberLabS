/* prog_066 - Cache replacement policies (WYEM7U)
 * An O(1) LRU cache built from a chained hash table and a doubly linked
 * recency list, plus FIFO, CLOCK (second chance), LFU and Belady's
 * optimal policy on page-reference traces. Prints hit ratios, shows
 * Belady's anomaly for FIFO (more frames, more faults) and checks that
 * LRU never exhibits it (stack property). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAX_FRAMES 64
#define BUCKETS 101

typedef struct Node {
    int key;
    int value;
    struct Node *prev, *next;     /* recency list */
    struct Node *chain;           /* hash bucket chain */
} Node;

typedef struct {
    int capacity;
    int size;
    Node *bucket[BUCKETS];
    Node head;                    /* sentinel: head.next = most recent */
    Node pool[MAX_FRAMES];
    int pool_used;
    Node *free_list;
    long hits, misses, evictions;
} Lru;

static void lru_init(Lru *c, int capacity) {
    memset(c, 0, sizeof(*c));
    c->capacity = capacity;
    c->head.next = c->head.prev = &c->head;
}

static unsigned hash_key(int k) { return (unsigned)(k * 2654435761u) % BUCKETS; }

static void list_unlink(Node *n) {
    n->prev->next = n->next;
    n->next->prev = n->prev;
}

static void list_push_front(Lru *c, Node *n) {
    n->next = c->head.next;
    n->prev = &c->head;
    c->head.next->prev = n;
    c->head.next = n;
}

static Node *bucket_find(Lru *c, int key) {
    for (Node *n = c->bucket[hash_key(key)]; n; n = n->chain)
        if (n->key == key) return n;
    return NULL;
}

static void bucket_remove(Lru *c, Node *target) {
    Node **pp = &c->bucket[hash_key(target->key)];
    while (*pp && *pp != target) pp = &(*pp)->chain;
    if (*pp) *pp = target->chain;
}

static Node *alloc_node(Lru *c) {
    if (c->free_list) {
        Node *n = c->free_list;
        c->free_list = n->chain;
        return n;
    }
    return &c->pool[c->pool_used++];
}

static int lru_get(Lru *c, int key, int *value) {
    Node *n = bucket_find(c, key);
    if (!n) {
        c->misses++;
        return 0;
    }
    c->hits++;
    list_unlink(n);
    list_push_front(c, n);
    *value = n->value;
    return 1;
}

static void lru_put(Lru *c, int key, int value) {
    Node *n = bucket_find(c, key);
    if (n) {
        n->value = value;
        list_unlink(n);
        list_push_front(c, n);
        return;
    }
    if (c->size == c->capacity) {
        Node *victim = c->head.prev;      /* least recently used */
        list_unlink(victim);
        bucket_remove(c, victim);
        victim->chain = c->free_list;
        c->free_list = victim;
        c->size--;
        c->evictions++;
    }
    n = alloc_node(c);
    n->key = key;
    n->value = value;
    unsigned h = hash_key(key);
    n->chain = c->bucket[h];
    c->bucket[h] = n;
    list_push_front(c, n);
    c->size++;
}

static void lru_dump(const Lru *c) {
    printf("    recency (new -> old):");
    for (const Node *n = c->head.next; n != &c->head; n = n->next) printf(" %d=%d", n->key, n->value);
    printf("\n");
}

/* ---- array-based simulators for the other policies ---- */

static int find_frame(const int *frames, int n, int page) {
    for (int i = 0; i < n; i++)
        if (frames[i] == page) return i;
    return -1;
}

static int faults_fifo(const int *ref, int len, int nf) {
    int frames[MAX_FRAMES], used = 0, next = 0, faults = 0;
    for (int i = 0; i < len; i++) {
        if (find_frame(frames, used, ref[i]) >= 0) continue;
        faults++;
        if (used < nf) frames[used++] = ref[i];
        else {
            frames[next] = ref[i];
            next = (next + 1) % nf;
        }
    }
    return faults;
}

static int faults_lru(const int *ref, int len, int nf) {
    Lru c;
    lru_init(&c, nf);
    int v;
    for (int i = 0; i < len; i++)
        if (!lru_get(&c, ref[i], &v)) lru_put(&c, ref[i], ref[i] * 10);
    return (int)c.misses;
}

static int faults_clock(const int *ref, int len, int nf) {
    int frames[MAX_FRAMES], refbit[MAX_FRAMES], used = 0, hand = 0, faults = 0;
    for (int i = 0; i < len; i++) {
        int f = find_frame(frames, used, ref[i]);
        if (f >= 0) {
            refbit[f] = 1;
            continue;
        }
        faults++;
        if (used < nf) {
            frames[used] = ref[i];
            refbit[used++] = 1;
            continue;
        }
        while (refbit[hand]) {
            refbit[hand] = 0;           /* second chance */
            hand = (hand + 1) % nf;
        }
        frames[hand] = ref[i];
        refbit[hand] = 1;
        hand = (hand + 1) % nf;
    }
    return faults;
}

static int faults_lfu(const int *ref, int len, int nf) {
    int frames[MAX_FRAMES], count[MAX_FRAMES], since[MAX_FRAMES], used = 0, faults = 0;
    for (int i = 0; i < len; i++) {
        int f = find_frame(frames, used, ref[i]);
        if (f >= 0) {
            count[f]++;
            continue;
        }
        faults++;
        int slot = used;
        if (used < nf) used++;
        else {
            slot = 0;   /* lowest count, ties broken by oldest arrival */
            for (int k = 1; k < nf; k++)
                if (count[k] < count[slot] || (count[k] == count[slot] && since[k] < since[slot])) slot = k;
        }
        frames[slot] = ref[i];
        count[slot] = 1;
        since[slot] = i;
    }
    return faults;
}

/* Belady: evict the page whose next use is farthest in the future */
static int faults_opt(const int *ref, int len, int nf) {
    int frames[MAX_FRAMES], used = 0, faults = 0;
    for (int i = 0; i < len; i++) {
        if (find_frame(frames, used, ref[i]) >= 0) continue;
        faults++;
        if (used < nf) {
            frames[used++] = ref[i];
            continue;
        }
        int victim = 0, farthest = -1;
        for (int k = 0; k < nf; k++) {
            int next = len;
            for (int j = i + 1; j < len; j++)
                if (ref[j] == frames[k]) {
                    next = j;
                    break;
                }
            if (next > farthest) {
                farthest = next;
                victim = k;
            }
        }
        frames[victim] = ref[i];
    }
    return faults;
}

typedef int (*Policy)(const int *, int, int);

static void compare(const char *title, const int *ref, int len, int nf_lo, int nf_hi) {
    struct {
        const char *name;
        Policy p;
    } pol[] = {{"OPT", faults_opt}, {"LRU", faults_lru}, {"CLOCK", faults_clock}, {"FIFO", faults_fifo},
               {"LFU", faults_lfu}};
    printf("%s (%d references)\n  frames", title, len);
    for (int k = 0; k < 5; k++) printf(" %7s", pol[k].name);
    printf("\n");
    for (int nf = nf_lo; nf <= nf_hi; nf++) {
        printf("  %6d", nf);
        for (int k = 0; k < 5; k++) printf(" %7d", pol[k].p(ref, len, nf));
        printf("\n");
    }
}

int main(void) {
    printf("Cache replacement [%s]\n", NEPTUN);
    Lru c;
    lru_init(&c, 3);
    int v;
    lru_put(&c, 1, 100);
    lru_put(&c, 2, 200);
    lru_put(&c, 3, 300);
    lru_dump(&c);
    int got = lru_get(&c, 1, &v);
    printf("  get(1) -> %s %d\n", got ? "hit" : "miss", got ? v : -1);
    lru_put(&c, 4, 400);
    printf("  put(4) evicts the least recent key (2)\n");
    lru_dump(&c);
    got = lru_get(&c, 2, &v);
    printf("  get(2) -> %s\n", got ? "hit" : "miss");
    lru_put(&c, 3, 333);
    lru_dump(&c);
    printf("  hits %ld misses %ld evictions %ld\n", c.hits, c.misses, c.evictions);

    int belady[] = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    compare("classic trace 1 2 3 4 1 2 5 1 2 3 4 5", belady, 12, 1, 5);
    printf("  FIFO with 3 frames: %d faults, with 4 frames: %d faults -> %s\n", faults_fifo(belady, 12, 3),
           faults_fifo(belady, 12, 4), faults_fifo(belady, 12, 4) > faults_fifo(belady, 12, 3) ?
           "Belady's anomaly" : "no anomaly");

    static int trace[3000];
    unsigned s = 8080u;
    int phase_base = 0;
    for (int i = 0; i < 3000; i++) {
        if (i % 500 == 0) phase_base = (i / 500) * 7;            /* locality shifts every 500 refs */
        s = s * 1103515245u + 12345u;
        int r = (int)((s >> 16) % 100);
        trace[i] = r < 85 ? phase_base + (int)((s >> 8) % 10) : (int)((s >> 4) % 60);
    }
    compare("phased locality trace", trace, 3000, 4, 14);
    int anomalies = 0;
    for (int nf = 1; nf < 20; nf++)
        if (faults_lru(trace, 3000, nf + 1) > faults_lru(trace, 3000, nf)) anomalies++;
    printf("LRU monotonicity check over 1..20 frames: %d violations (stack algorithm)\n", anomalies);
    double hr = 1.0 - faults_lru(trace, 3000, 10) / 3000.0;
    printf("LRU hit ratio with 10 frames: %.2f%%\n", 100 * hr);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
