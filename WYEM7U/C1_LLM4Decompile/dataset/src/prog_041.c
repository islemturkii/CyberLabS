/* prog_041 - Traffic intersection controller (WYEM7U)
 * A table-driven phase controller for a four-way junction with protected
 * left turns, pedestrian requests, an all-red clearance interval and
 * vehicle-actuated green extension. A tick-based simulation feeds cars
 * into queues and measures throughput, waiting time and safety. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

enum { NS_STRAIGHT, NS_LEFT, EW_STRAIGHT, EW_LEFT, NUM_MOVES };
enum { PH_NS_LEFT, PH_NS_GREEN, PH_NS_YELLOW, PH_ALL_RED_1, PH_EW_LEFT, PH_EW_GREEN, PH_EW_YELLOW,
       PH_ALL_RED_2, PH_PED, NUM_PHASES };

static const char *PHASE_NAME[NUM_PHASES] = {"NS-left", "NS-green", "NS-yellow", "all-red", "EW-left",
                                             "EW-green", "EW-yellow", "all-red", "pedestrian"};
static const char *MOVE_NAME[NUM_MOVES] = {"NS straight", "NS left", "EW straight", "EW left"};

typedef struct {
    int min_time;
    int max_time;
    int serves[NUM_MOVES];
    int next;
} PhaseSpec;

static PhaseSpec SPEC[NUM_PHASES] = {
    {4, 8, {0, 1, 0, 0}, PH_NS_GREEN},
    {8, 20, {1, 0, 0, 0}, PH_NS_YELLOW},
    {3, 3, {0, 0, 0, 0}, PH_ALL_RED_1},
    {2, 2, {0, 0, 0, 0}, PH_EW_LEFT},
    {4, 8, {0, 0, 0, 1}, PH_EW_GREEN},
    {8, 20, {0, 0, 1, 0}, PH_EW_YELLOW},
    {3, 3, {0, 0, 0, 0}, PH_ALL_RED_2},
    {2, 2, {0, 0, 0, 0}, PH_NS_LEFT},
    {10, 10, {0, 0, 0, 0}, PH_NS_LEFT}
};

typedef struct {
    int queue[NUM_MOVES];
    long long wait_sum[NUM_MOVES];
    int served[NUM_MOVES];
    int max_queue[NUM_MOVES];
    int phase;
    int phase_time;
    int ped_request;
    int ped_served;
    int phase_changes;
    int conflicts;
} Junction;

static unsigned int lcg = 12345u;

static int rand_percent(void) {
    lcg = lcg * 1664525u + 1013904223u;
    return (int)((lcg >> 16) % 100u);
}

static void arrivals(Junction *j, int tick) {
    static const int rate[NUM_MOVES] = {38, 12, 25, 9};
    int rush = (tick > 200 && tick < 400) ? 15 : 0;
    for (int m = 0; m < NUM_MOVES; m++) {
        int r = rate[m] + (m == NS_STRAIGHT ? rush : 0);
        if (rand_percent() < r) j->queue[m]++;
        if (j->queue[m] > j->max_queue[m]) j->max_queue[m] = j->queue[m];
    }
    if (rand_percent() < 2) j->ped_request = 1;
}

static int is_green(const Junction *j, int move) {
    return SPEC[j->phase].serves[move];
}

/* two greens conflict unless both belong to the same approach axis */
static int conflicting(int a, int b) {
    int axis_a = (a == NS_STRAIGHT || a == NS_LEFT) ? 0 : 1;
    int axis_b = (b == NS_STRAIGHT || b == NS_LEFT) ? 0 : 1;
    return axis_a != axis_b;
}

static void safety_check(Junction *j) {
    for (int a = 0; a < NUM_MOVES; a++)
        for (int b = a + 1; b < NUM_MOVES; b++)
            if (is_green(j, a) && is_green(j, b) && conflicting(a, b)) j->conflicts++;
}

static void discharge(Junction *j) {
    for (int m = 0; m < NUM_MOVES; m++) {
        if (is_green(j, m) && j->queue[m] > 0) {
            j->queue[m]--;
            j->served[m]++;
        }
        j->wait_sum[m] += j->queue[m];
    }
}

static int demand_for_phase(const Junction *j, int phase) {
    int d = 0;
    for (int m = 0; m < NUM_MOVES; m++)
        if (SPEC[phase].serves[m]) d += j->queue[m];
    return d;
}

static void advance(Junction *j, int verbose, int tick) {
    PhaseSpec *s = &SPEC[j->phase];
    j->phase_time++;
    int serving = demand_for_phase(j, j->phase) > 0;
    int must_end = j->phase_time >= s->max_time;
    int may_end = j->phase_time >= s->min_time && !serving;
    if (!must_end && !may_end) return;
    int next = s->next;
    if (j->phase == PH_ALL_RED_2 && j->ped_request) next = PH_PED;
    if (next == PH_NS_LEFT && demand_for_phase(j, PH_NS_LEFT) == 0) next = PH_NS_GREEN;
    if (next == PH_EW_LEFT && demand_for_phase(j, PH_EW_LEFT) == 0) next = PH_EW_GREEN;
    if (j->phase == PH_PED) {
        j->ped_request = 0;
        j->ped_served++;
    }
    if (verbose) printf("  t=%3d %-10s -> %-10s (after %d s)\n", tick, PHASE_NAME[j->phase], PHASE_NAME[next],
                        j->phase_time);
    j->phase = next;
    j->phase_time = 0;
    j->phase_changes++;
}

static void simulate(Junction *j, int ticks, int verbose_until) {
    memset(j, 0, sizeof(*j));
    j->phase = PH_NS_GREEN;
    for (int t = 0; t < ticks; t++) {
        arrivals(j, t);
        safety_check(j);
        discharge(j);
        advance(j, t < verbose_until, t);
    }
}

static void report(const Junction *j, int ticks) {
    int total = 0;
    for (int m = 0; m < NUM_MOVES; m++) {
        double avg_wait = j->served[m] ? (double)j->wait_sum[m] / j->served[m] : 0.0;
        printf("  %-12s served %4d  queue now %2d  max %2d  avg wait %.2f s\n", MOVE_NAME[m], j->served[m],
               j->queue[m], j->max_queue[m], avg_wait);
        total += j->served[m];
    }
    printf("  throughput %.2f veh/min, phase changes %d, pedestrian phases %d, conflicts %d\n",
           60.0 * total / ticks, j->phase_changes, j->ped_served, j->conflicts);
}

static void tune(int ticks) {
    int best_max = 0;
    double best_score = 1e18;
    for (int mx = 10; mx <= 40; mx += 5) {
        SPEC[PH_NS_GREEN].max_time = mx;
        SPEC[PH_EW_GREEN].max_time = mx;
        Junction j;
        lcg = 12345u;
        simulate(&j, ticks, 0);
        double score = 0.0;
        for (int m = 0; m < NUM_MOVES; m++) score += (double)j.wait_sum[m];
        printf("  max green %2d -> total queue-seconds %.0f\n", mx, score);
        if (score < best_score) {
            best_score = score;
            best_max = mx;
        }
    }
    printf("  best max green: %d s\n", best_max);
    SPEC[PH_NS_GREEN].max_time = 20;
    SPEC[PH_EW_GREEN].max_time = 20;
}

/* fixed-time control: every phase runs exactly its maximum time, ignoring demand */
static void simulate_fixed(Junction *j, int ticks) {
    memset(j, 0, sizeof(*j));
    j->phase = PH_NS_GREEN;
    for (int t = 0; t < ticks; t++) {
        arrivals(j, t);
        safety_check(j);
        discharge(j);
        j->phase_time++;
        if (j->phase_time >= SPEC[j->phase].max_time) {
            int next = SPEC[j->phase].next;
            if (j->phase == PH_ALL_RED_2 && j->ped_request) next = PH_PED;
            if (j->phase == PH_PED) {
                j->ped_request = 0;
                j->ped_served++;
            }
            j->phase = next;
            j->phase_time = 0;
            j->phase_changes++;
        }
    }
}

/* Webster: C0 = (1.5 L + 5) / (1 - Y), L lost time per cycle, Y sum of critical flow ratios */
static double webster_cycle(double lost_time, const double *flow, const double *saturation, int n) {
    double y = 0.0;
    for (int i = 0; i < n; i++) y += flow[i] / saturation[i];
    if (y >= 1.0) return -1.0;
    return (1.5 * lost_time + 5.0) / (1.0 - y);
}

/* HCM-style level of service from average control delay in seconds */
static char level_of_service(double delay) {
    if (delay <= 10.0) return 'A';
    if (delay <= 20.0) return 'B';
    if (delay <= 35.0) return 'C';
    if (delay <= 55.0) return 'D';
    if (delay <= 80.0) return 'E';
    return 'F';
}

static double overall_delay(const Junction *j) {
    long long wait = 0;
    int served = 0;
    for (int m = 0; m < NUM_MOVES; m++) {
        wait += j->wait_sum[m];
        served += j->served[m];
    }
    return served ? (double)wait / served : 0.0;
}

int main(void) {
    printf("Traffic intersection controller [%s]\n", NEPTUN);
    Junction j;
    printf("first phase changes:\n");
    simulate(&j, 600, 80);
    printf("statistics after 600 s:\n");
    report(&j, 600);
    double actuated = overall_delay(&j);
    lcg = 12345u;
    Junction fixed;
    simulate_fixed(&fixed, 600);
    printf("fixed-time controller after 600 s:\n");
    report(&fixed, 600);
    double fixed_delay = overall_delay(&fixed);
    printf("average delay: actuated %.1f s (LOS %c) vs fixed %.1f s (LOS %c)\n", actuated,
           level_of_service(actuated), fixed_delay, level_of_service(fixed_delay));
    double flow[2] = {0.38 * 3600, 0.25 * 3600};
    double sat[2] = {1800.0, 1800.0};
    double y_sum = flow[0] / sat[0] + flow[1] / sat[1];
    double cycle = webster_cycle(10.0, flow, sat, 2);
    if (cycle < 0) {
        printf("Webster: junction oversaturated (Y = %.2f >= 1), no finite optimal cycle -\n", y_sum);
        printf("  this is why the NS straight queue keeps growing during the rush period\n");
    } else {
        printf("Webster optimal cycle for these flows: %.1f s (Y = %.2f)\n", cycle, y_sum);
    }
    double off_peak[2] = {0.25 * 3600, 0.20 * 3600};
    printf("Webster optimal cycle off-peak: %.1f s\n", webster_cycle(10.0, off_peak, sat, 2));
    printf("green-time tuning:\n");
    tune(600);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
