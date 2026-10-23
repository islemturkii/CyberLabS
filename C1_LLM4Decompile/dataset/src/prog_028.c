/* prog_028 - Huffman coding with canonical codes (WYEM7U)
 * Builds a Huffman tree with a binary min-heap of nodes, derives code
 * lengths, converts them to canonical codes, packs the message into a
 * bit buffer, decodes it back and reports compression statistics. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define SYMS 256
#define MAXNODES 512
#define MAXBITS 4096

typedef struct {
    int freq;
    int sym;
    int left;
    int right;
} HNode;

static HNode nodes[MAXNODES];
static int node_count;
static int heap[MAXNODES];
static int heap_size;
static int code_len[SYMS];
static unsigned int code_bits[SYMS];

static int node_less(int a, int b) {
    if (nodes[a].freq != nodes[b].freq) return nodes[a].freq < nodes[b].freq;
    return a < b;
}

static void heap_push(int id) {
    int i = heap_size++;
    heap[i] = id;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (!node_less(heap[i], heap[p])) break;
        int t = heap[i];
        heap[i] = heap[p];
        heap[p] = t;
        i = p;
    }
}

static int heap_pop(void) {
    int top = heap[0];
    heap[0] = heap[--heap_size];
    int i = 0;
    for (;;) {
        int l = 2 * i + 1;
        int r = l + 1;
        int m = i;
        if (l < heap_size && node_less(heap[l], heap[m])) m = l;
        if (r < heap_size && node_less(heap[r], heap[m])) m = r;
        if (m == i) break;
        int t = heap[i];
        heap[i] = heap[m];
        heap[m] = t;
        i = m;
    }
    return top;
}

static int new_node(int freq, int sym, int left, int right) {
    nodes[node_count].freq = freq;
    nodes[node_count].sym = sym;
    nodes[node_count].left = left;
    nodes[node_count].right = right;
    return node_count++;
}

static int build_tree(const int *freq) {
    node_count = 0;
    heap_size = 0;
    for (int s = 0; s < SYMS; s++) {
        if (freq[s] > 0) heap_push(new_node(freq[s], s, -1, -1));
    }
    if (heap_size == 1) {
        int only = heap_pop();
        return new_node(nodes[only].freq, -1, only, -1);
    }
    while (heap_size > 1) {
        int a = heap_pop();
        int b = heap_pop();
        heap_push(new_node(nodes[a].freq + nodes[b].freq, -1, a, b));
    }
    return heap_pop();
}

static void assign_lengths(int id, int depth) {
    if (id < 0) return;
    if (nodes[id].sym >= 0) {
        code_len[nodes[id].sym] = depth > 0 ? depth : 1;
        return;
    }
    assign_lengths(nodes[id].left, depth + 1);
    assign_lengths(nodes[id].right, depth + 1);
}

/* canonical Huffman: sort by (length, symbol) and count upwards */
static void canonical_codes(void) {
    int order[SYMS];
    int n = 0;
    for (int s = 0; s < SYMS; s++)
        if (code_len[s]) order[n++] = s;
    for (int i = 1; i < n; i++) {
        int k = order[i];
        int j = i - 1;
        while (j >= 0 && (code_len[order[j]] > code_len[k] ||
                          (code_len[order[j]] == code_len[k] && order[j] > k))) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = k;
    }
    unsigned int code = 0;
    int prev_len = n ? code_len[order[0]] : 0;
    for (int i = 0; i < n; i++) {
        int s = order[i];
        code <<= (code_len[s] - prev_len);
        prev_len = code_len[s];
        code_bits[s] = code;
        code++;
    }
}

static unsigned char bitbuf[MAXBITS / 8 + 1];
static int bitpos;

static void put_bits(unsigned int value, int len) {
    for (int i = len - 1; i >= 0; i--) {
        int bit = (value >> i) & 1;
        if (bit) bitbuf[bitpos / 8] |= (unsigned char)(0x80 >> (bitpos % 8));
        bitpos++;
    }
}

static int get_bit(int pos) {
    return (bitbuf[pos / 8] >> (7 - pos % 8)) & 1;
}

static int encode(const char *msg) {
    memset(bitbuf, 0, sizeof(bitbuf));
    bitpos = 0;
    for (const char *p = msg; *p; p++) {
        unsigned char c = (unsigned char)*p;
        put_bits(code_bits[c], code_len[c]);
    }
    return bitpos;
}

static int decode(int nbits, char *out) {
    int k = 0;
    int pos = 0;
    while (pos < nbits) {
        unsigned int acc = 0;
        int len = 0;
        int found = -1;
        while (found < 0 && pos < nbits) {
            acc = (acc << 1) | (unsigned)get_bit(pos++);
            len++;
            for (int s = 0; s < SYMS; s++) {
                if (code_len[s] == len && code_bits[s] == acc) {
                    found = s;
                    break;
                }
            }
        }
        if (found < 0) break;
        out[k++] = (char)found;
    }
    out[k] = '\0';
    return k;
}

static void print_code(int s, const int *freq) {
    printf("  '%c' freq %3d len %2d code ", s == ' ' ? '_' : s, freq[s], code_len[s]);
    for (int i = code_len[s] - 1; i >= 0; i--) putchar(((code_bits[s] >> i) & 1) ? '1' : '0');
    printf("\n");
}

static double entropy(const int *freq, int total) {
    double h = 0.0;
    for (int s = 0; s < SYMS; s++) {
        if (!freq[s]) continue;
        double p = (double)freq[s] / total;
        h -= p * log2(p);
    }
    return h;
}

static int kraft_ok(void) {
    double sum = 0.0;
    for (int s = 0; s < SYMS; s++)
        if (code_len[s]) sum += pow(2.0, -code_len[s]);
    return sum <= 1.0 + 1e-12;
}

static int longest_code(void) {
    int m = 0;
    for (int s = 0; s < SYMS; s++)
        if (code_len[s] > m) m = code_len[s];
    return m;
}

static double expected_length(const int *freq, int total) {
    double e = 0.0;
    for (int s = 0; s < SYMS; s++) e += (double)freq[s] * code_len[s];
    return e / total;
}

static void run(const char *name, const char *msg) {
    int freq[SYMS] = {0};
    int total = 0;
    for (const char *p = msg; *p; p++) {
        freq[(unsigned char)*p]++;
        total++;
    }
    memset(code_len, 0, sizeof(code_len));
    int root = build_tree(freq);
    assign_lengths(root, 0);
    canonical_codes();
    int distinct = 0;
    for (int s = 0; s < SYMS; s++) distinct += freq[s] > 0;
    printf("== %s: %d symbols, %d distinct, tree nodes %d\n", name, total, distinct, node_count);
    int shown = 0;
    for (int s = 0; s < SYMS && shown < 8; s++) {
        if (!code_len[s]) continue;
        print_code(s, freq);
        shown++;
    }
    int bits = encode(msg);
    char back[MAXBITS];
    decode(bits, back);
    double h = entropy(freq, total);
    printf("  encoded %d bits vs %d raw (%.1f%%), avg %.3f bits/sym, entropy %.3f\n",
           bits, total * 8, 100.0 * bits / (total * 8), (double)bits / total, h);
    printf("  longest code %d bits, expected length %.3f, redundancy %.3f bits/sym\n",
           longest_code(), expected_length(freq, total), expected_length(freq, total) - h);
    printf("  kraft inequality ok: %d, round trip %s\n", kraft_ok(), strcmp(back, msg) ? "FAIL" : "ok");
}

int main(void) {
    printf("Huffman coding [%s]\n", NEPTUN);
    run("pangram", "the quick brown fox jumps over the lazy dog");
    run("skewed", "aaaaaaaaaaaaaaaaaaaaaaaabbbbbbbbbbbbccccccddde");
    run("dna", "ACGTTGCAACGGTTACGATCGATCGGGATTACAAACGTGTGTCA");
    run("single", "zzzzzzzzzz");
    run("course", "cyber security lab two, challenge one: decompile binaries WYEM7U");
    printf("done [%s]\n", NEPTUN);
    return 0;
}
