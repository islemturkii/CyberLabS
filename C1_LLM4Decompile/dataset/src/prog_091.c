/* prog_091 - Multi-level parking garage manager (WYEM7U)
 * Levels contain spots of three sizes (motorbike, compact, large). Vehicles
 * are assigned the smallest fitting spot closest to the entrance using a
 * per-level, per-size min-heap of free spot numbers. Tickets record entry
 * times; fees follow a tariff with a free first 15 minutes, hourly rates,
 * a daily cap and a lost-ticket charge. A day of arrivals and departures
 * is replayed from a deterministic schedule; reports cover occupancy by
 * hour, rejected vehicles, revenue by vehicle type and average stay. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

typedef enum { BIKE, CAR, VAN, NTYPES } VType;
typedef enum { SPOT_SMALL, SPOT_COMPACT, SPOT_LARGE, NSIZES } SpotSize;

static const char *VNAME[NTYPES] = {"bike", "car", "van"};
static const char *SNAME[NSIZES] = {"small", "compact", "large"};

#define LEVELS 3
#define MAX_SPOTS 64
#define MAX_TICKETS 1024

typedef struct {
    int heap[MAX_SPOTS];
    int n;
} FreeHeap;

typedef struct {
    int spots_of_size[NSIZES];
    FreeHeap free[NSIZES];
    int occupied;
    int capacity;
} Level;

typedef struct {
    int id;
    VType type;
    char plate[10];
    int level;
    SpotSize size;
    int spot;
    int entry_min;
    int exit_min;
    int fee;
    int active;
} Ticket;

static Level levels[LEVELS];
static Ticket tickets[MAX_TICKETS];
static int nticket;
static int rejected[NTYPES];
static int revenue[NTYPES];
static long stay_sum[NTYPES];
static int stays[NTYPES];

static void heap_push(FreeHeap *h, int v) {
    int i = h->n++;
    h->heap[i] = v;
    while (i > 0 && h->heap[(i - 1) / 2] > h->heap[i]) {
        int t = h->heap[i];
        h->heap[i] = h->heap[(i - 1) / 2];
        h->heap[(i - 1) / 2] = t;
        i = (i - 1) / 2;
    }
}

static int heap_pop(FreeHeap *h) {
    int top = h->heap[0];
    h->heap[0] = h->heap[--h->n];
    int i = 0;
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < h->n && h->heap[l] < h->heap[m]) m = l;
        if (r < h->n && h->heap[r] < h->heap[m]) m = r;
        if (m == i) return top;
        int t = h->heap[i];
        h->heap[i] = h->heap[m];
        h->heap[m] = t;
        i = m;
    }
}

static void garage_init(void) {
    int layout[LEVELS][NSIZES] = {{6, 10, 4}, {4, 14, 2}, {0, 12, 6}};
    for (int l = 0; l < LEVELS; l++) {
        memset(&levels[l], 0, sizeof(Level));
        int spot = 1;
        for (int s = 0; s < NSIZES; s++) {
            levels[l].spots_of_size[s] = layout[l][s];
            for (int k = 0; k < layout[l][s]; k++) heap_push(&levels[l].free[s], spot++);
            levels[l].capacity += layout[l][s];
        }
    }
}

/* a vehicle fits its own size class or any larger one */
static SpotSize smallest_size_for(VType t) { return (SpotSize)t; }

static int park(VType type, const char *plate, int now) {
    for (int s = smallest_size_for(type); s < NSIZES; s++)
        for (int l = 0; l < LEVELS; l++) {
            if (levels[l].free[s].n == 0) continue;
            Ticket *tk = &tickets[nticket];
            tk->id = nticket + 1;
            tk->type = type;
            snprintf(tk->plate, sizeof(tk->plate), "%s", plate);
            tk->level = l;
            tk->size = (SpotSize)s;
            tk->spot = heap_pop(&levels[l].free[s]);
            tk->entry_min = now;
            tk->active = 1;
            levels[l].occupied++;
            return nticket++;
        }
    rejected[type]++;
    return -1;
}

/* tariff in cents: first 15 minutes free, then per started hour up to a daily cap;
 * vans pay 1.5x the car rate; every complete 24 hours costs one cap; lost ticket is a flat charge */
static int hourly_rate(VType type) {
    static const int car_rate[NTYPES] = {100, 250, 250};
    return type == VAN ? car_rate[type] * 3 / 2 : car_rate[type];
}

static int daily_cap(VType type) {
    static const int cap[NTYPES] = {600, 1800, 2700};
    return cap[type];
}

static int compute_fee(VType type, int minutes, int lost) {
    if (lost) return 4000;
    if (minutes <= 15) return 0;
    int days = minutes / (24 * 60);
    int rest = minutes % (24 * 60);
    int rest_fee = (rest + 59) / 60 * hourly_rate(type);
    if (rest_fee > daily_cap(type)) rest_fee = daily_cap(type);
    return days * daily_cap(type) + rest_fee;
}

static int leave(int ticket_index, int now, int lost) {
    Ticket *tk = &tickets[ticket_index];
    if (!tk->active) return -1;
    tk->active = 0;
    tk->exit_min = now;
    int stay = now - tk->entry_min;
    tk->fee = compute_fee(tk->type, stay, lost);
    revenue[tk->type] += tk->fee;
    stay_sum[tk->type] += stay;
    stays[tk->type]++;
    heap_push(&levels[tk->level].free[tk->size], tk->spot);
    levels[tk->level].occupied--;
    return tk->fee;
}

static int occupancy(void) {
    int o = 0;
    for (int l = 0; l < LEVELS; l++) o += levels[l].occupied;
    return o;
}

static int capacity(void) {
    int c = 0;
    for (int l = 0; l < LEVELS; l++) c += levels[l].capacity;
    return c;
}

static void fmt_time(int m, char *out) { snprintf(out, 8, "%02d:%02d", (m / 60) % 24, m % 60); }

static unsigned int seed = 7777u;

static int rnd(int n) {
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) % (unsigned)n);
}

int main(void) {
    printf("Parking garage [%s]\n", NEPTUN);
    garage_init();
    printf("capacity %d spots:", capacity());
    for (int l = 0; l < LEVELS; l++)
        printf("  L%d small %d compact %d large %d", l, levels[l].spots_of_size[0], levels[l].spots_of_size[1],
               levels[l].spots_of_size[2]);
    printf("\n");
    printf("tariff examples (cents): car 10 min %d, car 61 min %d, car 5 h %d, car 9 h %d, van 3 h %d, bike 30 h %d, "
           "lost %d\n", compute_fee(CAR, 10, 0), compute_fee(CAR, 61, 0), compute_fee(CAR, 300, 0),
           compute_fee(CAR, 540, 0), compute_fee(VAN, 180, 0), compute_fee(BIKE, 1800, 0), compute_fee(CAR, 60, 1));
    int t1 = park(CAR, "WYE-007", 7 * 60);
    int t2 = park(VAN, "VAN-111", 7 * 60 + 5);
    int t3 = park(BIKE, "MB-42", 7 * 60 + 6);
    char a[8];
    for (int i = 0; i < 3; i++) {
        int t = i == 0 ? t1 : (i == 1 ? t2 : t3);
        fmt_time(tickets[t].entry_min, a);
        printf("  ticket %d: %-4s %-8s -> level %d %s spot %d at %s\n", tickets[t].id, VNAME[tickets[t].type],
               tickets[t].plate, tickets[t].level, SNAME[tickets[t].size], tickets[t].spot, a);
    }
    int fee = leave(t1, 9 * 60 + 40, 0);
    printf("  WYE-007 leaves at 09:40 and pays %d cents; its spot %d is free again\n", fee, tickets[t1].spot);
    int t4 = park(CAR, "NEW-001", 9 * 60 + 41);
    printf("  next car gets level %d spot %d (lowest free number)\n", tickets[t4].level, tickets[t4].spot);
    int first = leave(t2, 10 * 60, 0);
    int second = leave(t2, 10 * 60, 0);
    printf("  van pays %d cents at 10:00; presenting the same ticket again returns %d (rejected)\n", first, second);

    /* a busy day: arrivals every few minutes from 06:00 to 20:00, random stays */
    int peak = 0, peak_time = 0;
    int hourly_occ[24] = {0};
    static int planned_exit[MAX_TICKETS];
    for (int i = 0; i < MAX_TICKETS; i++) planned_exit[i] = -1;
    for (int now = 6 * 60; now < 24 * 60; now++) {
        for (int i = 0; i < nticket; i++)
            if (tickets[i].active && planned_exit[i] == now) leave(i, now, rnd(200) == 0);
        if (now < 20 * 60 && rnd(100) < (now >= 8 * 60 && now < 10 * 60 ? 45 : 18)) {
            int r = rnd(100);
            VType type = r < 12 ? BIKE : (r < 85 ? CAR : VAN);
            char plate[10];
            snprintf(plate, sizeof(plate), "P%04d", nticket);
            int t = park(type, plate, now);
            if (t >= 0) planned_exit[t] = now + 10 + rnd(r < 50 ? 120 : 540);
        }
        if (occupancy() > peak) {
            peak = occupancy();
            peak_time = now;
        }
        if (now % 60 == 0) hourly_occ[now / 60] = occupancy();
    }
    for (int i = 0; i < nticket; i++)
        if (tickets[i].active) leave(i, 24 * 60, 0);       /* overnight vehicles settle at midnight */
    printf("day simulation: %d tickets issued, peak occupancy %d/%d", nticket, peak, capacity());
    fmt_time(peak_time, a);
    printf(" at %s\n  occupancy by hour:", a);
    for (int h = 6; h < 24; h += 2) printf(" %02d:00=%d", h, hourly_occ[h]);
    printf("\n  rejected: bikes %d, cars %d, vans %d\n", rejected[BIKE], rejected[CAR], rejected[VAN]);
    int total = 0;
    for (int v = 0; v < NTYPES; v++) {
        printf("  %-4s: %3d stays, average %5.1f min, revenue %7.2f EUR\n", VNAME[v], stays[v],
               stays[v] ? (double)stay_sum[v] / stays[v] : 0.0, revenue[v] / 100.0);
        total += revenue[v];
    }
    int upgraded = 0;
    for (int i = 0; i < nticket; i++)
        if ((int)tickets[i].size > (int)tickets[i].type) upgraded++;
    printf("  total revenue %.2f EUR; %d vehicles were parked in a larger spot than needed\n", total / 100.0,
           upgraded);
    /* after midnight settlement every spot must be back in its free heap */
    int all_free = 1;
    for (int l = 0; l < LEVELS; l++)
        for (int sz = 0; sz < NSIZES; sz++)
            if (levels[l].free[sz].n != levels[l].spots_of_size[sz]) all_free = 0;
    printf("  consistency after settlement: occupancy %d, all spots free again: %s\n", occupancy(),
           all_free ? "yes" : "NO");
    printf("done [%s]\n", NEPTUN);
    return 0;
}
