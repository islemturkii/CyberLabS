/* prog_027 - Run-length and move-to-front coding (WYEM7U)
 * Byte-oriented run-length encoding with escape handling, a PackBits-style
 * codec, the Burrows-Wheeler transform with its inverse, move-to-front
 * coding, and a comparison of compression ratios on several inputs. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define BUF 512

/* simple RLE: (count, byte) pairs, counts limited to 255 */
static int rle_encode(const unsigned char *in, int n, unsigned char *out) {
    int k = 0;
    int i = 0;
    while (i < n) {
        int run = 1;
        while (i + run < n && in[i + run] == in[i] && run < 255) run++;
        out[k++] = (unsigned char)run;
        out[k++] = in[i];
        i += run;
    }
    return k;
}

static int rle_decode(const unsigned char *in, int n, unsigned char *out) {
    int k = 0;
    for (int i = 0; i + 1 < n; i += 2) {
        for (int r = 0; r < in[i]; r++) out[k++] = in[i + 1];
    }
    return k;
}

/* PackBits: header h in 0..127 copies h+1 literals, 129..255 repeats next byte 257-h times */
static int packbits_encode(const unsigned char *in, int n, unsigned char *out) {
    int k = 0;
    int i = 0;
    while (i < n) {
        int run = 1;
        while (i + run < n && in[i + run] == in[i] && run < 128) run++;
        if (run >= 3) {
            out[k++] = (unsigned char)(257 - run);
            out[k++] = in[i];
            i += run;
            continue;
        }
        int start = i;
        int lit = 0;
        while (i < n && lit < 128) {
            int r = 1;
            while (i + r < n && in[i + r] == in[i] && r < 3) r++;
            if (r >= 3) break;
            i++;
            lit++;
        }
        out[k++] = (unsigned char)(lit - 1);
        for (int j = 0; j < lit; j++) out[k++] = in[start + j];
    }
    return k;
}

static int packbits_decode(const unsigned char *in, int n, unsigned char *out) {
    int k = 0;
    int i = 0;
    while (i < n) {
        int h = in[i++];
        if (h < 128) {
            for (int j = 0; j <= h && i < n; j++) out[k++] = in[i++];
        } else if (h > 128) {
            int count = 257 - h;
            for (int j = 0; j < count; j++) out[k++] = in[i];
            i++;
        }
    }
    return k;
}

static const unsigned char *bwt_text;
static int bwt_len;

static int rot_cmp(const void *a, const void *b) {
    int x = *(const int *)a;
    int y = *(const int *)b;
    for (int k = 0; k < bwt_len; k++) {
        unsigned char cx = bwt_text[(x + k) % bwt_len];
        unsigned char cy = bwt_text[(y + k) % bwt_len];
        if (cx != cy) return cx - cy;
    }
    return 0;
}

static int bwt_forward(const unsigned char *in, int n, unsigned char *out) {
    int idx[BUF];
    for (int i = 0; i < n; i++) idx[i] = i;
    bwt_text = in;
    bwt_len = n;
    qsort(idx, (size_t)n, sizeof(int), rot_cmp);
    int primary = 0;
    for (int i = 0; i < n; i++) {
        out[i] = in[(idx[i] + n - 1) % n];
        if (idx[i] == 0) primary = i;
    }
    return primary;
}

static void bwt_inverse(const unsigned char *last, int n, int primary, unsigned char *out) {
    int count[256] = {0};
    int start[256];
    int next[BUF];
    for (int i = 0; i < n; i++) count[last[i]]++;
    int sum = 0;
    for (int c = 0; c < 256; c++) {
        start[c] = sum;
        sum += count[c];
    }
    int seen[256] = {0};
    for (int i = 0; i < n; i++) {
        int c = last[i];
        next[start[c] + seen[c]] = i;
        seen[c]++;
    }
    int p = next[primary];
    for (int i = 0; i < n; i++) {
        out[i] = last[p];
        p = next[p];
    }
}

static void mtf_encode(const unsigned char *in, int n, unsigned char *out) {
    unsigned char table[256];
    for (int i = 0; i < 256; i++) table[i] = (unsigned char)i;
    for (int i = 0; i < n; i++) {
        int pos = 0;
        while (table[pos] != in[i]) pos++;
        out[i] = (unsigned char)pos;
        memmove(table + 1, table, (size_t)pos);
        table[0] = in[i];
    }
}

static void mtf_decode(const unsigned char *in, int n, unsigned char *out) {
    unsigned char table[256];
    for (int i = 0; i < 256; i++) table[i] = (unsigned char)i;
    for (int i = 0; i < n; i++) {
        int pos = in[i];
        unsigned char c = table[pos];
        out[i] = c;
        memmove(table + 1, table, (size_t)pos);
        table[0] = c;
    }
}

static int count_zeros(const unsigned char *a, int n) {
    int z = 0;
    for (int i = 0; i < n; i++) z += a[i] == 0;
    return z;
}

static void show_bytes(const char *label, const unsigned char *a, int n, int limit) {
    printf("  %-8s", label);
    for (int i = 0; i < n && i < limit; i++) printf(" %02x", a[i]);
    if (n > limit) printf(" ...");
    printf(" (%d bytes)\n", n);
}

static void show_text(const char *label, const unsigned char *a, int n) {
    printf("  %-8s \"", label);
    for (int i = 0; i < n; i++) putchar(a[i] >= 32 && a[i] < 127 ? a[i] : '?');
    printf("\"\n");
}

static void delta_encode(const unsigned char *in, int n, unsigned char *out) {
    unsigned char prev = 0;
    for (int i = 0; i < n; i++) {
        out[i] = (unsigned char)(in[i] - prev);
        prev = in[i];
    }
}

static void delta_decode(const unsigned char *in, int n, unsigned char *out) {
    unsigned char acc = 0;
    for (int i = 0; i < n; i++) {
        acc = (unsigned char)(acc + in[i]);
        out[i] = acc;
    }
}

/* order-0 Shannon entropy in bits per byte */
static double entropy_bits(const unsigned char *a, int n) {
    int freq[256] = {0};
    for (int i = 0; i < n; i++) freq[a[i]]++;
    double h = 0.0;
    for (int c = 0; c < 256; c++) {
        if (!freq[c]) continue;
        double p = (double)freq[c] / n;
        h -= p * log2(p);
    }
    return h;
}

static void analyse(const char *name, const unsigned char *in, int n) {
    unsigned char enc[BUF * 2];
    unsigned char dec[BUF * 2];
    unsigned char bwt[BUF];
    unsigned char mtf[BUF];
    unsigned char back[BUF];
    printf("== %s (%d bytes)\n", name, n);
    int r = rle_encode(in, n, enc);
    int rd = rle_decode(enc, r, dec);
    printf("  rle      %4d bytes, round trip %s\n", r, (rd == n && !memcmp(dec, in, (size_t)n)) ? "ok" : "FAIL");
    int p = packbits_encode(in, n, enc);
    int pd = packbits_decode(enc, p, dec);
    printf("  packbits %4d bytes, round trip %s\n", p, (pd == n && !memcmp(dec, in, (size_t)n)) ? "ok" : "FAIL");
    int primary = bwt_forward(in, n, bwt);
    if (n <= 64) show_text("bwt", bwt, n);
    bwt_inverse(bwt, n, primary, back);
    printf("  bwt inverse %s (primary index %d)\n", memcmp(back, in, (size_t)n) ? "FAIL" : "ok", primary);
    int rb = rle_encode(bwt, n, enc);
    printf("  rle after bwt %d bytes\n", rb);
    mtf_encode(bwt, n, mtf);
    show_bytes("mtf", mtf, n, 16);
    printf("  zeros after bwt+mtf: %d of %d\n", count_zeros(mtf, n), n);
    mtf_decode(mtf, n, back);
    printf("  mtf round trip %s\n", memcmp(back, bwt, (size_t)n) ? "FAIL" : "ok");
    unsigned char delta[BUF];
    delta_encode(in, n, delta);
    delta_decode(delta, n, back);
    printf("  delta round trip %s, entropy raw %.3f / delta %.3f / bwt+mtf %.3f bits per byte\n",
           memcmp(back, in, (size_t)n) ? "FAIL" : "ok", entropy_bits(in, n), entropy_bits(delta, n), entropy_bits(mtf, n));
}

int main(void) {
    printf("Run-length and transform coding [%s]\n", NEPTUN);
    const char *t1 = "WWWWWWWWWWWWBWWWWWWWWWWWWBBBWWWWWWWWWWWWWWWWWWWWWWWWBWWWWWWWWWWWWWW";
    const char *t2 = "banana_bandana_banana_bandana";
    const char *t3 = "the quick brown fox jumps over the lazy dog";
    analyse("bitmap row", (const unsigned char *)t1, (int)strlen(t1));
    analyse("banana", (const unsigned char *)t2, (int)strlen(t2));
    analyse("pangram", (const unsigned char *)t3, (int)strlen(t3));

    unsigned char ramp[256];
    for (int i = 0; i < 256; i++) ramp[i] = (unsigned char)(i / 32);
    analyse("staircase", ramp, 256);
    unsigned char noise[200];
    unsigned int s = 31337u;
    for (int i = 0; i < 200; i++) {
        s = s * 1103515245u + 12345u;
        noise[i] = (unsigned char)(s >> 24);
    }
    analyse("noise", noise, 200);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
