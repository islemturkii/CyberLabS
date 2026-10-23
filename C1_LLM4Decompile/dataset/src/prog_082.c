/* prog_082 - Dictionary compression: LZ77, LZSS and LZW (WYEM7U)
 * LZ77 emits (offset, length, next) triples from a sliding window found
 * with hash chains; LZSS replaces short matches by literals with a flag
 * bit; LZW grows a code table of strings with variable code widths
 * (9..12 bits) packed into a bit stream and resets when full. Each codec
 * round-trips several inputs (prose, repetitive text, a run, pseudo
 * random bytes) and reports compressed size and ratio. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXIN 8192
#define WINDOW 4096
#define MAXLEN 18
#define MINLEN 3

/* ---------------- bit stream ---------------- */
typedef struct {
    uint8_t buf[MAXIN * 2];
    long bitpos;
} Bits;

static void put_bits(Bits *b, uint32_t v, int n) {
    for (int i = n - 1; i >= 0; i--) {
        long byte = b->bitpos >> 3;
        if (((b->bitpos) & 7) == 0) b->buf[byte] = 0;
        if ((v >> i) & 1) b->buf[byte] |= (uint8_t)(0x80 >> (b->bitpos & 7));
        b->bitpos++;
    }
}

static uint32_t get_bits(const Bits *b, long *pos, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; i++) {
        int bit = (b->buf[*pos >> 3] >> (7 - (*pos & 7))) & 1;
        v = (v << 1) | (uint32_t)bit;
        (*pos)++;
    }
    return v;
}

/* ---------------- match finder with hash chains ---------------- */
#define HBITS 12
static int head[1 << HBITS];
static int prev_pos[MAXIN];

static unsigned hash3(const uint8_t *p) { return ((p[0] << 8) ^ (p[1] << 4) ^ p[2]) & ((1 << HBITS) - 1); }

static void chains_reset(void) {
    for (int i = 0; i < (1 << HBITS); i++) head[i] = -1;
}

static void chains_insert(const uint8_t *in, int pos, int n) {
    if (pos + 2 >= n) return;
    unsigned h = hash3(in + pos);
    prev_pos[pos] = head[h];
    head[h] = pos;
}

static int longest_match(const uint8_t *in, int pos, int n, int *offset, long *probes) {
    int best = 0;
    if (pos + 2 >= n) return 0;
    int cand = head[hash3(in + pos)];
    int steps = 0;
    while (cand >= 0 && pos - cand <= WINDOW && steps++ < 64) {
        (*probes)++;
        int len = 0;
        while (len < MAXLEN && pos + len < n && in[cand + len] == in[pos + len]) len++;
        if (len > best) {
            best = len;
            *offset = pos - cand;
        }
        cand = prev_pos[cand];
    }
    return best;
}

/* ---------------- LZSS: flag bit, then 8-bit literal or 12-bit offset + 4-bit length ---------------- */
static long lzss_compress(const uint8_t *in, int n, Bits *out, long *probes) {
    out->bitpos = 0;
    chains_reset();
    int pos = 0;
    while (pos < n) {
        int off = 0;
        int len = longest_match(in, pos, n, &off, probes);
        if (len >= MINLEN) {
            put_bits(out, 1, 1);
            put_bits(out, (uint32_t)(off - 1), 12);
            put_bits(out, (uint32_t)(len - MINLEN), 4);
            for (int k = 0; k < len; k++) chains_insert(in, pos + k, n);
            pos += len;
        } else {
            put_bits(out, 0, 1);
            put_bits(out, in[pos], 8);
            chains_insert(in, pos, n);
            pos++;
        }
    }
    return out->bitpos;
}

static int lzss_decompress(const Bits *b, long bits, uint8_t *out) {
    long pos = 0;
    int n = 0;
    while (pos < bits) {
        if (get_bits(b, &pos, 1)) {
            int off = (int)get_bits(b, &pos, 12) + 1;
            int len = (int)get_bits(b, &pos, 4) + MINLEN;
            for (int k = 0; k < len; k++, n++) out[n] = out[n - off];   /* overlapping copy is intended */
        } else {
            out[n++] = (uint8_t)get_bits(b, &pos, 8);
        }
    }
    return n;
}

/* ---------------- LZ77 triples (offset, length, next byte) ---------------- */
static int lz77_tokens(const uint8_t *in, int n, int *triples, long *probes) {
    chains_reset();
    int pos = 0, t = 0;
    while (pos < n) {
        int off = 0;
        int len = longest_match(in, pos, n, &off, probes);
        if (len >= n - pos) len = n - pos - 1;           /* always leave a next byte */
        if (len < 1) {
            len = 0;
            off = 0;
        }
        triples[3 * t] = off;
        triples[3 * t + 1] = len;
        triples[3 * t + 2] = in[pos + len];
        t++;
        for (int k = 0; k <= len; k++) chains_insert(in, pos + k, n);
        pos += len + 1;
    }
    return t;
}

static int lz77_decode(const int *triples, int t, uint8_t *out) {
    int n = 0;
    for (int i = 0; i < t; i++) {
        int off = triples[3 * i], len = triples[3 * i + 1];
        for (int k = 0; k < len; k++, n++) out[n] = out[n - off];
        out[n++] = (uint8_t)triples[3 * i + 2];
    }
    return n;
}

/* ---------------- LZW with 9..12 bit codes ---------------- */
#define LZW_MAX 4096
#define CLEAR 256
#define FIRST 257

static int dict_prefix[LZW_MAX];
static uint8_t dict_char[LZW_MAX];

static int lzw_find(int next_code, int prefix, uint8_t c) {
    for (int code = FIRST; code < next_code; code++)
        if (dict_prefix[code] == prefix && dict_char[code] == c) return code;
    return -1;
}

static long lzw_compress(const uint8_t *in, int n, Bits *out, int *resets) {
    out->bitpos = 0;
    int next = FIRST, width = 9;
    *resets = 0;
    int w = in[0];
    for (int i = 1; i < n; i++) {
        int code = lzw_find(next, w, in[i]);
        if (code >= 0) {
            w = code;
            continue;
        }
        put_bits(out, (uint32_t)w, width);
        if (next < LZW_MAX) {
            dict_prefix[next] = w;
            dict_char[next] = in[i];
            next++;
            if (next > (1 << width) && width < 12) width++;
        } else {
            put_bits(out, CLEAR, width);
            next = FIRST;
            width = 9;
            (*resets)++;
        }
        w = in[i];
    }
    put_bits(out, (uint32_t)w, width);
    return out->bitpos;
}

static int lzw_emit(int code, uint8_t *out) {
    uint8_t stack[LZW_MAX];
    int k = 0;
    while (code >= FIRST) {
        stack[k++] = dict_char[code];
        code = dict_prefix[code];
    }
    stack[k++] = (uint8_t)code;
    for (int i = 0; i < k; i++) out[i] = stack[k - 1 - i];
    return k;
}

static int lzw_decompress(const Bits *b, long bits, uint8_t *out) {
    long pos = 0;
    int next = FIRST, width = 9, n = 0, prev = -1;
    while (pos + width <= bits) {
        int code = (int)get_bits(b, &pos, width);
        if (code == CLEAR) {
            next = FIRST;
            width = 9;
            prev = -1;
            continue;
        }
        int start = n;
        if (code < next) {
            n += lzw_emit(code, out + n);
        } else {                                   /* the KwKwK case: code not yet defined */
            n += lzw_emit(prev, out + n);
            out[n] = out[start];
            n++;
        }
        if (prev >= 0 && next < LZW_MAX) {
            dict_prefix[next] = prev;
            dict_char[next] = out[start];
            next++;
            if (next + 1 > (1 << width) && width < 12) width++;
        }
        prev = code;
    }
    return n;
}

static void run_codecs(const char *name, const uint8_t *in, int n) {
    static Bits bits;
    static uint8_t back[MAXIN];
    static int triples[3 * MAXIN];
    long probes = 0;
    int t = lz77_tokens(in, n, triples, &probes);
    int m = lz77_decode(triples, t, back);
    int ok77 = m == n && memcmp(in, back, n) == 0;
    long lzss_bits = lzss_compress(in, n, &bits, &probes);
    m = lzss_decompress(&bits, lzss_bits, back);
    int okss = m == n && memcmp(in, back, n) == 0;
    int resets;
    long lzw_bits = lzw_compress(in, n, &bits, &resets);
    m = lzw_decompress(&bits, lzw_bits, back);
    int okw = m == n && memcmp(in, back, n) == 0;
    long lzss_bytes = (lzss_bits + 7) / 8, lzw_bytes = (lzw_bits + 7) / 8;
    printf("%-18s %5d bytes\n", name, n);
    printf("    LZ77 %4d triples = %5d bytes as 3-byte triples (%6.1f%%) %s\n", t, 3 * t, 300.0 * t / n,
           ok77 ? "round trip ok" : "ROUND TRIP FAILED");
    printf("    LZSS %5ld bytes (%6.1f%%) %s\n", lzss_bytes, 100.0 * lzss_bytes / n,
           okss ? "round trip ok" : "ROUND TRIP FAILED");
    printf("    LZW  %5ld bytes (%6.1f%%, %d dictionary resets) %s\n", lzw_bytes, 100.0 * lzw_bytes / n, resets,
           okw ? "round trip ok" : "ROUND TRIP FAILED");
}

int main(void) {
    printf("Dictionary compression [%s]\n", NEPTUN);
    const char *demo = "abracadabra abracadabra abracadabra";
    static int triples[300];
    long probes = 0;
    int t = lz77_tokens((const uint8_t *)demo, (int)strlen(demo), triples, &probes);
    printf("LZ77 triples for \"%s\":\n ", demo);
    for (int i = 0; i < t; i++) printf(" (%d,%d,'%c')", triples[3 * i], triples[3 * i + 1], triples[3 * i + 2]);
    printf("\n");
    static uint8_t prose[MAXIN], rep[MAXIN], run[MAXIN], noise[MAXIN];
    const char *base = "In the laboratory the students compile programs, disassemble the binaries and ask a "
                       "model to reconstruct the source code, then they measure how much of it runs again. ";
    int pn = 0;
    unsigned s = 4u;
    while (pn < 3000) {
        s = s * 1103515245u + 12345u;
        int word_start = (int)((s >> 16) % 150);
        while (base[word_start] && base[word_start] != ' ') word_start++;
        for (int k = word_start; base[k] && pn < 3000 && k < word_start + 40; k++) prose[pn++] = (uint8_t)base[k];
    }
    run_codecs("shuffled prose", prose, pn);
    for (int i = 0; i < 4000; i++) rep[i] = (uint8_t)("WYEM7U-"[i % 7]);
    run_codecs("repeating WYEM7U-", rep, 4000);
    memset(run, 'z', 5000);
    run_codecs("single-byte run", run, 5000);
    for (int i = 0; i < 4000; i++) {
        s = s * 1664525u + 1013904223u;
        noise[i] = (uint8_t)(s >> 24);
    }
    run_codecs("random bytes", noise, 4000);
    run_codecs("tiny input", (const uint8_t *)"aaab", 4);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
