/* prog_097 - B-tree with configurable minimum degree (WYEM7U)
 * Implements the CLRS B-tree: every node except the root holds between
 * t-1 and 2t-1 keys; insertion splits full nodes on the way down, and
 * deletion borrows from or merges with siblings so that every visited
 * node has at least t keys. With t = 2 it is a 2-3-4 tree. Node reads
 * are counted as simulated disk accesses; height, node count and fill
 * factor are reported for several degrees, and a validator checks key
 * order, key counts and uniform leaf depth after random operations. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXT 16

typedef struct BNode {
    int n;                          /* number of keys */
    int leaf;
    int key[2 * MAXT - 1];
    struct BNode *child[2 * MAXT];
} BNode;

typedef struct {
    BNode *root;
    int t;
    long reads;
    long splits, merges, borrows;
} BTree;

static BNode *node_new(int leaf) {
    BNode *x = calloc(1, sizeof(BNode));
    x->leaf = leaf;
    return x;
}

static void bt_init(BTree *b, int t) {
    memset(b, 0, sizeof(*b));
    b->t = t;
    b->root = node_new(1);
}

static int bt_search(BTree *b, int k) {
    BNode *x = b->root;
    while (x) {
        b->reads++;
        int i = 0;
        while (i < x->n && k > x->key[i]) i++;
        if (i < x->n && k == x->key[i]) return 1;
        if (x->leaf) return 0;
        x = x->child[i];
    }
    return 0;
}

/* splits the full child y = x->child[i] around its median key */
static void split_child(BTree *b, BNode *x, int i) {
    int t = b->t;
    BNode *y = x->child[i];
    BNode *z = node_new(y->leaf);
    z->n = t - 1;
    for (int j = 0; j < t - 1; j++) z->key[j] = y->key[j + t];
    if (!y->leaf)
        for (int j = 0; j < t; j++) z->child[j] = y->child[j + t];
    y->n = t - 1;
    for (int j = x->n; j >= i + 1; j--) x->child[j + 1] = x->child[j];
    x->child[i + 1] = z;
    for (int j = x->n - 1; j >= i; j--) x->key[j + 1] = x->key[j];
    x->key[i] = y->key[t - 1];
    x->n++;
    b->splits++;
}

static void insert_nonfull(BTree *b, BNode *x, int k) {
    int i = x->n - 1;
    if (x->leaf) {
        while (i >= 0 && k < x->key[i]) {
            x->key[i + 1] = x->key[i];
            i--;
        }
        x->key[i + 1] = k;
        x->n++;
        return;
    }
    while (i >= 0 && k < x->key[i]) i--;
    i++;
    b->reads++;
    if (x->child[i]->n == 2 * b->t - 1) {
        split_child(b, x, i);
        if (k > x->key[i]) i++;
    }
    insert_nonfull(b, x->child[i], k);
}

static void bt_insert(BTree *b, int k) {
    if (bt_search(b, k)) return;                     /* keys are unique */
    BNode *r = b->root;
    if (r->n == 2 * b->t - 1) {
        BNode *s = node_new(0);
        s->child[0] = r;
        b->root = s;
        split_child(b, s, 0);
        insert_nonfull(b, s, k);
    } else {
        insert_nonfull(b, r, k);
    }
}

static int max_key(BNode *x) {
    while (!x->leaf) x = x->child[x->n];
    return x->key[x->n - 1];
}

static int min_key(BNode *x) {
    while (!x->leaf) x = x->child[0];
    return x->key[0];
}

/* merges child[i], key[i] and child[i+1] of x into child[i] */
static void merge(BTree *b, BNode *x, int i) {
    BNode *y = x->child[i], *z = x->child[i + 1];
    y->key[y->n] = x->key[i];
    for (int j = 0; j < z->n; j++) y->key[y->n + 1 + j] = z->key[j];
    if (!y->leaf)
        for (int j = 0; j <= z->n; j++) y->child[y->n + 1 + j] = z->child[j];
    y->n += z->n + 1;
    for (int j = i; j < x->n - 1; j++) x->key[j] = x->key[j + 1];
    for (int j = i + 1; j < x->n; j++) x->child[j] = x->child[j + 1];
    x->n--;
    free(z);
    b->merges++;
}

/* makes sure child[i] has at least t keys before descending into it */
static void fill_child(BTree *b, BNode *x, int i) {
    int t = b->t;
    if (i > 0 && x->child[i - 1]->n >= t) {                  /* borrow from the left sibling */
        BNode *c = x->child[i], *l = x->child[i - 1];
        for (int j = c->n - 1; j >= 0; j--) c->key[j + 1] = c->key[j];
        if (!c->leaf)
            for (int j = c->n; j >= 0; j--) c->child[j + 1] = c->child[j];
        c->key[0] = x->key[i - 1];
        if (!c->leaf) c->child[0] = l->child[l->n];
        x->key[i - 1] = l->key[l->n - 1];
        l->n--;
        c->n++;
        b->borrows++;
    } else if (i < x->n && x->child[i + 1]->n >= t) {       /* borrow from the right sibling */
        BNode *c = x->child[i], *r = x->child[i + 1];
        c->key[c->n] = x->key[i];
        if (!c->leaf) c->child[c->n + 1] = r->child[0];
        x->key[i] = r->key[0];
        for (int j = 0; j < r->n - 1; j++) r->key[j] = r->key[j + 1];
        if (!r->leaf)
            for (int j = 0; j < r->n; j++) r->child[j] = r->child[j + 1];
        r->n--;
        c->n++;
        b->borrows++;
    } else if (i < x->n) {
        merge(b, x, i);
    } else {
        merge(b, x, i - 1);
    }
}

static int delete_from(BTree *b, BNode *x, int k) {
    int t = b->t;
    int i = 0;
    while (i < x->n && k > x->key[i]) i++;
    if (i < x->n && x->key[i] == k) {
        if (x->leaf) {
            for (int j = i; j < x->n - 1; j++) x->key[j] = x->key[j + 1];
            x->n--;
            return 1;
        }
        if (x->child[i]->n >= t) {
            int pred = max_key(x->child[i]);
            x->key[i] = pred;
            return delete_from(b, x->child[i], pred);
        }
        if (x->child[i + 1]->n >= t) {
            int succ = min_key(x->child[i + 1]);
            x->key[i] = succ;
            return delete_from(b, x->child[i + 1], succ);
        }
        merge(b, x, i);
        return delete_from(b, x->child[i], k);
    }
    if (x->leaf) return 0;
    int last = (i == x->n);
    b->reads++;
    if (x->child[i]->n < t) fill_child(b, x, i);
    if (last && i > x->n) i--;                               /* the last child was merged into its left */
    return delete_from(b, x->child[i], k);
}

static int bt_delete(BTree *b, int k) {
    int ok = delete_from(b, b->root, k);
    if (b->root->n == 0 && !b->root->leaf) {                 /* tree shrinks in height */
        BNode *old = b->root;
        b->root = old->child[0];
        free(old);
    }
    return ok;
}

typedef struct {
    int ok, leaf_depth, nodes, keys;
    long prev;
} Check;

static void validate(const BTree *b, const BNode *x, int depth, Check *c) {
    c->nodes++;
    c->keys += x->n;
    if (x != b->root && (x->n < b->t - 1 || x->n > 2 * b->t - 1)) c->ok = 0;
    for (int i = 0; i <= x->n; i++) {
        if (!x->leaf) validate(b, x->child[i], depth + 1, c);
        if (i < x->n) {
            if (x->key[i] <= c->prev) c->ok = 0;               /* in-order keys must increase */
            c->prev = x->key[i];
        }
    }
    if (x->leaf) {
        if (c->leaf_depth < 0) c->leaf_depth = depth;
        else if (c->leaf_depth != depth) c->ok = 0;
    }
}

static Check check_tree(const BTree *b) {
    Check c = {1, -1, 0, 0, -1000000000L};
    validate(b, b->root, 0, &c);
    return c;
}

/* keys are shown as characters when they are printable ASCII codes */
static void print_node(const BNode *x, int depth) {
    printf("    %*s[", 2 * depth, "");
    for (int i = 0; i < x->n; i++) {
        if (i) putchar(' ');
        if (x->key[i] >= 33 && x->key[i] < 127) printf("%c", x->key[i]);
        else printf("%d", x->key[i]);
    }
    printf("]\n");
    if (!x->leaf)
        for (int i = 0; i <= x->n; i++) print_node(x->child[i], depth + 1);
}

static void free_nodes(BNode *x) {
    if (!x->leaf)
        for (int i = 0; i <= x->n; i++) free_nodes(x->child[i]);
    free(x);
}

int main(void) {
    printf("B-tree [%s]\n", NEPTUN);
    BTree b;
    bt_init(&b, 2);
    const char *word = "WYEM7U CYBERSECURITY LAB";
    for (const char *p = word; *p; p++)
        if (*p != ' ') bt_insert(&b, *p);
    printf("2-3-4 tree (t=2) of the distinct letters/digits of \"%s\" (keys are character codes):\n", word);
    print_node(b.root, 0);
    int dels[] = {'Y', 'E', 'R', 'A', '7'};
    for (int i = 0; i < 5; i++) bt_delete(&b, dels[i]);
    printf("after deleting Y E R A 7 (splits %ld, merges %ld, borrows %ld):\n", b.splits, b.merges, b.borrows);
    print_node(b.root, 0);
    Check c = check_tree(&b);
    printf("  valid %s, %d keys in %d nodes\n", c.ok ? "yes" : "NO", c.keys, c.nodes);
    free_nodes(b.root);

    int degrees[] = {2, 3, 5, 10, 16};
    printf("  t   height  nodes   fill    reads/search  splits  merges  borrows  valid\n");
    for (int d = 0; d < 5; d++) {
        bt_init(&b, degrees[d]);
        unsigned s = 2718u;
        int present = 0;
        for (int i = 0; i < 40000; i++) {
            s = s * 1664525u + 1013904223u;
            bt_insert(&b, (int)((s >> 8) % 100000));
        }
        for (int i = 0; i < 15000; i++) {
            s = s * 1664525u + 1013904223u;
            bt_delete(&b, (int)((s >> 8) % 100000));
        }
        c = check_tree(&b);
        b.reads = 0;
        s = 99u;
        for (int i = 0; i < 10000; i++) {
            s = s * 1664525u + 1013904223u;
            present += bt_search(&b, (int)((s >> 8) % 100000));
        }
        double fill = (double)c.keys / (c.nodes * (2.0 * degrees[d] - 1));
        printf("  %-3d %4d  %6d  %5.1f%%  %8.2f      %6ld  %6ld  %7ld  %s (%d keys, %d hits)\n", degrees[d],
               c.leaf_depth + 1, c.nodes, 100 * fill, b.reads / 10000.0, b.splits, b.merges, b.borrows,
               c.ok ? "yes" : "NO", c.keys, present);
        free_nodes(b.root);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
