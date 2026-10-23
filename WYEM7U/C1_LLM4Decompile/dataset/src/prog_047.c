/* prog_047 - Recursive-descent parser building an expression AST (WYEM7U)
 * Grammar:
 *   expr    := term (('+' | '-') term)*
 *   term    := unary (('*' | '/' | '%') unary)*
 *   unary   := '-' unary | power
 *   power   := primary ('^' unary)?          right associative
 *   primary := number | ident | ident '(' expr ')' | '(' expr ')'
 * The AST is evaluated with variable bindings, printed fully parenthesised,
 * constant-folded, differentiated symbolically with respect to x and
 * measured (node count, depth). Syntax errors report their column. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

typedef enum { N_NUM, N_VAR, N_ADD, N_SUB, N_MUL, N_DIV, N_MOD, N_POW, N_NEG, N_CALL } Kind;

typedef struct Node {
    Kind kind;
    double value;
    char name[8];
    struct Node *left;
    struct Node *right;
} Node;

#define POOL 4096
static Node pool[POOL];
static int pool_used = 0;

static Node *new_node(Kind k, Node *l, Node *r) {
    if (pool_used >= POOL) return NULL;
    Node *n = &pool[pool_used++];
    memset(n, 0, sizeof(*n));
    n->kind = k;
    n->left = l;
    n->right = r;
    return n;
}

static Node *num_node(double v) {
    Node *n = new_node(N_NUM, NULL, NULL);
    n->value = v;
    return n;
}

static Node *var_node(const char *name) {
    Node *n = new_node(N_VAR, NULL, NULL);
    snprintf(n->name, sizeof(n->name), "%s", name);
    return n;
}

typedef struct {
    const char *src;
    int pos;
    int error;
    int error_col;
    char message[48];
} Parser;

static void skip_spaces(Parser *p) {
    while (p->src[p->pos] == ' ') p->pos++;
}

static void fail(Parser *p, const char *msg) {
    if (p->error) return;
    p->error = 1;
    p->error_col = p->pos;
    snprintf(p->message, sizeof(p->message), "%s", msg);
}

static int accept(Parser *p, char c) {
    skip_spaces(p);
    if (p->src[p->pos] == c) {
        p->pos++;
        return 1;
    }
    return 0;
}

static Node *parse_expr(Parser *p);
static Node *parse_unary(Parser *p);

static Node *parse_primary(Parser *p) {
    skip_spaces(p);
    char c = p->src[p->pos];
    if (isdigit((unsigned char)c) || c == '.') {
        double v = 0.0;
        double scale = 0.0;
        while (isdigit((unsigned char)p->src[p->pos]) || p->src[p->pos] == '.') {
            char d = p->src[p->pos++];
            if (d == '.') {
                scale = 1.0;
                continue;
            }
            if (scale > 0.0) {
                scale /= 10.0;
                v += (d - '0') * scale;
            } else {
                v = v * 10.0 + (d - '0');
            }
        }
        return num_node(v);
    }
    if (isalpha((unsigned char)c)) {
        char name[8];
        int k = 0;
        while (isalnum((unsigned char)p->src[p->pos])) {
            if (k < 7) name[k++] = p->src[p->pos];
            p->pos++;
        }
        name[k] = '\0';
        if (accept(p, '(')) {
            Node *arg = parse_expr(p);
            if (!accept(p, ')')) fail(p, "expected ')' after argument");
            Node *call = new_node(N_CALL, arg, NULL);
            snprintf(call->name, sizeof(call->name), "%s", name);
            return call;
        }
        return var_node(name);
    }
    if (accept(p, '(')) {
        Node *inner = parse_expr(p);
        if (!accept(p, ')')) fail(p, "expected ')'");
        return inner;
    }
    fail(p, "unexpected character");
    return num_node(0.0);
}

static Node *parse_power(Parser *p) {
    Node *base = parse_primary(p);
    if (accept(p, '^')) return new_node(N_POW, base, parse_unary(p));
    return base;
}

static Node *parse_unary(Parser *p) {
    if (accept(p, '-')) return new_node(N_NEG, parse_unary(p), NULL);
    return parse_power(p);
}

static Node *parse_term(Parser *p) {
    Node *left = parse_unary(p);
    for (;;) {
        if (accept(p, '*')) left = new_node(N_MUL, left, parse_unary(p));
        else if (accept(p, '/')) left = new_node(N_DIV, left, parse_unary(p));
        else if (accept(p, '%')) left = new_node(N_MOD, left, parse_unary(p));
        else return left;
    }
}

static Node *parse_expr(Parser *p) {
    Node *left = parse_term(p);
    for (;;) {
        if (accept(p, '+')) left = new_node(N_ADD, left, parse_term(p));
        else if (accept(p, '-')) left = new_node(N_SUB, left, parse_term(p));
        else return left;
    }
}

static Node *parse(const char *src, Parser *p) {
    memset(p, 0, sizeof(*p));
    p->src = src;
    Node *root = parse_expr(p);
    skip_spaces(p);
    if (!p->error && p->src[p->pos] != '\0') fail(p, "trailing input");
    return root;
}

typedef struct {
    const char *name;
    double value;
} Binding;

static double lookup(const char *name, const Binding *env, int n) {
    for (int i = 0; i < n; i++)
        if (strcmp(env[i].name, name) == 0) return env[i].value;
    return 0.0;
}

static double call_fn(const char *name, double x) {
    if (strcmp(name, "sin") == 0) return sin(x);
    if (strcmp(name, "cos") == 0) return cos(x);
    if (strcmp(name, "exp") == 0) return exp(x);
    if (strcmp(name, "ln") == 0) return log(x);
    if (strcmp(name, "sqrt") == 0) return sqrt(x);
    return 0.0;
}

static double eval(const Node *n, const Binding *env, int ne) {
    switch (n->kind) {
    case N_NUM: return n->value;
    case N_VAR: return lookup(n->name, env, ne);
    case N_ADD: return eval(n->left, env, ne) + eval(n->right, env, ne);
    case N_SUB: return eval(n->left, env, ne) - eval(n->right, env, ne);
    case N_MUL: return eval(n->left, env, ne) * eval(n->right, env, ne);
    case N_DIV: return eval(n->left, env, ne) / eval(n->right, env, ne);
    case N_MOD: return fmod(eval(n->left, env, ne), eval(n->right, env, ne));
    case N_POW: return pow(eval(n->left, env, ne), eval(n->right, env, ne));
    case N_NEG: return -eval(n->left, env, ne);
    case N_CALL: return call_fn(n->name, eval(n->left, env, ne));
    }
    return 0.0;
}

static const char OPCHAR[] = {'?', '?', '+', '-', '*', '/', '%', '^'};

static void print_tree(const Node *n) {
    switch (n->kind) {
    case N_NUM: printf("%g", n->value); break;
    case N_VAR: printf("%s", n->name); break;
    case N_NEG:
        printf("(-");
        print_tree(n->left);
        printf(")");
        break;
    case N_CALL:
        printf("%s(", n->name);
        print_tree(n->left);
        printf(")");
        break;
    default:
        printf("(");
        print_tree(n->left);
        printf(" %c ", OPCHAR[n->kind]);
        print_tree(n->right);
        printf(")");
    }
}

static int count_nodes(const Node *n) {
    if (!n) return 0;
    return 1 + count_nodes(n->left) + count_nodes(n->right);
}

static int depth(const Node *n) {
    if (!n) return 0;
    int a = depth(n->left);
    int b = depth(n->right);
    return 1 + (a > b ? a : b);
}

static int is_num(const Node *n, double v) { return n->kind == N_NUM && n->value == v; }

/* constant folding plus the identities x+0, x*1, x*0, x^1, x^0 */
static Node *simplify(Node *n) {
    if (!n) return n;
    n->left = simplify(n->left);
    n->right = simplify(n->right);
    Node *l = n->left;
    Node *r = n->right;
    if (n->kind == N_NEG && l->kind == N_NUM) return num_node(-l->value);
    if (n->kind == N_CALL && l->kind == N_NUM) return num_node(call_fn(n->name, l->value));
    if (n->kind >= N_ADD && n->kind <= N_POW && l->kind == N_NUM && r->kind == N_NUM)
        return num_node(eval(n, NULL, 0));
    switch (n->kind) {
    case N_ADD:
        if (is_num(l, 0)) return r;
        if (is_num(r, 0)) return l;
        break;
    case N_SUB:
        if (is_num(r, 0)) return l;
        break;
    case N_MUL:
        if (is_num(l, 0) || is_num(r, 0)) return num_node(0);
        if (is_num(l, 1)) return r;
        if (is_num(r, 1)) return l;
        break;
    case N_DIV:
        if (is_num(r, 1)) return l;
        break;
    case N_POW:
        if (is_num(r, 1)) return l;
        if (is_num(r, 0)) return num_node(1);
        break;
    default: break;
    }
    return n;
}

/* symbolic derivative d/dx; power rule only for constant exponents */
static Node *derive(const Node *n) {
    Node *cn = (Node *)n;
    switch (n->kind) {
    case N_NUM: return num_node(0);
    case N_VAR: return num_node(strcmp(n->name, "x") == 0 ? 1 : 0);
    case N_ADD: return new_node(N_ADD, derive(n->left), derive(n->right));
    case N_SUB: return new_node(N_SUB, derive(n->left), derive(n->right));
    case N_NEG: return new_node(N_NEG, derive(n->left), NULL);
    case N_MUL:
        return new_node(N_ADD, new_node(N_MUL, derive(n->left), cn->right),
                        new_node(N_MUL, cn->left, derive(n->right)));
    case N_DIV: {
        Node *num = new_node(N_SUB, new_node(N_MUL, derive(n->left), cn->right),
                             new_node(N_MUL, cn->left, derive(n->right)));
        return new_node(N_DIV, num, new_node(N_POW, cn->right, num_node(2)));
    }
    case N_POW: {
        Node *k = cn->right;
        Node *lowered = new_node(N_POW, cn->left, new_node(N_SUB, k, num_node(1)));
        return new_node(N_MUL, new_node(N_MUL, k, lowered), derive(n->left));
    }
    case N_CALL: {
        Node *inner = derive(n->left);
        Node *outer;
        if (strcmp(n->name, "sin") == 0) {
            outer = new_node(N_CALL, cn->left, NULL);
            snprintf(outer->name, sizeof(outer->name), "cos");
        } else if (strcmp(n->name, "cos") == 0) {
            Node *s = new_node(N_CALL, cn->left, NULL);
            snprintf(s->name, sizeof(s->name), "sin");
            outer = new_node(N_NEG, s, NULL);
        } else if (strcmp(n->name, "exp") == 0) {
            outer = cn;
        } else if (strcmp(n->name, "ln") == 0) {
            outer = new_node(N_DIV, num_node(1), cn->left);
        } else {
            outer = num_node(0);
        }
        return new_node(N_MUL, outer, inner);
    }
    default: return num_node(0);
    }
}

static double numeric_derivative(const Node *n, double x) {
    double h = 1e-6;
    Binding up[1] = {{"x", x + h}};
    Binding dn[1] = {{"x", x - h}};
    return (eval(n, up, 1) - eval(n, dn, 1)) / (2 * h);
}

static void analyse(const char *src) {
    Parser p;
    Node *root = parse(src, &p);
    printf("input: %s\n", src);
    if (p.error) {
        printf("  syntax error at column %d: %s\n", p.error_col, p.message);
        printf("    %s\n    %*s^\n", src, p.error_col, "");
        return;
    }
    Binding env[3] = {{"x", 2.0}, {"y", 3.0}, {"pi", 3.14159265358979}};
    printf("  tree : ");
    print_tree(root);
    printf("\n  nodes=%d depth=%d value(x=2,y=3)=%.6f\n", count_nodes(root), depth(root), eval(root, env, 3));
    Node *simple = simplify(root);
    printf("  simplified: ");
    print_tree(simple);
    printf("\n");
    Node *d = simplify(derive(simple));
    printf("  d/dx: ");
    print_tree(d);
    double sym = eval(d, env, 3);
    double numeric = numeric_derivative(simple, 2.0);
    printf("\n  d/dx at x=2: symbolic %.6f numeric %.6f %s\n", sym, numeric,
           fabs(sym - numeric) < 1e-4 * (1 + fabs(sym)) ? "agree" : "DISAGREE");
}

int main(void) {
    printf("Recursive-descent expression parser [%s]\n", NEPTUN);
    const char *inputs[] = {
        "1 + 2 * 3",
        "(1 + 2) * 3",
        "2 ^ 3 ^ 2",
        "-x ^ 2 + 3 * x - 7",
        "x * x * x / (1 + x)",
        "sin(x) * cos(x) + exp(0 * y)",
        "ln(x ^ 2 + 1) * 4 + 0",
        "17 % 5 + y * 1 - 0",
        "3 * (x + 4",
        "2 + * 5",
        "x y",
    };
    int n = sizeof(inputs) / sizeof(inputs[0]);
    for (int i = 0; i < n; i++) analyse(inputs[i]);
    printf("AST nodes allocated: %d of %d\n", pool_used, POOL);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
