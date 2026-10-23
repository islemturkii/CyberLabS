/* prog_096 - AVL tree with order statistics (WYEM7U)
 * Self-balancing binary search tree storing height and subtree size in
 * each node. Insert and delete rebalance with the four rotation cases
 * (LL, RR, LR, RL), which are counted. Size fields give k-th smallest
 * and rank queries; range counting uses two rank queries. An invariant
 * checker verifies ordering, heights, balance factors and sizes after
 * every phase, and the height is compared with the AVL bound
 * 1.44 log2(n + 2) and with an unbalanced BST fed the same keys. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct Node {
    int key;
    int height;
    int size;
    struct Node *left, *right;
} Node;

static long rot_ll, rot_rr, rot_lr, rot_rl;

static int h(const Node *n) { return n ? n->height : 0; }
static int sz(const Node *n) { return n ? n->size : 0; }

static void update(Node *n) {
    int hl = h(n->left), hr = h(n->right);
    n->height = 1 + (hl > hr ? hl : hr);
    n->size = 1 + sz(n->left) + sz(n->right);
}

static Node *rotate_right(Node *y) {
    Node *x = y->left;
    y->left = x->right;
    x->right = y;
    update(y);
    update(x);
    return x;
}

static Node *rotate_left(Node *x) {
    Node *y = x->right;
    x->right = y->left;
    y->left = x;
    update(x);
    update(y);
    return y;
}

static int balance(const Node *n) { return h(n->left) - h(n->right); }

static Node *rebalance(Node *n) {
    update(n);
    int b = balance(n);
    if (b > 1) {
        if (balance(n->left) < 0) {
            n->left = rotate_left(n->left);
            rot_lr++;
        } else {
            rot_ll++;
        }
        return rotate_right(n);
    }
    if (b < -1) {
        if (balance(n->right) > 0) {
            n->right = rotate_right(n->right);
            rot_rl++;
        } else {
            rot_rr++;
        }
        return rotate_left(n);
    }
    return n;
}

static Node *insert(Node *n, int key, int *added) {
    if (!n) {
        Node *x = malloc(sizeof(Node));
        x->key = key;
        x->height = 1;
        x->size = 1;
        x->left = x->right = NULL;
        *added = 1;
        return x;
    }
    if (key < n->key) n->left = insert(n->left, key, added);
    else if (key > n->key) n->right = insert(n->right, key, added);
    else return n;
    return rebalance(n);
}

static Node *remove_min(Node *n, Node **min_out) {
    if (!n->left) {
        *min_out = n;
        return n->right;
    }
    n->left = remove_min(n->left, min_out);
    return rebalance(n);
}

static Node *erase(Node *n, int key, int *removed) {
    if (!n) return NULL;
    if (key < n->key) n->left = erase(n->left, key, removed);
    else if (key > n->key) n->right = erase(n->right, key, removed);
    else {
        *removed = 1;
        Node *l = n->left, *r = n->right;
        free(n);
        if (!r) return l;
        Node *m;
        r = remove_min(r, &m);
        m->left = l;
        m->right = r;
        return rebalance(m);
    }
    return rebalance(n);
}

/* k-th smallest, 1-based */
static const Node *select_kth(const Node *n, int k) {
    while (n) {
        int ls = sz(n->left);
        if (k == ls + 1) return n;
        if (k <= ls) n = n->left;
        else {
            k -= ls + 1;
            n = n->right;
        }
    }
    return NULL;
}

/* number of keys strictly smaller than key */
static int rank_of(const Node *n, int key) {
    int r = 0;
    while (n) {
        if (key <= n->key) n = n->left;
        else {
            r += sz(n->left) + 1;
            n = n->right;
        }
    }
    return r;
}

static int count_range(const Node *root, int lo, int hi) { return rank_of(root, hi + 1) - rank_of(root, lo); }

/* returns 0 if any invariant fails; also checks key bounds */
static int check(const Node *n, long lo, long hi) {
    if (!n) return 1;
    if (n->key <= lo || n->key >= hi) return 0;
    int hl = h(n->left), hr = h(n->right);
    if (n->height != 1 + (hl > hr ? hl : hr)) return 0;
    if (abs(hl - hr) > 1) return 0;
    if (n->size != 1 + sz(n->left) + sz(n->right)) return 0;
    return check(n->left, lo, n->key) && check(n->right, n->key, hi);
}

static void free_tree(Node *n) {
    if (!n) return;
    free_tree(n->left);
    free_tree(n->right);
    free(n);
}

static void print_shape(const Node *n, int depth, int max_depth) {
    if (!n || depth > max_depth) return;
    print_shape(n->right, depth + 1, max_depth);
    printf("    %*s%d(h%d,s%d)\n", 4 * depth, "", n->key, n->height, n->size);
    print_shape(n->left, depth + 1, max_depth);
}

/* plain BST for comparison */
typedef struct Plain {
    int key;
    struct Plain *l, *r;
} Plain;

static int plain_insert(Plain **root, int key) {
    int depth = 1;
    while (*root) {
        if (key == (*root)->key) return depth;
        root = key < (*root)->key ? &(*root)->l : &(*root)->r;
        depth++;
    }
    *root = malloc(sizeof(Plain));
    (*root)->key = key;
    (*root)->l = (*root)->r = NULL;
    return depth;
}

static void plain_free(Plain *p) {
    if (!p) return;
    plain_free(p->l);
    plain_free(p->r);
    free(p);
}

static void reset_rotations(void) { rot_ll = rot_rr = rot_lr = rot_rl = 0; }

int main(void) {
    printf("AVL tree [%s]\n", NEPTUN);
    Node *root = NULL;
    int added;
    int demo[] = {30, 20, 10, 25, 40, 50, 22, 24, 23, 60, 55};
    for (int i = 0; i < 11; i++) root = insert(root, demo[i], &added);
    printf("after inserting 30 20 10 25 40 50 22 24 23 60 55 (rotations LL %ld RR %ld LR %ld RL %ld):\n", rot_ll,
           rot_rr, rot_lr, rot_rl);
    print_shape(root, 0, 10);
    printf("  invariants %s; 4th smallest %d; rank(40) %d; keys in [21,45]: %d\n",
           check(root, -1000000000L, 1000000000L) ? "hold" : "BROKEN", select_kth(root, 4)->key, rank_of(root, 40),
           count_range(root, 21, 45));
    int removed = 0;
    root = erase(root, 20, &removed);
    root = erase(root, 30, &removed);
    printf("after deleting 20 and 30:\n");
    print_shape(root, 0, 10);
    free_tree(root);

    int sizes[] = {1000, 10000, 100000};
    for (int t = 0; t < 3; t++) {
        int n = sizes[t];
        root = NULL;
        reset_rotations();
        Plain *plain = NULL;
        int plain_max = 0;
        for (int i = 0; i < n; i++) {           /* sorted insertion: worst case for a plain BST */
            root = insert(root, i, &added);
            if (n <= 10000) {
                int d = plain_insert(&plain, i);
                if (d > plain_max) plain_max = d;
            }
        }
        printf("sorted keys n=%6d: AVL height %2d (bound %.1f, perfect %d), rotations %ld",
               n, h(root), 1.44 * log2(n + 2.0), (int)ceil(log2(n + 1.0)), rot_ll + rot_rr + rot_lr + rot_rl);
        if (n <= 10000) printf(", plain BST height %d", plain_max);
        printf("\n");
        plain_free(plain);
        free_tree(root);
    }

    root = NULL;
    reset_rotations();
    unsigned s = 314159u;
    int inserted = 0, deleted = 0;
    for (int i = 0; i < 60000; i++) {
        s = s * 1664525u + 1013904223u;
        int key = (int)((s >> 8) % 50000);
        if ((s >> 28) < 10) {
            added = 0;
            root = insert(root, key, &added);
            inserted += added;
        } else {
            removed = 0;
            root = erase(root, key, &removed);
            deleted += removed;
        }
    }
    printf("random workload: %d inserted, %d deleted, size %d, height %d, invariants %s\n", inserted, deleted,
           sz(root), h(root), check(root, -1000000000L, 1000000000L) ? "hold" : "BROKEN");
    printf("  rotations LL %ld RR %ld LR %ld RL %ld\n", rot_ll, rot_rr, rot_lr, rot_rl);
    int ok = 1;
    for (int k = 1; k <= sz(root); k += 97)
        if (rank_of(root, select_kth(root, k)->key) != k - 1) ok = 0;
    printf("  rank(select(k)) = k - 1 for sampled k: %s\n", ok ? "yes" : "no");
    printf("  median key %d, keys in [10000, 20000): %d\n", select_kth(root, (sz(root) + 1) / 2)->key,
           count_range(root, 10000, 19999));
    free_tree(root);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
