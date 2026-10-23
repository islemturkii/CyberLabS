/* prog_002 - Binary search tree workbench (WYEM7U)
 * Build a BST, run traversals, structural queries, deletion, mirroring,
 * and range queries. Deterministic output, no input. */
#include <stdio.h>
#include <stdlib.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct TNode { int key; struct TNode *left, *right; } TNode;

static TNode *new_tnode(int k) {
    TNode *t = (TNode *)malloc(sizeof(TNode));
    t->key = k; t->left = t->right = NULL; return t;
}

static TNode *bst_insert(TNode *root, int k) {
    if (!root) return new_tnode(k);
    if (k < root->key) root->left = bst_insert(root->left, k);
    else if (k > root->key) root->right = bst_insert(root->right, k);
    return root;
}

static int bst_contains(TNode *root, int k) {
    while (root) {
        if (k == root->key) return 1;
        root = (k < root->key) ? root->left : root->right;
    }
    return 0;
}

static int tree_height(TNode *root) {
    if (!root) return 0;
    int l = tree_height(root->left), r = tree_height(root->right);
    return 1 + (l > r ? l : r);
}

static int node_count(TNode *root) {
    if (!root) return 0;
    return 1 + node_count(root->left) + node_count(root->right);
}

static int leaf_count(TNode *root) {
    if (!root) return 0;
    if (!root->left && !root->right) return 1;
    return leaf_count(root->left) + leaf_count(root->right);
}

static int tree_min(TNode *root) {
    while (root->left) root = root->left;
    return root->key;
}

static int tree_max(TNode *root) {
    while (root->right) root = root->right;
    return root->key;
}

static void inorder(TNode *root) {
    if (!root) return;
    inorder(root->left);
    printf(" %d", root->key);
    inorder(root->right);
}

static void preorder(TNode *root) {
    if (!root) return;
    printf(" %d", root->key);
    preorder(root->left);
    preorder(root->right);
}

static void postorder(TNode *root) {
    if (!root) return;
    postorder(root->left);
    postorder(root->right);
    printf(" %d", root->key);
}

static int sum_tree(TNode *root) {
    if (!root) return 0;
    return root->key + sum_tree(root->left) + sum_tree(root->right);
}

static int count_in_range(TNode *root, int lo, int hi) {
    if (!root) return 0;
    int here = (root->key >= lo && root->key <= hi) ? 1 : 0;
    int left = (root->key > lo) ? count_in_range(root->left, lo, hi) : 0;
    int right = (root->key < hi) ? count_in_range(root->right, lo, hi) : 0;
    return here + left + right;
}

static TNode *bst_delete(TNode *root, int k) {
    if (!root) return NULL;
    if (k < root->key) root->left = bst_delete(root->left, k);
    else if (k > root->key) root->right = bst_delete(root->right, k);
    else {
        if (!root->left) { TNode *r = root->right; free(root); return r; }
        if (!root->right) { TNode *l = root->left; free(root); return l; }
        TNode *succ = root->right;
        while (succ->left) succ = succ->left;
        root->key = succ->key;
        root->right = bst_delete(root->right, succ->key);
    }
    return root;
}

static void mirror(TNode *root) {
    if (!root) return;
    TNode *tmp = root->left; root->left = root->right; root->right = tmp;
    mirror(root->left); mirror(root->right);
}

static int is_bst(TNode *root, long lo, long hi) {
    if (!root) return 1;
    if (root->key <= lo || root->key >= hi) return 0;
    return is_bst(root->left, lo, root->key) && is_bst(root->right, root->key, hi);
}

static int depth_of(TNode *root, int k) {
    int d = 0;
    while (root) {
        if (k == root->key) return d;
        root = (k < root->key) ? root->left : root->right;
        d++;
    }
    return -1;
}

static void free_tree(TNode *root) {
    if (!root) return;
    free_tree(root->left); free_tree(root->right); free(root);
}

static void level_order(TNode *root) {
    if (!root) return;
    TNode *queue[256]; int head = 0, tail = 0;
    queue[tail++] = root;
    printf("level-order:");
    while (head < tail) {
        TNode *cur = queue[head++];
        printf(" %d", cur->key);
        if (cur->left) queue[tail++] = cur->left;
        if (cur->right) queue[tail++] = cur->right;
    }
    printf("\n");
}

static int nodes_at_depth(TNode *root, int d) {
    if (!root) return 0;
    if (d == 0) return 1;
    return nodes_at_depth(root->left, d - 1) + nodes_at_depth(root->right, d - 1);
}

static void fill_inorder(TNode *root, int *out, int *idx) {
    if (!root) return;
    fill_inorder(root->left, out, idx);
    out[(*idx)++] = root->key;
    fill_inorder(root->right, out, idx);
}

static int kth_smallest(TNode *root, int k) {
    int buf[256], idx = 0;
    fill_inorder(root, buf, &idx);
    if (k < 1 || k > idx) return -1;
    return buf[k - 1];
}

static int lca(TNode *root, int a, int b) {
    while (root) {
        if (a < root->key && b < root->key) root = root->left;
        else if (a > root->key && b > root->key) root = root->right;
        else return root->key;
    }
    return -1;
}

static int is_balanced(TNode *root) {
    if (!root) return 1;
    int l = tree_height(root->left), r = tree_height(root->right);
    int diff = l - r; if (diff < 0) diff = -diff;
    return diff <= 1 && is_balanced(root->left) && is_balanced(root->right);
}

static int path_sum_to(TNode *root, int k) {
    int sum = 0;
    while (root) {
        sum += root->key;
        if (k == root->key) return sum;
        root = (k < root->key) ? root->left : root->right;
    }
    return -1;
}

static int successor(TNode *root, int k) {
    int succ = -1;
    while (root) {
        if (k < root->key) { succ = root->key; root = root->left; }
        else root = root->right;
    }
    return succ;
}

static int predecessor(TNode *root, int k) {
    int pred = -1;
    while (root) {
        if (k > root->key) { pred = root->key; root = root->right; }
        else root = root->left;
    }
    return pred;
}

static int range_sum(TNode *root, int lo, int hi) {
    if (!root) return 0;
    if (root->key < lo) return range_sum(root->right, lo, hi);
    if (root->key > hi) return range_sum(root->left, lo, hi);
    return root->key + range_sum(root->left, lo, hi) + range_sum(root->right, lo, hi);
}

int main(void) {
    printf("Binary search tree workbench [%s]\n", NEPTUN);
    int keys[] = {50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45, 65, 75, 5, 90, 55};
    int n = (int)(sizeof(keys) / sizeof(keys[0]));

    TNode *root = NULL;
    for (int i = 0; i < n; i++) root = bst_insert(root, keys[i]);

    printf("inorder  :"); inorder(root);  printf("\n");
    printf("preorder :"); preorder(root); printf("\n");
    printf("postorder:"); postorder(root); printf("\n");

    printf("count=%d leaves=%d height=%d\n",
           node_count(root), leaf_count(root), tree_height(root));
    printf("min=%d max=%d sum=%d\n", tree_min(root), tree_max(root), sum_tree(root));
    printf("is_bst=%d\n", is_bst(root, -1000000, 1000000));

    level_order(root);
    for (int d = 0; d < tree_height(root); d++)
        printf("depth %d has %d nodes\n", d, nodes_at_depth(root, d));
    printf("3rd smallest=%d 7th smallest=%d\n", kth_smallest(root, 3), kth_smallest(root, 7));
    printf("lca(10,25)=%d lca(60,80)=%d lca(5,90)=%d\n",
           lca(root, 10, 25), lca(root, 60, 80), lca(root, 5, 90));
    printf("is_balanced=%d path_sum_to(45)=%d\n", is_balanced(root), path_sum_to(root, 45));

    int probes[] = {25, 33, 90, 1, 55};
    for (int i = 0; i < 5; i++)
        printf("contains(%d)=%d depth=%d\n", probes[i],
               bst_contains(root, probes[i]), depth_of(root, probes[i]));

    printf("in range [30,65]=%d\n", count_in_range(root, 30, 65));
    printf("in range [0,25]=%d\n", count_in_range(root, 0, 25));

    root = bst_delete(root, 30);
    root = bst_delete(root, 70);
    root = bst_delete(root, 50);
    printf("after deleting 30,70,50 inorder:"); inorder(root); printf("\n");
    printf("count=%d height=%d is_bst=%d\n",
           node_count(root), tree_height(root), is_bst(root, -1000000, 1000000));

    mirror(root);
    printf("mirrored preorder:"); preorder(root); printf("\n");
    printf("is_bst after mirror=%d\n", is_bst(root, -1000000, 1000000));

    printf("successor(40)=%d predecessor(40)=%d\n", successor(root, 40), predecessor(root, 40));
    printf("range_sum[30,70]=%d range_sum[0,40]=%d\n", range_sum(root, 30, 70), range_sum(root, 0, 40));

    int checksum = 0;
    for (int i = 0; i < n; i++) checksum += keys[i] * (i + 1);
    printf("weighted key checksum=%d\n", checksum);

    free_tree(root);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
