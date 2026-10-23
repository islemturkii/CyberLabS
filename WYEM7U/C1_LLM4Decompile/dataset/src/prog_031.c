/* prog_031 - Checksums and error detection (WYEM7U)
 * Table-driven and bitwise CRC-32, CRC-16/CCITT, Adler-32, Fletcher-16,
 * the Internet checksum, Luhn and ISBN check digits, plus an experiment
 * measuring how many single and double bit errors each code detects. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

static uint32_t crc_table[256];

static void crc32_init(void) {
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++) {
            if (c & 1) c = 0xEDB88320u ^ (c >> 1);
            else c >>= 1;
        }
        crc_table[i] = c;
    }
}

static uint32_t crc32_table(const uint8_t *data, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) c = crc_table[(c ^ data[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static uint32_t crc32_bitwise(const uint8_t *data, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        c ^= data[i];
        for (int k = 0; k < 8; k++) {
            uint32_t mask = (uint32_t)(-(int32_t)(c & 1));
            c = (c >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~c;
}

static uint16_t crc16_ccitt(const uint8_t *data, size_t n) {
    uint16_t c = 0xFFFF;
    for (size_t i = 0; i < n; i++) {
        c ^= (uint16_t)(data[i] << 8);
        for (int k = 0; k < 8; k++) {
            if (c & 0x8000) c = (uint16_t)((c << 1) ^ 0x1021);
            else c = (uint16_t)(c << 1);
        }
    }
    return c;
}

static uint32_t adler32(const uint8_t *data, size_t n) {
    uint32_t a = 1;
    uint32_t b = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static uint16_t fletcher16(const uint8_t *data, size_t n) {
    uint16_t s1 = 0;
    uint16_t s2 = 0;
    for (size_t i = 0; i < n; i++) {
        s1 = (uint16_t)((s1 + data[i]) % 255);
        s2 = (uint16_t)((s2 + s1) % 255);
    }
    return (uint16_t)((s2 << 8) | s1);
}

static uint16_t internet_checksum(const uint8_t *data, size_t n) {
    uint32_t sum = 0;
    for (size_t i = 0; i + 1 < n; i += 2) sum += (uint32_t)(data[i] << 8 | data[i + 1]);
    if (n & 1) sum += (uint32_t)(data[n - 1] << 8);
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (uint16_t)~sum;
}

static uint8_t xor_sum(const uint8_t *data, size_t n) {
    uint8_t x = 0;
    for (size_t i = 0; i < n; i++) x ^= data[i];
    return x;
}

static int luhn_valid(const char *digits) {
    int sum = 0;
    int dbl = 0;
    for (int i = (int)strlen(digits) - 1; i >= 0; i--) {
        int d = digits[i] - '0';
        if (dbl) {
            d *= 2;
            if (d > 9) d -= 9;
        }
        sum += d;
        dbl = !dbl;
    }
    return sum % 10 == 0;
}

static int luhn_check_digit(const char *partial) {
    for (int d = 0; d <= 9; d++) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%s%d", partial, d);
        if (luhn_valid(buf)) return d;
    }
    return -1;
}

static char isbn10_check(const char *first9) {
    int sum = 0;
    for (int i = 0; i < 9; i++) sum += (first9[i] - '0') * (10 - i);
    int c = (11 - sum % 11) % 11;
    return c == 10 ? 'X' : (char)('0' + c);
}

static int isbn13_check(const char *first12) {
    int sum = 0;
    for (int i = 0; i < 12; i++) sum += (first12[i] - '0') * (i % 2 ? 3 : 1);
    return (10 - sum % 10) % 10;
}

typedef uint32_t (*CheckFn)(const uint8_t *, size_t);

static uint32_t w_crc32(const uint8_t *d, size_t n) { return crc32_table(d, n); }
static uint32_t w_crc16(const uint8_t *d, size_t n) { return crc16_ccitt(d, n); }
static uint32_t w_adler(const uint8_t *d, size_t n) { return adler32(d, n); }
static uint32_t w_fletcher(const uint8_t *d, size_t n) { return fletcher16(d, n); }
static uint32_t w_inet(const uint8_t *d, size_t n) { return internet_checksum(d, n); }
static uint32_t w_xor(const uint8_t *d, size_t n) { return xor_sum(d, n); }

static void error_detection(const char *name, CheckFn fn, const uint8_t *msg, size_t n) {
    uint8_t buf[64];
    uint32_t good = fn(msg, n);
    int single_total = 0;
    int single_caught = 0;
    int double_total = 0;
    int double_caught = 0;
    int bits = (int)n * 8;
    for (int a = 0; a < bits; a++) {
        memcpy(buf, msg, n);
        buf[a / 8] ^= (uint8_t)(1 << (a % 8));
        single_total++;
        if (fn(buf, n) != good) single_caught++;
        for (int b = a + 1; b < bits; b += 3) {
            memcpy(buf, msg, n);
            buf[a / 8] ^= (uint8_t)(1 << (a % 8));
            buf[b / 8] ^= (uint8_t)(1 << (b % 8));
            double_total++;
            if (fn(buf, n) != good) double_caught++;
        }
    }
    printf("  %-9s single-bit %3d/%3d  double-bit %5d/%5d (%.2f%%)\n", name, single_caught, single_total,
           double_caught, double_total, 100.0 * double_caught / double_total);
}

/* Hamming(7,4): encode 4 data bits with 3 parity bits; corrects one flipped bit */
static uint8_t hamming74_encode(uint8_t nibble) {
    int d1 = (nibble >> 3) & 1;
    int d2 = (nibble >> 2) & 1;
    int d3 = (nibble >> 1) & 1;
    int d4 = nibble & 1;
    int p1 = d1 ^ d2 ^ d4;
    int p2 = d1 ^ d3 ^ d4;
    int p3 = d2 ^ d3 ^ d4;
    /* bit positions 1..7: p1 p2 d1 p3 d2 d3 d4 */
    return (uint8_t)((p1 << 6) | (p2 << 5) | (d1 << 4) | (p3 << 3) | (d2 << 2) | (d3 << 1) | d4);
}

static uint8_t hamming74_decode(uint8_t code, int *corrected_pos) {
    int b[8];
    for (int pos = 1; pos <= 7; pos++) b[pos] = (code >> (7 - pos)) & 1;
    int s1 = b[1] ^ b[3] ^ b[5] ^ b[7];
    int s2 = b[2] ^ b[3] ^ b[6] ^ b[7];
    int s3 = b[4] ^ b[5] ^ b[6] ^ b[7];
    int syndrome = s1 | (s2 << 1) | (s3 << 2);
    *corrected_pos = syndrome;
    if (syndrome) b[syndrome] ^= 1;
    return (uint8_t)((b[3] << 3) | (b[5] << 2) | (b[6] << 1) | b[7]);
}

static void hamming_demo(void) {
    int corrected_ok = 0;
    int trials = 0;
    for (uint8_t nib = 0; nib < 16; nib++) {
        uint8_t code = hamming74_encode(nib);
        for (int flip = 0; flip < 7; flip++) {
            int pos;
            uint8_t got = hamming74_decode((uint8_t)(code ^ (1 << flip)), &pos);
            trials++;
            if (got == nib) corrected_ok++;
        }
    }
    printf("hamming(7,4): corrected %d of %d single-bit errors\n", corrected_ok, trials);
    int pos = 0;
    uint8_t code = hamming74_encode(0xB);
    uint8_t fixed = hamming74_decode((uint8_t)(code ^ 0x10), &pos);
    printf("  encode(1011) = %02x, decode with bit 3 flipped -> %x (syndrome %d)\n", code, fixed, pos);
}

/* burst errors: flip a run of consecutive bits; CRC-32 catches every burst up to 32 bits */
static void burst_test(int burst_len) {
    uint8_t buf[32];
    const uint8_t *msg = (const uint8_t *)"burst error experiment text 01";
    size_t n = 30;
    uint32_t good = crc32_table(msg, n);
    int total = 0;
    int caught = 0;
    for (int start = 0; start + burst_len <= (int)n * 8; start += 5) {
        memcpy(buf, msg, n);
        for (int b = start; b < start + burst_len; b++) {
            if (b == start || b == start + burst_len - 1 || (b * 7) % 3) buf[b / 8] ^= (uint8_t)(1 << (b % 8));
        }
        total++;
        if (crc32_table(buf, n) != good) caught++;
    }
    printf("crc32 burst length %2d: caught %d of %d\n", burst_len, caught, total);
}

int main(void) {
    printf("Checksums and error detection [%s]\n", NEPTUN);
    crc32_init();
    const char *check = "123456789";
    const uint8_t *c9 = (const uint8_t *)check;
    printf("standard check value for \"123456789\":\n");
    printf("  crc32 table   %08x\n", crc32_table(c9, 9));
    printf("  crc32 bitwise %08x\n", crc32_bitwise(c9, 9));
    printf("  crc16-ccitt   %04x\n", crc16_ccitt(c9, 9));
    printf("  adler32       %08x\n", adler32(c9, 9));
    printf("  fletcher16    %04x\n", fletcher16(c9, 9));
    printf("  internet      %04x\n", internet_checksum(c9, 9));

    const char *texts[] = {"", "a", "abc", "message digest", "WYEM7U", "The quick brown fox jumps over the lazy dog"};
    for (int i = 0; i < 6; i++) {
        const uint8_t *t = (const uint8_t *)texts[i];
        size_t n = strlen(texts[i]);
        printf("\"%.20s\": crc32 %08x adler32 %08x\n", texts[i], crc32_table(t, n), adler32(t, n));
    }

    const char *cards[] = {"4539578763621486", "4539578763621487", "79927398713", "1234567812345670"};
    for (int i = 0; i < 4; i++) printf("luhn(%s) = %s\n", cards[i], luhn_valid(cards[i]) ? "valid" : "invalid");
    printf("luhn check digit for 7992739871: %d\n", luhn_check_digit("7992739871"));
    printf("isbn-10 check for 030640615: %c\n", isbn10_check("030640615"));
    printf("isbn-13 check for 978030640615: %d\n", isbn13_check("978030640615"));

    const uint8_t *msg = (const uint8_t *)"ELTE SECLAB";
    size_t mlen = 11;
    printf("bit-error detection on an 11-byte message:\n");
    error_detection("crc32", w_crc32, msg, mlen);
    error_detection("crc16", w_crc16, msg, mlen);
    error_detection("adler32", w_adler, msg, mlen);
    error_detection("fletcher", w_fletcher, msg, mlen);
    error_detection("internet", w_inet, msg, mlen);
    error_detection("xor", w_xor, msg, mlen);
    hamming_demo();
    burst_test(8);
    burst_test(17);
    burst_test(32);
    burst_test(40);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
