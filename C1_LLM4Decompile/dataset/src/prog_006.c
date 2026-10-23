/* prog_006 - Chained hash table word frequency analyser (WYEM7U)
 * Tokenises an embedded text, counts words in a separately chained hash
 * table with dynamic resizing, and reports frequency and bucket statistics. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

typedef struct Entry {
    char *word;
    int count;
    struct Entry *next;
} Entry;

typedef struct {
    Entry **buckets;
    int nbuckets;
    int size;
    int resizes;
} Table;

static const char *TEXT =
    "the quick brown fox jumps over the lazy dog while the dog sleeps "
    "under the old oak tree near the river the river runs fast and the "
    "fox runs faster than the river a lazy afternoon for a lazy dog "
    "brown leaves fall from the oak tree into the fast river and the "
    "quick fox watches the leaves drift away from the old tree";

static unsigned long djb2(const char *s) {
    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char)*s++)) h = ((h << 5) + h) + c;
    return h;
}

static unsigned long fnv1a(const char *s) {
    unsigned long h = 2166136261UL;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 16777619UL;
        h &= 0xFFFFFFFFUL;
    }
    return h;
}

static char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *d = (char *)malloc(n);
    memcpy(d, s, n);
    return d;
}

static Table *table_new(int n) {
    Table *t = (Table *)malloc(sizeof(Table));
    t->buckets = (Entry **)calloc((size_t)n, sizeof(Entry *));
    t->nbuckets = n;
    t->size = 0;
    t->resizes = 0;
    return t;
}

static void table_rehash(Table *t, int newn) {
    Entry **nb = (Entry **)calloc((size_t)newn, sizeof(Entry *));
    for (int i = 0; i < t->nbuckets; i++) {
        Entry *e = t->buckets[i];
        while (e) {
            Entry *nx = e->next;
            unsigned long idx = djb2(e->word) % (unsigned long)newn;
            e->next = nb[idx];
            nb[idx] = e;
            e = nx;
        }
    }
    free(t->buckets);
    t->buckets = nb;
    t->nbuckets = newn;
    t->resizes++;
}

static void table_add(Table *t, const char *word) {
    unsigned long idx = djb2(word) % (unsigned long)t->nbuckets;
    for (Entry *e = t->buckets[idx]; e; e = e->next) {
        if (strcmp(e->word, word) == 0) { e->count++; return; }
    }
    Entry *e = (Entry *)malloc(sizeof(Entry));
    e->word = dup_str(word);
    e->count = 1;
    e->next = t->buckets[idx];
    t->buckets[idx] = e;
    t->size++;
    if (t->size > t->nbuckets * 2) table_rehash(t, t->nbuckets * 2 + 1);
}

static int table_get(Table *t, const char *word) {
    unsigned long idx = djb2(word) % (unsigned long)t->nbuckets;
    for (Entry *e = t->buckets[idx]; e; e = e->next)
        if (strcmp(e->word, word) == 0) return e->count;
    return 0;
}

static int table_remove(Table *t, const char *word) {
    unsigned long idx = djb2(word) % (unsigned long)t->nbuckets;
    Entry **pp = &t->buckets[idx];
    while (*pp) {
        if (strcmp((*pp)->word, word) == 0) {
            Entry *d = *pp;
            *pp = d->next;
            free(d->word);
            free(d);
            t->size--;
            return 1;
        }
        pp = &(*pp)->next;
    }
    return 0;
}

static int tokenize_and_count(Table *t, const char *text) {
    char buf[64];
    int len = 0, words = 0;
    for (const char *p = text;; p++) {
        if (*p && isalpha((unsigned char)*p)) {
            if (len < 63) buf[len++] = (char)tolower((unsigned char)*p);
        } else {
            if (len > 0) {
                buf[len] = '\0';
                table_add(t, buf);
                words++;
                len = 0;
            }
            if (!*p) break;
        }
    }
    return words;
}

static int cmp_entry(const void *a, const void *b) {
    const Entry *x = *(const Entry * const *)a;
    const Entry *y = *(const Entry * const *)b;
    if (y->count != x->count) return y->count - x->count;
    return strcmp(x->word, y->word);
}

static Entry **snapshot(Table *t) {
    Entry **arr = (Entry **)malloc(sizeof(Entry *) * (size_t)(t->size ? t->size : 1));
    int k = 0;
    for (int i = 0; i < t->nbuckets; i++)
        for (Entry *e = t->buckets[i]; e; e = e->next) arr[k++] = e;
    qsort(arr, (size_t)k, sizeof(Entry *), cmp_entry);
    return arr;
}

static void bucket_stats(Table *t) {
    int empty = 0, longest = 0;
    double sumsq = 0;
    for (int i = 0; i < t->nbuckets; i++) {
        int len = 0;
        for (Entry *e = t->buckets[i]; e; e = e->next) len++;
        if (len == 0) empty++;
        if (len > longest) longest = len;
        sumsq += (double)len * len;
    }
    double load = (double)t->size / t->nbuckets;
    printf("buckets=%d entries=%d load=%.2f empty=%d longest_chain=%d resizes=%d\n",
           t->nbuckets, t->size, load, empty, longest, t->resizes);
    printf("mean squared chain length=%.3f\n", sumsq / t->nbuckets);
}

static void compare_hashes(Table *t) {
    int same = 0, total = 0;
    for (int i = 0; i < t->nbuckets; i++)
        for (Entry *e = t->buckets[i]; e; e = e->next) {
            total++;
            if (djb2(e->word) % 7 == fnv1a(e->word) % 7) same++;
        }
    printf("djb2 vs fnv1a agree mod 7 on %d of %d words\n", same, total);
}

static void length_histogram(Table *t) {
    int hist[16] = {0};
    for (int i = 0; i < t->nbuckets; i++)
        for (Entry *e = t->buckets[i]; e; e = e->next) {
            int L = (int)strlen(e->word);
            hist[L < 15 ? L : 15] += e->count;
        }
    printf("word-length histogram (weighted by count):\n");
    for (int L = 1; L < 16; L++) {
        if (!hist[L]) continue;
        printf("  len %2d | ", L);
        for (int k = 0; k < hist[L]; k++) putchar('#');
        printf(" %d\n", hist[L]);
    }
}

/* count adjacent word pairs into a second table keyed by "w1 w2" */
static int count_bigrams(Table *bt, const char *text) {
    char prev[64] = "", cur[64], key[130];
    int len = 0, pairs = 0;
    for (const char *p = text;; p++) {
        if (*p && isalpha((unsigned char)*p)) {
            if (len < 63) cur[len++] = (char)tolower((unsigned char)*p);
        } else {
            if (len > 0) {
                cur[len] = '\0';
                if (prev[0]) {
                    snprintf(key, sizeof(key), "%s %s", prev, cur);
                    table_add(bt, key);
                    pairs++;
                }
                strcpy(prev, cur);
                len = 0;
            }
            if (!*p) break;
        }
    }
    return pairs;
}

static int list_hapax(Table *t, int limit) {
    int found = 0;
    printf("hapax legomena:");
    for (int i = 0; i < t->nbuckets; i++)
        for (Entry *e = t->buckets[i]; e; e = e->next)
            if (e->count == 1) {
                if (found < limit) printf(" %s", e->word);
                found++;
            }
    printf("  (%d total)\n", found);
    return found;
}

static void table_free(Table *t) {
    for (int i = 0; i < t->nbuckets; i++) {
        Entry *e = t->buckets[i];
        while (e) {
            Entry *nx = e->next;
            free(e->word);
            free(e);
            e = nx;
        }
    }
    free(t->buckets);
    free(t);
}

int main(void) {
    printf("Hash table word frequency analyser [%s]\n", NEPTUN);
    Table *t = table_new(5);
    int words = tokenize_and_count(t, TEXT);
    printf("tokens=%d distinct=%d\n", words, t->size);
    bucket_stats(t);

    Entry **top = snapshot(t);
    printf("top 8 words:\n");
    for (int i = 0; i < 8 && i < t->size; i++)
        printf("  %-10s %d\n", top[i]->word, top[i]->count);
    free(top);

    const char *probe[] = {"the", "fox", "river", "cat", "lazy", "oak"};
    for (int i = 0; i < 6; i++) printf("lookup %-6s -> %d\n", probe[i], table_get(t, probe[i]));

    int removed_the = table_remove(t, "the");
    int removed_cat = table_remove(t, "cat");
    printf("remove 'the': %d, remove 'cat': %d, distinct now=%d\n", removed_the, removed_cat, t->size);
    compare_hashes(t);
    length_histogram(t);

    list_hapax(t, 10);
    Table *bt = table_new(7);
    int pairs = count_bigrams(bt, TEXT);
    Entry **btop = snapshot(bt);
    printf("bigrams=%d distinct=%d, top 5:\n", pairs, bt->size);
    for (int i = 0; i < 5 && i < bt->size; i++)
        printf("  %-16s %d\n", btop[i]->word, btop[i]->count);
    free(btop);
    table_free(bt);

    unsigned long digest = 0;
    for (int i = 0; i < t->nbuckets; i++)
        for (Entry *e = t->buckets[i]; e; e = e->next) digest ^= djb2(e->word) * (unsigned long)e->count;
    printf("table digest=%lu\n", digest & 0xFFFFFFFFUL);
    table_free(t);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
