/* prog_029 - Classical cipher cryptanalysis (WYEM7U)
 * Caesar, affine and Vigenere ciphers with encryption and decryption,
 * chi-squared scoring against English letter frequencies, brute-force
 * Caesar breaking, index of coincidence, Kasiski-style key length
 * estimation and column-wise recovery of a Vigenere key. */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXT 1024

static const double ENGLISH[26] = {
    8.167, 1.492, 2.782, 4.253, 12.702, 2.228, 2.015, 6.094, 6.966, 0.153,
    0.772, 4.025, 2.406, 6.749, 7.507, 1.929, 0.095, 5.987, 6.327, 9.056,
    2.758, 0.978, 2.360, 0.150, 1.974, 0.074
};

static int letters_only(const char *in, char *out) {
    int k = 0;
    for (const char *p = in; *p; p++) {
        if (isalpha((unsigned char)*p)) out[k++] = (char)toupper((unsigned char)*p);
    }
    out[k] = '\0';
    return k;
}

static void caesar(const char *in, char *out, int shift) {
    int i = 0;
    for (; in[i]; i++) {
        char c = in[i];
        if (c >= 'A' && c <= 'Z') out[i] = (char)('A' + (c - 'A' + shift + 26) % 26);
        else out[i] = c;
    }
    out[i] = '\0';
}

static int mod_inverse(int a, int m) {
    for (int x = 1; x < m; x++)
        if ((a * x) % m == 1) return x;
    return -1;
}

static void affine_encrypt(const char *in, char *out, int a, int b) {
    int i = 0;
    for (; in[i]; i++) out[i] = (char)('A' + (a * (in[i] - 'A') + b) % 26);
    out[i] = '\0';
}

static void affine_decrypt(const char *in, char *out, int a, int b) {
    int inv = mod_inverse(a, 26);
    int i = 0;
    for (; in[i]; i++) out[i] = (char)('A' + (inv * ((in[i] - 'A') - b + 26 * 26)) % 26);
    out[i] = '\0';
}

static void vigenere(const char *in, char *out, const char *key, int decrypt) {
    int klen = (int)strlen(key);
    int i = 0;
    for (; in[i]; i++) {
        int k = key[i % klen] - 'A';
        if (decrypt) k = 26 - k;
        out[i] = (char)('A' + (in[i] - 'A' + k) % 26);
    }
    out[i] = '\0';
}

static double chi_squared(const char *text, int len) {
    int count[26] = {0};
    for (int i = 0; i < len; i++) count[text[i] - 'A']++;
    double chi = 0.0;
    for (int c = 0; c < 26; c++) {
        double expected = ENGLISH[c] * len / 100.0;
        double d = count[c] - expected;
        chi += d * d / expected;
    }
    return chi;
}

static int break_caesar(const char *ct, double *best_score) {
    char trial[MAXT];
    int len = (int)strlen(ct);
    int best = 0;
    *best_score = 1e18;
    for (int s = 0; s < 26; s++) {
        caesar(ct, trial, -s);
        double score = chi_squared(trial, len);
        if (score < *best_score) {
            *best_score = score;
            best = s;
        }
    }
    return best;
}

static double index_of_coincidence(const char *text, int len) {
    int count[26] = {0};
    for (int i = 0; i < len; i++) count[text[i] - 'A']++;
    double sum = 0.0;
    for (int c = 0; c < 26; c++) sum += (double)count[c] * (count[c] - 1);
    return len > 1 ? sum / ((double)len * (len - 1)) : 0.0;
}

static double avg_column_ioc(const char *text, int len, int period) {
    char col[MAXT];
    double total = 0.0;
    for (int c = 0; c < period; c++) {
        int k = 0;
        for (int i = c; i < len; i += period) col[k++] = text[i];
        total += index_of_coincidence(col, k);
    }
    return total / period;
}

static int guess_key_length(const char *text, int len, int max_period) {
    int best = 1;
    double best_ioc = 0.0;
    for (int p = 1; p <= max_period; p++) {
        double ioc = avg_column_ioc(text, len, p);
        printf("    period %2d avg IoC %.4f\n", p, ioc);
        if (ioc > best_ioc + 0.004) {
            best_ioc = ioc;
            best = p;
        }
    }
    return best;
}

static void recover_key(const char *text, int len, int period, char *key) {
    char col[MAXT];
    for (int c = 0; c < period; c++) {
        int k = 0;
        for (int i = c; i < len; i += period) col[k++] = text[i];
        col[k] = '\0';
        double score;
        key[c] = (char)('A' + break_caesar(col, &score));
    }
    key[period] = '\0';
}

static int kasiski_distance(const char *text, int len) {
    /* gcd of distances between repeated trigrams */
    int g = 0;
    for (int i = 0; i + 3 <= len; i++) {
        for (int j = i + 1; j + 3 <= len; j++) {
            if (strncmp(text + i, text + j, 3) == 0) {
                int d = j - i;
                int a = g;
                int b = d;
                while (b) {
                    int t = a % b;
                    a = b;
                    b = t;
                }
                g = a;
            }
        }
    }
    return g;
}

static void atbash(const char *in, char *out) {
    int i = 0;
    for (; in[i]; i++) out[i] = (char)('Z' - (in[i] - 'A'));
    out[i] = '\0';
}

/* rail fence transposition: write in a zig-zag over r rails, read row by row */
static void rail_fence(const char *in, char *out, int rails, int decrypt) {
    int n = (int)strlen(in);
    int rail_of[MAXT];
    int r = 0;
    int dir = 1;
    for (int i = 0; i < n; i++) {
        rail_of[i] = r;
        if (rails > 1) {
            if (r == 0) dir = 1;
            else if (r == rails - 1) dir = -1;
            r += dir;
        }
    }
    int k = 0;
    for (int rail = 0; rail < rails; rail++) {
        for (int i = 0; i < n; i++) {
            if (rail_of[i] != rail) continue;
            if (decrypt) out[i] = in[k++];
            else out[k++] = in[i];
        }
    }
    out[n] = '\0';
}

int main(void) {
    printf("Classical cipher cryptanalysis [%s]\n", NEPTUN);
    const char *plain_raw =
        "It was the best of times it was the worst of times it was the age of wisdom "
        "it was the age of foolishness it was the epoch of belief it was the epoch of "
        "incredulity it was the season of light it was the season of darkness it was "
        "the spring of hope it was the winter of despair";
    char plain[MAXT];
    char ct[MAXT];
    char pt[MAXT];
    int len = letters_only(plain_raw, plain);
    printf("plaintext letters: %d, IoC %.4f, chi2 %.1f\n", len, index_of_coincidence(plain, len),
           chi_squared(plain, len));

    caesar(plain, ct, 17);
    double score;
    int shift = break_caesar(ct, &score);
    caesar(ct, pt, -shift);
    printf("caesar: recovered shift %d (chi2 %.1f), match %s\n", shift, score, strcmp(pt, plain) ? "no" : "yes");

    affine_encrypt(plain, ct, 7, 11);
    int found_a = 0;
    int found_b = 0;
    double best = 1e18;
    int valid_a[] = {1, 3, 5, 7, 9, 11, 15, 17, 19, 21, 23, 25};
    for (int ia = 0; ia < 12; ia++) {
        for (int b = 0; b < 26; b++) {
            affine_decrypt(ct, pt, valid_a[ia], b);
            double s = chi_squared(pt, len);
            if (s < best) {
                best = s;
                found_a = valid_a[ia];
                found_b = b;
            }
        }
    }
    affine_decrypt(ct, pt, found_a, found_b);
    printf("affine: recovered a=%d b=%d (chi2 %.1f), match %s\n", found_a, found_b, best,
           strcmp(pt, plain) ? "no" : "yes");

    const char *key = "DICKENS";
    vigenere(plain, ct, key, 0);
    printf("vigenere ciphertext IoC %.4f, kasiski gcd %d\n", index_of_coincidence(ct, len), kasiski_distance(ct, len));
    int period = guess_key_length(ct, len, 10);
    char recovered[16];
    recover_key(ct, len, period, recovered);
    vigenere(ct, pt, recovered, 1);
    printf("vigenere: key length %d, recovered key %s, match %s\n", period, recovered,
           strcmp(pt, plain) ? "no" : "yes");
    printf("first 60 decrypted: %.60s\n", pt);
    atbash(plain, ct);
    atbash(ct, pt);
    printf("atbash is an involution: %s, chi2 of atbash text %.1f\n",
           strcmp(pt, plain) ? "no" : "yes", chi_squared(ct, len));
    for (int rails = 2; rails <= 5; rails++) {
        rail_fence(plain, ct, rails, 0);
        rail_fence(ct, pt, rails, 1);
        printf("rail fence %d rails: %.24s... round trip %s, letter stats unchanged chi2 %.1f\n",
               rails, ct, strcmp(pt, plain) ? "FAIL" : "ok", chi_squared(ct, len));
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
