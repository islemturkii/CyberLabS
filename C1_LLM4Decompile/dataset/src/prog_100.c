/* prog_100 - Spreadsheet with formulas and dependency tracking (WYEM7U)
 * A 6 x 12 grid of cells holds numbers or formulas such as
 * "=SUM(B2:B7)*1.27" or "=(C3-C2)/C2". Formulas are evaluated by a small
 * recursive evaluator that supports + - * / ^, unary minus, parentheses,
 * cell references, ranges and the functions SUM, AVG, MIN, MAX, COUNT and
 * IF. Each cell records the cells it reads; evaluation follows a
 * topological order of the dependency graph, cycles are reported as
 * #CYCLE, division by zero as #DIV0 and bad references as #REF. Updating
 * an input recomputes only the cells that depend on it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

static const char NEPTUN[] = "WYEM7U";

#define COLS 6
#define ROWS 12
#define NCELLS (COLS * ROWS)

typedef enum { OK, ERR_DIV0, ERR_REF, ERR_CYCLE, ERR_SYNTAX } Err;

static const char *ERR_TEXT[] = {"", "#DIV0", "#REF", "#CYCLE", "#SYNTAX"};

typedef struct {
    char src[64];          /* text as typed */
    int is_formula;
    double value;
    Err err;
    unsigned char reads[NCELLS];
    int evaluated_in_pass;
} Cell;

static Cell sheet[NCELLS];
static long evaluations;

static int cell_index(int col, int row) { return row * COLS + col; }

static void cell_name(int idx, char *out) { snprintf(out, 8, "%c%d", 'A' + idx % COLS, idx / COLS + 1); }

/* parses "B12" at *p; returns index or -1 */
static int parse_ref(const char **p) {
    const char *s = *p;
    if (!isupper((unsigned char)s[0]) || !isdigit((unsigned char)s[1])) return -1;
    int col = s[0] - 'A';
    int row = 0;
    s++;
    while (isdigit((unsigned char)*s)) row = row * 10 + (*s++ - '0');
    if (col >= COLS || row < 1 || row > ROWS) {
        *p = s;
        return -2;                              /* well-formed but outside the sheet */
    }
    *p = s;
    return cell_index(col, row - 1);
}

typedef struct {
    const char *p;
    int self;
    Err err;
} Ctx;

static double eval_cell(int idx);
static double expr(Ctx *c);

static void skip(Ctx *c) {
    while (*c->p == ' ') c->p++;
}

static double read_cell(Ctx *c, int idx) {
    sheet[c->self].reads[idx] = 1;
    double v = eval_cell(idx);
    if (sheet[idx].err != OK && c->err == OK) c->err = sheet[idx].err;
    return v;
}

/* aggregates over a rectangular range */
static double range_fn(Ctx *c, const char *fn, int a, int b) {
    int c1 = a % COLS, r1 = a / COLS, c2 = b % COLS, r2 = b / COLS;
    if (c1 > c2) { int t = c1; c1 = c2; c2 = t; }
    if (r1 > r2) { int t = r1; r1 = r2; r2 = t; }
    double sum = 0, mn = INFINITY, mx = -INFINITY;
    int count = 0;
    for (int r = r1; r <= r2; r++)
        for (int col = c1; col <= c2; col++) {
            int idx = cell_index(col, r);
            double v = read_cell(c, idx);
            if (sheet[idx].src[0] == '\0') continue;   /* empty cells are skipped */
            sum += v;
            if (v < mn) mn = v;
            if (v > mx) mx = v;
            count++;
        }
    if (!strcmp(fn, "SUM")) return sum;
    if (!strcmp(fn, "COUNT")) return count;
    if (count == 0) {
        if (c->err == OK) c->err = ERR_DIV0;
        return 0;
    }
    if (!strcmp(fn, "AVG")) return sum / count;
    if (!strcmp(fn, "MIN")) return mn;
    return mx;
}

static double primary(Ctx *c) {
    skip(c);
    if (*c->p == '(') {
        c->p++;
        double v = expr(c);
        skip(c);
        if (*c->p == ')') c->p++;
        else c->err = ERR_SYNTAX;
        return v;
    }
    if (isdigit((unsigned char)*c->p) || *c->p == '.') {
        char *end;
        double v = strtod(c->p, &end);
        c->p = end;
        return v;
    }
    if (isupper((unsigned char)*c->p) && isupper((unsigned char)c->p[1])) {   /* function name */
        char fn[8];
        int k = 0;
        while (isupper((unsigned char)*c->p) && k < 7) fn[k++] = *c->p++;
        fn[k] = '\0';
        skip(c);
        if (*c->p != '(') {
            c->err = ERR_SYNTAX;
            return 0;
        }
        c->p++;
        skip(c);
        if (!strcmp(fn, "IF")) {
            double cond = expr(c);
            skip(c);
            if (*c->p == ',') c->p++;
            double a = expr(c);
            skip(c);
            if (*c->p == ',') c->p++;
            double b = expr(c);
            skip(c);
            if (*c->p == ')') c->p++;
            return cond != 0 ? a : b;
        }
        int from = parse_ref(&c->p);
        int to = from;
        if (*c->p == ':') {
            c->p++;
            to = parse_ref(&c->p);
        }
        skip(c);
        if (*c->p == ')') c->p++;
        if (from < 0 || to < 0) {
            c->err = from == -2 || to == -2 ? ERR_REF : ERR_SYNTAX;
            return 0;
        }
        return range_fn(c, fn, from, to);
    }
    int ref = parse_ref(&c->p);
    if (ref == -2) {
        c->err = ERR_REF;
        return 0;
    }
    if (ref >= 0) return read_cell(c, ref);
    c->err = ERR_SYNTAX;
    return 0;
}

static double unary(Ctx *c) {
    skip(c);
    if (*c->p == '-') {
        c->p++;
        return -unary(c);
    }
    double base = primary(c);
    skip(c);
    if (*c->p == '^') {
        c->p++;
        return pow(base, unary(c));
    }
    return base;
}

static double term(Ctx *c) {
    double v = unary(c);
    for (;;) {
        skip(c);
        char op = *c->p;
        if (op != '*' && op != '/') return v;
        c->p++;
        double r = unary(c);
        if (op == '*') v *= r;
        else if (r == 0) {
            if (c->err == OK) c->err = ERR_DIV0;
            v = 0;
        } else v /= r;
    }
}

static double expr(Ctx *c) {
    double v = term(c);
    for (;;) {
        skip(c);
        char op = *c->p;
        if (op == '<' || op == '>') {           /* comparison yields 1 or 0 */
            c->p++;
            double r = term(c);
            v = op == '<' ? v < r : v > r;
            continue;
        }
        if (op != '+' && op != '-') return v;
        c->p++;
        double r = term(c);
        v = op == '+' ? v + r : v - r;
    }
}

/* evaluation with an "in progress" mark so that cycles are detected */
static int pass_id = 1;
static unsigned char in_progress[NCELLS];

static double eval_cell(int idx) {
    Cell *cell = &sheet[idx];
    if (cell->evaluated_in_pass == pass_id) return cell->value;
    if (in_progress[idx]) {
        cell->err = ERR_CYCLE;
        return 0;
    }
    in_progress[idx] = 1;
    evaluations++;
    memset(cell->reads, 0, sizeof(cell->reads));
    cell->err = OK;
    if (!cell->is_formula) {
        cell->value = cell->src[0] ? strtod(cell->src, NULL) : 0;
    } else {
        Ctx c = {cell->src + 1, idx, OK};
        double v = expr(&c);
        skip(&c);
        if (*c.p && c.err == OK) c.err = ERR_SYNTAX;
        if (cell->err == ERR_CYCLE) c.err = ERR_CYCLE;
        cell->value = c.err == OK ? v : 0;
        cell->err = c.err;
    }
    in_progress[idx] = 0;
    cell->evaluated_in_pass = pass_id;
    return cell->value;
}

static void set_cell(const char *name, const char *text) {
    const char *p = name;
    int idx = parse_ref(&p);
    if (idx < 0) return;
    snprintf(sheet[idx].src, sizeof(sheet[idx].src), "%s", text);
    sheet[idx].is_formula = text[0] == '=';
}

static void recalc_all(void) {
    pass_id++;
    for (int i = 0; i < NCELLS; i++) eval_cell(i);
}

/* marks every cell that (transitively) reads from the changed cell, then re-evaluates only those */
static int recalc_dependents(int changed) {
    unsigned char dirty[NCELLS] = {0};
    int stack[NCELLS], top = 0, count = 0;
    dirty[changed] = 1;
    stack[top++] = changed;
    while (top) {
        int x = stack[--top];
        for (int i = 0; i < NCELLS; i++)
            if (!dirty[i] && sheet[i].reads[x]) {
                dirty[i] = 1;
                stack[top++] = i;
            }
    }
    pass_id++;
    for (int i = 0; i < NCELLS; i++)
        if (!dirty[i]) sheet[i].evaluated_in_pass = pass_id;      /* keep cached values */
    for (int i = 0; i < NCELLS; i++)
        if (dirty[i]) {
            eval_cell(i);
            count++;
        }
    return count;
}

static void print_sheet(int rows) {
    printf("      ");
    for (int c = 0; c < COLS; c++) printf("%12c", 'A' + c);
    printf("\n");
    for (int r = 0; r < rows; r++) {
        printf("  %3d ", r + 1);
        for (int c = 0; c < COLS; c++) {
            Cell *cell = &sheet[cell_index(c, r)];
            if (cell->err != OK) printf("%12s", ERR_TEXT[cell->err]);
            else if (!cell->src[0]) printf("%12s", "");
            else if (!cell->is_formula && !isdigit((unsigned char)cell->src[0]) && cell->src[0] != '-')
                printf("%12.11s", cell->src);
            else printf("%12.2f", cell->value);
        }
        printf("\n");
    }
}

int main(void) {
    printf("Spreadsheet [%s]\n", NEPTUN);
    set_cell("A1", "Item");      set_cell("B1", "Net");      set_cell("C1", "Qty");   set_cell("D1", "Total");
    set_cell("A2", "Laptop");    set_cell("B2", "899");      set_cell("C2", "3");     set_cell("D2", "=B2*C2");
    set_cell("A3", "Router");    set_cell("B3", "129.5");    set_cell("C3", "5");     set_cell("D3", "=B3*C3");
    set_cell("A4", "YubiKey");   set_cell("B4", "55");       set_cell("C4", "12");    set_cell("D4", "=B4*C4");
    set_cell("A5", "Pi kit");    set_cell("B5", "89.9");     set_cell("C5", "8");     set_cell("D5", "=B5*C5");
    set_cell("A6", "Sum");       set_cell("D6", "=SUM(D2:D5)");
    set_cell("A7", "VAT 27%");   set_cell("D7", "=D6*0.27");
    set_cell("A8", "Gross");     set_cell("D8", "=D6+D7");
    set_cell("A9", "Avg price"); set_cell("B9", "=AVG(B2:B5)"); set_cell("C9", "=COUNT(C2:C5)");
    set_cell("D9", "=MAX(D2:D5)/MIN(D2:D5)");
    set_cell("E2", "=IF(D2>1000, D2*0.05, 0)"); set_cell("E3", "=IF(D3>1000, D3*0.05, 0)");
    set_cell("E6", "=SUM(E2:E5)");
    set_cell("F2", "=2^10-24");  set_cell("F3", "=-(F2/8)+0.5");
    /* error cases */
    set_cell("A11", "errors");   set_cell("B11", "=B12/(C12-C12)"); set_cell("C11", "=G4+1");
    set_cell("D11", "=D12+1");   set_cell("D12", "=E12*2"); set_cell("E12", "=D11-3");
    set_cell("F11", "=3+*4");    set_cell("B12", "7"); set_cell("C12", "2");
    set_cell("F12", "=D11+1");
    evaluations = 0;
    recalc_all();
    print_sheet(ROWS);
    printf("full recalculation evaluated %ld cells\n", evaluations);
    char name[8];
    int d8 = cell_index(3, 7);
    printf("D8 reads:");
    for (int i = 0; i < NCELLS; i++)
        if (sheet[d8].reads[i]) {
            cell_name(i, name);
            printf(" %s", name);
        }
    printf("\n");
    set_cell("C2", "4");
    int b = cell_index(2, 1);
    evaluations = 0;
    int dirty = recalc_dependents(b);
    printf("after C2 := 4: %d dirty cells re-evaluated (%ld evaluations); D2 = %.2f, D8 = %.2f, E6 = %.2f\n", dirty,
           evaluations, sheet[cell_index(3, 1)].value, sheet[d8].value, sheet[cell_index(4, 5)].value);
    set_cell("E12", "5");
    dirty = recalc_dependents(cell_index(4, 11));
    printf("breaking the cycle (E12 := 5): %d cells re-evaluated; D11 = %.2f %s, D12 = %.2f, F12 = %.2f\n", dirty,
           sheet[cell_index(3, 10)].value, ERR_TEXT[sheet[cell_index(3, 10)].err], sheet[cell_index(3, 11)].value,
           sheet[cell_index(5, 11)].value);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
