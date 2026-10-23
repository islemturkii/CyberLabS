/* prog_033 - Bit manipulation techniques (WYEM7U)
 * Population count variants, bit reversal, rotations, power-of-two
 * tests, lowest/highest set bit, Gray code conversion, next permutation
 * of bits (Gosper's hack), subset enumeration, Morton (Z-order) encoding,
 * branchless min/max/abs and parity, each checked against a slow version. */
#include <stdio.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

static int pop_naive(uint32_t x) {
    int c = 0;
    for (int i = 0; i < 32; i++) c += (x >> i) & 1;
    return c;
}

static int pop_kernighan(uint32_t x) {
    int c = 0;
    while (x) {
        x &= x - 1;
        c++;
    }
    return c;
}

static int pop_swar(uint32_t x) {
    x = x - ((x >> 1) & 0x55555555u);
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    x = (x + (x >> 4)) & 0x0F0F0F0Fu;
    return (int)((x * 0x01010101u) >> 24);
}

static uint32_t reverse_naive(uint32_t x) {
    uint32_t r = 0;
    for (int i = 0; i < 32; i++) {
        r = (r << 1) | (x & 1);
        x >>= 1;
    }
    return r;
}

static uint32_t reverse_fast(uint32_t x) {
    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1);
    x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);
    x = ((x >> 4) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4);
    x = ((x >> 8) & 0x00FF00FFu) | ((x & 0x00FF00FFu) << 8);
    return (x >> 16) | (x << 16);
}

static uint32_t rotl(uint32_t x, int k) {
    k &= 31;
    return k ? (x << k) | (x >> (32 - k)) : x;
}

static uint32_t rotr(uint32_t x, int k) {
    k &= 31;
    return k ? (x >> k) | (x << (32 - k)) : x;
}

static int is_pow2(uint32_t x) {
    return x && !(x & (x - 1));
}

static uint32_t next_pow2(uint32_t x) {
    if (x == 0) return 1;
    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1;
}

static int lowest_set(uint32_t x) {
    if (!x) return -1;
    int i = 0;
    while (!((x >> i) & 1)) i++;
    return i;
}

static int highest_set(uint32_t x) {
    if (!x) return -1;
    int i = 31;
    while (!((x >> i) & 1)) i--;
    return i;
}

static uint32_t to_gray(uint32_t x) {
    return x ^ (x >> 1);
}

static uint32_t from_gray(uint32_t g) {
    uint32_t x = g;
    for (uint32_t s = 1; s < 32; s <<= 1) x ^= x >> s;
    return x;
}

/* Gosper's hack: next larger integer with the same number of set bits */
static uint32_t next_same_popcount(uint32_t x) {
    uint32_t c = x & (0u - x);
    uint32_t r = x + c;
    return (((r ^ x) >> 2) / c) | r;
}

static uint32_t part1by1(uint32_t x) {
    x &= 0x0000FFFFu;
    x = (x | (x << 8)) & 0x00FF00FFu;
    x = (x | (x << 4)) & 0x0F0F0F0Fu;
    x = (x | (x << 2)) & 0x33333333u;
    x = (x | (x << 1)) & 0x55555555u;
    return x;
}

static uint32_t compact1by1(uint32_t x) {
    x &= 0x55555555u;
    x = (x | (x >> 1)) & 0x33333333u;
    x = (x | (x >> 2)) & 0x0F0F0F0Fu;
    x = (x | (x >> 4)) & 0x00FF00FFu;
    x = (x | (x >> 8)) & 0x0000FFFFu;
    return x;
}

static uint32_t morton(uint32_t xcoord, uint32_t ycoord) {
    return part1by1(xcoord) | (part1by1(ycoord) << 1);
}

static int32_t branchless_min(int32_t a, int32_t b) {
    return b ^ ((a ^ b) & -(int32_t)(a < b));
}

static int32_t branchless_abs(int32_t v) {
    int32_t mask = v >> 31;
    return (v + mask) ^ mask;
}

static int parity(uint32_t x) {
    x ^= x >> 16;
    x ^= x >> 8;
    x ^= x >> 4;
    x ^= x >> 2;
    x ^= x >> 1;
    return (int)(x & 1);
}

/* count trailing zeros by isolating the lowest bit and a de Bruijn table lookup */
static int ctz_debruijn(uint32_t x) {
    static const int table[32] = {
        0, 1, 28, 2, 29, 14, 24, 3, 30, 22, 20, 15, 25, 17, 4, 8,
        31, 27, 13, 23, 21, 19, 16, 7, 26, 12, 18, 6, 11, 5, 10, 9
    };
    if (!x) return 32;
    return table[((x & (0u - x)) * 0x077CB531u) >> 27];
}

static int32_t sign_extend(uint32_t value, int bits) {
    uint32_t m = 1u << (bits - 1);
    value &= (1u << bits) - 1;
    return (int32_t)((value ^ m) - m);
}

static uint8_t saturating_add_u8(uint8_t a, uint8_t b) {
    unsigned int s = (unsigned int)a + b;
    return (uint8_t)(s | -(s >> 8));
}

static int32_t saturating_add_i32(int32_t a, int32_t b) {
    int64_t s = (int64_t)a + b;
    if (s > INT32_MAX) return INT32_MAX;
    if (s < INT32_MIN) return INT32_MIN;
    return (int32_t)s;
}

static uint32_t swap_nibbles(uint32_t x) {
    return ((x & 0x0F0F0F0Fu) << 4) | ((x & 0xF0F0F0F0u) >> 4);
}

static void to_binary(uint32_t x, int bits, char *out) {
    for (int i = 0; i < bits; i++) {
        out[i] = ((x >> (bits - 1 - i)) & 1) ? '1' : '0';
    }
    out[bits] = '\0';
}

static uint32_t lcg_next(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s;
}

int main(void) {
    printf("Bit manipulation techniques [%s]\n", NEPTUN);
    uint32_t seed = 2026u;
    int mismatches = 0;
    for (int t = 0; t < 20000; t++) {
        uint32_t x = lcg_next(&seed);
        if (pop_naive(x) != pop_kernighan(x) || pop_naive(x) != pop_swar(x)) mismatches++;
        if (reverse_naive(x) != reverse_fast(x)) mismatches++;
        if (rotr(rotl(x, t), t) != x) mismatches++;
        if (from_gray(to_gray(x)) != x) mismatches++;
        if (parity(x) != (pop_naive(x) & 1)) mismatches++;
        if (x && ctz_debruijn(x) != lowest_set(x)) mismatches++;
        if (swap_nibbles(swap_nibbles(x)) != x) mismatches++;
        uint32_t m = morton(x & 0xFFFF, x >> 16);
        if (compact1by1(m) != (x & 0xFFFF) || compact1by1(m >> 1) != (x >> 16)) mismatches++;
    }
    printf("20000 random cross-checks, mismatches: %d\n", mismatches);

    uint32_t samples[] = {0u, 1u, 6u, 64u, 100u, 0x80000000u, 0xDEADBEEFu, 1023u};
    printf("     value       pop  low high pow2 nextpow2   reversed\n");
    for (int i = 0; i < 8; i++) {
        uint32_t x = samples[i];
        printf("  %10u %5d %4d %4d %4d %10u %10u\n", x, pop_swar(x), lowest_set(x), highest_set(x),
               is_pow2(x), next_pow2(x), reverse_fast(x));
    }

    char bin[33];
    printf("binary/gray table:");
    for (uint32_t i = 0; i < 8; i++) {
        to_binary(to_gray(i), 3, bin);
        printf(" %u->%s", i, bin);
    }
    printf("\n");
    printf("4-bit Gray code sequence:");
    for (uint32_t i = 0; i < 16; i++) printf(" %u", to_gray(i));
    printf("\nconsecutive Gray codes differ in one bit: ");
    int ok = 1;
    for (uint32_t i = 0; i < 1000; i++) ok &= pop_kernighan(to_gray(i) ^ to_gray(i + 1)) == 1;
    printf("%s\n", ok ? "yes" : "no");

    printf("3-bit subsets of 6 items via Gosper:");
    int count = 0;
    for (uint32_t x = 0x7; x < (1u << 6); x = next_same_popcount(x)) {
        if (count < 8) printf(" %02x", x);
        count++;
    }
    printf(" ... total %d (C(6,3) = 20)\n", count);

    uint32_t mask = 0x2D;
    printf("submasks of 0x%02x:", mask);
    for (uint32_t sub = mask;; sub = (sub - 1) & mask) {
        printf(" %02x", sub);
        if (sub == 0) break;
    }
    printf("\nmorton(3,5)=%u morton(7,7)=%u morton(255,0)=%u\n", morton(3, 5), morton(7, 7), morton(255, 0));
    printf("min(-7,4)=%d min(12,9)=%d abs(-42)=%d abs(17)=%d\n", branchless_min(-7, 4), branchless_min(12, 9),
           branchless_abs(-42), branchless_abs(17));
    printf("sign_extend(0x1F,5)=%d sign_extend(0x0F,5)=%d sign_extend(0x80,8)=%d\n",
           sign_extend(0x1F, 5), sign_extend(0x0F, 5), sign_extend(0x80, 8));
    printf("saturating u8: 200+100=%u 20+30=%u; i32: max+1=%d min-1=%d\n",
           saturating_add_u8(200, 100), saturating_add_u8(20, 30),
           saturating_add_i32(INT32_MAX, 1), saturating_add_i32(INT32_MIN, -1));
    printf("swap_nibbles(0x12AB34CD)=0x%08X ctz(0x50)=%d\n", swap_nibbles(0x12AB34CDu), ctz_debruijn(0x50u));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
