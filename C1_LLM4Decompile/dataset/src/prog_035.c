/* prog_035 - Numeral systems and number words (WYEM7U)
 * Roman numerals with validation, Babylonian sexagesimal, arbitrary base
 * conversion, balanced ternary, Fibonacci (Zeckendorf) representation,
 * factorial number system and English number words. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

static const int ROMAN_VALUES[13] = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
static const char *ROMAN_SYMBOLS[13] = {"M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I"};

static void to_roman(int n, char *out) {
    out[0] = '\0';
    for (int i = 0; i < 13; i++) {
        while (n >= ROMAN_VALUES[i]) {
            strcat(out, ROMAN_SYMBOLS[i]);
            n -= ROMAN_VALUES[i];
        }
    }
}

static int roman_digit(char c) {
    switch (c) {
        case 'I': return 1;
        case 'V': return 5;
        case 'X': return 10;
        case 'L': return 50;
        case 'C': return 100;
        case 'D': return 500;
        case 'M': return 1000;
        default: return -1;
    }
}

/* parse, then re-encode to verify the numeral is in canonical form */
static int from_roman(const char *s) {
    int total = 0;
    int n = (int)strlen(s);
    for (int i = 0; i < n; i++) {
        int v = roman_digit(s[i]);
        if (v < 0) return -1;
        int next = i + 1 < n ? roman_digit(s[i + 1]) : 0;
        if (next > v) total -= v;
        else total += v;
    }
    char check[64];
    if (total <= 0 || total >= 4000) return -1;
    to_roman(total, check);
    return strcmp(check, s) == 0 ? total : -1;
}

static void to_base(long long n, int base, char *out) {
    const char *digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char tmp[80];
    int k = 0;
    int neg = n < 0;
    if (neg) n = -n;
    do {
        tmp[k++] = digits[n % base];
        n /= base;
    } while (n > 0);
    int j = 0;
    if (neg) out[j++] = '-';
    while (k > 0) out[j++] = tmp[--k];
    out[j] = '\0';
}

static long long from_base(const char *s, int base) {
    long long v = 0;
    int neg = 0;
    if (*s == '-') {
        neg = 1;
        s++;
    }
    for (; *s; s++) {
        int d;
        if (*s >= '0' && *s <= '9') d = *s - '0';
        else if (*s >= 'A' && *s <= 'Z') d = *s - 'A' + 10;
        else return -1;
        if (d >= base) return -1;
        v = v * base + d;
    }
    return neg ? -v : v;
}

static void balanced_ternary(long long n, char *out) {
    char tmp[64];
    int k = 0;
    if (n == 0) {
        strcpy(out, "0");
        return;
    }
    while (n != 0) {
        int r = (int)(((n % 3) + 3) % 3);
        if (r == 2) {
            tmp[k++] = 'T';
            n = (n + 1) / 3;
        } else {
            tmp[k++] = (char)('0' + r);
            n = (n - r) / 3;
        }
    }
    int j = 0;
    while (k > 0) out[j++] = tmp[--k];
    out[j] = '\0';
}

static long long from_balanced_ternary(const char *s) {
    long long v = 0;
    for (; *s; s++) v = v * 3 + (*s == 'T' ? -1 : *s - '0');
    return v;
}

static int zeckendorf(long long n, long long *parts) {
    long long fib[92];
    int f = 0;
    fib[f++] = 1;
    fib[f++] = 2;
    while (fib[f - 1] <= n) {
        fib[f] = fib[f - 1] + fib[f - 2];
        f++;
    }
    int k = 0;
    for (int i = f - 1; i >= 0 && n > 0; i--) {
        if (fib[i] <= n) {
            parts[k++] = fib[i];
            n -= fib[i];
            i--;
        }
    }
    return k;
}

static void factoradic(long long n, char *out) {
    char tmp[32];
    int k = 0;
    int radix = 1;
    do {
        tmp[k++] = (char)('0' + n % radix);
        n /= radix;
        radix++;
    } while (n > 0);
    int j = 0;
    while (k > 0) out[j++] = tmp[--k];
    out[j] = '\0';
}

static void sexagesimal(long seconds, char *out) {
    int parts[8];
    int k = 0;
    do {
        parts[k++] = (int)(seconds % 60);
        seconds /= 60;
    } while (seconds > 0);
    out[0] = '\0';
    for (int i = k - 1; i >= 0; i--) {
        char buf[8];
        snprintf(buf, sizeof(buf), i == k - 1 ? "%d" : ";%02d", parts[i]);
        strcat(out, buf);
    }
}

static const char *ONES[20] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine",
                               "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen",
                               "seventeen", "eighteen", "nineteen"};
static const char *TENS[10] = {"", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"};

static void words_below_1000(int n, char *out) {
    if (n >= 100) {
        strcat(out, ONES[n / 100]);
        strcat(out, " hundred");
        n %= 100;
        if (n) strcat(out, " and ");
    }
    if (n >= 20) {
        strcat(out, TENS[n / 10]);
        if (n % 10) {
            strcat(out, "-");
            strcat(out, ONES[n % 10]);
        }
    } else if (n > 0) {
        strcat(out, ONES[n]);
    }
}

static void number_words(long n, char *out) {
    static const char *SCALE[4] = {"", " thousand", " million", " billion"};
    out[0] = '\0';
    if (n == 0) {
        strcpy(out, "zero");
        return;
    }
    int groups[4] = {0};
    int g = 0;
    while (n > 0 && g < 4) {
        groups[g++] = (int)(n % 1000);
        n /= 1000;
    }
    for (int i = g - 1; i >= 0; i--) {
        if (!groups[i]) continue;
        if (out[0]) strcat(out, " ");
        words_below_1000(groups[i], out);
        strcat(out, SCALE[i]);
    }
}

int main(void) {
    printf("Numeral systems [%s]\n", NEPTUN);
    int years[] = {1, 4, 9, 14, 40, 90, 400, 1984, 2026, 3999};
    char buf[256];
    for (int i = 0; i < 10; i++) {
        to_roman(years[i], buf);
        printf("%4d -> %-12s -> %d\n", years[i], buf, from_roman(buf));
    }
    const char *bad[] = {"IIII", "VX", "IC", "MCMXCIV", "XLII", "MMMM", "ABC"};
    for (int i = 0; i < 7; i++) printf("parse %-8s = %d\n", bad[i], from_roman(bad[i]));

    long long values[] = {0, 255, -255, 1000000, 2026, 4294967295LL};
    int bases[] = {2, 3, 7, 16, 36};
    for (int i = 0; i < 6; i++) {
        printf("%lld:", values[i]);
        for (int b = 0; b < 5; b++) {
            to_base(values[i], bases[b], buf);
            printf(" b%d=%s", bases[b], buf);
            if (from_base(buf, bases[b]) != values[i]) printf("(!)");
        }
        printf("\n");
    }
    for (long long n = -6; n <= 10; n += 4) {
        balanced_ternary(n, buf);
        printf("balanced ternary %3lld = %-6s -> %lld\n", n, buf, from_balanced_ternary(buf));
    }
    long long parts[64];
    long long zs[] = {100, 2026, 1000000};
    for (int i = 0; i < 3; i++) {
        int k = zeckendorf(zs[i], parts);
        printf("zeckendorf %lld =", zs[i]);
        for (int j = 0; j < k; j++) printf(j ? " + %lld" : " %lld", parts[j]);
        printf("\n");
    }
    long long fs[] = {5, 23, 463, 3628799};
    for (int i = 0; i < 4; i++) {
        factoradic(fs[i], buf);
        printf("factoradic %lld = %s\n", fs[i], buf);
    }
    long secs[] = {59, 3600, 86399, 1000000};
    for (int i = 0; i < 4; i++) {
        sexagesimal(secs[i], buf);
        printf("sexagesimal %ld = %s\n", secs[i], buf);
    }
    long words[] = {0, 13, 85, 342, 2026, 1000001, 987654321};
    for (int i = 0; i < 7; i++) {
        number_words(words[i], buf);
        printf("%ld: %s\n", words[i], buf);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
