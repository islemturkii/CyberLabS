/* prog_030 - Binary-to-text encodings (WYEM7U)
 * Base64 (standard and URL-safe), Base32, hexadecimal and Ascii85
 * encoders and decoders with validation of malformed input, padding
 * handling, round-trip checks and size-overhead comparison. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define BUF 512

static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static const char B64URL[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
static const char B32[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";

static int b64_encode(const unsigned char *in, int n, char *out, const char *alphabet, int pad) {
    int k = 0;
    int i = 0;
    while (i + 2 < n) {
        unsigned int v = ((unsigned)in[i] << 16) | ((unsigned)in[i + 1] << 8) | in[i + 2];
        out[k++] = alphabet[(v >> 18) & 63];
        out[k++] = alphabet[(v >> 12) & 63];
        out[k++] = alphabet[(v >> 6) & 63];
        out[k++] = alphabet[v & 63];
        i += 3;
    }
    int rest = n - i;
    if (rest == 1) {
        unsigned int v = (unsigned)in[i] << 16;
        out[k++] = alphabet[(v >> 18) & 63];
        out[k++] = alphabet[(v >> 12) & 63];
        if (pad) {
            out[k++] = '=';
            out[k++] = '=';
        }
    } else if (rest == 2) {
        unsigned int v = ((unsigned)in[i] << 16) | ((unsigned)in[i + 1] << 8);
        out[k++] = alphabet[(v >> 18) & 63];
        out[k++] = alphabet[(v >> 12) & 63];
        out[k++] = alphabet[(v >> 6) & 63];
        if (pad) out[k++] = '=';
    }
    out[k] = '\0';
    return k;
}

static int alphabet_index(const char *alphabet, char c) {
    const char *p = strchr(alphabet, c);
    return (p && c) ? (int)(p - alphabet) : -1;
}

/* returns decoded length, or -1 on malformed input */
static int b64_decode(const char *in, unsigned char *out, const char *alphabet) {
    int n = (int)strlen(in);
    while (n > 0 && in[n - 1] == '=') n--;
    if (n % 4 == 1) return -1;
    unsigned int acc = 0;
    int bits = 0;
    int k = 0;
    for (int i = 0; i < n; i++) {
        int v = alphabet_index(alphabet, in[i]);
        if (v < 0) return -1;
        acc = (acc << 6) | (unsigned)v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out[k++] = (unsigned char)((acc >> bits) & 0xFF);
        }
    }
    return k;
}

static int b32_encode(const unsigned char *in, int n, char *out) {
    int k = 0;
    unsigned int acc = 0;
    int bits = 0;
    for (int i = 0; i < n; i++) {
        acc = (acc << 8) | in[i];
        bits += 8;
        while (bits >= 5) {
            bits -= 5;
            out[k++] = B32[(acc >> bits) & 31];
        }
    }
    if (bits > 0) out[k++] = B32[(acc << (5 - bits)) & 31];
    while (k % 8) out[k++] = '=';
    out[k] = '\0';
    return k;
}

static int b32_decode(const char *in, unsigned char *out) {
    unsigned int acc = 0;
    int bits = 0;
    int k = 0;
    for (const char *p = in; *p && *p != '='; p++) {
        int v = alphabet_index(B32, *p);
        if (v < 0) return -1;
        acc = (acc << 5) | (unsigned)v;
        bits += 5;
        if (bits >= 8) {
            bits -= 8;
            out[k++] = (unsigned char)((acc >> bits) & 0xFF);
        }
    }
    return k;
}

static int hex_encode(const unsigned char *in, int n, char *out) {
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < n; i++) {
        out[2 * i] = digits[in[i] >> 4];
        out[2 * i + 1] = digits[in[i] & 15];
    }
    out[2 * n] = '\0';
    return 2 * n;
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int hex_decode(const char *in, unsigned char *out) {
    int n = (int)strlen(in);
    if (n % 2) return -1;
    for (int i = 0; i < n; i += 2) {
        int hi = hex_value(in[i]);
        int lo = hex_value(in[i + 1]);
        if (hi < 0 || lo < 0) return -1;
        out[i / 2] = (unsigned char)(hi * 16 + lo);
    }
    return n / 2;
}

static int a85_encode(const unsigned char *in, int n, char *out) {
    int k = 0;
    for (int i = 0; i < n; i += 4) {
        unsigned int v = 0;
        int chunk = n - i < 4 ? n - i : 4;
        for (int j = 0; j < 4; j++) v = (v << 8) | (j < chunk ? in[i + j] : 0);
        if (v == 0 && chunk == 4) {
            out[k++] = 'z';
            continue;
        }
        char digits[5];
        for (int j = 4; j >= 0; j--) {
            digits[j] = (char)('!' + v % 85);
            v /= 85;
        }
        for (int j = 0; j < chunk + 1; j++) out[k++] = digits[j];
    }
    out[k] = '\0';
    return k;
}

static int a85_decode(const char *in, unsigned char *out) {
    int k = 0;
    int n = (int)strlen(in);
    int i = 0;
    while (i < n) {
        if (in[i] == 'z') {
            for (int j = 0; j < 4; j++) out[k++] = 0;
            i++;
            continue;
        }
        int chunk = n - i < 5 ? n - i : 5;
        unsigned long long v = 0;
        for (int j = 0; j < 5; j++) v = v * 85 + (unsigned)((j < chunk ? in[i + j] : 'u') - '!');
        for (int j = 0; j < chunk - 1; j++) out[k++] = (unsigned char)((v >> (24 - 8 * j)) & 0xFF);
        i += chunk;
    }
    return k;
}

/* quoted-printable (RFC 2045 style, without line wrapping) */
static int qp_encode(const unsigned char *in, int n, char *out) {
    static const char digits[] = "0123456789ABCDEF";
    int k = 0;
    for (int i = 0; i < n; i++) {
        unsigned char c = in[i];
        if ((c >= 33 && c <= 126 && c != '=') || c == ' ') {
            out[k++] = (char)c;
        } else {
            out[k++] = '=';
            out[k++] = digits[c >> 4];
            out[k++] = digits[c & 15];
        }
    }
    out[k] = '\0';
    return k;
}

static int qp_decode(const char *in, unsigned char *out) {
    int k = 0;
    for (int i = 0; in[i]; i++) {
        if (in[i] == '=') {
            int hi = hex_value(in[i + 1]);
            int lo = hi >= 0 ? hex_value(in[i + 2]) : -1;
            if (hi < 0 || lo < 0) return -1;
            out[k++] = (unsigned char)(hi * 16 + lo);
            i += 2;
        } else {
            out[k++] = (unsigned char)in[i];
        }
    }
    return k;
}

static void roundtrip(const char *label, const unsigned char *data, int n) {
    char enc[BUF * 2];
    unsigned char dec[BUF];
    printf("== %s (%d bytes)\n", label, n);
    int e = b64_encode(data, n, enc, B64, 1);
    int d = b64_decode(enc, dec, B64);
    printf("  base64     %-44s len %3d ok=%d\n", enc, e, d == n && !memcmp(dec, data, (size_t)n));
    e = b64_encode(data, n, enc, B64URL, 0);
    d = b64_decode(enc, dec, B64URL);
    printf("  base64url  %-44s len %3d ok=%d\n", enc, e, d == n && !memcmp(dec, data, (size_t)n));
    e = b32_encode(data, n, enc);
    d = b32_decode(enc, dec);
    printf("  base32     %-44.44s len %3d ok=%d\n", enc, e, d == n && !memcmp(dec, data, (size_t)n));
    e = hex_encode(data, n, enc);
    d = hex_decode(enc, dec);
    printf("  hex        %-44.44s len %3d ok=%d\n", enc, e, d == n && !memcmp(dec, data, (size_t)n));
    e = a85_encode(data, n, enc);
    d = a85_decode(enc, dec);
    printf("  ascii85    %-44.44s len %3d ok=%d\n", enc, e, d == n && !memcmp(dec, data, (size_t)n));
    e = qp_encode(data, n, enc);
    d = qp_decode(enc, dec);
    printf("  quoted-pr  %-44.44s len %3d ok=%d\n", enc, e, d == n && !memcmp(dec, data, (size_t)n));
}

int main(void) {
    printf("Binary-to-text encodings [%s]\n", NEPTUN);
    const char *vectors[] = {"", "f", "fo", "foo", "foob", "fooba", "foobar"};
    char enc[BUF];
    printf("RFC 4648 test vectors:\n");
    for (int i = 0; i < 7; i++) {
        int n = (int)strlen(vectors[i]);
        b64_encode((const unsigned char *)vectors[i], n, enc, B64, 1);
        printf("  BASE64(\"%s\") = \"%s\"", vectors[i], enc);
        b32_encode((const unsigned char *)vectors[i], n, enc);
        printf("  BASE32 = \"%s\"\n", enc);
    }
    roundtrip("text", (const unsigned char *)"Cyber Security Lab II - WYEM7U", 30);
    unsigned char bin[40];
    for (int i = 0; i < 40; i++) bin[i] = (unsigned char)(i * 37 + 11);
    roundtrip("binary", bin, 40);
    unsigned char zeros[8] = {0};
    roundtrip("zeros", zeros, 8);

    unsigned char out[BUF];
    const char *bad[] = {"QUJD#", "QUJDR", "QUJDRA==", "!!!!"};
    for (int i = 0; i < 4; i++) printf("decode \"%s\" -> %d\n", bad[i], b64_decode(bad[i], out, B64));
    printf("hex decode \"abc\" -> %d, \"zz\" -> %d\n", hex_decode("abc", out), hex_decode("zz", out));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
