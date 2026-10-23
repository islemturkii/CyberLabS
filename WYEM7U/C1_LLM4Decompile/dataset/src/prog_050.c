/* prog_050 - Comparison sorting suite with instrumentation (WYEM7U)
 * Implements insertion, selection, bubble (with early exit), shell (Ciura
 * gaps), merge (top-down), quick (median-of-three, Hoare partition),
 * heap and comb sort. Every algorithm counts comparisons and moves on
 * several input shapes (random, sorted, reversed, few unique, organ pipe)
 * and is checked for correctness and stability where applicable. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct {
    int key;
    int tag;   /* original position, used for the stability check */
} Item;

static long comparisons;
static long moves;

static int less(const Item *a, const Item *b) {
    comparisons++;
    return a->key < b->key;
}

static void swap_items(Item *a, Item *b) {
    Item t = *a;
    *a = *b;
    *b = t;
    moves += 3;
}

static void insertion_sort(Item *v, int n) {
    for (int i = 1; i < n; i++) {
        Item x = v[i];
        int j = i - 1;
        while (j >= 0 && less(&x, &v[j])) {
            v[j + 1] = v[j];
            moves++;
            j--;
        }
        v[j + 1] = x;
        moves++;
    }
}

static void selection_sort(Item *v, int n) {
    for (int i = 0; i < n - 1; i++) {
        int m = i;
        for (int j = i + 1; j < n; j++)
            if (less(&v[j], &v[m])) m = j;
        if (m != i) swap_items(&v[i], &v[m]);
    }
}

static void bubble_sort(Item *v, int n) {
    for (int end = n - 1; end > 0; end--) {
        int swapped = 0;
        for (int i = 0; i < end; i++) {
            if (less(&v[i + 1], &v[i])) {
                swap_items(&v[i], &v[i + 1]);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

static void shell_sort(Item *v, int n) {
    static const int gaps[] = {701, 301, 132, 57, 23, 10, 4, 1};
    for (int g = 0; g < 8; g++) {
        int gap = gaps[g];
        for (int i = gap; i < n; i++) {
            Item x = v[i];
            int j = i;
            while (j >= gap && less(&x, &v[j - gap])) {
                v[j] = v[j - gap];
                moves++;
                j -= gap;
            }
            v[j] = x;
            moves++;
        }
    }
}

static Item merge_buf[4096];

static void merge_rec(Item *v, int lo, int hi) {
    if (hi - lo < 2) return;
    int mid = lo + (hi - lo) / 2;
    merge_rec(v, lo, mid);
    merge_rec(v, mid, hi);
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (less(&v[j], &v[i])) merge_buf[k++] = v[j++];
        else merge_buf[k++] = v[i++];
        moves++;
    }
    while (i < mid) {
        merge_buf[k++] = v[i++];
        moves++;
    }
    while (j < hi) {
        merge_buf[k++] = v[j++];
        moves++;
    }
    for (k = lo; k < hi; k++) v[k] = merge_buf[k];
    moves += hi - lo;
}

static void merge_sort(Item *v, int n) { merge_rec(v, 0, n); }

static int median_of_three(Item *v, int a, int b, int c) {
    if (less(&v[a], &v[b])) {
        if (less(&v[b], &v[c])) return b;
        return less(&v[a], &v[c]) ? c : a;
    }
    if (less(&v[a], &v[c])) return a;
    return less(&v[b], &v[c]) ? c : b;
}

static void quick_rec(Item *v, int lo, int hi) {
    while (hi - lo > 16) {
        int m = median_of_three(v, lo, lo + (hi - lo) / 2, hi);
        Item pivot = v[m];
        int i = lo - 1;
        int j = hi + 1;
        for (;;) {
            do i++; while (less(&v[i], &pivot));
            do j--; while (less(&pivot, &v[j]));
            if (i >= j) break;
            swap_items(&v[i], &v[j]);
        }
        /* recurse into the smaller half, loop on the larger one */
        if (j - lo < hi - j) {
            quick_rec(v, lo, j);
            lo = j + 1;
        } else {
            quick_rec(v, j + 1, hi);
            hi = j;
        }
    }
    insertion_sort(v + lo, hi - lo + 1);
}

static void quick_sort(Item *v, int n) {
    if (n > 1) quick_rec(v, 0, n - 1);
}

static void sift_down(Item *v, int start, int n) {
    int root = start;
    while (2 * root + 1 < n) {
        int child = 2 * root + 1;
        if (child + 1 < n && less(&v[child], &v[child + 1])) child++;
        if (!less(&v[root], &v[child])) return;
        swap_items(&v[root], &v[child]);
        root = child;
    }
}

static void heap_sort(Item *v, int n) {
    for (int i = n / 2 - 1; i >= 0; i--) sift_down(v, i, n);
    for (int end = n - 1; end > 0; end--) {
        swap_items(&v[0], &v[end]);
        sift_down(v, 0, end);
    }
}

static void comb_sort(Item *v, int n) {
    int gap = n;
    int sorted = 0;
    while (!sorted) {
        gap = gap * 10 / 13;
        if (gap <= 1) {
            gap = 1;
            sorted = 1;
        }
        for (int i = 0; i + gap < n; i++) {
            if (less(&v[i + gap], &v[i])) {
                swap_items(&v[i], &v[i + gap]);
                sorted = 0;
            }
        }
    }
}

typedef void (*SortFn)(Item *, int);

typedef struct {
    const char *name;
    SortFn fn;
    int stable;
} Algorithm;

static unsigned int seed = 12345u;

static int next_rand(void) {
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) & 0x7FFF);
}

static void make_input(Item *v, int n, int shape) {
    seed = 777u;
    for (int i = 0; i < n; i++) {
        int k;
        switch (shape) {
        case 0: k = next_rand() % 10000; break;
        case 1: k = i; break;
        case 2: k = n - i; break;
        case 3: k = next_rand() % 5; break;
        default: k = i < n / 2 ? i : n - i; break;
        }
        v[i].key = k;
        v[i].tag = i;
    }
}

static const char *SHAPE_NAME[] = {"random", "sorted", "reversed", "few-unique", "organ-pipe"};

static int is_sorted(const Item *v, int n) {
    for (int i = 1; i < n; i++)
        if (v[i].key < v[i - 1].key) return 0;
    return 1;
}

static int is_stable(const Item *v, int n) {
    for (int i = 1; i < n; i++)
        if (v[i].key == v[i - 1].key && v[i].tag < v[i - 1].tag) return 0;
    return 1;
}

static unsigned long checksum(const Item *v, int n) {
    unsigned long s = 0;
    for (int i = 0; i < n; i++) s = s * 31 + v[i].key;
    return s;
}

int main(void) {
    printf("Sorting suite [%s]\n", NEPTUN);
    Algorithm algs[] = {
        {"insertion", insertion_sort, 1}, {"selection", selection_sort, 0}, {"bubble", bubble_sort, 1},
        {"shell", shell_sort, 0}, {"merge", merge_sort, 1}, {"quick", quick_sort, 0},
        {"heap", heap_sort, 0}, {"comb", comb_sort, 0},
    };
    int na = sizeof(algs) / sizeof(algs[0]);
    const int n = 1000;
    static Item data[1000];
    static Item ref[1000];
    for (int shape = 0; shape < 5; shape++) {
        make_input(ref, n, shape);
        printf("input %-10s n=%d\n", SHAPE_NAME[shape], n);
        printf("  %-10s %10s %10s %7s %7s\n", "algorithm", "compares", "moves", "sorted", "stable");
        unsigned long expected = 0;
        int have_expected = 0;
        for (int a = 0; a < na; a++) {
            memcpy(data, ref, sizeof(ref));
            comparisons = 0;
            moves = 0;
            algs[a].fn(data, n);
            int ok = is_sorted(data, n);
            int st = is_stable(data, n);
            unsigned long cs = checksum(data, n);
            if (!have_expected) {
                expected = cs;
                have_expected = 1;
            }
            printf("  %-10s %10ld %10ld %7s %7s%s%s\n", algs[a].name, comparisons, moves, ok ? "yes" : "NO",
                   st ? "yes" : "no", (algs[a].stable && !st) ? "  <- expected stable!" : "",
                   cs != expected ? "  <- checksum differs" : "");
        }
    }
    printf("scaling of compares on random input:\n  %-10s", "n");
    int sizes[] = {64, 128, 256, 512, 1000};
    for (int s = 0; s < 5; s++) printf(" %8d", sizes[s]);
    printf("\n");
    for (int a = 0; a < na; a++) {
        printf("  %-10s", algs[a].name);
        for (int s = 0; s < 5; s++) {
            make_input(data, sizes[s], 0);
            comparisons = 0;
            algs[a].fn(data, sizes[s]);
            printf(" %8ld", comparisons);
        }
        printf("\n");
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
