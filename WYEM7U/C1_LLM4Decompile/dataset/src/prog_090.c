/* prog_090 - Discrete-event simulation of a bank with tellers (WYEM7U)
 * Customers arrive as a Poisson process and are served by c tellers with
 * exponential service times (an M/M/c queue). A binary-heap event list
 * drives arrivals and departures; statistics include average wait, time
 * in system, queue length (time-weighted), teller utilisation and the
 * waiting-time distribution. Results are compared with the Erlang C
 * formula, and a single shared queue is compared with one queue per
 * teller (random choice) and with join-the-shortest-queue. */
#include <stdio.h>
#include <math.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAX_EVENTS 4096
#define MAX_TELLERS 8
#define MAX_QUEUE 65536          /* circular buffer capacity per line */

typedef enum { ARRIVAL, DEPARTURE } EventType;

typedef struct {
    double time;
    EventType type;
    int teller;
} Event;

static Event heap[MAX_EVENTS];
static int heap_n;

static void heap_push(Event e) {
    int i = heap_n++;
    heap[i] = e;
    while (i > 0 && heap[(i - 1) / 2].time > heap[i].time) {
        Event t = heap[i];
        heap[i] = heap[(i - 1) / 2];
        heap[(i - 1) / 2] = t;
        i = (i - 1) / 2;
    }
}

static Event heap_pop(void) {
    Event top = heap[0];
    heap[0] = heap[--heap_n];
    int i = 0;
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < heap_n && heap[l].time < heap[m].time) m = l;
        if (r < heap_n && heap[r].time < heap[m].time) m = r;
        if (m == i) break;
        Event t = heap[i];
        heap[i] = heap[m];
        heap[m] = t;
        i = m;
    }
    return top;
}

static unsigned long long rng_state;

static double uniform01(void) {
    rng_state ^= rng_state >> 12;
    rng_state ^= rng_state << 25;
    rng_state ^= rng_state >> 27;
    return ((rng_state * 2685821657736338717ULL) >> 11) * (1.0 / 9007199254740992.0);
}

static double exponential(double rate) { return -log(1.0 - uniform01()) / rate; }

typedef enum { SHARED, RANDOM_LINE, SHORTEST_LINE } Discipline;

static const char *DISC_NAME[] = {"single shared line", "random line per teller", "join shortest line"};

typedef struct {
    double served, wait_sum, wait_sq, area_queue, area_system, busy_time[MAX_TELLERS];
    double service_sum;
    long hist[12];            /* waiting times in 2-minute bins, last bin open ended */
    double max_wait;
    long waited_over[3];      /* waits longer than 1, 5, 10 minutes */
    long waited_zero;
} Stats;

/* FIFO queues of arrival times; one per teller, or a single one (index 0) when shared */
static double qbuf[MAX_TELLERS][MAX_QUEUE];
static int qhead[MAX_TELLERS], qtail[MAX_TELLERS];

static int qlen(int q) { return qtail[q] - qhead[q]; }

static void simulate(int tellers, double lambda, double mu, long customers, Discipline d, Stats *st,
                     unsigned long long seed) {
    memset(st, 0, sizeof(*st));
    memset(qhead, 0, sizeof(qhead));
    memset(qtail, 0, sizeof(qtail));
    rng_state = seed;
    heap_n = 0;
    int busy[MAX_TELLERS] = {0};
    double busy_since[MAX_TELLERS] = {0};
    double now = 0, last = 0;
    long arrived = 0;
    heap_push((Event){exponential(lambda), ARRIVAL, -1});
    while (heap_n > 0) {
        Event e = heap_pop();
        int queued = 0, in_service = 0;
        for (int q = 0; q < tellers; q++) queued += qlen(q);
        for (int t = 0; t < tellers; t++) in_service += busy[t];
        st->area_queue += queued * (e.time - last);
        st->area_system += (queued + in_service) * (e.time - last);
        last = now = e.time;
        if (e.type == ARRIVAL) {
            arrived++;
            if (arrived < customers) heap_push((Event){now + exponential(lambda), ARRIVAL, -1});
            int line;
            if (d == SHARED) line = 0;
            else if (d == RANDOM_LINE) line = (int)(uniform01() * tellers);
            else {
                line = 0;
                for (int q = 1; q < tellers; q++)
                    if (qlen(q) + busy[q] < qlen(line) + busy[line]) line = q;
            }
            int free_teller = -1;
            if (d == SHARED) {
                for (int t = 0; t < tellers && free_teller < 0; t++)
                    if (!busy[t]) free_teller = t;
            } else if (!busy[line] && qlen(line) == 0) {
                free_teller = line;
            }
            if (free_teller >= 0) {
                busy[free_teller] = 1;
                busy_since[free_teller] = now;
                st->waited_zero++;
                st->served++;
                st->hist[0]++;
                double service = exponential(mu);
                st->service_sum += service;
                heap_push((Event){now + service, DEPARTURE, free_teller});
            } else {
                qbuf[line][qtail[line]++ % MAX_QUEUE] = now;
            }
        } else {
            int t = e.teller;
            int line = d == SHARED ? 0 : t;
            if (qlen(line) > 0) {
                double arrival_time = qbuf[line][qhead[line]++ % MAX_QUEUE];
                double w = now - arrival_time;
                st->wait_sum += w;
                st->wait_sq += w * w;
                if (w > st->max_wait) st->max_wait = w;
                if (w > 1) st->waited_over[0]++;
                if (w > 5) st->waited_over[1]++;
                if (w > 10) st->waited_over[2]++;
                st->served++;
                st->hist[(int)(w / 2) < 11 ? (int)(w / 2) : 11]++;
                double service = exponential(mu);
                st->service_sum += service;
                heap_push((Event){now + service, DEPARTURE, t});
            } else {
                busy[t] = 0;
                st->busy_time[t] += now - busy_since[t];
            }
        }
    }
    st->area_queue /= now;
    st->area_system /= now;
    for (int t = 0; t < tellers; t++) st->busy_time[t] /= now;
}

/* Erlang C: probability that an arriving customer has to wait in M/M/c */
static double erlang_c(int c, double lambda, double mu) {
    double a = lambda / mu, rho = a / c;
    double term = 1, sum = 1;
    for (int k = 1; k < c; k++) {
        term *= a / k;
        sum += term;
    }
    double last = term * a / c;               /* a^c / c! */
    double top = last / (1 - rho);
    return top / (sum + top);
}

static void report(int c, double lambda, double mu, Discipline d, long customers) {
    Stats st;
    simulate(c, lambda, mu, customers, d, &st, 0x9E3779B97F4A7C15ULL);
    double served = st.served;
    double mean_wait = st.wait_sum / served;
    double sd = sqrt(st.wait_sq / served - mean_wait * mean_wait);
    double util = 0;
    for (int t = 0; t < c; t++) util += st.busy_time[t];
    util /= c;
    printf("  %-24s Wq %.3f (sd %.3f, max %.2f)  Lq %.3f  util %.3f  P(wait=0) %.3f  P(W>5) %.4f\n",
           DISC_NAME[d], mean_wait, sd, st.max_wait, st.area_queue, util, st.waited_zero / served,
           st.waited_over[1] / served);
    if (d == SHARED) {
        /* Little's law: time-average number in system L equals lambda times mean time in system W */
        double w = mean_wait + st.service_sum / served;
        printf("    Little's law: L = %.3f, lambda * W = %.3f\n", st.area_system, lambda * w);
    }
    if (d == SHARED && c == 2) {
        printf("    waiting-time histogram (2-minute bins):\n");
        for (int b = 0; b < 12; b++) {
            if (b < 11) printf("      %2d-%-2d min %6.2f%% ", 2 * b, 2 * b + 2, 100.0 * st.hist[b] / served);
            else printf("      >= %2d min %6.2f%% ", 2 * b, 100.0 * st.hist[b] / served);
            for (int k = 0; k < (int)(60.0 * st.hist[b] / served); k++) putchar('#');
            printf("\n");
        }
    }
}


/* staffing: fewest tellers so that at most a target share waits longer than t minutes.
 * For M/M/c, P(W > t) = ErlangC * exp(-(c mu - lambda) t). */
static void staffing(double mu, double t, double target) {
    printf("staffing for P(wait > %.0f min) <= %.0f%% (service rate %.2f/min):\n", t, 100 * target, mu);
    double lambdas[] = {0.5, 1.0, 2.0, 4.0};
    for (int i = 0; i < 4; i++) {
        double lambda = lambdas[i];
        int c = (int)(lambda / mu) + 1;               /* stability needs c mu > lambda */
        double p;
        for (;; c++) {
            p = erlang_c(c, lambda, mu) * exp(-(c * mu - lambda) * t);
            if (p <= target) break;
        }
        printf("  %.1f arrivals/min (offered load %.1f erlangs): %2d tellers, P(wait > %.0f) = %.4f, utilisation %.2f\n",
               lambda, lambda / mu, c, t, p, lambda / (c * mu));
    }
}

int main(void) {
    printf("Bank queue simulation (M/M/c) [%s]\n", NEPTUN);
    double mu = 1.0 / 4.0;        /* a teller serves one customer every 4 minutes on average */
    int configs[][2] = {{1, 20}, {2, 35}, {3, 55}, {4, 85}};   /* tellers, arrivals per 100 minutes */
    for (int i = 0; i < 4; i++) {
        int c = configs[i][0];
        double lambda = configs[i][1] / 100.0;
        double rho = lambda / (c * mu);
        double pw = erlang_c(c, lambda, mu);
        double wq = pw / (c * mu - lambda);
        printf("c=%d tellers, lambda=%.2f/min, mu=%.2f/min, utilisation rho=%.3f\n", c, lambda, mu, rho);
        printf("  Erlang C theory: P(wait) %.4f, Wq %.3f min, Lq %.3f\n", pw, wq, lambda * wq);
        report(c, lambda, mu, SHARED, 200000);
        if (c > 1) {
            report(c, lambda, mu, RANDOM_LINE, 200000);
            report(c, lambda, mu, SHORTEST_LINE, 200000);
        }
    }
    printf("heavy traffic for 2 tellers (Wq grows like 1/(1-rho)):\n");
    for (int pct = 50; pct <= 95; pct += 15) {
        double lambda = 2 * mu * pct / 100.0;
        double pw = erlang_c(2, lambda, mu);
        Stats st;
        simulate(2, lambda, mu, 300000, SHARED, &st, 12345ULL);
        printf("  rho=%.2f: simulated Wq %.3f, theory %.3f\n", pct / 100.0, st.wait_sum / st.served,
               pw / (2 * mu - lambda));
    }
    staffing(mu, 2.0, 0.2);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
