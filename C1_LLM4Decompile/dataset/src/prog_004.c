/* prog_004 - Stack machine and RPN calculator (WYEM7U)
 * Converts infix expressions to postfix with the shunting-yard algorithm,
 * evaluates them on an explicit stack, and reports operator statistics. */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

#define STACK_MAX 128

typedef struct {
    double items[STACK_MAX];
    int top;
} NumStack;

typedef struct {
    char items[STACK_MAX];
    int top;
} OpStack;

static int op_count[6];   /* + - * / ^ % */

static void num_init(NumStack *s) { s->top = -1; }
static void op_init(OpStack *s) { s->top = -1; }

static int num_push(NumStack *s, double v) {
    if (s->top >= STACK_MAX - 1) return 0;
    s->items[++s->top] = v;
    return 1;
}

static double num_pop(NumStack *s, int *ok) {
    if (s->top < 0) { *ok = 0; return 0.0; }
    return s->items[s->top--];
}

static void op_push(OpStack *s, char c) {
    if (s->top < STACK_MAX - 1) s->items[++s->top] = c;
}

static char op_pop(OpStack *s) {
    return s->top >= 0 ? s->items[s->top--] : '\0';
}

static char op_peek(OpStack *s) {
    return s->top >= 0 ? s->items[s->top] : '\0';
}

static int precedence(char op) {
    switch (op) {
        case '^': return 3;
        case '*': case '/': case '%': return 2;
        case '+': case '-': return 1;
        default: return 0;
    }
}

static int right_assoc(char op) {
    return op == '^';
}

static int op_index(char op) {
    const char *ops = "+-*/^%";
    const char *p = strchr(ops, op);
    return p ? (int)(p - ops) : -1;
}

static double ipow(double base, int exp) {
    double r = 1.0;
    int neg = exp < 0;
    if (neg) exp = -exp;
    while (exp > 0) {
        if (exp & 1) r *= base;
        base *= base;
        exp >>= 1;
    }
    return neg ? 1.0 / r : r;
}

static double apply(char op, double a, double b, int *ok) {
    int k = op_index(op);
    if (k >= 0) op_count[k]++;
    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/':
            if (b == 0.0) { *ok = 0; return 0.0; }
            return a / b;
        case '%':
            if ((long)b == 0) { *ok = 0; return 0.0; }
            return (double)((long)a % (long)b);
        case '^': return ipow(a, (int)b);
    }
    *ok = 0;
    return 0.0;
}

/* shunting-yard: infix -> space separated postfix */
static int to_postfix(const char *infix, char *out, int cap) {
    OpStack ops;
    op_init(&ops);
    int pos = 0;
    for (const char *p = infix; *p; p++) {
        if (isspace((unsigned char)*p)) continue;
        if (isdigit((unsigned char)*p) || *p == '.') {
            while (isdigit((unsigned char)*p) || *p == '.') {
                if (pos < cap - 2) out[pos++] = *p;
                p++;
            }
            out[pos++] = ' ';
            p--;
        } else if (*p == '(') {
            op_push(&ops, *p);
        } else if (*p == ')') {
            while (op_peek(&ops) && op_peek(&ops) != '(') {
                out[pos++] = op_pop(&ops);
                out[pos++] = ' ';
            }
            if (op_peek(&ops) != '(') return 0;
            op_pop(&ops);
        } else if (precedence(*p) > 0) {
            char c = *p;
            while (op_peek(&ops) && op_peek(&ops) != '(' &&
                   (precedence(op_peek(&ops)) > precedence(c) ||
                    (precedence(op_peek(&ops)) == precedence(c) && !right_assoc(c)))) {
                out[pos++] = op_pop(&ops);
                out[pos++] = ' ';
            }
            op_push(&ops, c);
        } else {
            return 0;
        }
    }
    while (op_peek(&ops)) {
        char c = op_pop(&ops);
        if (c == '(') return 0;
        out[pos++] = c;
        out[pos++] = ' ';
    }
    out[pos] = '\0';
    return 1;
}

static double eval_postfix(const char *postfix, int *ok) {
    NumStack st;
    num_init(&st);
    *ok = 1;
    const char *p = postfix;
    while (*p) {
        if (*p == ' ') { p++; continue; }
        if (isdigit((unsigned char)*p) || *p == '.') {
            double v = 0.0, frac = 0.1;
            int seen_dot = 0;
            while (isdigit((unsigned char)*p) || *p == '.') {
                if (*p == '.') seen_dot = 1;
                else if (!seen_dot) v = v * 10 + (*p - '0');
                else { v += (*p - '0') * frac; frac /= 10; }
                p++;
            }
            num_push(&st, v);
        } else {
            double b = num_pop(&st, ok);
            double a = num_pop(&st, ok);
            if (!*ok) return 0.0;
            num_push(&st, apply(*p, a, b, ok));
            if (!*ok) return 0.0;
            p++;
        }
    }
    double r = num_pop(&st, ok);
    if (st.top != -1) *ok = 0;
    return r;
}

static int depth_of(const char *infix) {
    int d = 0, best = 0;
    for (const char *p = infix; *p; p++) {
        if (*p == '(') { d++; if (d > best) best = d; }
        else if (*p == ')') d--;
    }
    return best;
}

/* rebuild a fully parenthesised infix string from postfix */
static int postfix_to_infix(const char *postfix, char *out, int cap) {
    char parts[STACK_MAX][128];
    int top = -1;
    const char *p = postfix;
    while (*p) {
        if (*p == ' ') { p++; continue; }
        if (isdigit((unsigned char)*p) || *p == '.') {
            int k = 0;
            top++;
            while ((isdigit((unsigned char)*p) || *p == '.') && k < 120) parts[top][k++] = *p++;
            parts[top][k] = '\0';
        } else {
            if (top < 1) return 0;
            char tmp[128];
            snprintf(tmp, sizeof(tmp), "(%s %c %s)", parts[top - 1], *p, parts[top]);
            top--;
            strncpy(parts[top], tmp, 127);
            parts[top][127] = '\0';
            p++;
        }
    }
    if (top != 0) return 0;
    strncpy(out, parts[0], cap - 1);
    out[cap - 1] = '\0';
    return 1;
}

static int count_tokens(const char *postfix) {
    int n = 0, in = 0;
    for (const char *p = postfix; *p; p++) {
        if (*p != ' ' && !in) { n++; in = 1; }
        else if (*p == ' ') in = 0;
    }
    return n;
}

static void report_ops(void) {
    const char *ops = "+-*/^%";
    printf("operator usage:");
    for (int i = 0; i < 6; i++) printf(" %c=%d", ops[i], op_count[i]);
    printf("\n");
}

int main(void) {
    printf("Stack machine / RPN calculator [%s]\n", NEPTUN);
    const char *exprs[] = {
        "3 + 4 * 2",
        "(1 + 2) * (3 + 4)",
        "2 ^ 3 ^ 2",
        "100 / (5 - 3) + 7 % 4",
        "((15 / (7 - (1 + 1))) * 3) - (2 + (1 + 1))",
        "2.5 * 4 - 0.5",
        "10 / (4 - 4)",
        "(8 + 2",
        "6 * 7 - 2 ^ 5 + 81 / 9"
    };
    int n = (int)(sizeof(exprs) / sizeof(exprs[0]));
    char postfix[256];
    double total = 0.0;
    int good = 0;
    for (int i = 0; i < n; i++) {
        printf("[%d] infix   : %s (depth %d)\n", i, exprs[i], depth_of(exprs[i]));
        if (!to_postfix(exprs[i], postfix, sizeof(postfix))) {
            printf("    error   : unbalanced parentheses\n");
            continue;
        }
        printf("    postfix : %s (%d tokens)\n", postfix, count_tokens(postfix));
        char rebuilt[256];
        if (postfix_to_infix(postfix, rebuilt, sizeof(rebuilt)))
            printf("    rebuilt : %s\n", rebuilt);
        int ok;
        double v = eval_postfix(postfix, &ok);
        if (ok) {
            printf("    value   : %.4f\n", v);
            total += v;
            good++;
        } else {
            printf("    error   : evaluation failed\n");
        }
    }
    printf("evaluated %d of %d, sum of values = %.4f\n", good, n, total);
    report_ops();
    printf("done [%s]\n", NEPTUN);
    return 0;
}
