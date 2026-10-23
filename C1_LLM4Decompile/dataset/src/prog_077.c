/* prog_077 - UTF-8 and UTF-16 encoding, decoding and validation (WYEM7U)
 * Encodes Unicode code points to UTF-8 and UTF-16 (with surrogate pairs),
 * decodes them back with full validation (overlong forms, surrogates in
 * UTF-8, truncated sequences, stray continuation bytes, out-of-range
 * values), replaces errors with U+FFFD, counts code points versus bytes,
 * reverses a string by code point, and classifies scripts by block. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

#define REPLACEMENT 0xFFFDu

static int utf8_encode(uint32_t cp, unsigned char *out) {
    if (cp < 0x80) {
        out[0] = (unsigned char)cp;
        return 1;
    }
    if (cp < 0x800) {
        out[0] = (unsigned char)(0xC0 | (cp >> 6));
        out[1] = (unsigned char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp >= 0xD800 && cp <= 0xDFFF) return 0;       /* surrogates are not scalar values */
    if (cp < 0x10000) {
        out[0] = (unsigned char)(0xE0 | (cp >> 12));
        out[1] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (unsigned char)(0x80 | (cp & 0x3F));
        return 3;
    }
    if (cp <= 0x10FFFF) {
        out[0] = (unsigned char)(0xF0 | (cp >> 18));
        out[1] = (unsigned char)(0x80 | ((cp >> 12) & 0x3F));
        out[2] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
        out[3] = (unsigned char)(0x80 | (cp & 0x3F));
        return 4;
    }
    return 0;
}

typedef enum { OK, TRUNCATED, BAD_LEAD, BAD_CONT, OVERLONG, SURROGATE, TOO_LARGE } DecodeStatus;

static const char *STATUS[] = {"ok", "truncated", "invalid lead byte", "bad continuation", "overlong",
                               "encoded surrogate", "beyond U+10FFFF"};

/* decodes one code point at s[0..n); *used = bytes consumed (at least 1 on error) */
static DecodeStatus utf8_decode(const unsigned char *s, int n, uint32_t *cp, int *used) {
    unsigned char b = s[0];
    int len;
    uint32_t min;
    *used = 1;
    if (b < 0x80) {
        *cp = b;
        return OK;
    }
    if (b < 0xC0) return BAD_LEAD;                 /* continuation byte without a lead */
    if (b < 0xE0) {
        len = 2;
        min = 0x80;
        *cp = b & 0x1F;
    } else if (b < 0xF0) {
        len = 3;
        min = 0x800;
        *cp = b & 0x0F;
    } else if (b < 0xF8) {
        len = 4;
        min = 0x10000;
        *cp = b & 0x07;
    } else {
        return BAD_LEAD;
    }
    for (int i = 1; i < len; i++) {
        if (i >= n) {
            *used = i;                             /* swallow the valid prefix as one error */
            return TRUNCATED;
        }
        if ((s[i] & 0xC0) != 0x80) {
            *used = i;
            return BAD_CONT;
        }
        *cp = (*cp << 6) | (s[i] & 0x3F);
    }
    *used = len;
    if (*cp < min) return OVERLONG;
    if (*cp >= 0xD800 && *cp <= 0xDFFF) return SURROGATE;
    if (*cp > 0x10FFFF) return TOO_LARGE;
    return OK;
}

static int utf16_encode(uint32_t cp, uint16_t *out) {
    if (cp < 0x10000) {
        out[0] = (uint16_t)cp;
        return 1;
    }
    cp -= 0x10000;
    out[0] = (uint16_t)(0xD800 | (cp >> 10));
    out[1] = (uint16_t)(0xDC00 | (cp & 0x3FF));
    return 2;
}

static int utf16_decode(const uint16_t *u, int n, uint32_t *cp) {
    if (u[0] >= 0xD800 && u[0] <= 0xDBFF) {
        if (n < 2 || u[1] < 0xDC00 || u[1] > 0xDFFF) {
            *cp = REPLACEMENT;
            return 1;                                  /* unpaired high surrogate */
        }
        *cp = 0x10000 + (((uint32_t)u[0] - 0xD800) << 10) + (u[1] - 0xDC00);
        return 2;
    }
    *cp = (u[0] >= 0xDC00 && u[0] <= 0xDFFF) ? REPLACEMENT : u[0];
    return 1;
}

static void print_hex(const unsigned char *b, int n) {
    for (int i = 0; i < n; i++) printf("%s%02X", i ? " " : "", b[i]);
}

/* decodes a whole buffer, replacing every error by U+FFFD; returns code point count */
static int sanitize(const unsigned char *in, int n, unsigned char *out, int *out_len, int *errors) {
    int i = 0, o = 0, count = 0;
    *errors = 0;
    while (i < n) {
        uint32_t cp;
        int used;
        DecodeStatus st = utf8_decode(in + i, n - i, &cp, &used);
        if (st != OK) {
            cp = REPLACEMENT;
            (*errors)++;
        }
        o += utf8_encode(cp, out + o);
        i += used;
        count++;
    }
    *out_len = o;
    return count;
}

static const char *block_name(uint32_t cp) {
    if (cp < 0x80) return "Basic Latin";
    if (cp < 0x250) return "Latin extended";
    if (cp >= 0x370 && cp < 0x400) return "Greek";
    if (cp >= 0x400 && cp < 0x500) return "Cyrillic";
    if (cp >= 0x600 && cp < 0x700) return "Arabic";
    if (cp >= 0x3040 && cp < 0x30A0) return "Hiragana";
    if (cp >= 0x4E00 && cp < 0xA000) return "CJK ideograph";
    if (cp >= 0x1F300 && cp < 0x1FB00) return "Emoji/pictograph";
    if (cp >= 0x2000 && cp < 0x2070) return "Punctuation";
    if (cp >= 0x20A0 && cp < 0x20D0) return "Currency symbols";
    if (cp >= 0xFFF0 && cp <= 0xFFFF) return "Specials";
    if (cp >= 0x100000) return "Private use plane 16";
    return "other";
}

/* reverses by code point (not by byte), so multibyte sequences stay intact */
static void reverse_utf8(const unsigned char *in, int n, unsigned char *out) {
    int starts[256], k = 0, i = 0;
    while (i < n && k < 256) {
        uint32_t cp;
        int used;
        utf8_decode(in + i, n - i, &cp, &used);
        starts[k++] = i;
        i += used;
    }
    starts[k] = n;
    int o = 0;
    for (int j = k - 1; j >= 0; j--) {
        memcpy(out + o, in + starts[j], starts[j + 1] - starts[j]);
        o += starts[j + 1] - starts[j];
    }
    out[o] = '\0';
}


/* storage cost of the same text in the three encoding forms, plus a UTF-8 length histogram */
static void encoding_sizes(const char *label, const uint32_t *cps, int n) {
    int b8 = 0, b16 = 0, hist[5] = {0};
    for (int i = 0; i < n; i++) {
        unsigned char tmp[4];
        uint16_t u[2];
        int k = utf8_encode(cps[i], tmp);
        b8 += k;
        hist[k]++;
        b16 += 2 * utf16_encode(cps[i], u);
    }
    printf("  %-10s %2d code points: UTF-8 %3d bytes, UTF-16 %3d bytes, UTF-32 %3d bytes  (1/2/3/4-byte: %d/%d/%d/%d)\n",
           label, n, b8, b16, 4 * n, hist[1], hist[2], hist[3], hist[4]);
}

int main(void) {
    printf("Unicode encodings [%s]\n", NEPTUN);
    uint32_t points[] = {0x41, 0xE9, 0x3A9, 0x416, 0x627, 0x20AC, 0x3042, 0x6F22, 0xFFFD, 0x1F600, 0x10FFFF};
    printf("  code point  block               UTF-8          UTF-16      round trip\n");
    for (int i = 0; i < 11; i++) {
        unsigned char b[4];
        uint16_t u[2];
        int nb = utf8_encode(points[i], b);
        int nu = utf16_encode(points[i], u);
        uint32_t back8, back16;
        int used;
        DecodeStatus st = utf8_decode(b, nb, &back8, &used);
        utf16_decode(u, nu, &back16);
        printf("  U+%06X    %-18s  ", points[i], block_name(points[i]));
        print_hex(b, nb);
        printf("%*s", 14 - 3 * nb + 1, "");
        for (int k = 0; k < nu; k++) printf("%04X ", u[k]);
        printf("%*s%s\n", 10 - 5 * nu + 1, "", st == OK && back8 == points[i] && back16 == points[i] ? "ok" : "FAIL");
    }
    unsigned char tmp[4];
    printf("  encoding U+D800 (lone surrogate) gives %d bytes, U+110000 gives %d bytes\n",
           utf8_encode(0xD800, tmp), utf8_encode(0x110000, tmp));

    struct {
        const char *label;
        unsigned char bytes[6];
        int n;
    } bad[] = {
        {"stray continuation", {0x80}, 1},       {"overlong '/'", {0xC0, 0xAF}, 2},
        {"overlong NUL (3 bytes)", {0xE0, 0x80, 0x80}, 3}, {"truncated euro", {0xE2, 0x82}, 2},
        {"bad continuation", {0xE2, 0x28, 0xA1}, 3}, {"UTF-8 surrogate", {0xED, 0xA0, 0x80}, 3},
        {"beyond U+10FFFF", {0xF4, 0x90, 0x80, 0x80}, 4}, {"0xFF lead", {0xFF}, 1},
    };
    printf("malformed sequences:\n");
    for (int i = 0; i < 8; i++) {
        uint32_t cp;
        int used;
        DecodeStatus st = utf8_decode(bad[i].bytes, bad[i].n, &cp, &used);
        printf("  %-24s ", bad[i].label);
        print_hex(bad[i].bytes, bad[i].n);
        printf("%*s-> %s (consumed %d)\n", 14 - 3 * bad[i].n, "", STATUS[st], used);
    }

    const unsigned char mixed[] = "Gr\xC3\xBC\xC3\x9F" "e \xE2\x82\xAC 5 \xF0\x9F\x98\x80 \xC0\xAF ok\xE2\x82";
    int n = (int)sizeof(mixed) - 1;
    unsigned char clean[128];
    int clean_len, errors;
    int cps = sanitize(mixed, n, clean, &clean_len, &errors);
    printf("mixed buffer: %d bytes -> %d code points, %d errors replaced, %d bytes after cleaning\n", n, cps, errors,
           clean_len);
    unsigned char rev[128];
    const unsigned char word[] = "na\xC3\xAFve \xE2\x82\xAC\xF0\x9F\x98\x80";
    reverse_utf8(word, (int)sizeof(word) - 1, rev);
    printf("reverse by code point: ");
    print_hex(rev, (int)strlen((const char *)rev));
    printf("\n");
    uint16_t lone[3] = {0x0041, 0xD83D, 0x0042};
    uint32_t cp;
    int pos = 0;
    printf("UTF-16 with an unpaired surrogate decodes to:");
    while (pos < 3) {
        pos += utf16_decode(lone + pos, 3 - pos, &cp);
        printf(" U+%04X", cp);
    }
    printf("\nstorage comparison:\n");
    uint32_t english[] = {'s', 'e', 'c', 'u', 'r', 'i', 't', 'y'};
    uint32_t greek[] = {0x3B1, 0x3C3, 0x3C6, 0x3AC, 0x3BB, 0x3B5, 0x3B9, 0x3B1};
    uint32_t japanese[] = {0x5B89, 0x5168, 0x6027};
    uint32_t emoji[] = {0x1F512, 0x1F511, 0x1F4BB};
    encoding_sizes("english", english, 8);
    encoding_sizes("greek", greek, 8);
    encoding_sizes("japanese", japanese, 3);
    encoding_sizes("emoji", emoji, 3);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
