/* prog_042 - Elevator bank scheduler (WYEM7U)
 * Simulates three elevator cars serving hall calls in a 16-floor building.
 * Compares the SCAN (elevator algorithm) dispatch policy against nearest
 * car dispatch, tracking waiting time, ride time, travelled floors,
 * door cycles and car utilisation over a deterministic call schedule. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const char NEPTUN[] = "WYEM7U";

#define FLOORS 16
#define CARS 3
#define MAXREQ 96
#define CAPACITY 8

typedef enum { IDLE, UP, DOWN } Dir;

typedef struct {
    int origin;
    int dest;
    int time;
    int car;
    int picked;
    int dropped;
} Request;

typedef struct {
    int floor;
    Dir dir;
    int load;
    int travelled;
    int door_cycles;
    int busy_ticks;
    int stops[FLOORS];
} Car;

static Request reqs[MAXREQ];
static int nreqs;
static Car cars[CARS];

static unsigned int seed_state;

static unsigned int next_rand(void) {
    seed_state = seed_state * 1103515245u + 12345u;
    return (seed_state >> 16) & 0x7FFF;
}

static void make_schedule(unsigned int seed) {
    seed_state = seed;
    nreqs = 0;
    for (int t = 0; t < 300 && nreqs < MAXREQ; t += 1 + (int)(next_rand() % 6)) {
        Request *r = &reqs[nreqs];
        int morning = t < 100;
        if (morning && next_rand() % 3 != 0) {
            r->origin = 0;
            r->dest = 1 + (int)(next_rand() % (FLOORS - 1));
        } else {
            r->origin = (int)(next_rand() % FLOORS);
            do {
                r->dest = (int)(next_rand() % FLOORS);
            } while (r->dest == r->origin);
        }
        r->time = t;
        r->car = -1;
        r->picked = -1;
        r->dropped = -1;
        nreqs++;
    }
}

static void reset_cars(void) {
    memset(cars, 0, sizeof(cars));
    for (int c = 0; c < CARS; c++) {
        cars[c].floor = c * (FLOORS - 1) / (CARS - 1);
        cars[c].dir = IDLE;
    }
}

static int distance_cost(const Car *car, int floor, int scan) {
    int d = abs(car->floor - floor);
    if (!scan) return d;
    if (car->dir == IDLE) return d;
    if (car->dir == UP && floor >= car->floor) return d;
    if (car->dir == DOWN && floor <= car->floor) return d;
    return d + 2 * FLOORS;
}

static int choose_car(int floor, int scan) {
    int best = 0;
    int best_cost = 1 << 30;
    for (int c = 0; c < CARS; c++) {
        int cost = distance_cost(&cars[c], floor, scan) + cars[c].load * 2;
        if (cost < best_cost) {
            best_cost = cost;
            best = c;
        }
    }
    return best;
}

static int has_stop_ahead(const Car *car, Dir dir) {
    if (dir == UP) {
        for (int f = car->floor + 1; f < FLOORS; f++)
            if (car->stops[f]) return 1;
    } else if (dir == DOWN) {
        for (int f = car->floor - 1; f >= 0; f--)
            if (car->stops[f]) return 1;
    }
    return 0;
}

static int any_stop(const Car *car) {
    for (int f = 0; f < FLOORS; f++)
        if (car->stops[f]) return 1;
    return 0;
}

static void serve_floor(int c, int now) {
    Car *car = &cars[c];
    int opened = 0;
    for (int i = 0; i < nreqs; i++) {
        Request *r = &reqs[i];
        if (r->car != c) continue;
        if (r->picked >= 0 && r->dropped < 0 && r->dest == car->floor) {
            r->dropped = now;
            car->load--;
            opened = 1;
        }
    }
    for (int i = 0; i < nreqs; i++) {
        Request *r = &reqs[i];
        if (r->car != c || r->picked >= 0 || r->origin != car->floor || car->load >= CAPACITY) continue;
        r->picked = now;
        car->load++;
        car->stops[r->dest] = 1;
        opened = 1;
    }
    if (opened) car->door_cycles++;
    car->stops[car->floor] = 0;
    for (int i = 0; i < nreqs; i++) {
        Request *r = &reqs[i];
        if (r->car == c && r->picked < 0 && r->origin == car->floor) car->stops[car->floor] = 1;
    }
}

static void move_car(int c) {
    Car *car = &cars[c];
    if (!any_stop(car)) {
        car->dir = IDLE;
        return;
    }
    if (car->dir == IDLE) car->dir = has_stop_ahead(car, UP) ? UP : DOWN;
    if (!has_stop_ahead(car, car->dir)) car->dir = car->dir == UP ? DOWN : UP;
    if (car->stops[car->floor]) return;
    car->floor += car->dir == UP ? 1 : -1;
    car->travelled++;
    car->busy_ticks++;
}

static int all_done(void) {
    for (int i = 0; i < nreqs; i++)
        if (reqs[i].dropped < 0) return 0;
    return 1;
}

static int simulate(int scan) {
    reset_cars();
    for (int i = 0; i < nreqs; i++) {
        reqs[i].car = -1;
        reqs[i].picked = -1;
        reqs[i].dropped = -1;
    }
    int now = 0;
    while (now < 2000 && !(now > 300 && all_done())) {
        for (int i = 0; i < nreqs; i++) {
            if (reqs[i].time == now && reqs[i].car < 0) {
                int c = choose_car(reqs[i].origin, scan);
                reqs[i].car = c;
                cars[c].stops[reqs[i].origin] = 1;
            }
        }
        for (int c = 0; c < CARS; c++) {
            serve_floor(c, now);
            move_car(c);
        }
        now++;
    }
    return now;
}

static void report(const char *label, int end_time) {
    double wait = 0.0;
    double ride = 0.0;
    int worst = 0;
    int served = 0;
    for (int i = 0; i < nreqs; i++) {
        if (reqs[i].dropped < 0) continue;
        int w = reqs[i].picked - reqs[i].time;
        wait += w;
        ride += reqs[i].dropped - reqs[i].picked;
        if (w > worst) worst = w;
        served++;
    }
    printf("%s: served %d/%d by t=%d, avg wait %.2f, avg ride %.2f, worst wait %d\n", label, served, nreqs, end_time,
           served ? wait / served : 0.0, served ? ride / served : 0.0, worst);
    for (int c = 0; c < CARS; c++) {
        printf("  car %d: floors travelled %3d, door cycles %3d, utilisation %5.1f%%\n", c, cars[c].travelled,
               cars[c].door_cycles, 100.0 * cars[c].busy_ticks / end_time);
    }
}

/* rough energy model: 1.0 unit per floor travelled, 0.4 per door cycle */
static double energy_used(void) {
    double e = 0.0;
    for (int c = 0; c < CARS; c++) e += cars[c].travelled * 1.0 + cars[c].door_cycles * 0.4;
    return e;
}

static void traffic_profile(void) {
    int up = 0;
    int down = 0;
    int from_lobby = 0;
    int per_floor[FLOORS] = {0};
    for (int i = 0; i < nreqs; i++) {
        if (reqs[i].dest > reqs[i].origin) up++;
        else down++;
        if (reqs[i].origin == 0) from_lobby++;
        per_floor[reqs[i].dest]++;
    }
    printf("traffic: %d calls, %d up, %d down, %d from lobby\n", nreqs, up, down, from_lobby);
    printf("destination histogram:");
    for (int f = 0; f < FLOORS; f++) printf(" %d", per_floor[f]);
    printf("\n");
}

int main(void) {
    printf("Elevator bank scheduler [%s]\n", NEPTUN);
    unsigned int seeds[] = {2026u, 7u, 31337u};
    for (int s = 0; s < 3; s++) {
        make_schedule(seeds[s]);
        printf("== schedule seed %u\n", seeds[s]);
        traffic_profile();
        int t_near = simulate(0);
        report("nearest-car", t_near);
        double e_near = energy_used();
        int t_scan = simulate(1);
        report("SCAN", t_scan);
        double e_scan = energy_used();
        printf("energy units: nearest-car %.1f, SCAN %.1f\n", e_near, e_scan);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
