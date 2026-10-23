/* prog_007 - Trie dictionary with prefix completion (WYEM7U)
 * Builds a 26-way trie from an embedded vocabulary, supports insertion,
 * lookup, deletion, prefix completion, longest common prefix and stats. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define ALPHA 26
#define MAXW 32

typedef struct TrieNode {
    struct TrieNode *child[ALPHA];
    int terminal;
    int passes;
} TrieNode;

static TrieNode *node_new(void) {
    TrieNode *n = (TrieNode *)calloc(1, sizeof(TrieNode));
    return n;
}

static int letter(char c) {
    if (c >= 'a' && c <= 'z') return c - 'a';
    if (c >= 'A' && c <= 'Z') return c - 'A';
    return -1;
}

static int trie_insert(TrieNode *root, const char *w) {
    TrieNode *cur = root;
    for (const char *p = w; *p; p++) {
        int k = letter(*p);
        if (k < 0) return 0;
        if (!cur->child[k]) cur->child[k] = node_new();
        cur = cur->child[k];
        cur->passes++;
    }
    if (cur->terminal) return 0;
    cur->terminal = 1;
    return 1;
}

static TrieNode *walk(TrieNode *root, const char *prefix) {
    TrieNode *cur = root;
    for (const char *p = prefix; *p && cur; p++) {
        int k = letter(*p);
        if (k < 0) return NULL;
        cur = cur->child[k];
    }
    return cur;
}

static int trie_contains(TrieNode *root, const char *w) {
    TrieNode *n = walk(root, w);
    return n && n->terminal;
}

static int count_words(TrieNode *n) {
    if (!n) return 0;
    int c = n->terminal;
    for (int i = 0; i < ALPHA; i++) c += count_words(n->child[i]);
    return c;
}

static int count_nodes(TrieNode *n) {
    if (!n) return 0;
    int c = 1;
    for (int i = 0; i < ALPHA; i++) c += count_nodes(n->child[i]);
    return c;
}

static int height(TrieNode *n) {
    if (!n) return 0;
    int best = 0;
    for (int i = 0; i < ALPHA; i++) {
        int h = height(n->child[i]);
        if (h > best) best = h;
    }
    return best + 1;
}

static void collect(TrieNode *n, char *buf, int depth, int *left) {
    if (!n || *left <= 0) return;
    if (n->terminal) {
        buf[depth] = '\0';
        printf(" %s", buf);
        (*left)--;
    }
    for (int i = 0; i < ALPHA && *left > 0; i++) {
        if (n->child[i]) {
            buf[depth] = (char)('a' + i);
            collect(n->child[i], buf, depth + 1, left);
        }
    }
}

static void complete(TrieNode *root, const char *prefix, int limit) {
    char buf[MAXW];
    TrieNode *n = walk(root, prefix);
    printf("complete('%s'):", prefix);
    if (!n) { printf(" <none>\n"); return; }
    strncpy(buf, prefix, MAXW - 1);
    buf[MAXW - 1] = '\0';
    int left = limit;
    collect(n, buf, (int)strlen(prefix), &left);
    printf("  [%d with prefix]\n", count_words(n));
}

static int has_children(TrieNode *n) {
    for (int i = 0; i < ALPHA; i++) if (n->child[i]) return 1;
    return 0;
}

static int delete_rec(TrieNode *n, const char *w, int *removed) {
    if (!*w) {
        if (!n->terminal) return 0;
        n->terminal = 0;
        *removed = 1;
        return !has_children(n);
    }
    int k = letter(*w);
    if (k < 0 || !n->child[k]) return 0;
    int prune = delete_rec(n->child[k], w + 1, removed);
    if (*removed) n->child[k]->passes--;
    if (prune) {
        free(n->child[k]);
        n->child[k] = NULL;
        return !n->terminal && !has_children(n);
    }
    return 0;
}

static int trie_delete(TrieNode *root, const char *w) {
    int removed = 0;
    delete_rec(root, w, &removed);
    return removed;
}

static void longest_common_prefix(TrieNode *root, char *out) {
    TrieNode *cur = root;
    int len = 0;
    while (cur && !cur->terminal) {
        int only = -1, kids = 0;
        for (int i = 0; i < ALPHA; i++) if (cur->child[i]) { kids++; only = i; }
        if (kids != 1) break;
        out[len++] = (char)('a' + only);
        cur = cur->child[only];
    }
    out[len] = '\0';
}

static int prefix_count(TrieNode *root, const char *prefix) {
    TrieNode *n = walk(root, prefix);
    return n ? n->passes : 0;
}

static void collect_reverse(TrieNode *n, char *buf, int depth, int *left) {
    if (!n || *left <= 0) return;
    for (int i = ALPHA - 1; i >= 0 && *left > 0; i--) {
        if (n->child[i]) {
            buf[depth] = (char)('a' + i);
            collect_reverse(n->child[i], buf, depth + 1, left);
        }
    }
    if (n->terminal && *left > 0) {
        buf[depth] = '\0';
        printf(" %s", buf);
        (*left)--;
    }
}

/* suggest completions for the longest prefix of w that exists in the trie */
static void suggest(TrieNode *root, const char *w) {
    char prefix[MAXW];
    int len = 0;
    TrieNode *cur = root;
    for (const char *p = w; *p && len < MAXW - 1; p++) {
        int k = letter(*p);
        if (k < 0 || !cur->child[k]) break;
        cur = cur->child[k];
        prefix[len++] = *p;
    }
    prefix[len] = '\0';
    printf("suggest('%s') via prefix '%s':", w, prefix);
    char buf[MAXW];
    strcpy(buf, prefix);
    int left = 5;
    collect(cur, buf, len, &left);
    printf("\n");
}

static void length_distribution(TrieNode *n, int depth, int *hist) {
    if (!n) return;
    if (n->terminal && depth < MAXW) hist[depth]++;
    for (int i = 0; i < ALPHA; i++) length_distribution(n->child[i], depth + 1, hist);
}

static int branching_nodes(TrieNode *n) {
    if (!n) return 0;
    int kids = 0, total = 0;
    for (int i = 0; i < ALPHA; i++) {
        if (n->child[i]) { kids++; total += branching_nodes(n->child[i]); }
    }
    return total + (kids > 1);
}

static void trie_free(TrieNode *n) {
    if (!n) return;
    for (int i = 0; i < ALPHA; i++) trie_free(n->child[i]);
    free(n);
}

int main(void) {
    printf("Trie dictionary [%s]\n", NEPTUN);
    const char *vocab[] = {
        "car", "card", "care", "careful", "cart", "carbon", "cat", "catalog",
        "dog", "dodge", "door", "dorm", "do", "trie", "tree", "treat", "trend",
        "triangle", "tribe", "trick", "zebra", "zero", "zone", "car"
    };
    int n = (int)(sizeof(vocab) / sizeof(vocab[0]));
    TrieNode *root = node_new();
    int inserted = 0;
    for (int i = 0; i < n; i++) inserted += trie_insert(root, vocab[i]);
    printf("inserted %d of %d (duplicates rejected)\n", inserted, n);
    printf("words=%d nodes=%d height=%d\n", count_words(root), count_nodes(root), height(root) - 1);

    const char *probes[] = {"car", "ca", "careful", "dorm", "doge", "tri", "zone"};
    for (int i = 0; i < 7; i++)
        printf("contains %-8s -> %d  (prefix passes %d)\n", probes[i],
               trie_contains(root, probes[i]), prefix_count(root, probes[i]));

    complete(root, "car", 10);
    complete(root, "tr", 4);
    complete(root, "do", 10);
    complete(root, "q", 5);

    int del1 = trie_delete(root, "card");
    int del2 = trie_delete(root, "card");
    int del3 = trie_delete(root, "do");
    printf("delete 'card' -> %d, delete 'card' again -> %d, delete 'do' -> %d\n", del1, del2, del3);
    complete(root, "car", 10);
    complete(root, "do", 10);
    printf("words=%d nodes=%d after deletions\n", count_words(root), count_nodes(root));

    char rb[MAXW];
    int left = 8;
    printf("reverse order (first 8):");
    collect_reverse(root, rb, 0, &left);
    printf("\n");
    suggest(root, "carpet");
    suggest(root, "trix");
    suggest(root, "zeal");
    int hist[MAXW] = {0};
    length_distribution(root, 0, hist);
    printf("length distribution:");
    for (int L = 1; L < MAXW; L++) if (hist[L]) printf(" %d:%d", L, hist[L]);
    printf("\nbranching nodes=%d\n", branching_nodes(root));

    TrieNode *sub = node_new();
    const char *group[] = {"interview", "internet", "interval", "internal"};
    for (int i = 0; i < 4; i++) trie_insert(sub, group[i]);
    char lcp[MAXW];
    longest_common_prefix(sub, lcp);
    printf("longest common prefix of group: '%s'\n", lcp);

    trie_free(sub);
    trie_free(root);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
