/* prog_069 - Ring buffer and a simulated producer/consumer system (WYEM7U)
 * A power-of-two ring buffer with free-running head/tail counters (no
 * wasted slot), bulk read/write with wrap-around, and overwrite mode.
 * A discrete-time simulation drives producers and consumers with
 * different rates and burst patterns through the buffer, modelling
 * blocking, dropping and overwriting back-pressure strategies, and
 * reports throughput, drops, occupancy histogram and latency. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define CAPACITY 16          /* must be a power of two */
#define MASK (CAPACITY - 1)

typedef struct {
    int stamp;               /* tick at which the item was produced */
    int producer;
    int seq;
} Item;

typedef struct {
    Item slot[CAPACITY];
    unsigned int head;       /* next write position (free running) */
    unsigned int tail;       /* next read position (free running) */
    long overwritten;
} Ring;

static void ring_init(Ring *r) { memset(r, 0, sizeof(*r)); }

static unsigned int ring_count(const Ring *r) { return r->head - r->tail; }   /* wraps correctly */

static int ring_full(const Ring *r) { return ring_count(r) == CAPACITY; }

static int ring_empty(const Ring *r) { return r->head == r->tail; }

static int ring_push(Ring *r, Item it) {
    if (ring_full(r)) return 0;
    r->slot[r->head & MASK] = it;
    r->head++;
    return 1;
}

static void ring_push_overwrite(Ring *r, Item it) {
    if (ring_full(r)) {
        r->tail++;            /* drop the oldest */
        r->overwritten++;
    }
    r->slot[r->head & MASK] = it;
    r->head++;
}

static int ring_pop(Ring *r, Item *out) {
    if (ring_empty(r)) return 0;
    *out = r->slot[r->tail & MASK];
    r->tail++;
    return 1;
}

/* copies up to n items in at most two memcpy calls (the wrap point splits the copy) */
static int ring_write_bulk(Ring *r, const Item *src, int n) {
    int space = CAPACITY - (int)ring_count(r);
    if (n > space) n = space;
    int start = (int)(r->head & MASK);
    int first = n < CAPACITY - start ? n : CAPACITY - start;
    memcpy(&r->slot[start], src, first * sizeof(Item));
    memcpy(&r->slot[0], src + first, (n - first) * sizeof(Item));
    r->head += n;
    return n;
}

static int ring_read_bulk(Ring *r, Item *dst, int n) {
    int avail = (int)ring_count(r);
    if (n > avail) n = avail;
    int start = (int)(r->tail & MASK);
    int first = n < CAPACITY - start ? n : CAPACITY - start;
    memcpy(dst, &r->slot[start], first * sizeof(Item));
    memcpy(dst + first, &r->slot[0], (n - first) * sizeof(Item));
    r->tail += n;
    return n;
}

static void ring_show(const char *label, const Ring *r) {
    printf("  %-26s count %2u head %u tail %u :", label, ring_count(r), r->head, r->tail);
    for (unsigned int i = r->tail; i != r->head; i++) printf(" %d", r->slot[i & MASK].seq);
    printf("\n");
}

typedef enum { BLOCK, DROP, OVERWRITE } Strategy;

static const char *STRATEGY_NAME[] = {"block", "drop newest", "overwrite oldest"};

typedef struct {
    int period;      /* produces a burst every `period` ticks */
    int burst;       /* items per burst */
    int offset;
    int seq;
    int pending;     /* items waiting because the buffer was full (blocking mode) */
    long produced;
    long dropped;
    long blocked_ticks;
} Producer;

typedef struct {
    int period;      /* consumes up to `batch` items every `period` ticks */
    int batch;
    long consumed;
    long latency_sum;
    int latency_max;
    int last_seq[3];         /* last sequence number seen from each producer */
    long gaps;               /* items missing between consecutive sequence numbers */
    long out_of_order;
    long per_producer[3];
} Consumer;

/* per-producer FIFO check: sequence numbers must increase; skipped numbers were lost */
static void check_order(Consumer *c, const Item *it) {
    int p = it->producer;
    if (it->seq <= c->last_seq[p]) c->out_of_order++;
    else c->gaps += it->seq - c->last_seq[p] - 1;
    c->last_seq[p] = it->seq;
    c->per_producer[p]++;
}

static unsigned int sim_seed;

static int jitter(void) {
    sim_seed = sim_seed * 1103515245u + 12345u;
    return (int)((sim_seed >> 16) % 3);
}

static void simulate(Strategy st, int ticks, int consumer_period) {
    Ring r;
    ring_init(&r);
    sim_seed = 4242u;
    Producer prod[3] = {{3, 2, 0, 0, 0, 0, 0, 0}, {5, 4, 1, 0, 0, 0, 0, 0}, {11, 9, 4, 0, 0, 0, 0, 0}};
    Consumer cons;
    memset(&cons, 0, sizeof(cons));
    cons.period = consumer_period;
    cons.batch = 3;
    for (int p = 0; p < 3; p++) cons.last_seq[p] = -1;
    long occupancy_hist[CAPACITY + 1] = {0};
    for (int t = 0; t < ticks; t++) {
        for (int p = 0; p < 3; p++) {
            Producer *pr = &prod[p];
            if ((t + pr->offset) % pr->period == 0) pr->pending += pr->burst + (jitter() == 0 ? 1 : 0);
            while (pr->pending > 0) {
                Item it = {t, p, pr->seq};
                if (st == OVERWRITE) {
                    ring_push_overwrite(&r, it);
                } else if (!ring_push(&r, it)) {
                    if (st == DROP) {
                        pr->dropped += pr->pending;
                        pr->seq += pr->pending;
                        pr->pending = 0;
                    } else {
                        pr->blocked_ticks++;
                    }
                    break;
                }
                pr->seq++;
                pr->produced++;
                pr->pending--;
            }
        }
        if (t % cons.period == 0) {
            Item batch[8];
            int got = ring_read_bulk(&r, batch, cons.batch);
            for (int i = 0; i < got; i++) {
                int lat = t - batch[i].stamp;
                cons.latency_sum += lat;
                if (lat > cons.latency_max) cons.latency_max = lat;
                check_order(&cons, &batch[i]);
            }
            cons.consumed += got;
        }
        occupancy_hist[ring_count(&r)]++;
    }
    long produced = 0, dropped = 0, blocked = 0, backlog = 0;
    for (int p = 0; p < 3; p++) {
        produced += prod[p].produced;
        dropped += prod[p].dropped;
        blocked += prod[p].blocked_ticks;
        backlog += prod[p].pending;
    }
    printf("strategy %-16s consumer every %d tick(s): produced %ld consumed %ld dropped %ld overwritten %ld\n",
           STRATEGY_NAME[st], consumer_period, produced, cons.consumed, dropped, r.overwritten);
    printf("  producer blocked ticks %ld, still waiting %ld, in buffer %u, mean latency %.2f max %d\n", blocked,
           backlog, ring_count(&r), cons.consumed ? (double)cons.latency_sum / cons.consumed : 0.0,
           cons.latency_max);
    long conserved = cons.consumed + ring_count(&r) + r.overwritten;
    printf("  conservation: consumed + buffered + overwritten = %ld (produced %ld) %s\n", conserved, produced,
           conserved == produced ? "ok" : "MISMATCH");
    printf("  FIFO per producer: %ld out-of-order, %ld sequence gaps; consumed per producer %ld/%ld/%ld\n",
           cons.out_of_order, cons.gaps, cons.per_producer[0], cons.per_producer[1], cons.per_producer[2]);
    printf("  occupancy at end of tick:");
    for (int lo = 0; lo < CAPACITY; lo += 4) {
        long sum = 0;
        for (int k = lo; k < lo + 4; k++) sum += occupancy_hist[k];
        printf(" %d-%d:%.1f%%", lo, lo + 3, 100.0 * sum / ticks);
    }
    printf(" full:%.1f%%\n", 100.0 * occupancy_hist[CAPACITY] / ticks);
}

int main(void) {
    printf("Ring buffer [%s]\n", NEPTUN);
    Ring r;
    ring_init(&r);
    for (int i = 0; i < 10; i++) {
        Item it = {0, 0, i};
        ring_push(&r, it);
    }
    ring_show("pushed 0..9", &r);
    Item out[CAPACITY];
    int n = ring_read_bulk(&r, out, 7);
    printf("  bulk read %d items, first %d last %d\n", n, out[0].seq, out[n - 1].seq);
    Item batch[14];
    for (int i = 0; i < 14; i++) batch[i].seq = 100 + i;
    n = ring_write_bulk(&r, batch, 14);
    ring_show("bulk write of 14 (wraps)", &r);
    printf("  bulk write accepted %d of 14 (space was 13), full=%d\n", n, ring_full(&r));
    Item extra = {0, 0, 999};
    printf("  push when full -> %s\n", ring_push(&r, extra) ? "accepted" : "rejected");
    ring_push_overwrite(&r, extra);
    ring_show("overwrite push of 999", &r);
    Item it;
    int popped = 0;
    while (ring_pop(&r, &it)) popped++;
    printf("  drained %d items, empty=%d\n", popped, ring_empty(&r));

    /* counter wrap-around: start near UINT_MAX so head overflows during the test */
    ring_init(&r);
    r.head = r.tail = 0xFFFFFFF8u;
    for (int i = 0; i < 12; i++) {
        Item w = {0, 0, i};
        ring_push(&r, w);
    }
    ring_show("counters across 2^32", &r);
    /* head has wrapped past zero while tail has not: unsigned subtraction still gives the count */
    unsigned int h = r.head, t = r.tail;
    printf("  head - tail = %u - %u = %u (mod 2^32)\n", h, t, h - t);
    int drained = 0;
    while (ring_pop(&r, &it)) drained++;
    printf("  drained %d items across the wrap, tail now %u\n", drained, r.tail);

    for (int cp = 1; cp <= 2; cp++) {
        simulate(BLOCK, 3000, cp);
        simulate(DROP, 3000, cp);
        simulate(OVERWRITE, 3000, cp);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
