/* prog_087 - The Josephus problem (WYEM7U)
 * n people stand in a circle and every k-th one is eliminated. The
 * survivor is found by direct simulation on a circular linked list, by
 * simulation on an array with a moving index, by the O(n) recurrence
 * J(n,k) = (J(n-1,k) + k) mod n, by the O(k log n) jump recurrence for
 * large n, and for k = 2 by the closed form 2L + 1 (rotate the top bit).
 * Also prints full elimination orders, the safe positions for the
 * historical 41/3 setting, and the position of the m-th eliminated. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct Person {
    int id;
    struct Person *next;
} Person;

static long steps_list;

/* simulation on a circular singly linked list; order receives the elimination sequence */
static int josephus_list(int n, int k, int *order) {
    Person *ring = malloc(n * sizeof(Person));
    for (int i = 0; i < n; i++) {
        ring[i].id = i + 1;
        ring[i].next = &ring[(i + 1) % n];
    }
    Person *prev = &ring[n - 1];
    int out = 0;
    while (out < n - 1) {
        for (int s = 1; s < k; s++) {
            prev = prev->next;
            steps_list++;
        }
        Person *victim = prev->next;
        order[out++] = victim->id;
        prev->next = victim->next;
    }
    int survivor = prev->id;
    order[out] = survivor;
    free(ring);
    return survivor;
}

/* simulation on an array: remove index (idx + k - 1) mod size, shifting the tail */
static int josephus_array(int n, int k) {
    int *alive = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) alive[i] = i + 1;
    int size = n, idx = 0;
    while (size > 1) {
        idx = (idx + k - 1) % size;
        for (int i = idx; i < size - 1; i++) alive[i] = alive[i + 1];
        size--;
    }
    int s = alive[0];
    free(alive);
    return s;
}

/* J(1) = 0, J(n) = (J(n-1) + k) mod n, 0-based */
static long josephus_rec(long n, long k) {
    long j = 0;
    for (long m = 2; m <= n; m++) j = (j + k) % m;
    return j + 1;
}

/* for n much larger than k: eliminate floor(n/k) people per lap and recurse on what is left */
static long josephus_fast(long n, long k) {
    if (n == 1) return 0;
    if (k == 1) return n - 1;
    if (k > n) return (josephus_fast(n - 1, k) + k) % n;
    long cnt = n / k;
    long res = josephus_fast(n - cnt, k);
    res -= n % k;
    if (res < 0) res += n;
    else res += res / (k - 1);
    return res;
}

static uint64_t josephus_k2(uint64_t n) {
    int top = 63 - __builtin_clzll(n);
    uint64_t l = n - (1ULL << top);
    return 2 * l + 1;
}

/* position (1-based) of the m-th person to be eliminated, via the recurrence in reverse */
static long mth_eliminated(long n, long k, long m) {
    long x = (k - 1) % (n - m + 1);           /* 0-based index in a circle of n - m + 1 people */
    for (long size = n - m + 2; size <= n; size++) x = (x + k) % size;
    return x + 1;
}

static void print_order(int n, int k) {
    int *order = malloc(n * sizeof(int));
    int s = josephus_list(n, k, order);
    printf("  n=%2d k=%d: elimination order", n, k);
    for (int i = 0; i < n - 1; i++) printf(" %d", order[i]);
    printf(" | survivor %d\n", s);
    free(order);
}


/* ---- Fenwick tree over seats: find the r-th remaining person in O(log n) ---- */
#define FMAX (1 << 17)
static int fen[FMAX + 1];
static int fen_size;

static void fen_add(int i, int delta) {
    for (; i <= fen_size; i += i & -i) fen[i] += delta;
}

static int fen_kth(int r) {             /* smallest index whose prefix count reaches r */
    int pos = 0;
    for (int step = FMAX; step; step >>= 1)
        if (pos + step <= fen_size && fen[pos + step] < r) {
            pos += step;
            r -= fen[pos];
        }
    return pos + 1;
}

/* every round the step can change: step_of(round) */
static int josephus_fenwick(int n, int (*step_of)(int), int *order) {
    fen_size = n;
    for (int i = 0; i <= n; i++) fen[i] = 0;
    for (int i = 1; i <= n; i++) fen_add(i, 1);
    int idx = 0;                        /* 0-based rank of the current start among the living */
    for (int round = 0; round < n; round++) {
        int alive = n - round;
        idx = (idx + step_of(round) - 1) % alive;
        int seat = fen_kth(idx + 1);
        order[round] = seat;
        fen_add(seat, -1);
    }
    return order[n - 1];
}

static int fixed_k;
static int step_fixed(int round) {
    (void)round;
    return fixed_k;
}

static int step_growing(int round) { return round + 1; }    /* 1, 2, 3, ... */

/* smallest k for which seat s survives among n people */
static int smallest_k_for(int n, int s) {
    for (int k = 1; k <= 10 * n; k++)
        if (josephus_rec(n, k) == s) return k;
    return -1;
}


/* for k = 2 the survivor climbs by 2 and resets to 1 at every power of two: a sawtooth */
static void k2_sawtooth(int upto) {
    printf("k = 2 survivors for n = 1..%d (resets at powers of two):\n", upto);
    for (int row = 31; row >= 1; row -= 3) {   /* each text row covers three survivor values */
        printf("  %2d |", row);
        for (int n = 1; n <= upto; n++) {
            uint64_t j = josephus_k2((uint64_t)n);
            putchar(j >= (uint64_t)row && j < (uint64_t)row + 3 ? '*' : ' ');
        }
        printf("\n");
    }
    printf("     +");
    for (int n = 1; n <= upto; n++) putchar((n & (n - 1)) == 0 ? '|' : '-');
    printf("\n");
}

int main(void) {
    printf("Josephus problem [%s]\n", NEPTUN);
    print_order(7, 3);
    print_order(10, 2);
    print_order(12, 4);
    print_order(41, 3);
    int order[41];
    josephus_list(41, 3, order);
    printf("historical setting (41 people, every 3rd): the last two eliminated are %d and %d\n", order[39],
           order[40]);
    printf("survivor table J(n,k):\n     k=");
    for (int k = 1; k <= 8; k++) printf("%5d", k);
    printf("\n");
    int disagreements = 0;
    for (int n = 1; n <= 16; n++) {
        printf("  n=%2d", n);
        for (int k = 1; k <= 8; k++) {
            int *ord = malloc(n * sizeof(int));
            int a = josephus_list(n, k, ord);
            int b = josephus_array(n, k);
            long c = josephus_rec(n, k);
            long d = josephus_fast(n, k) + 1;
            if (a != b || a != c || a != d) disagreements++;
            free(ord);
            printf("%5d", a);
        }
        printf("\n");
    }
    printf("list, array, recurrence and fast recurrence disagree in %d cells\n", disagreements);
    int bad2 = 0;
    for (uint64_t n = 1; n <= 5000; n++)
        if (josephus_k2(n) != (uint64_t)josephus_rec((long)n, 2)) bad2++;
    printf("k = 2 closed form 2L+1 vs recurrence for n <= 5000: %d mismatches\n", bad2);
    k2_sawtooth(40);
    uint64_t bigs[] = {1000000ULL, 1ULL << 40, 1000000000000000000ULL};
    for (int i = 0; i < 3; i++)
        printf("  J(%llu, 2) = %llu\n", (unsigned long long)bigs[i], (unsigned long long)josephus_k2(bigs[i]));
    long large_n[] = {1000000L, 100000000L, 1000000000000L};
    for (int i = 0; i < 3; i++) {
        long n = large_n[i];
        printf("  J(%ld, 3) = %ld by the fast recurrence", n, josephus_fast(n, 3) + 1);
        if (n <= 100000000L) printf(" (O(n) recurrence: %ld)", josephus_rec(n, 3));
        printf("\n");
    }
    steps_list = 0;
    int *ord = malloc(2000 * sizeof(int));
    josephus_list(2000, 7, ord);
    printf("linked-list simulation of n=2000, k=7 followed %ld links (about n*k)\n", steps_list);
    int ok = 1;
    for (int m = 1; m <= 2000; m++)
        if (mth_eliminated(2000, 7, m) != ord[m - 1]) ok = 0;
    printf("closed recurrence for the m-th eliminated matches the simulation for all m: %s\n", ok ? "yes" : "no");
    free(ord);
    static int fo[FMAX];
    fixed_k = 7;
    int fs = josephus_fenwick(2000, step_fixed, fo);
    int same = 1;
    int *ref = malloc(2000 * sizeof(int));
    josephus_list(2000, 7, ref);
    for (int i = 0; i < 2000; i++)
        if (fo[i] != ref[i]) same = 0;
    printf("Fenwick-tree elimination (n=2000, k=7): survivor %d, order identical to the list: %s\n", fs,
           same ? "yes" : "no");
    free(ref);
    fixed_k = 1000;
    fs = josephus_fenwick(100000, step_fixed, fo);
    printf("  n=100000, k=1000: survivor %d (recurrence %ld)\n", fs, josephus_rec(100000, 1000));
    fs = josephus_fenwick(100000, step_growing, fo);
    printf("  growing step 1,2,3,...: survivor of 100000 is %d; first eliminated %d %d %d %d %d\n", fs, fo[0],
           fo[1], fo[2], fo[3], fo[4]);
    printf("n for which seat 1 survives with k = 3:");
    for (int n = 1; n <= 5000; n++)
        if (josephus_rec(n, 3) == 1) printf(" %d", n);
    printf("\nsmallest k that saves a given seat among 10 people:");
    for (int seat = 1; seat <= 10; seat++) printf(" seat%d:k=%d", seat, smallest_k_for(10, seat));
    printf("\n");
    printf("safe seats when two friends want to survive in 41/3: %d and %d\n", (int)mth_eliminated(41, 3, 40),
           (int)mth_eliminated(41, 3, 41));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
