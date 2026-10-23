/* prog_049 - CSV parsing and group-by aggregation (WYEM7U)
 * Parses an embedded CSV text (RFC 4180 style quoting, embedded commas
 * and doubled quotes), converts typed columns, rejects malformed rows,
 * and produces reports: group-by with count/sum/min/max/mean, a pivot
 * table (region x quarter), top-N by revenue and a running total. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

static const char *CSV_TEXT =
    "id,region,product,quarter,units,unit_price,note\n"
    "1,North,Widget,Q1,120,2.50,\n"
    "2,South,Gadget,Q1,45,10.00,\"bulk, discounted\"\n"
    "3,East,Widget,Q2,80,2.50,\n"
    "4,West,Gizmo,Q1,15,25.00,\"said \"\"urgent\"\"\"\n"
    "5,North,Gadget,Q2,60,10.00,\n"
    "6,South,Widget,Q3,200,2.40,promo\n"
    "7,East,Gizmo,Q3,22,24.50,\n"
    "8,West,Widget,Q2,95,2.50,\n"
    "9,North,Gizmo,Q4,30,25.00,\n"
    "10,South,Gadget,Q4,52,9.50,\n"
    "11,East,Gadget,Q4,38,10.00,\n"
    "12,West,Gadget,Q3,41,10.00,\n"
    "13,North,Widget,Q3,150,2.45,\n"
    "14,South,Gizmo,Q2,12,25.00,\n"
    "15,East,Widget,Q1,70,2.50,\n"
    "16,West,Gizmo,Q4,18,24.00,\"end, of year\"\n"
    "17,North,Gadget,abc,10,10.00,bad quarter\n"
    "18,South,Widget,Q1,-5,2.50,negative units\n"
    "19,East,Gizmo,Q2,25\n"
    "20,West,Widget,Q4,110,2.50,\n";

#define MAX_FIELDS 10
#define FIELD_LEN 48
#define MAX_ROWS 64

typedef struct {
    int id;
    char region[16];
    char product[16];
    int quarter;
    int units;
    double price;
    char note[FIELD_LEN];
    double revenue;
} Sale;

/* splits one CSV record; returns the number of fields, advances *pos past the newline */
static int parse_record(const char *text, int *pos, char fields[][FIELD_LEN]) {
    int n = 0;
    int k = 0;
    int in_quotes = 0;
    int i = *pos;
    if (text[i] == '\0') return 0;
    fields[0][0] = '\0';
    for (;; i++) {
        char c = text[i];
        if (in_quotes) {
            if (c == '"' && text[i + 1] == '"') {
                if (k < FIELD_LEN - 1) fields[n][k++] = '"';
                i++;
            } else if (c == '"') {
                in_quotes = 0;
            } else if (c == '\0') {
                break;
            } else if (k < FIELD_LEN - 1) {
                fields[n][k++] = c;
            }
            continue;
        }
        if (c == '"') {
            in_quotes = 1;
        } else if (c == ',') {
            fields[n][k] = '\0';
            if (n + 1 < MAX_FIELDS) n++;
            k = 0;
        } else if (c == '\n' || c == '\0') {
            fields[n][k] = '\0';
            if (c == '\n') i++;
            break;
        } else if (k < FIELD_LEN - 1) {
            fields[n][k++] = c;
        }
    }
    *pos = i;
    return n + 1;
}

static int parse_int(const char *s, int *out) {
    char *end;
    long v = strtol(s, &end, 10);
    if (*s == '\0' || *end != '\0') return 0;
    *out = (int)v;
    return 1;
}

static int parse_double(const char *s, double *out) {
    char *end;
    double v = strtod(s, &end);
    if (*s == '\0' || *end != '\0') return 0;
    *out = v;
    return 1;
}

static const char *validate(char f[][FIELD_LEN], int nf, Sale *s) {
    if (nf != 7) return "wrong field count";
    if (!parse_int(f[0], &s->id)) return "bad id";
    snprintf(s->region, sizeof(s->region), "%s", f[1]);
    snprintf(s->product, sizeof(s->product), "%s", f[2]);
    if (f[3][0] != 'Q' || f[3][1] < '1' || f[3][1] > '4' || f[3][2] != '\0') return "bad quarter";
    s->quarter = f[3][1] - '0';
    if (!parse_int(f[4], &s->units)) return "bad units";
    if (s->units < 0) return "negative units";
    if (!parse_double(f[5], &s->price)) return "bad price";
    snprintf(s->note, sizeof(s->note), "%s", f[6]);
    s->revenue = s->units * s->price;
    return NULL;
}

static int load(Sale *rows) {
    char fields[MAX_FIELDS][FIELD_LEN];
    int pos = 0;
    int line = 1;
    int nf = parse_record(CSV_TEXT, &pos, fields);
    printf("header has %d columns:", nf);
    for (int i = 0; i < nf; i++) printf(" [%s]", fields[i]);
    printf("\n");
    int n = 0;
    while ((nf = parse_record(CSV_TEXT, &pos, fields)) > 0) {
        line++;
        if (nf == 1 && fields[0][0] == '\0') continue;
        Sale s;
        memset(&s, 0, sizeof(s));
        const char *err = validate(fields, nf, &s);
        if (err) {
            printf("  line %d rejected: %s\n", line, err);
            continue;
        }
        if (n < MAX_ROWS) rows[n++] = s;
    }
    return n;
}

typedef struct {
    char key[16];
    int count;
    int units;
    double revenue;
    double min_rev;
    double max_rev;
} Group;

static int find_group(Group *g, int n, const char *key) {
    for (int i = 0; i < n; i++)
        if (strcmp(g[i].key, key) == 0) return i;
    return -1;
}

static int group_by(const Sale *rows, int n, int by_region, Group *out) {
    int ng = 0;
    for (int i = 0; i < n; i++) {
        const char *key = by_region ? rows[i].region : rows[i].product;
        int gi = find_group(out, ng, key);
        if (gi < 0) {
            gi = ng++;
            memset(&out[gi], 0, sizeof(Group));
            snprintf(out[gi].key, sizeof(out[gi].key), "%s", key);
            out[gi].min_rev = 1e300;
        }
        Group *g = &out[gi];
        g->count++;
        g->units += rows[i].units;
        g->revenue += rows[i].revenue;
        if (rows[i].revenue < g->min_rev) g->min_rev = rows[i].revenue;
        if (rows[i].revenue > g->max_rev) g->max_rev = rows[i].revenue;
    }
    return ng;
}

static int cmp_group_key(const void *a, const void *b) {
    return strcmp(((const Group *)a)->key, ((const Group *)b)->key);
}

static void print_groups(const char *title, Group *g, int n) {
    qsort(g, n, sizeof(Group), cmp_group_key);
    printf("%s\n  %-8s %5s %6s %10s %9s %9s %9s\n", title, "key", "rows", "units", "revenue", "min", "max",
           "mean");
    for (int i = 0; i < n; i++)
        printf("  %-8s %5d %6d %10.2f %9.2f %9.2f %9.2f\n", g[i].key, g[i].count, g[i].units, g[i].revenue,
               g[i].min_rev, g[i].max_rev, g[i].revenue / g[i].count);
}

static void pivot(const Sale *rows, int n) {
    const char *regions[] = {"East", "North", "South", "West"};
    double cell[4][5] = {{0}};
    double col_total[5] = {0};
    for (int i = 0; i < n; i++) {
        for (int r = 0; r < 4; r++) {
            if (strcmp(rows[i].region, regions[r]) == 0) {
                cell[r][rows[i].quarter] += rows[i].revenue;
                cell[r][0] += rows[i].revenue;
                col_total[rows[i].quarter] += rows[i].revenue;
                col_total[0] += rows[i].revenue;
            }
        }
    }
    printf("pivot revenue (region x quarter)\n  %-6s %9s %9s %9s %9s %10s\n", "", "Q1", "Q2", "Q3", "Q4", "total");
    for (int r = 0; r < 4; r++)
        printf("  %-6s %9.2f %9.2f %9.2f %9.2f %10.2f\n", regions[r], cell[r][1], cell[r][2], cell[r][3],
               cell[r][4], cell[r][0]);
    printf("  %-6s %9.2f %9.2f %9.2f %9.2f %10.2f\n", "total", col_total[1], col_total[2], col_total[3],
           col_total[4], col_total[0]);
}

static int cmp_revenue_desc(const void *a, const void *b) {
    double x = ((const Sale *)a)->revenue;
    double y = ((const Sale *)b)->revenue;
    if (x != y) return (x < y) - (x > y);
    return ((const Sale *)a)->id - ((const Sale *)b)->id;
}

static void top_n(const Sale *rows, int n, int k) {
    Sale sorted[MAX_ROWS];
    memcpy(sorted, rows, n * sizeof(Sale));
    qsort(sorted, n, sizeof(Sale), cmp_revenue_desc);
    printf("top %d sales by revenue\n", k);
    for (int i = 0; i < k && i < n; i++)
        printf("  #%d id=%-3d %-6s %-7s Q%d %4d x %6.2f = %8.2f  %s\n", i + 1, sorted[i].id, sorted[i].region,
               sorted[i].product, sorted[i].quarter, sorted[i].units, sorted[i].price, sorted[i].revenue,
               sorted[i].note);
}

static void running_total(const Sale *rows, int n) {
    double q[5] = {0};
    for (int i = 0; i < n; i++) q[rows[i].quarter] += rows[i].revenue;
    double run = 0;
    printf("cumulative revenue by quarter:");
    for (int k = 1; k <= 4; k++) {
        run += q[k];
        printf(" Q%d=%.2f", k, run);
    }
    printf("\n");
}

static void notes_report(const Sale *rows, int n) {
    printf("rows with notes:\n");
    for (int i = 0; i < n; i++)
        if (rows[i].note[0]) printf("  id=%d note=<%s> (%d chars)\n", rows[i].id, rows[i].note,
                                    (int)strlen(rows[i].note));
}

static void write_csv_line(const Group *g) {
    /* fields containing a comma or quote are quoted, quotes doubled */
    const char *k = g->key;
    int needs = strpbrk(k, ",\"") != NULL;
    if (needs) {
        putchar('"');
        for (; *k; k++) {
            if (*k == '"') putchar('"');
            putchar(*k);
        }
        putchar('"');
    } else {
        printf("%s", k);
    }
    printf(",%d,%.2f\n", g->units, g->revenue);
}

int main(void) {
    printf("CSV aggregation [%s]\n", NEPTUN);
    static Sale rows[MAX_ROWS];
    int n = load(rows);
    printf("loaded %d valid rows\n", n);
    Group groups[16];
    int ng = group_by(rows, n, 1, groups);
    print_groups("group by region", groups, ng);
    ng = group_by(rows, n, 0, groups);
    print_groups("group by product", groups, ng);
    pivot(rows, n);
    top_n(rows, n, 5);
    running_total(rows, n);
    notes_report(rows, n);
    printf("export product summary as CSV:\nproduct,units,revenue\n");
    for (int i = 0; i < ng; i++) write_csv_line(&groups[i]);
    Group tricky = {"a,\"b\"", 1, 2, 3.0, 0, 0};
    write_csv_line(&tricky);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
