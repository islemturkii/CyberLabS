/* prog_001 - Singly linked list laboratory (WYEM7U)
 * A self-contained suite of singly linked list algorithms: construction,
 * traversal, structural transforms, sorting, set-like operations, and
 * numeric analyses. Deterministic: no input, fixed data, prints a report. */
#include <stdio.h>
#include <stdlib.h>

static const char NEPTUN[] = "WYEM7U";   /* NEPTUN code embedded in output */

typedef struct Node { int value; struct Node *next; } Node;

static Node *make_node(int v) {
    Node *n = (Node *)malloc(sizeof(Node));
    n->value = v; n->next = NULL; return n;
}

static Node *push_front(Node *head, int v) {
    Node *n = make_node(v); n->next = head; return n;
}

static Node *append(Node *head, int v) {
    Node *n = make_node(v);
    if (!head) return n;
    Node *c = head;
    while (c->next) c = c->next;
    c->next = n; return head;
}

static int length(Node *head) {
    int k = 0;
    for (Node *c = head; c; c = c->next) k++;
    return k;
}

static void print_list(const char *label, Node *head) {
    printf("%-16s:", label);
    for (Node *c = head; c; c = c->next) printf(" %d", c->value);
    printf("\n");
}

static Node *reverse_list(Node *head) {
    Node *prev = NULL;
    while (head) { Node *nx = head->next; head->next = prev; prev = head; head = nx; }
    return prev;
}

static Node *split_half(Node *head) {
    if (!head || !head->next) return NULL;
    Node *slow = head, *fast = head->next;
    while (fast && fast->next) { slow = slow->next; fast = fast->next->next; }
    Node *second = slow->next; slow->next = NULL; return second;
}

static Node *merge_sorted(Node *a, Node *b) {
    Node dummy; Node *tail = &dummy; dummy.next = NULL;
    while (a && b) {
        if (a->value <= b->value) { tail->next = a; a = a->next; }
        else { tail->next = b; b = b->next; }
        tail = tail->next;
    }
    tail->next = a ? a : b;
    return dummy.next;
}

static Node *merge_sort(Node *head) {
    if (!head || !head->next) return head;
    Node *second = split_half(head);
    return merge_sorted(merge_sort(head), merge_sort(second));
}

static Node *dedup_sorted(Node *head) {
    for (Node *c = head; c && c->next; ) {
        if (c->value == c->next->value) {
            Node *dup = c->next; c->next = dup->next; free(dup);
        } else c = c->next;
    }
    return head;
}

static Node *rotate_left(Node *head, int k) {
    int len = length(head);
    if (len < 2) return head;
    k %= len; if (k == 0) return head;
    Node *c = head;
    for (int i = 1; i < k; i++) c = c->next;
    Node *new_head = c->next; c->next = NULL;
    Node *t = new_head;
    while (t->next) t = t->next;
    t->next = head;
    return new_head;
}

static int sum_list(Node *head) {
    int s = 0;
    for (Node *c = head; c; c = c->next) s += c->value;
    return s;
}

static int max_list(Node *head) {
    int m = head ? head->value : 0;
    for (Node *c = head; c; c = c->next) if (c->value > m) m = c->value;
    return m;
}

static int min_list(Node *head) {
    int m = head ? head->value : 0;
    for (Node *c = head; c; c = c->next) if (c->value < m) m = c->value;
    return m;
}

static int count_value(Node *head, int v) {
    int k = 0;
    for (Node *c = head; c; c = c->next) if (c->value == v) k++;
    return k;
}

static Node *remove_value(Node *head, int v) {
    while (head && head->value == v) { Node *d = head; head = head->next; free(d); }
    for (Node *c = head; c && c->next; ) {
        if (c->next->value == v) { Node *d = c->next; c->next = d->next; free(d); }
        else c = c->next;
    }
    return head;
}

static Node *partition_parity(Node *head) {
    Node evens; Node odds; Node *te = &evens, *to = &odds;
    evens.next = odds.next = NULL;
    for (Node *c = head; c; c = c->next) {
        if (c->value % 2 == 0) { te->next = c; te = c; }
        else { to->next = c; to = c; }
    }
    to->next = NULL; te->next = odds.next;
    return evens.next;
}

static int is_palindrome(Node *head) {
    int n = length(head), i = 0;
    int *a = (int *)malloc(sizeof(int) * (n > 0 ? n : 1));
    for (Node *c = head; c; c = c->next) a[i++] = c->value;
    int ok = 1;
    for (int l = 0, r = n - 1; l < r; l++, r--) if (a[l] != a[r]) { ok = 0; break; }
    free(a); return ok;
}

static Node *interleave(Node *a, Node *b) {
    Node dummy; Node *tail = &dummy; dummy.next = NULL;
    while (a || b) {
        if (a) { tail->next = a; tail = a; a = a->next; }
        if (b) { tail->next = b; tail = b; b = b->next; }
    }
    tail->next = NULL; return dummy.next;
}

static int nth_from_end(Node *head, int k) {
    Node *lead = head;
    for (int i = 0; i < k; i++) { if (!lead) return -1; lead = lead->next; }
    Node *trail = head;
    while (lead) { lead = lead->next; trail = trail->next; }
    return trail ? trail->value : -1;
}

static void free_list(Node *head) {
    while (head) { Node *nx = head->next; free(head); head = nx; }
}

static Node *copy_list(Node *head) {
    Node *out = NULL;
    for (Node *c = head; c; c = c->next) out = append(out, c->value);
    return out;
}

static Node *insertion_sorted_insert(Node *head, int v) {
    Node *n = make_node(v);
    if (!head || v < head->value) { n->next = head; return n; }
    Node *c = head;
    while (c->next && c->next->value < v) c = c->next;
    n->next = c->next; c->next = n; return head;
}

static Node *build_insertion_sorted(int *a, int n) {
    Node *head = NULL;
    for (int i = 0; i < n; i++) head = insertion_sorted_insert(head, a[i]);
    return head;
}

static int range_span(Node *head) {
    if (!head) return 0;
    return max_list(head) - min_list(head);
}

int main(void) {
    printf("Singly linked list laboratory [%s]\n", NEPTUN);
    int seed[] = {17, 4, 42, 4, 9, 23, 17, 1, 55, 23, 8, 16, 42, 0, 31, 12, 7, 7};
    int count = (int)(sizeof(seed) / sizeof(seed[0]));

    Node *list = NULL;
    for (int i = 0; i < count; i++) list = append(list, seed[i]);
    print_list("initial", list);
    printf("length=%d sum=%d min=%d max=%d\n",
           length(list), sum_list(list), min_list(list), max_list(list));
    printf("count(7)=%d count(42)=%d\n", count_value(list, 7), count_value(list, 42));

    Node *backup = copy_list(list);

    list = reverse_list(list);
    print_list("reversed", list);

    list = partition_parity(list);
    print_list("evens|odds", list);

    list = merge_sort(list);
    print_list("sorted", list);
    printf("is_palindrome(sorted)=%d\n", is_palindrome(list));

    printf("2nd from end=%d  5th from end=%d\n",
           nth_from_end(list, 2), nth_from_end(list, 5));

    list = dedup_sorted(list);
    print_list("deduped", list);
    printf("after dedup length=%d sum=%d\n", length(list), sum_list(list));

    list = remove_value(list, 17);
    print_list("no17", list);

    list = rotate_left(list, 3);
    print_list("rotated3", list);

    Node *squares = NULL;
    for (int i = 1; i <= 7; i++) squares = push_front(squares, i * i);
    print_list("squares", squares);
    squares = merge_sort(squares);
    print_list("squares_sorted", squares);

    Node *woven = interleave(copy_list(list), copy_list(squares));
    print_list("interleaved", woven);
    printf("interleaved length=%d sum=%d\n", length(woven), sum_list(woven));

    Node *merged = merge_sorted(merge_sort(copy_list(list)), merge_sort(squares));
    print_list("merged", merged);
    printf("merged length=%d sum=%d min=%d max=%d\n",
           length(merged), sum_list(merged), min_list(merged), max_list(merged));

    int checksum = 0, idx = 0;
    for (Node *c = merged; c; c = c->next, idx++) checksum += c->value * (idx + 1);
    printf("weighted checksum=%d\n", checksum);

    int palin = is_palindrome(backup);
    printf("original palindrome=%d\n", palin);


    int small[] = {9, 3, 7, 1, 8, 2, 5};
    Node *ins = build_insertion_sorted(small, 7);
    print_list("insert_sorted", ins);
    printf("range_span=%d sum=%d\n", range_span(ins), sum_list(ins));
    free_list(ins);

    free_list(list); free_list(merged); free_list(woven); free_list(backup);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
