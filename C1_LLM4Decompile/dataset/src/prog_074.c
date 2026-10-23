/* prog_074 - Anagram grouping and word puzzles (WYEM7U)
 * A built-in word list is grouped into anagram classes with two keys:
 * the sorted-letter signature (string hash table with chaining) and a
 * 26-letter count vector packed into a prime product. Also finds words
 * that can be built from a rack of tiles (multiset containment), scores
 * them with Scrabble letter values, detects pangram-like coverage,
 * computes the "anagram distance" (letters to delete to make two words
 * anagrams), lists words hidden in a phrase and finds two-word anagrams. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

static const char *WORDS[] = {
    "listen", "silent", "enlist", "tinsel", "inlets", "google", "stone", "tones", "notes", "onset", "seton",
    "night", "thing", "angel", "glean", "angle", "evil", "vile", "live", "veil", "levi", "elvis", "lives",
    "dusty", "study", "inch", "chin", "brag", "grab", "cat", "act", "tac", "dog", "god", "below", "elbow",
    "state", "taste", "tates", "teats", "meat", "team", "mate", "tame", "item", "time", "mite", "emit",
    "secure", "rescue", "recuse", "cruel", "lucre", "ulcer", "peach", "cheap", "parse", "spare", "pears",
    "reaps", "spear", "rapes", "apple", "zebra", "quartz", "rhythm", "algorithm", "logarithm", "tea", "eat",
    "ate", "eta"
};
#define NWORDS (int)(sizeof(WORDS) / sizeof(WORDS[0]))

static int cmp_char(const void *a, const void *b) { return *(const char *)a - *(const char *)b; }

static void signature(const char *w, char *out) {
    strcpy(out, w);
    qsort(out, strlen(out), 1, cmp_char);
}

static const unsigned long long PRIMES[26] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41,
                                              43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101};

/* product of one prime per letter: equal products <=> same multiset (until overflow) */
static unsigned long long prime_key(const char *w) {
    unsigned long long k = 1;
    for (; *w; w++) k *= PRIMES[*w - 'a'];
    return k;
}

#define BUCKETS 64

typedef struct Group {
    char sig[24];
    int members[16];
    int count;
    struct Group *next;
} Group;

static Group group_pool[NWORDS];
static int groups_used;
static Group *table[BUCKETS];

static unsigned hash_str(const char *s) {
    unsigned h = 2166136261u;           /* FNV-1a */
    for (; *s; s++) {
        h ^= (unsigned char)*s;
        h *= 16777619u;
    }
    return h;
}

static void add_word(int idx) {
    char sig[24];
    signature(WORDS[idx], sig);
    unsigned b = hash_str(sig) % BUCKETS;
    Group *g = table[b];
    while (g && strcmp(g->sig, sig) != 0) g = g->next;
    if (!g) {
        g = &group_pool[groups_used++];
        strcpy(g->sig, sig);
        g->count = 0;
        g->next = table[b];
        table[b] = g;
    }
    if (g->count < 16) g->members[g->count++] = idx;
}

static int cmp_group(const void *a, const void *b) {
    const Group *x = *(const Group *const *)a, *y = *(const Group *const *)b;
    if (x->count != y->count) return y->count - x->count;
    return strcmp(x->sig, y->sig);
}

static void letter_counts(const char *w, int *c) {
    memset(c, 0, 26 * sizeof(int));
    for (; *w; w++)
        if (isalpha((unsigned char)*w)) c[tolower((unsigned char)*w) - 'a']++;
}

static int can_build(const char *word, const int *rack) {
    int need[26];
    letter_counts(word, need);
    for (int i = 0; i < 26; i++)
        if (need[i] > rack[i]) return 0;
    return 1;
}

static const int SCRABBLE[26] = {1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};

static int score(const char *w) {
    int s = 0;
    for (; *w; w++) s += SCRABBLE[*w - 'a'];
    return s;
}

static int anagram_distance(const char *a, const char *b) {
    int ca[26], cb[26], d = 0;
    letter_counts(a, ca);
    letter_counts(b, cb);
    for (int i = 0; i < 26; i++) d += abs(ca[i] - cb[i]);
    return d;
}

static int bucket_stats(int *longest) {
    int used = 0;
    *longest = 0;
    for (int b = 0; b < BUCKETS; b++) {
        int len = 0;
        for (Group *g = table[b]; g; g = g->next) len++;
        if (len) used++;
        if (len > *longest) *longest = len;
    }
    return used;
}


/* all unordered pairs of list words whose letters together are exactly the letters of the phrase */
static int two_word_anagrams(const char *phrase, int show) {
    int target[26];
    letter_counts(phrase, target);
    int found = 0;
    for (int i = 0; i < NWORDS; i++) {
        int ci[26];
        letter_counts(WORDS[i], ci);
        int fits = 1;
        for (int k = 0; k < 26; k++)
            if (ci[k] > target[k]) fits = 0;
        if (!fits) continue;
        for (int j = i; j < NWORDS; j++) {
            int cj[26];
            letter_counts(WORDS[j], cj);
            int exact = 1;
            for (int k = 0; k < 26 && exact; k++)
                if (ci[k] + cj[k] != target[k]) exact = 0;
            if (exact) {
                if (show && found < 12) printf(" %s+%s", WORDS[i], WORDS[j]);
                found++;
            }
        }
    }
    return found;
}

int main(void) {
    printf("Anagram grouping [%s]\n", NEPTUN);
    for (int i = 0; i < NWORDS; i++) add_word(i);
    Group *sorted[NWORDS];
    for (int i = 0; i < groups_used; i++) sorted[i] = &group_pool[i];
    qsort(sorted, groups_used, sizeof(Group *), cmp_group);
    int longest;
    int used = bucket_stats(&longest);
    printf("%d words in %d anagram classes (%d of %d buckets used, longest chain %d)\n", NWORDS, groups_used, used,
           BUCKETS, longest);
    int singles = 0;
    for (int i = 0; i < groups_used; i++) {
        if (sorted[i]->count == 1) {
            singles++;
            continue;
        }
        printf("  %-10s (%d):", sorted[i]->sig, sorted[i]->count);
        for (int k = 0; k < sorted[i]->count; k++) printf(" %s", WORDS[sorted[i]->members[k]]);
        printf("\n");
    }
    printf("  words without an anagram partner: %d\n", singles);
    int by_len[16] = {0};
    for (int i = 0; i < groups_used; i++) {
        size_t len = strlen(group_pool[i].sig);
        if (len < 16) by_len[len]++;
    }
    printf("  classes by word length:");
    for (int len = 1; len < 16; len++)
        if (by_len[len]) printf(" %d:%d", len, by_len[len]);
    printf("\n");

    /* the prime-product key must induce exactly the same partition */
    int agree = 1;
    for (int i = 0; i < NWORDS; i++)
        for (int j = i + 1; j < NWORDS; j++) {
            char si[24], sj[24];
            signature(WORDS[i], si);
            signature(WORDS[j], sj);
            int same_sig = strcmp(si, sj) == 0;
            int same_prime = prime_key(WORDS[i]) == prime_key(WORDS[j]);
            if (same_sig != same_prime) agree = 0;
        }
    printf("prime-product keys agree with sorted signatures on all %d pairs: %s\n", NWORDS * (NWORDS - 1) / 2,
           agree ? "yes" : "NO");
    printf("  key(listen) = %llu, key(algorithm) = %llu\n", prime_key("listen"), prime_key("algorithm"));

    const char *rack_letters = "aesttmrl";
    int rack[26];
    letter_counts(rack_letters, rack);
    printf("words buildable from tiles '%s':", rack_letters);
    int best = -1, best_score = -1, buildable = 0;
    for (int i = 0; i < NWORDS; i++)
        if (can_build(WORDS[i], rack)) {
            printf(" %s(%d)", WORDS[i], score(WORDS[i]));
            buildable++;
            if (score(WORDS[i]) > best_score) {
                best_score = score(WORDS[i]);
                best = i;
            }
        }
    printf("\n  %d words, best scoring: %s for %d points\n", buildable, best >= 0 ? WORDS[best] : "-", best_score);

    int seen[26] = {0};
    int covered = 0;
    for (int i = 0; i < NWORDS; i++)
        for (const char *c = WORDS[i]; *c; c++)
            if (!seen[*c - 'a']) {
                seen[*c - 'a'] = 1;
                covered++;
            }
    printf("letters covered by the whole list: %d of 26; missing:", covered);
    for (int i = 0; i < 26; i++)
        if (!seen[i]) printf(" %c", 'a' + i);
    printf("\n");

    const char *pairs[][2] = {{"listen", "silent"}, {"angel", "angle"}, {"rhythm", "algorithm"},
                              {"secure", "cruel"}, {"apple", "peach"}, {"zebra", "quartz"}};
    for (int i = 0; i < 6; i++)
        printf("  deletions to make '%s' and '%s' anagrams: %d\n", pairs[i][0], pairs[i][1],
               anagram_distance(pairs[i][0], pairs[i][1]));

    const char *phrase = "Dormitory Lane Meats";
    int pc[26];
    letter_counts(phrase, pc);
    printf("list words hidden in the letters of \"%s\":", phrase);
    int found = 0;
    for (int i = 0; i < NWORDS; i++)
        if (can_build(WORDS[i], pc) && strlen(WORDS[i]) >= 5) {
            printf(" %s", WORDS[i]);
            found++;
        }
    printf(" (%d)\n", found);
    const char *targets[] = {"tea time", "silent stone", "meat team", "night angel"};
    for (int t = 0; t < 4; t++) {
        printf("two-word anagrams of \"%s\":", targets[t]);
        int k = two_word_anagrams(targets[t], 1);
        printf("%s (%d total)\n", k > 12 ? " ..." : "", k);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
