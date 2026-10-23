/* prog_005 - Round-robin CPU scheduler simulation (WYEM7U)
 * A circular ready queue drives a time-sliced scheduler; the program
 * compares quantum sizes and reports waiting/turnaround statistics. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXP 16
#define QCAP 64

typedef struct {
    int pid;
    int arrival;
    int burst;
    int remaining;
    int start;
    int finish;
    int responded;
} Process;

typedef struct {
    int slots[QCAP];
    int head, tail, count;
} RingQueue;

static void rq_init(RingQueue *q) { q->head = q->tail = q->count = 0; }

static int rq_empty(const RingQueue *q) { return q->count == 0; }

static int rq_push(RingQueue *q, int v) {
    if (q->count == QCAP) return 0;
    q->slots[q->tail] = v;
    q->tail = (q->tail + 1) % QCAP;
    q->count++;
    return 1;
}

static int rq_pop(RingQueue *q) {
    int v = q->slots[q->head];
    q->head = (q->head + 1) % QCAP;
    q->count--;
    return v;
}

static void reset_processes(Process *p, int n) {
    for (int i = 0; i < n; i++) {
        p[i].remaining = p[i].burst;
        p[i].start = -1;
        p[i].finish = 0;
        p[i].responded = 0;
    }
}

static void admit_arrivals(Process *p, int n, int now, int *admitted, RingQueue *q) {
    for (int i = 0; i < n; i++) {
        if (!admitted[i] && p[i].arrival <= now) {
            admitted[i] = 1;
            rq_push(q, i);
        }
    }
}

static int all_done(const Process *p, int n) {
    for (int i = 0; i < n; i++) if (p[i].remaining > 0) return 0;
    return 1;
}

static int run_round_robin(Process *p, int n, int quantum, char *gantt, int gcap) {
    RingQueue q;
    rq_init(&q);
    int admitted[MAXP] = {0};
    int now = 0, switches = 0, glen = 0, last = -1;
    reset_processes(p, n);
    admit_arrivals(p, n, now, admitted, &q);
    while (!all_done(p, n)) {
        if (rq_empty(&q)) {
            now++;
            if (glen < gcap - 1) gantt[glen++] = '.';
            admit_arrivals(p, n, now, admitted, &q);
            continue;
        }
        int i = rq_pop(&q);
        if (p[i].start < 0) p[i].start = now;
        if (last != -1 && last != i) switches++;
        last = i;
        int slice = p[i].remaining < quantum ? p[i].remaining : quantum;
        for (int t = 0; t < slice; t++) {
            if (glen < gcap - 1) gantt[glen++] = (char)('A' + p[i].pid - 1);
            now++;
            admit_arrivals(p, n, now, admitted, &q);
        }
        p[i].remaining -= slice;
        if (p[i].remaining > 0) rq_push(&q, i);
        else p[i].finish = now;
    }
    gantt[glen] = '\0';
    return switches;
}

static void run_fcfs(Process *p, int n) {
    int order[MAXP];
    for (int i = 0; i < n; i++) order[i] = i;
    for (int i = 1; i < n; i++) {
        int k = order[i], j = i - 1;
        while (j >= 0 && p[order[j]].arrival > p[k].arrival) { order[j + 1] = order[j]; j--; }
        order[j + 1] = k;
    }
    reset_processes(p, n);
    int now = 0;
    for (int k = 0; k < n; k++) {
        Process *pr = &p[order[k]];
        if (now < pr->arrival) now = pr->arrival;
        pr->start = now;
        now += pr->burst;
        pr->finish = now;
        pr->remaining = 0;
    }
}

static void stats(const char *label, const Process *p, int n) {
    double wait = 0, tat = 0, resp = 0;
    int makespan = 0;
    for (int i = 0; i < n; i++) {
        int t = p[i].finish - p[i].arrival;
        tat += t;
        wait += t - p[i].burst;
        resp += p[i].start - p[i].arrival;
        if (p[i].finish > makespan) makespan = p[i].finish;
    }
    printf("%-14s avg_wait=%6.2f avg_tat=%6.2f avg_resp=%6.2f makespan=%d\n",
           label, wait / n, tat / n, resp / n, makespan);
}

static void table(const Process *p, int n) {
    printf("  pid arr burst start finish wait\n");
    for (int i = 0; i < n; i++) {
        int t = p[i].finish - p[i].arrival;
        printf("  %3d %3d %5d %5d %6d %4d\n", p[i].pid, p[i].arrival, p[i].burst,
               p[i].start, p[i].finish, t - p[i].burst);
    }
}

static int best_quantum(Process *p, int n, int lo, int hi) {
    char g[512];
    int best_q = lo;
    double best_wait = 1e18;
    for (int q = lo; q <= hi; q++) {
        run_round_robin(p, n, q, g, sizeof(g));
        double w = 0;
        for (int i = 0; i < n; i++) w += (p[i].finish - p[i].arrival) - p[i].burst;
        if (w < best_wait) { best_wait = w; best_q = q; }
    }
    return best_q;
}

/* non-preemptive shortest job first */
static void run_sjf(Process *p, int n) {
    int done[MAXP] = {0};
    reset_processes(p, n);
    int now = 0, finished = 0;
    while (finished < n) {
        int pick = -1;
        for (int i = 0; i < n; i++) {
            if (done[i] || p[i].arrival > now) continue;
            if (pick < 0 || p[i].burst < p[pick].burst ||
                (p[i].burst == p[pick].burst && p[i].arrival < p[pick].arrival)) pick = i;
        }
        if (pick < 0) { now++; continue; }
        p[pick].start = now;
        now += p[pick].burst;
        p[pick].finish = now;
        p[pick].remaining = 0;
        done[pick] = 1;
        finished++;
    }
}

/* preemptive shortest remaining time first, 1-unit steps */
static int run_srtf(Process *p, int n, char *gantt, int gcap) {
    reset_processes(p, n);
    int now = 0, glen = 0, last = -1, preemptions = 0;
    while (!all_done(p, n)) {
        int pick = -1;
        for (int i = 0; i < n; i++) {
            if (p[i].remaining <= 0 || p[i].arrival > now) continue;
            if (pick < 0 || p[i].remaining < p[pick].remaining) pick = i;
        }
        if (pick < 0) {
            if (glen < gcap - 1) gantt[glen++] = '.';
            now++;
            continue;
        }
        if (last >= 0 && last != pick && p[last].remaining > 0) preemptions++;
        if (p[pick].start < 0) p[pick].start = now;
        if (glen < gcap - 1) gantt[glen++] = (char)('A' + p[pick].pid - 1);
        p[pick].remaining--;
        now++;
        if (p[pick].remaining == 0) p[pick].finish = now;
        last = pick;
    }
    gantt[glen] = '\0';
    return preemptions;
}

static double cpu_utilisation(const Process *p, int n) {
    int busy = 0, end = 0;
    for (int i = 0; i < n; i++) {
        busy += p[i].burst;
        if (p[i].finish > end) end = p[i].finish;
    }
    return end ? 100.0 * busy / end : 0.0;
}

int main(void) {
    printf("Round-robin CPU scheduler [%s]\n", NEPTUN);
    Process procs[] = {
        {1, 0, 7, 0, 0, 0, 0}, {2, 1, 4, 0, 0, 0, 0}, {3, 2, 9, 0, 0, 0, 0},
        {4, 3, 2, 0, 0, 0, 0}, {5, 6, 5, 0, 0, 0, 0}, {6, 8, 3, 0, 0, 0, 0},
        {7, 14, 6, 0, 0, 0, 0}
    };
    int n = (int)(sizeof(procs) / sizeof(procs[0]));
    char gantt[512];

    int quanta[] = {1, 2, 4, 8};
    for (int k = 0; k < 4; k++) {
        int sw = run_round_robin(procs, n, quanta[k], gantt, sizeof(gantt));
        char label[32];
        snprintf(label, sizeof(label), "RR q=%d", quanta[k]);
        stats(label, procs, n);
        printf("  gantt: %s\n  context switches: %d\n", gantt, sw);
    }
    run_round_robin(procs, n, 3, gantt, sizeof(gantt));
    printf("detail for RR q=3\n");
    table(procs, n);

    run_fcfs(procs, n);
    stats("FCFS", procs, n);
    table(procs, n);

    run_sjf(procs, n);
    stats("SJF", procs, n);
    printf("  utilisation: %.1f%%\n", cpu_utilisation(procs, n));

    int pre = run_srtf(procs, n, gantt, sizeof(gantt));
    stats("SRTF", procs, n);
    printf("  gantt: %s\n  preemptions: %d\n", gantt, pre);
    table(procs, n);

    int bq = best_quantum(procs, n, 1, 10);
    printf("quantum minimising total wait in [1,10]: %d\n", bq);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
