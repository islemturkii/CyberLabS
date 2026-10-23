/* prog_052 - Interval algorithms for a room booking system (WYEM7U)
 * Bookings are half-open [start, end) intervals in minutes. The program
 * merges overlapping intervals, finds free gaps in a working day, computes
 * the minimum number of rooms (sweep line), assigns rooms greedily,
 * selects the maximum set of non-overlapping talks (activity selection),
 * solves weighted interval scheduling with DP, and answers point
 * stabbing queries with a sorted endpoint list. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    int start;
    int end;
    int weight;
    char label[12];
    int room;
} Interval;

static void fmt_time(int minutes, char *out) {
    snprintf(out, 6, "%02d:%02d", (minutes / 60) % 100, minutes % 60);
}

static void print_interval(const Interval *iv) {
    char a[8], b[8];
    fmt_time(iv->start, a);
    fmt_time(iv->end, b);
    printf("%s-%s", a, b);
}

static int by_start(const void *x, const void *y) {
    const Interval *a = x, *b = y;
    if (a->start != b->start) return a->start - b->start;
    return a->end - b->end;
}

static int by_end(const void *x, const void *y) {
    const Interval *a = x, *b = y;
    if (a->end != b->end) return a->end - b->end;
    return a->start - b->start;
}

static int merge_intervals(const Interval *in, int n, Interval *out) {
    Interval tmp[64];
    memcpy(tmp, in, n * sizeof(Interval));
    qsort(tmp, n, sizeof(Interval), by_start);
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (m > 0 && tmp[i].start <= out[m - 1].end) {
            if (tmp[i].end > out[m - 1].end) out[m - 1].end = tmp[i].end;
        } else {
            out[m++] = tmp[i];
        }
    }
    return m;
}

static int free_gaps(const Interval *merged, int m, int day_start, int day_end, Interval *gaps) {
    int g = 0;
    int cursor = day_start;
    for (int i = 0; i < m; i++) {
        if (merged[i].start > cursor) {
            gaps[g].start = cursor;
            gaps[g].end = merged[i].start < day_end ? merged[i].start : day_end;
            if (gaps[g].end > gaps[g].start) g++;
        }
        if (merged[i].end > cursor) cursor = merged[i].end;
    }
    if (cursor < day_end) {
        gaps[g].start = cursor;
        gaps[g].end = day_end;
        g++;
    }
    return g;
}

typedef struct {
    int time;
    int delta;
} Event;

static int by_event(const void *x, const void *y) {
    const Event *a = x, *b = y;
    if (a->time != b->time) return a->time - b->time;
    return a->delta - b->delta;   /* ends (-1) before starts (+1) at equal times */
}

static int min_rooms(const Interval *iv, int n, int *peak_time) {
    Event ev[128];
    for (int i = 0; i < n; i++) {
        ev[2 * i].time = iv[i].start;
        ev[2 * i].delta = 1;
        ev[2 * i + 1].time = iv[i].end;
        ev[2 * i + 1].delta = -1;
    }
    qsort(ev, 2 * n, sizeof(Event), by_event);
    int cur = 0, best = 0;
    for (int i = 0; i < 2 * n; i++) {
        cur += ev[i].delta;
        if (cur > best) {
            best = cur;
            *peak_time = ev[i].time;
        }
    }
    return best;
}

static int assign_rooms(Interval *iv, int n) {
    qsort(iv, n, sizeof(Interval), by_start);
    int room_free_at[32];
    int rooms = 0;
    for (int i = 0; i < n; i++) {
        int chosen = -1;
        for (int r = 0; r < rooms; r++) {
            if (room_free_at[r] <= iv[i].start && (chosen < 0 || room_free_at[r] < room_free_at[chosen]))
                chosen = r;
        }
        if (chosen < 0) chosen = rooms++;
        room_free_at[chosen] = iv[i].end;
        iv[i].room = chosen;
    }
    return rooms;
}

static int activity_selection(const Interval *in, int n, int *chosen_idx, Interval *sorted) {
    memcpy(sorted, in, n * sizeof(Interval));
    qsort(sorted, n, sizeof(Interval), by_end);
    int k = 0;
    int last_end = -1;
    for (int i = 0; i < n; i++) {
        if (sorted[i].start >= last_end) {
            chosen_idx[k++] = i;
            last_end = sorted[i].end;
        }
    }
    return k;
}

/* p(j) = rightmost i < j with sorted[i].end <= sorted[j].start */
static int predecessor(const Interval *s, int j) {
    int lo = 0, hi = j - 1, ans = -1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (s[mid].end <= s[j].start) {
            ans = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return ans;
}

static int weighted_schedule(const Interval *in, int n, Interval *sorted, int *picked, int *npicked) {
    memcpy(sorted, in, n * sizeof(Interval));
    qsort(sorted, n, sizeof(Interval), by_end);
    int dp[65];
    int p[64];
    dp[0] = 0;
    for (int j = 0; j < n; j++) {
        p[j] = predecessor(sorted, j);
        int take = sorted[j].weight + dp[p[j] + 1];
        int skip = dp[j];
        dp[j + 1] = take > skip ? take : skip;
    }
    int k = 0;
    int j = n - 1;
    while (j >= 0) {
        if (sorted[j].weight + dp[p[j] + 1] >= dp[j]) {
            picked[k++] = j;
            j = p[j];
        } else {
            j--;
        }
    }
    *npicked = k;
    return dp[n];
}

static int stab_count(const Interval *iv, int n, int t) {
    int starts[64], ends[64];
    for (int i = 0; i < n; i++) {
        starts[i] = iv[i].start;
        ends[i] = iv[i].end;
    }
    /* insertion sort both endpoint lists */
    for (int i = 1; i < n; i++) {
        int a = starts[i], b = ends[i], j = i - 1, k = i - 1;
        while (j >= 0 && starts[j] > a) {
            starts[j + 1] = starts[j];
            j--;
        }
        starts[j + 1] = a;
        while (k >= 0 && ends[k] > b) {
            ends[k + 1] = ends[k];
            k--;
        }
        ends[k + 1] = b;
    }
    int started = 0, ended = 0;
    while (started < n && starts[started] <= t) started++;
    while (ended < n && ends[ended] <= t) ended++;
    return started - ended;
}

static Interval mk(const char *label, int h1, int m1, int h2, int m2, int w) {
    Interval iv;
    memset(&iv, 0, sizeof(iv));
    iv.start = h1 * 60 + m1;
    iv.end = h2 * 60 + m2;
    iv.weight = w;
    snprintf(iv.label, sizeof(iv.label), "%s", label);
    return iv;
}

int main(void) {
    printf("Interval scheduling [%s]\n", NEPTUN);
    Interval book[] = {
        mk("standup", 9, 0, 9, 15, 2), mk("design", 9, 30, 11, 0, 8), mk("review", 10, 30, 12, 0, 6),
        mk("lunch", 12, 0, 13, 0, 3), mk("1on1", 13, 0, 13, 30, 4), mk("lab", 13, 15, 15, 45, 9),
        mk("seminar", 14, 0, 15, 0, 7), mk("sync", 15, 0, 15, 30, 2), mk("demo", 15, 30, 16, 30, 5),
        mk("retro", 16, 0, 17, 0, 4), mk("late", 17, 30, 18, 0, 1),
    };
    int n = sizeof(book) / sizeof(book[0]);
    Interval merged[64], gaps[64], sorted[64];
    int m = merge_intervals(book, n, merged);
    printf("busy blocks after merging (%d):", m);
    for (int i = 0; i < m; i++) {
        printf(" ");
        print_interval(&merged[i]);
    }
    int g = free_gaps(merged, m, 8 * 60, 18 * 60, gaps);
    printf("\nfree gaps between 08:00 and 18:00 (%d):", g);
    int free_total = 0;
    for (int i = 0; i < g; i++) {
        printf(" ");
        print_interval(&gaps[i]);
        free_total += gaps[i].end - gaps[i].start;
    }
    printf("\nfree minutes: %d\n", free_total);

    int peak = 0;
    int need = min_rooms(book, n, &peak);
    char pt[8];
    fmt_time(peak, pt);
    printf("minimum rooms: %d (first reached at %s)\n", need, pt);
    Interval rooms_copy[64];
    memcpy(rooms_copy, book, sizeof(book));
    int used = assign_rooms(rooms_copy, n);
    printf("greedy room assignment uses %d rooms:\n", used);
    for (int i = 0; i < n; i++) {
        printf("  room %d  %-8s ", rooms_copy[i].room, rooms_copy[i].label);
        print_interval(&rooms_copy[i]);
        printf("\n");
    }

    int chosen[64];
    int k = activity_selection(book, n, chosen, sorted);
    printf("max non-overlapping meetings (%d):", k);
    for (int i = 0; i < k; i++) printf(" %s", sorted[chosen[i]].label);
    printf("\n");

    int picked[64], np;
    int best = weighted_schedule(book, n, sorted, picked, &np);
    printf("best total weight %d using:", best);
    for (int i = np - 1; i >= 0; i--) printf(" %s(%d)", sorted[picked[i]].label, sorted[picked[i]].weight);
    printf("\n");

    int probes[] = {9 * 60 + 5, 10 * 60 + 45, 13 * 60 + 20, 14 * 60 + 30, 15 * 60 + 30, 17 * 60 + 10};
    for (int i = 0; i < 6; i++) {
        fmt_time(probes[i], pt);
        printf("meetings running at %s: %d\n", pt, stab_count(book, n, probes[i]));
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
