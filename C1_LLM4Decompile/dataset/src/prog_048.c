/* prog_048 - JSON tokenizer, validator and pretty printer (WYEM7U)
 * A hand-written lexer turns JSON text into tokens (with line/column),
 * a recursive validator checks the grammar and nesting, a statistics pass
 * counts value types and maximum depth, a pretty printer re-indents the
 * document, and a minifier removes insignificant whitespace. Strings are
 * checked for valid escapes including \uXXXX. Several malformed inputs
 * exercise the error reporting. */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

typedef enum {
    T_LBRACE, T_RBRACE, T_LBRACKET, T_RBRACKET, T_COLON, T_COMMA,
    T_STRING, T_NUMBER, T_TRUE, T_FALSE, T_NULL, T_EOF, T_ERROR
} TokType;

static const char *TOK_NAME[] = {"{", "}", "[", "]", ":", ",", "string", "number", "true", "false", "null",
                                 "eof", "error"};

typedef struct {
    TokType type;
    int start;
    int len;
    int line;
    int col;
} Token;

#define MAX_TOKENS 512

typedef struct {
    const char *src;
    int pos;
    int line;
    int col;
    Token toks[MAX_TOKENS];
    int n;
    char error[64];
} Lexer;

static void advance(Lexer *lx) {
    if (lx->src[lx->pos] == '\n') {
        lx->line++;
        lx->col = 1;
    } else {
        lx->col++;
    }
    lx->pos++;
}

static int lex_string(Lexer *lx) {
    advance(lx); /* opening quote */
    while (lx->src[lx->pos] && lx->src[lx->pos] != '"') {
        char c = lx->src[lx->pos];
        if ((unsigned char)c < 0x20) {
            snprintf(lx->error, sizeof(lx->error), "control character in string");
            return 0;
        }
        if (c == '\\') {
            advance(lx);
            char e = lx->src[lx->pos];
            if (e == 'u') {
                for (int i = 0; i < 4; i++) {
                    advance(lx);
                    if (!isxdigit((unsigned char)lx->src[lx->pos])) {
                        snprintf(lx->error, sizeof(lx->error), "bad \\u escape");
                        return 0;
                    }
                }
            } else if (!strchr("\"\\/bfnrt", e) || e == '\0') {
                snprintf(lx->error, sizeof(lx->error), "invalid escape \\%c", e ? e : '0');
                return 0;
            }
        }
        advance(lx);
    }
    if (lx->src[lx->pos] != '"') {
        snprintf(lx->error, sizeof(lx->error), "unterminated string");
        return 0;
    }
    advance(lx);
    return 1;
}

/* number := -? (0 | [1-9][0-9]*) (. [0-9]+)? ([eE] [+-]? [0-9]+)? */
static int lex_number(Lexer *lx) {
    const char *s = lx->src;
    if (s[lx->pos] == '-') advance(lx);
    if (s[lx->pos] == '0') {
        advance(lx);
        if (isdigit((unsigned char)s[lx->pos])) {
            snprintf(lx->error, sizeof(lx->error), "leading zero in number");
            return 0;
        }
    } else if (isdigit((unsigned char)s[lx->pos])) {
        while (isdigit((unsigned char)s[lx->pos])) advance(lx);
    } else {
        snprintf(lx->error, sizeof(lx->error), "digit expected");
        return 0;
    }
    if (s[lx->pos] == '.') {
        advance(lx);
        if (!isdigit((unsigned char)s[lx->pos])) {
            snprintf(lx->error, sizeof(lx->error), "digit expected after '.'");
            return 0;
        }
        while (isdigit((unsigned char)s[lx->pos])) advance(lx);
    }
    if (s[lx->pos] == 'e' || s[lx->pos] == 'E') {
        advance(lx);
        if (s[lx->pos] == '+' || s[lx->pos] == '-') advance(lx);
        if (!isdigit((unsigned char)s[lx->pos])) {
            snprintf(lx->error, sizeof(lx->error), "exponent digits expected");
            return 0;
        }
        while (isdigit((unsigned char)s[lx->pos])) advance(lx);
    }
    return 1;
}

static int match_word(Lexer *lx, const char *word) {
    int n = (int)strlen(word);
    if (strncmp(lx->src + lx->pos, word, n) != 0) return 0;
    for (int i = 0; i < n; i++) advance(lx);
    return 1;
}

static int tokenize(Lexer *lx, const char *src) {
    memset(lx, 0, sizeof(*lx));
    lx->src = src;
    lx->line = 1;
    lx->col = 1;
    for (;;) {
        while (lx->src[lx->pos] && strchr(" \t\r\n", lx->src[lx->pos])) advance(lx);
        if (lx->n >= MAX_TOKENS - 1) {
            snprintf(lx->error, sizeof(lx->error), "too many tokens");
            return 0;
        }
        Token *t = &lx->toks[lx->n];
        t->start = lx->pos;
        t->line = lx->line;
        t->col = lx->col;
        char c = lx->src[lx->pos];
        int ok = 1;
        if (c == '\0') {
            t->type = T_EOF;
            t->len = 0;
            lx->n++;
            return 1;
        }
        switch (c) {
        case '{': t->type = T_LBRACE; advance(lx); break;
        case '}': t->type = T_RBRACE; advance(lx); break;
        case '[': t->type = T_LBRACKET; advance(lx); break;
        case ']': t->type = T_RBRACKET; advance(lx); break;
        case ':': t->type = T_COLON; advance(lx); break;
        case ',': t->type = T_COMMA; advance(lx); break;
        case '"': t->type = T_STRING; ok = lex_string(lx); break;
        default:
            if (c == '-' || isdigit((unsigned char)c)) {
                t->type = T_NUMBER;
                ok = lex_number(lx);
            } else if (match_word(lx, "true")) {
                t->type = T_TRUE;
            } else if (match_word(lx, "false")) {
                t->type = T_FALSE;
            } else if (match_word(lx, "null")) {
                t->type = T_NULL;
            } else {
                snprintf(lx->error, sizeof(lx->error), "unexpected character '%c'", c);
                ok = 0;
            }
        }
        if (!ok) {
            t->type = T_ERROR;
            return 0;
        }
        t->len = lx->pos - t->start;
        lx->n++;
    }
}

typedef struct {
    const Lexer *lx;
    int i;
    int ok;
    int depth;
    int max_depth;
    int counts[T_ERROR + 1];
    int objects;
    int arrays;
    int members;
    char error[80];
} Checker;

static const Token *peek(Checker *c) { return &c->lx->toks[c->i]; }

static void check_fail(Checker *c, const char *what) {
    if (!c->ok) return;
    const Token *t = peek(c);
    c->ok = 0;
    snprintf(c->error, sizeof(c->error), "%s at line %d col %d (found %s)", what, t->line, t->col,
             TOK_NAME[t->type]);
}

static void check_value(Checker *c);

static void check_object(Checker *c) {
    c->i++;
    c->objects++;
    if (peek(c)->type == T_RBRACE) {
        c->i++;
        return;
    }
    for (;;) {
        if (peek(c)->type != T_STRING) {
            check_fail(c, "member name expected");
            return;
        }
        c->counts[T_STRING]++;
        c->i++;
        if (peek(c)->type != T_COLON) {
            check_fail(c, "':' expected");
            return;
        }
        c->i++;
        c->members++;
        check_value(c);
        if (!c->ok) return;
        if (peek(c)->type == T_COMMA) {
            c->i++;
            continue;
        }
        if (peek(c)->type == T_RBRACE) {
            c->i++;
            return;
        }
        check_fail(c, "',' or '}' expected");
        return;
    }
}

static void check_array(Checker *c) {
    c->i++;
    c->arrays++;
    if (peek(c)->type == T_RBRACKET) {
        c->i++;
        return;
    }
    for (;;) {
        check_value(c);
        if (!c->ok) return;
        if (peek(c)->type == T_COMMA) {
            c->i++;
            continue;
        }
        if (peek(c)->type == T_RBRACKET) {
            c->i++;
            return;
        }
        check_fail(c, "',' or ']' expected");
        return;
    }
}

static void check_value(Checker *c) {
    const Token *t = peek(c);
    c->depth++;
    if (c->depth > c->max_depth) c->max_depth = c->depth;
    switch (t->type) {
    case T_LBRACE: check_object(c); break;
    case T_LBRACKET: check_array(c); break;
    case T_STRING: case T_NUMBER: case T_TRUE: case T_FALSE: case T_NULL:
        c->counts[t->type]++;
        c->i++;
        break;
    default: check_fail(c, "value expected");
    }
    c->depth--;
}

static void print_indent(int level) {
    for (int i = 0; i < level; i++) printf("  ");
}

static void print_token(const Lexer *lx, const Token *t) {
    printf("%.*s", t->len, lx->src + t->start);
}

/* re-emits a validated token stream with two-space indentation */
static void pretty(const Lexer *lx) {
    int level = 0;
    for (int i = 0; i < lx->n && lx->toks[i].type != T_EOF; i++) {
        const Token *t = &lx->toks[i];
        TokType next = lx->toks[i + 1].type;
        switch (t->type) {
        case T_LBRACE: case T_LBRACKET:
            print_token(lx, t);
            if (next == T_RBRACE || next == T_RBRACKET) break;
            printf("\n");
            print_indent(++level);
            break;
        case T_RBRACE: case T_RBRACKET:
            print_token(lx, t);
            break;
        case T_COMMA:
            printf(",\n");
            print_indent(level);
            break;
        case T_COLON:
            printf(": ");
            break;
        default:
            print_token(lx, t);
        }
        if ((next == T_RBRACE || next == T_RBRACKET) && t->type != T_LBRACE && t->type != T_LBRACKET) {
            printf("\n");
            print_indent(--level);
        }
    }
    printf("\n");
}

static int minify(const Lexer *lx, char *out, int cap) {
    int k = 0;
    for (int i = 0; i < lx->n && lx->toks[i].type != T_EOF; i++) {
        const Token *t = &lx->toks[i];
        if (k + t->len >= cap) break;
        memcpy(out + k, lx->src + t->start, t->len);
        k += t->len;
    }
    out[k] = '\0';
    return k;
}

static void process(const char *title, const char *json, int show_pretty) {
    static Lexer lx;
    printf("== %s ==\n", title);
    if (!tokenize(&lx, json)) {
        const Token *t = &lx.toks[lx.n];
        printf("  lexical error at line %d col %d: %s\n", t->line, t->col, lx.error);
        return;
    }
    Checker c;
    memset(&c, 0, sizeof(c));
    c.lx = &lx;
    c.ok = 1;
    check_value(&c);
    if (c.ok && peek(&c)->type != T_EOF) check_fail(&c, "single top-level value expected");
    if (!c.ok) {
        printf("  syntax error: %s\n", c.error);
        return;
    }
    printf("  valid: %d tokens, objects=%d arrays=%d members=%d max depth=%d\n", lx.n - 1, c.objects, c.arrays,
           c.members, c.max_depth);
    printf("  values: strings=%d numbers=%d true=%d false=%d null=%d\n", c.counts[T_STRING], c.counts[T_NUMBER],
           c.counts[T_TRUE], c.counts[T_FALSE], c.counts[T_NULL]);
    char mini[1024];
    int m = minify(&lx, mini, sizeof(mini));
    printf("  minified (%d of %d bytes): %s\n", m, (int)strlen(json), mini);
    if (show_pretty) pretty(&lx);
}

int main(void) {
    printf("JSON tokenizer and validator [%s]\n", NEPTUN);
    process("course record",
            "{\"course\": \"Cyber Security Lab II\", \"neptun\": \"WYEM7U\",\n"
            " \"challenges\": [1, 2, 3, 4, 5, 6, 7, 8], \"pass_mark\": 120,\n"
            " \"weights\": {\"mandatory\": [25, 25], \"optional\": 150},\n"
            " \"online\": false, \"room\": null, \"ratio\": 0.6, \"big\": -1.5e+3}",
            1);
    process("nested arrays", "[[], [[]], [[[1]]], {}, {\"a\": {\"b\": {\"c\": [true]}}}]", 1);
    process("escapes", "[\"tab\\there\", \"quote \\\" inside\", \"\\u00e9t\\u00E9\", \"slash \\/\"]", 0);
    process("scalar", "  42  ", 0);
    process("trailing comma", "{\"a\": 1, \"b\": 2,}", 0);
    process("missing colon", "{\"a\" 1}", 0);
    process("bad escape", "[\"oops \\x41\"]", 0);
    process("leading zero", "[01]", 0);
    process("unterminated", "{\"open\": \"never closed}", 0);
    process("two roots", "{} []", 0);
    process("bare word", "[True]", 0);
    process("bad exponent", "[1e]", 0);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
