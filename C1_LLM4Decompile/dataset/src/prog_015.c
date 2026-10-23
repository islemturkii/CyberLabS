/* prog_015 - Arbitrary precision decimal integers (WYEM7U)
 * Big integers stored as little-endian decimal digit arrays with sign.
 * Implements comparison, addition, subtraction, schoolbook multiplication,
 * division by a small integer, factorials, Fibonacci and powers. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXD 400

typedef struct {
    int d[MAXD];
    int len;
    int neg;
} Big;

static void big_set_int(Big *a, long long v) {
    memset(a->d, 0, sizeof(a->d));
    a->neg = v < 0;
    if (v < 0) v = -v;
    a->len = 0;
    do {
        a->d[a->len++] = (int)(v % 10);
        v /= 10;
    } while (v > 0);
}

static void big_parse(Big *a, const char *s) {
    memset(a->d, 0, sizeof(a->d));
    a->neg = 0;
    if (*s == '-') {
        a->neg = 1;
        s++;
    }
    int n = (int)strlen(s);
    a->len = n;
    for (int i = 0; i < n; i++) a->d[i] = s[n - 1 - i] - '0';
    while (a->len > 1 && a->d[a->len - 1] == 0) a->len--;
}

static void big_trim(Big *a) {
    while (a->len > 1 && a->d[a->len - 1] == 0) a->len--;
    if (a->len == 1 && a->d[0] == 0) a->neg = 0;
}

static void big_print(const char *label, const Big *a) {
    printf("%s = %s", label, a->neg ? "-" : "");
    for (int i = a->len - 1; i >= 0; i--) putchar('0' + a->d[i]);
    printf("  (%d digits)\n", a->len);
}

static int cmp_abs(const Big *a, const Big *b) {
    if (a->len != b->len) return a->len < b->len ? -1 : 1;
    for (int i = a->len - 1; i >= 0; i--)
        if (a->d[i] != b->d[i]) return a->d[i] < b->d[i] ? -1 : 1;
    return 0;
}

static void add_abs(const Big *a, const Big *b, Big *r) {
    Big t;
    memset(t.d, 0, sizeof(t.d));
    int n = a->len > b->len ? a->len : b->len;
    int carry = 0;
    for (int i = 0; i < n || carry; i++) {
        int s = carry + (i < a->len ? a->d[i] : 0) + (i < b->len ? b->d[i] : 0);
        t.d[i] = s % 10;
        carry = s / 10;
        t.len = i + 1;
    }
    t.neg = 0;
    *r = t;
}

/* requires |a| >= |b| */
static void sub_abs(const Big *a, const Big *b, Big *r) {
    Big t;
    memset(t.d, 0, sizeof(t.d));
    int borrow = 0;
    for (int i = 0; i < a->len; i++) {
        int s = a->d[i] - borrow - (i < b->len ? b->d[i] : 0);
        borrow = s < 0;
        if (s < 0) s += 10;
        t.d[i] = s;
    }
    t.len = a->len;
    t.neg = 0;
    big_trim(&t);
    *r = t;
}

static void big_add(const Big *a, const Big *b, Big *r) {
    if (a->neg == b->neg) {
        add_abs(a, b, r);
        r->neg = a->neg;
    } else if (cmp_abs(a, b) >= 0) {
        sub_abs(a, b, r);
        r->neg = a->neg;
    } else {
        sub_abs(b, a, r);
        r->neg = b->neg;
    }
    big_trim(r);
}

static void big_sub(const Big *a, const Big *b, Big *r) {
    Big nb = *b;
    nb.neg = !b->neg;
    big_add(a, &nb, r);
}

static void big_mul(const Big *a, const Big *b, Big *r) {
    Big t;
    memset(t.d, 0, sizeof(t.d));
    for (int i = 0; i < a->len; i++) {
        int carry = 0;
        for (int j = 0; j < b->len || carry; j++) {
            if (i + j >= MAXD) break;
            int cur = t.d[i + j] + carry + (j < b->len ? a->d[i] * b->d[j] : 0);
            t.d[i + j] = cur % 10;
            carry = cur / 10;
        }
    }
    t.len = a->len + b->len;
    if (t.len > MAXD) t.len = MAXD;
    t.neg = a->neg != b->neg;
    big_trim(&t);
    *r = t;
}

static int big_divmod_small(const Big *a, int k, Big *q) {
    Big t;
    memset(t.d, 0, sizeof(t.d));
    long long rem = 0;
    for (int i = a->len - 1; i >= 0; i--) {
        rem = rem * 10 + a->d[i];
        t.d[i] = (int)(rem / k);
        rem %= k;
    }
    t.len = a->len;
    t.neg = a->neg;
    big_trim(&t);
    *q = t;
    return (int)rem;
}

static void big_factorial(int n, Big *r) {
    big_set_int(r, 1);
    Big k;
    for (int i = 2; i <= n; i++) {
        big_set_int(&k, i);
        big_mul(r, &k, r);
    }
}

static void big_fib(int n, Big *r) {
    Big a, b, t;
    big_set_int(&a, 0);
    big_set_int(&b, 1);
    for (int i = 0; i < n; i++) {
        big_add(&a, &b, &t);
        a = b;
        b = t;
    }
    *r = a;
}

static void big_pow(int base, int e, Big *r) {
    Big b, acc;
    big_set_int(&acc, 1);
    big_set_int(&b, base);
    while (e > 0) {
        if (e & 1) big_mul(&acc, &b, &acc);
        big_mul(&b, &b, &b);
        e >>= 1;
    }
    *r = acc;
}

static int digit_sum(const Big *a) {
    int s = 0;
    for (int i = 0; i < a->len; i++) s += a->d[i];
    return s;
}

static int trailing_zeros(const Big *a) {
    int z = 0;
    while (z < a->len && a->d[z] == 0) z++;
    return z;
}

/* C(n, k) by the multiplicative formula, dividing exactly at each step */
static void big_binomial(int n, int k, Big *r) {
    if (k > n - k) k = n - k;
    big_set_int(r, 1);
    Big t;
    for (int i = 1; i <= k; i++) {
        big_set_int(&t, n - k + i);
        big_mul(r, &t, r);
        big_divmod_small(r, i, r);
    }
}

static int is_palindrome_big(const Big *a) {
    for (int i = 0, j = a->len - 1; i < j; i++, j--)
        if (a->d[i] != a->d[j]) return 0;
    return 1;
}

int main(void) {
    printf("Arbitrary precision integers [%s]\n", NEPTUN);
    Big a, b, r, q;
    big_parse(&a, "98765432109876543210987654321");
    big_parse(&b, "-12345678901234567890");
    big_print("a", &a);
    big_print("b", &b);
    big_add(&a, &b, &r);
    big_print("a + b", &r);
    big_sub(&a, &b, &r);
    big_print("a - b", &r);
    big_mul(&a, &b, &r);
    big_print("a * b", &r);
    int rem = big_divmod_small(&a, 97, &q);
    big_print("a / 97", &q);
    printf("a mod 97 = %d\n", rem);

    Big f;
    big_factorial(50, &f);
    big_print("50!", &f);
    printf("digit sum of 50! = %d, trailing zeros = %d\n", digit_sum(&f), trailing_zeros(&f));

    Big fib;
    big_fib(150, &fib);
    big_print("fib(150)", &fib);

    Big p;
    big_pow(2, 256, &p);
    big_print("2^256", &p);
    big_pow(3, 100, &p);
    big_print("3^100", &p);
    printf("digit sum of 3^100 = %d\n", digit_sum(&p));

    Big bc;
    big_binomial(100, 50, &bc);
    big_print("C(100,50)", &bc);
    Big pal;
    big_parse(&pal, "12345678987654321");
    printf("palindrome(12345678987654321)=%d palindrome(2^256)=%d\n",
           is_palindrome_big(&pal), is_palindrome_big(&p));

    Big x, y;
    big_set_int(&x, 1000000007LL);
    big_set_int(&y, 998244353LL);
    big_mul(&x, &y, &r);
    big_print("1000000007 * 998244353", &r);
    big_sub(&y, &x, &r);
    big_print("998244353 - 1000000007", &r);
    printf("compare |a| vs |b|: %d\n", cmp_abs(&a, &b));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
