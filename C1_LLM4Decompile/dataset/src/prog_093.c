/* prog_093 - Regular expression matching two ways (WYEM7U)
 * Supported syntax: literals, '.', character classes [a-z0-9_] and [^...],
 * grouping (), alternation |, and the postfix operators * + ?. The pattern
 * is parsed by recursive descent into an AST, then matched by
 * (1) a backtracking matcher over the AST with continuation passing and
 * (2) Thompson's construction to an NFA simulated with state sets.
 * Both agree on full-match tests; the classic pathological pattern
 * (a?)^n a^n shows exponential backtracking against linear NFA work. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const char NEPTUN[] = "WYEM7U";

typedef enum { R_CHAR, R_ANY, R_CLASS, R_CAT, R_ALT, R_STAR, R_PLUS, R_OPT, R_EMPTY } RKind;

typedef struct Re {
    RKind kind;
    int ch;
    unsigned char set[32];     /* bitmap for classes */
    struct Re *a, *b;
} Re;

static Re pool[512];
static int pool_n;

static Re *mk(RKind k, Re *a, Re *b) {
    Re *r = &pool[pool_n++];
    memset(r, 0, sizeof(*r));
    r->kind = k;
    r->a = a;
    r->b = b;
    return r;
}

static const char *pat;
static int parse_error;

static Re *parse_alt(void);

static Re *parse_atom(void) {
    char c = *pat;
    if (c == '(') {
        pat++;
        Re *inner = parse_alt();
        if (*pat != ')') parse_error = 1;
        else pat++;
        return inner;
    }
    if (c == '.') {
        pat++;
        return mk(R_ANY, NULL, NULL);
    }
    if (c == '[') {
        pat++;
        Re *r = mk(R_CLASS, NULL, NULL);
        int negate = 0;
        if (*pat == '^') {
            negate = 1;
            pat++;
        }
        while (*pat && *pat != ']') {
            int lo = (unsigned char)*pat++, hi = lo;
            if (*pat == '-' && pat[1] && pat[1] != ']') {
                hi = (unsigned char)pat[1];
                pat += 2;
            }
            for (int x = lo; x <= hi; x++) r->set[x >> 3] |= (unsigned char)(1 << (x & 7));
        }
        if (*pat != ']') parse_error = 1;
        else pat++;
        if (negate)
            for (int i = 0; i < 32; i++) r->set[i] = (unsigned char)~r->set[i];
        return r;
    }
    if (c == '\0' || c == ')' || c == '|' || c == '*' || c == '+' || c == '?') {
        if (c == '*' || c == '+' || c == '?') parse_error = 1;
        return mk(R_EMPTY, NULL, NULL);
    }
    pat++;
    Re *r = mk(R_CHAR, NULL, NULL);
    r->ch = (unsigned char)c;
    return r;
}

static Re *parse_postfix(void) {
    Re *r = parse_atom();
    while (*pat == '*' || *pat == '+' || *pat == '?') {
        char op = *pat++;
        if (op == '+') r = mk(R_PLUS, r, mk(R_STAR, r, NULL));   /* b: the "zero or more" tail, built once */
        else r = mk(op == '*' ? R_STAR : R_OPT, r, NULL);
    }
    return r;
}

static Re *parse_cat(void) {
    Re *r = parse_postfix();
    while (*pat && *pat != '|' && *pat != ')') r = mk(R_CAT, r, parse_postfix());
    return r;
}

static Re *parse_alt(void) {
    Re *r = parse_cat();
    while (*pat == '|') {
        pat++;
        r = mk(R_ALT, r, parse_cat());
    }
    return r;
}

static Re *compile_ast(const char *p) {
    pool_n = 0;
    parse_error = 0;
    pat = p;
    Re *r = parse_alt();
    if (*pat) parse_error = 1;
    return r;
}

static int class_has(const Re *r, int c) { return (r->set[c >> 3] >> (c & 7)) & 1; }

/* ---------------- backtracking with continuations ---------------- */
static long bt_steps;
static const char *subject;
static int subject_len;

typedef int (*Cont)(int pos, void *env);

static int bt(const Re *r, int pos, Cont k, void *env);

typedef struct {
    const Re *next;
    Cont k;
    void *env;
} CatEnv;

static int cat_cont(int pos, void *e) {
    CatEnv *c = e;
    return bt(c->next, pos, c->k, c->env);
}

typedef struct {
    const Re *loop;
    Cont k;
    void *env;
    int start;
} StarEnv;

static int star_cont(int pos, void *e) {
    StarEnv *s = e;
    if (pos == s->start) return 0;               /* empty iteration: stop to avoid looping */
    return bt(s->loop, pos, s->k, s->env);
}

static int bt(const Re *r, int pos, Cont k, void *env) {
    bt_steps++;
    switch (r->kind) {
    case R_EMPTY: return k(pos, env);
    case R_CHAR: return pos < subject_len && (unsigned char)subject[pos] == r->ch && k(pos + 1, env);
    case R_ANY: return pos < subject_len && k(pos + 1, env);
    case R_CLASS: return pos < subject_len && class_has(r, (unsigned char)subject[pos]) && k(pos + 1, env);
    case R_CAT: {
        CatEnv c = {r->b, k, env};
        return bt(r->a, pos, cat_cont, &c);
    }
    case R_ALT: return bt(r->a, pos, k, env) || bt(r->b, pos, k, env);
    case R_OPT: return bt(r->a, pos, k, env) || k(pos, env);
    case R_STAR: {                                 /* greedy: one more iteration first, then stop */
        StarEnv s = {r, k, env, pos};
        return bt(r->a, pos, star_cont, &s) || k(pos, env);
    }
    case R_PLUS: {
        StarEnv s = {r->b, k, env, -1};           /* after one copy of a, continue with a* */
        return bt(r->a, pos, star_cont, &s);
    }
    }
    return 0;
}

static int at_end(int pos, void *env) {
    (void)env;
    return pos == subject_len;
}

static int match_backtrack(const Re *r, const char *s) {
    subject = s;
    subject_len = (int)strlen(s);
    return bt(r, 0, at_end, NULL);
}

/* ---------------- Thompson NFA ---------------- */
enum { ST_CHAR, ST_ANY, ST_CLASS, ST_SPLIT, ST_MATCH };

typedef struct {
    int type;
    int ch;
    const Re *cls;
    int out, out1;
} State;

static State st[1024];
static int nst;

typedef struct {
    int start;
    int *dangling[64];   /* out pointers to patch */
    int ndangling;
} Frag;

static int new_state(int type, int ch, const Re *cls) {
    st[nst].type = type;
    st[nst].ch = ch;
    st[nst].cls = cls;
    st[nst].out = st[nst].out1 = -1;
    return nst++;
}

static void patch(Frag *f, int target) {
    for (int i = 0; i < f->ndangling; i++) *f->dangling[i] = target;
}

static void append(Frag *f, const Frag *g) {
    for (int i = 0; i < g->ndangling && f->ndangling < 64; i++) f->dangling[f->ndangling++] = g->dangling[i];
}

static Frag build(const Re *r) {
    Frag f = {0, {0}, 0};
    int s;
    switch (r->kind) {
    case R_EMPTY:
        s = new_state(ST_SPLIT, 0, NULL);       /* epsilon via a split whose second arm is unused */
        st[s].out1 = -2;
        f.start = s;
        f.dangling[f.ndangling++] = &st[s].out;
        return f;
    case R_CHAR: case R_ANY: case R_CLASS:
        s = new_state(r->kind == R_CHAR ? ST_CHAR : r->kind == R_ANY ? ST_ANY : ST_CLASS, r->ch, r);
        f.start = s;
        f.dangling[f.ndangling++] = &st[s].out;
        return f;
    case R_CAT: {
        Frag a = build(r->a), b = build(r->b);
        patch(&a, b.start);
        b.start = a.start;                        /* a's exits now lead into b; b's exits stay open */
        return b;
    }
    case R_ALT: {
        Frag a = build(r->a), b = build(r->b);
        s = new_state(ST_SPLIT, 0, NULL);
        st[s].out = a.start;
        st[s].out1 = b.start;
        f.start = s;
        append(&f, &a);
        append(&f, &b);
        return f;
    }
    case R_STAR: case R_PLUS: case R_OPT: {
        Frag a = build(r->a);
        s = new_state(ST_SPLIT, 0, NULL);
        st[s].out = a.start;
        if (r->kind != R_OPT) patch(&a, s);       /* loop back */
        f.start = r->kind == R_PLUS ? a.start : s;
        f.dangling[f.ndangling++] = &st[s].out1;
        if (r->kind == R_OPT) append(&f, &a);
        return f;
    }
    }
    return f;
}

static int nfa_start;
static long nfa_steps;

static void add_state(int *list, int *n, unsigned char *on, int s) {
    if (s < 0 || on[s]) return;
    on[s] = 1;
    nfa_steps++;
    if (st[s].type == ST_SPLIT) {
        add_state(list, n, on, st[s].out);
        add_state(list, n, on, st[s].out1);
        return;
    }
    list[(*n)++] = s;
}

static void compile_nfa(const Re *r) {
    nst = 0;
    Frag f = build(r);
    int m = new_state(ST_MATCH, 0, NULL);
    patch(&f, m);
    nfa_start = f.start;
}

static int match_nfa(const char *s) {
    int cur[1024], nxt[1024], nc = 0, nn;
    unsigned char on[1024];
    memset(on, 0, (size_t)nst);
    add_state(cur, &nc, on, nfa_start);
    for (; *s; s++) {
        nn = 0;
        memset(on, 0, (size_t)nst);
        int c = (unsigned char)*s;
        for (int i = 0; i < nc; i++) {
            const State *x = &st[cur[i]];
            int ok = (x->type == ST_CHAR && x->ch == c) || x->type == ST_ANY ||
                     (x->type == ST_CLASS && class_has(x->cls, c));
            if (ok) add_state(nxt, &nn, on, x->out);
        }
        memcpy(cur, nxt, nn * sizeof(int));
        nc = nn;
    }
    for (int i = 0; i < nc; i++)
        if (st[cur[i]].type == ST_MATCH) return 1;
    return 0;
}

int main(void) {
    printf("Regular expressions [%s]\n", NEPTUN);
    struct {
        const char *re;
        const char *s;
    } tests[] = {
        {"abc", "abc"}, {"abc", "abd"}, {"a.c", "axc"}, {"a*b", "aaab"}, {"a*b", "b"}, {"a+b", "b"},
        {"(ab)+", "ababab"}, {"(ab)+", "aba"}, {"colou?r", "color"}, {"colou?r", "colour"},
        {"(cat|dog)s?", "dogs"}, {"(cat|dog)s?", "cow"}, {"[A-Z][a-z]*", "Neptun"}, {"[A-Z][a-z]*", "neptun"},
        {"[A-Z0-9]+", "WYEM7U"}, {"[^0-9]+", "abc"}, {"[^0-9]+", "ab5"}, {"(a|b)*abb", "babaabb"},
        {"(a|b)*abb", "babab"}, {"(a*)*b", "aaab"}, {"x(y|)z", "xz"}, {"((a|b)(c|d))+", "acbdad"},
    };
    int n = sizeof(tests) / sizeof(tests[0]), agree = 0;
    for (int i = 0; i < n; i++) {
        Re *r = compile_ast(tests[i].re);
        int b = match_backtrack(r, tests[i].s);
        compile_nfa(r);
        int f = match_nfa(tests[i].s);
        agree += b == f;
        printf("  %-16s %-10s backtrack %-5s nfa %-5s%s\n", tests[i].re, tests[i].s, b ? "match" : "no",
               f ? "match" : "no", b == f ? "" : "  DISAGREE");
    }
    printf("%d of %d tests agree\n", agree, n);
    compile_ast("(ab");
    printf("syntax check: \"(ab\" %s, ", parse_error ? "rejected" : "accepted");
    compile_ast("*a");
    printf("\"*a\" %s\n", parse_error ? "rejected" : "accepted");
    printf("pathological (a?)^n a^n against a^n:\n  n   backtrack steps   nfa steps\n");
    for (int k = 4; k <= 20; k += 4) {
        char re[128] = "", s[32] = "";
        for (int i = 0; i < k; i++) strcat(re, "a?");
        for (int i = 0; i < k; i++) strcat(re, "a");
        for (int i = 0; i < k; i++) strcat(s, "a");
        Re *r = compile_ast(re);
        bt_steps = 0;
        int b = match_backtrack(r, s);
        compile_nfa(r);
        nfa_steps = 0;
        int f = match_nfa(s);
        printf("  %2d  %15ld  %10ld   (%s/%s)\n", k, bt_steps, nfa_steps, b ? "match" : "no", f ? "match" : "no");
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
