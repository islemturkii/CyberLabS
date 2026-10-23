/* prog_070 - Memory allocators over a static arena (WYEM7U)
 * Three allocators manage their own byte arrays: a bump (arena) allocator
 * with mark/reset, a fixed-size block pool with an intrusive free list,
 * and a general first-fit/best-fit heap with boundary-tag headers,
 * block splitting and coalescing of free neighbours. A deterministic
 * workload measures external fragmentation, largest free block and
 * failed requests for each placement policy; a heap walker validates the
 * block chain after every phase. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

/* ---------------- bump allocator ---------------- */
typedef struct {
    unsigned char mem[4096];
    size_t used;
    size_t peak;
} Arena;

static void *arena_alloc(Arena *a, size_t n, size_t align) {
    size_t start = (a->used + align - 1) & ~(align - 1);
    if (start + n > sizeof(a->mem)) return NULL;
    a->used = start + n;
    if (a->used > a->peak) a->peak = a->used;
    return a->mem + start;
}

static size_t arena_mark(const Arena *a) { return a->used; }
static void arena_reset(Arena *a, size_t mark) { a->used = mark; }

/* ---------------- fixed block pool ---------------- */
#define BLOCK 32
#define NBLOCKS 64

typedef struct {
    unsigned char mem[BLOCK * NBLOCKS];
    void *free_list;
    int in_use;
} Pool;

static void pool_init(Pool *p) {
    p->free_list = NULL;
    p->in_use = 0;
    for (int i = NBLOCKS - 1; i >= 0; i--) {
        void **blk = (void **)(p->mem + i * BLOCK);
        *blk = p->free_list;            /* the free block stores the next pointer */
        p->free_list = blk;
    }
}

static void *pool_alloc(Pool *p) {
    if (!p->free_list) return NULL;
    void **blk = (void **)p->free_list;
    p->free_list = *blk;
    p->in_use++;
    return blk;
}

static void pool_free(Pool *p, void *ptr) {
    *(void **)ptr = p->free_list;
    p->free_list = ptr;
    p->in_use--;
}

/* ---------------- general heap with boundary tags ---------------- */
#define HEAP_SIZE 16384
#define ALIGN 16

typedef struct {
    uint32_t size;      /* total block size including header and footer */
    uint32_t free;
} Tag;

typedef struct {
    _Alignas(16) unsigned char mem[HEAP_SIZE];
    int best_fit;
    long failures;
    long splits;
    long merges;
} Heap;

static Tag *tag_at(Heap *h, uint32_t off) { return (Tag *)(h->mem + off); }

static void set_block(Heap *h, uint32_t off, uint32_t size, uint32_t is_free) {
    Tag *hd = tag_at(h, off);
    Tag *ft = tag_at(h, off + size - sizeof(Tag));
    hd->size = ft->size = size;
    hd->free = ft->free = is_free;
}

static void heap_init(Heap *h, int best_fit) {
    memset(h, 0, sizeof(*h));
    h->best_fit = best_fit;
    set_block(h, 0, HEAP_SIZE, 1);
}

static uint32_t round_up(uint32_t n) { return (n + ALIGN - 1) & ~(uint32_t)(ALIGN - 1); }

static void *heap_alloc(Heap *h, uint32_t n) {
    uint32_t need = round_up(n + 2 * sizeof(Tag));
    uint32_t off = 0, chosen = UINT32_MAX, chosen_size = UINT32_MAX;
    while (off < HEAP_SIZE) {
        Tag *t = tag_at(h, off);
        if (t->free && t->size >= need) {
            if (!h->best_fit) {
                chosen = off;
                chosen_size = t->size;
                break;
            }
            if (t->size < chosen_size) {
                chosen = off;
                chosen_size = t->size;
            }
        }
        off += t->size;
    }
    if (chosen == UINT32_MAX) {
        h->failures++;
        return NULL;
    }
    if (chosen_size - need >= 2 * ALIGN) {          /* split, keep the remainder free */
        set_block(h, chosen, need, 0);
        set_block(h, chosen + need, chosen_size - need, 1);
        h->splits++;
    } else {
        set_block(h, chosen, chosen_size, 0);
    }
    return h->mem + chosen + sizeof(Tag);
}

static void heap_free(Heap *h, void *ptr) {
    uint32_t off = (uint32_t)((unsigned char *)ptr - h->mem) - sizeof(Tag);
    uint32_t size = tag_at(h, off)->size;
    /* merge with the following block */
    if (off + size < HEAP_SIZE && tag_at(h, off + size)->free) {
        size += tag_at(h, off + size)->size;
        h->merges++;
    }
    /* merge with the preceding block using its footer */
    if (off > 0) {
        Tag *prev_footer = tag_at(h, off - sizeof(Tag));
        if (prev_footer->free) {
            off -= prev_footer->size;
            size += prev_footer->size;
            h->merges++;
        }
    }
    set_block(h, off, size, 1);
}

typedef struct {
    int blocks, free_blocks;
    uint32_t free_bytes, largest_free, used_bytes;
    int adjacent_free;      /* must be 0 if coalescing works */
    int ok;
} HeapStats;

static HeapStats heap_walk(Heap *h) {
    HeapStats s = {0, 0, 0, 0, 0, 0, 1};
    uint32_t off = 0;
    int prev_free = 0;
    while (off < HEAP_SIZE) {
        Tag *hd = tag_at(h, off);
        Tag *ft = tag_at(h, off + hd->size - sizeof(Tag));
        if (hd->size == 0 || hd->size != ft->size || hd->free != ft->free) {
            s.ok = 0;
            break;
        }
        s.blocks++;
        if (hd->free) {
            s.free_blocks++;
            s.free_bytes += hd->size;
            if (hd->size > s.largest_free) s.largest_free = hd->size;
            if (prev_free) s.adjacent_free++;
        } else {
            s.used_bytes += hd->size;
        }
        prev_free = hd->free;
        off += hd->size;
    }
    if (off != HEAP_SIZE) s.ok = 0;
    return s;
}

static void print_stats(const char *phase, HeapStats s) {
    double frag = s.free_bytes ? 100.0 * (1.0 - (double)s.largest_free / s.free_bytes) : 0.0;
    printf("    %-18s blocks %3d free %3d used %5u free %5u largest %5u frag %5.1f%% %s%s\n", phase, s.blocks,
           s.free_blocks, s.used_bytes, s.free_bytes, s.largest_free, frag, s.ok ? "valid" : "CORRUPT",
           s.adjacent_free ? " (uncoalesced!)" : "");
}

/* random interleaving of allocations (mostly small, some large) and frees */
static void workload(int best_fit) {
    static Heap h;
    heap_init(&h, best_fit);
    enum { SLOTS = 120 };
    void *ptr[SLOTS] = {0};
    uint32_t sizes[SLOTS] = {0};
    unsigned char fill[SLOTS] = {0};
    unsigned s = 1357u;
    long requests = 0, bytes_requested = 0;
    printf("  policy %s\n", best_fit ? "best fit" : "first fit");
    for (int op = 0; op < 6000; op++) {
        if (op == 3000) print_stats("after 3000 ops", heap_walk(&h));
        s = s * 1103515245u + 12345u;
        int slot = (int)((s >> 8) % SLOTS);
        if (ptr[slot]) {
            if ((s >> 20) % 100 < 45) {
                heap_free(&h, ptr[slot]);
                ptr[slot] = NULL;
            }
            continue;
        }
        uint32_t n = (s >> 24) % 10 < 8 ? 16 + (s >> 4) % 64 : 200 + (s >> 3) % 500;
        requests++;
        bytes_requested += n;
        ptr[slot] = heap_alloc(&h, n);
        if (ptr[slot]) {
            sizes[slot] = n;
            fill[slot] = (unsigned char)(op & 0xFF);
            memset(ptr[slot], fill[slot], n);
        }
    }
    print_stats("after 6000 ops", heap_walk(&h));
    printf("    requests %ld (%ld bytes), failures %ld, splits %ld, merges %ld\n", requests, bytes_requested,
           h.failures, h.splits, h.merges);
    int intact = 1;
    for (int i = 0; i < SLOTS; i++) {
        if (!ptr[i]) continue;
        for (uint32_t k = 0; k < sizes[i]; k++)
            if (((unsigned char *)ptr[i])[k] != fill[i]) intact = 0;
    }
    printf("    live blocks keep their contents: %s\n", intact ? "yes" : "NO");
    for (int i = 0; i < SLOTS; i++)
        if (ptr[i]) heap_free(&h, ptr[i]);
    print_stats("everything freed", heap_walk(&h));
}

int main(void) {
    printf("Memory allocators [%s]\n", NEPTUN);
    static Arena a;
    char *name = arena_alloc(&a, 7, 1);
    strcpy(name, NEPTUN);
    double *vec = arena_alloc(&a, 10 * sizeof(double), 8);
    for (int i = 0; i < 10; i++) vec[i] = i * 0.5;
    size_t mark = arena_mark(&a);
    for (int i = 0; i < 20; i++) arena_alloc(&a, 100, 16);
    printf("arena: string '%s' at offset 0, doubles at offset %ld, used %zu after scratch allocations\n", name,
           (long)((unsigned char *)vec - a.mem), a.used);
    arena_reset(&a, mark);
    printf("  reset to mark: used %zu, peak %zu, vec[9] still %.1f\n", a.used, a.peak, vec[9]);
    void *too_big = arena_alloc(&a, 5000, 1);
    printf("  5000-byte request: %s\n", too_big ? "granted" : "refused (arena exhausted)");

    static Pool p;
    pool_init(&p);
    void *blocks[NBLOCKS + 1];
    int got = 0;
    while ((blocks[got] = pool_alloc(&p)) != NULL) got++;
    printf("pool: %d blocks of %d bytes allocated, next request fails\n", got, BLOCK);
    for (int i = 0; i < got; i += 3) pool_free(&p, blocks[i]);
    printf("  freed every third block: %d in use\n", p.in_use);
    void *again = pool_alloc(&p);
    printf("  next allocation reuses block index %ld (LIFO free list)\n",
           (long)(((unsigned char *)again - p.mem) / BLOCK));

    printf("heap of %d bytes, boundary tags of %zu bytes, %d-byte alignment\n", HEAP_SIZE, sizeof(Tag), ALIGN);
    workload(0);
    workload(1);
    static Heap h;
    heap_init(&h, 0);
    void *x = heap_alloc(&h, 100), *y = heap_alloc(&h, 100), *z = heap_alloc(&h, 100);
    heap_free(&h, x);
    heap_free(&h, z);
    print_stats("x,z freed", heap_walk(&h));
    heap_free(&h, y);
    print_stats("y freed (2 merges)", heap_walk(&h));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
