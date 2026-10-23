/* prog_003 - Binary heap and priority queue (WYEM7U)
 * A max-heap on a dynamic array: push, pop, heapify, heapsort, k-largest,
 * and priority scheduling of tasks. Deterministic, no input. */
#include <stdio.h>
#include <stdlib.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct { int *data; int size, cap; } Heap;

static Heap *heap_new(int cap) {
    Heap *h = (Heap *)malloc(sizeof(Heap));
    h->data = (int *)malloc(sizeof(int) * (cap > 0 ? cap : 1));
    h->size = 0; h->cap = cap > 0 ? cap : 1; return h;
}

static void heap_grow(Heap *h) {
    if (h->size < h->cap) return;
    h->cap *= 2;
    h->data = (int *)realloc(h->data, sizeof(int) * h->cap);
}

static void swap_int(int *a, int *b) { int t = *a; *a = *b; *b = t; }

static void sift_up(Heap *h, int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->data[parent] >= h->data[i]) break;
        swap_int(&h->data[parent], &h->data[i]);
        i = parent;
    }
}

static void sift_down(Heap *h, int i) {
    for (;;) {
        int l = 2 * i + 1, r = 2 * i + 2, big = i;
        if (l < h->size && h->data[l] > h->data[big]) big = l;
        if (r < h->size && h->data[r] > h->data[big]) big = r;
        if (big == i) break;
        swap_int(&h->data[i], &h->data[big]);
        i = big;
    }
}

static void heap_push(Heap *h, int v) {
    heap_grow(h);
    h->data[h->size++] = v;
    sift_up(h, h->size - 1);
}

static int heap_pop(Heap *h) {
    int top = h->data[0];
    h->data[0] = h->data[--h->size];
    sift_down(h, 0);
    return top;
}

static int heap_peek(Heap *h) { return h->data[0]; }

static void heap_build(Heap *h, int *a, int n) {
    for (int i = 0; i < n; i++) { heap_grow(h); h->data[h->size++] = a[i]; }
    for (int i = h->size / 2 - 1; i >= 0; i--) sift_down(h, i);
}

static void heapsort_desc(int *a, int n) {
    Heap *h = heap_new(n);
    heap_build(h, a, n);
    for (int i = 0; i < n; i++) a[i] = heap_pop(h);
    free(h->data); free(h);
}

static int heap_sum(Heap *h) {
    int s = 0;
    for (int i = 0; i < h->size; i++) s += h->data[i];
    return s;
}

static int valid_heap(Heap *h) {
    for (int i = 0; i < h->size; i++) {
        int l = 2 * i + 1, r = 2 * i + 2;
        if (l < h->size && h->data[l] > h->data[i]) return 0;
        if (r < h->size && h->data[r] > h->data[i]) return 0;
    }
    return 1;
}

static void print_array(const char *label, int *a, int n) {
    printf("%-14s:", label);
    for (int i = 0; i < n; i++) printf(" %d", a[i]);
    printf("\n");
}

typedef struct { int id, priority; } Task;

static void schedule_tasks(Task *tasks, int n) {
    Heap *h = heap_new(n);
    int *order = (int *)malloc(sizeof(int) * n);
    for (int i = 0; i < n; i++) heap_push(h, tasks[i].priority * 100 + tasks[i].id);
    int k = 0;
    while (h->size) {
        int packed = heap_pop(h);
        order[k++] = packed % 100;
    }
    printf("task order    :");
    for (int i = 0; i < n; i++) printf(" T%d", order[i]);
    printf("\n");
    free(order); free(h->data); free(h);
}

typedef struct { int *data; int size, cap; } MinHeap;

static MinHeap *minheap_new(int cap) {
    MinHeap *h = (MinHeap *)malloc(sizeof(MinHeap));
    h->data = (int *)malloc(sizeof(int) * (cap > 0 ? cap : 1));
    h->size = 0; h->cap = cap > 0 ? cap : 1; return h;
}

static void minheap_push(MinHeap *h, int v) {
    if (h->size >= h->cap) { h->cap *= 2; h->data = realloc(h->data, sizeof(int) * h->cap); }
    int i = h->size++; h->data[i] = v;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->data[p] <= h->data[i]) break;
        swap_int(&h->data[p], &h->data[i]); i = p;
    }
}

static int minheap_pop(MinHeap *h) {
    int top = h->data[0]; h->data[0] = h->data[--h->size];
    int i = 0;
    for (;;) {
        int l = 2*i+1, r = 2*i+2, s = i;
        if (l < h->size && h->data[l] < h->data[s]) s = l;
        if (r < h->size && h->data[r] < h->data[s]) s = r;
        if (s == i) break;
        swap_int(&h->data[i], &h->data[s]); i = s;
    }
    return top;
}

static void running_median(int *stream, int n) {
    Heap *lo = heap_new(n);            /* max-heap: lower half */
    MinHeap *hi = minheap_new(n);      /* min-heap: upper half */
    printf("running median:");
    for (int i = 0; i < n; i++) {
        int x = stream[i];
        if (lo->size == 0 || x <= heap_peek(lo)) heap_push(lo, x);
        else minheap_push(hi, x);
        if (lo->size > hi->size + 1) minheap_push(hi, heap_pop(lo));
        else if (hi->size > lo->size) heap_push(lo, minheap_pop(hi));
        int med = (lo->size >= hi->size) ? heap_peek(lo) : hi->data[0];
        printf(" %d", med);
    }
    printf("\n");
    free(lo->data); free(lo); free(hi->data); free(hi);
}

static void merge_k_sorted(int rows[][5], int k, int cols) {
    MinHeap *h = minheap_new(k * cols);
    for (int i = 0; i < k; i++)
        for (int j = 0; j < cols; j++) minheap_push(h, rows[i][j]);
    printf("merged k-sorted:");
    while (h->size) printf(" %d", minheap_pop(h));
    printf("\n");
    free(h->data); free(h);
}

static void top_k_frequent(int *a, int n, int k) {
    int vals[64], cnt[64], m = 0;
    for (int i = 0; i < n; i++) {
        int f = -1;
        for (int j = 0; j < m; j++) if (vals[j] == a[i]) { f = j; break; }
        if (f < 0) { vals[m] = a[i]; cnt[m] = 1; m++; }
        else cnt[f]++;
    }
    printf("top-%d frequent:", k);
    for (int r = 0; r < k && r < m; r++) {
        int best = -1;
        for (int j = 0; j < m; j++) if (cnt[j] >= 0 && (best < 0 || cnt[j] > cnt[best])) best = j;
        printf(" %d(x%d)", vals[best], cnt[best]);
        cnt[best] = -1;
    }
    printf("\n");
}

static int kth_largest_stream(int *a, int n, int k) {
    MinHeap *h = minheap_new(k);
    for (int i = 0; i < n; i++) {
        if (h->size < k) minheap_push(h, a[i]);
        else if (a[i] > h->data[0]) { minheap_pop(h); minheap_push(h, a[i]); }
    }
    int r = h->data[0];
    free(h->data); free(h);
    return r;
}

static int heap_replace_top(Heap *h, int v) {
    /* pop the maximum and push v in a single sift-down */
    int top = h->data[0];
    h->data[0] = v;
    sift_down(h, 0);
    return top;
}

static int heap_height(Heap *h) {
    int levels = 0;
    for (int n = h->size; n > 0; n >>= 1) levels++;
    return levels;
}

int main(void) {
    printf("Binary heap and priority queue [%s]\n", NEPTUN);
    int values[] = {15, 3, 42, 7, 28, 1, 56, 19, 9, 33, 22, 48, 11};
    int n = (int)(sizeof(values) / sizeof(values[0]));

    Heap *h = heap_new(4);
    for (int i = 0; i < n; i++) heap_push(h, values[i]);
    printf("heap size=%d peek=%d valid=%d sum=%d\n",
           h->size, heap_peek(h), valid_heap(h), heap_sum(h));

    printf("pop order     :");
    Heap *copy = heap_new(h->size);
    for (int i = 0; i < h->size; i++) { heap_grow(copy); copy->data[copy->size++] = h->data[i]; }
    for (int i = copy->size / 2 - 1; i >= 0; i--) sift_down(copy, i);
    while (copy->size) printf(" %d", heap_pop(copy));
    printf("\n");
    free(copy->data); free(copy);

    int arr[13];
    for (int i = 0; i < n; i++) arr[i] = values[i];
    heapsort_desc(arr, n);
    print_array("heapsorted", arr, n);

    printf("3 largest     :");
    Heap *h2 = heap_new(n);
    heap_build(h2, values, n);
    for (int i = 0; i < 3; i++) printf(" %d", heap_pop(h2));
    printf("\n");
    free(h2->data); free(h2);

    Task tasks[] = {{1, 2}, {2, 5}, {3, 1}, {4, 5}, {5, 3}, {6, 4}};
    schedule_tasks(tasks, 6);

    int stream[] = {5, 15, 1, 3, 8, 7, 9, 2, 6};
    running_median(stream, 9);
    int rows[3][5] = {{1,4,7,10,13},{2,5,8,11,14},{3,6,9,12,15}};
    merge_k_sorted(rows, 3, 5);

    int freq[] = {3, 7, 3, 9, 3, 7, 1, 9, 9, 7, 3, 5};
    top_k_frequent(freq, 12, 3);
    printf("2nd largest(stream)=%d 4th largest(stream)=%d\n",
           kth_largest_stream(values, n, 2), kth_largest_stream(values, n, 4));

    int replaced = heap_replace_top(h, 30);
    printf("replace_top: removed=%d new_peek=%d height=%d valid=%d\n",
           replaced, heap_peek(h), heap_height(h), valid_heap(h));

    int checksum = 0;
    for (int i = 0; i < n; i++) checksum += arr[i] * (i + 1);
    printf("weighted checksum=%d\n", checksum);

    free(h->data); free(h);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
