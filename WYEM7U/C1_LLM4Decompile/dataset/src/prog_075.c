/* prog_075 - Paragraph formatting and text justification (WYEM7U)
 * Splits a paragraph into words, then lays it out at several widths with
 * greedy first-fit line breaking and with the minimum-raggedness dynamic
 * program (sum of squared trailing spaces, last line free). Lines are
 * rendered left-aligned, right-aligned, centred and fully justified with
 * extra spaces distributed left to right. Over-long words are split with
 * a hyphen. Badness totals compare the two breaking strategies. */
#include <stdio.h>
#include <string.h>
#include <limits.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXW 256
#define WLEN 64

static char words[MAXW][WLEN];
static int wlen[MAXW];
static int nwords;

static void tokenize(const char *text, int width) {
    nwords = 0;
    const char *p = text;
    while (*p) {
        while (*p == ' ' || *p == '\n') p++;
        if (!*p) break;
        char buf[128];
        int k = 0;
        while (*p && *p != ' ' && *p != '\n' && k < 127) buf[k++] = *p++;
        buf[k] = '\0';
        /* words longer than the width are split into hyphenated chunks */
        int off = 0;
        while (k - off > width && nwords < MAXW) {
            int take = width - 1;
            memcpy(words[nwords], buf + off, take);
            words[nwords][take] = '-';
            words[nwords][take + 1] = '\0';
            wlen[nwords++] = take + 1;
            off += take;
        }
        if (nwords < MAXW) {
            snprintf(words[nwords], WLEN, "%s", buf + off);
            wlen[nwords] = (int)strlen(words[nwords]);
            nwords++;
        }
    }
}

/* length of words i..j on one line with single spaces */
static int line_length(int i, int j) {
    int len = 0;
    for (int k = i; k <= j; k++) len += wlen[k];
    return len + (j - i);
}

static int greedy_breaks(int width, int *starts) {
    int lines = 0, i = 0;
    while (i < nwords) {
        starts[lines++] = i;
        int j = i;
        while (j + 1 < nwords && line_length(i, j + 1) <= width) j++;
        i = j + 1;
    }
    starts[lines] = nwords;
    return lines;
}

/* cost[i] = minimum badness of setting words i..n-1; the last line costs nothing */
static int optimal_breaks(int width, int *starts) {
    static long cost[MAXW + 1];
    static int next[MAXW + 1];
    cost[nwords] = 0;
    for (int i = nwords - 1; i >= 0; i--) {
        cost[i] = LONG_MAX;
        for (int j = i; j < nwords; j++) {
            int len = line_length(i, j);
            if (len > width) break;
            long slack = width - len;
            long c = (j == nwords - 1 ? 0 : slack * slack) + cost[j + 1];
            if (c < cost[i]) {
                cost[i] = c;
                next[i] = j + 1;
            }
        }
    }
    int lines = 0;
    for (int i = 0; i < nwords; i = next[i]) starts[lines++] = i;
    starts[lines] = nwords;
    return lines;
}

static long badness(const int *starts, int lines, int width) {
    long b = 0;
    for (int l = 0; l < lines - 1; l++) {
        long slack = width - line_length(starts[l], starts[l + 1] - 1);
        b += slack * slack;
    }
    return b;
}

typedef enum { LEFT, RIGHT, CENTRE, JUSTIFY } Align;

static void render_line(int i, int j, int width, Align a, int last) {
    int len = line_length(i, j);
    int slack = width - len;
    char out[256];
    int k = 0;
    if (a == RIGHT) for (int s = 0; s < slack; s++) out[k++] = ' ';
    if (a == CENTRE) for (int s = 0; s < slack / 2; s++) out[k++] = ' ';
    int gaps = j - i;
    for (int w = i; w <= j; w++) {
        memcpy(out + k, words[w], wlen[w]);
        k += wlen[w];
        if (w == j) break;
        int spaces = 1;
        if (a == JUSTIFY && !last && gaps > 0) {
            int g = w - i;                                   /* index of this gap */
            spaces += slack / gaps + (g < slack % gaps ? 1 : 0);
        }
        for (int s = 0; s < spaces; s++) out[k++] = ' ';
    }
    if (a == JUSTIFY && !last && gaps == 0)
        for (int s = 0; s < slack; s++) out[k++] = ' ';
    while (k < width && a != RIGHT) out[k++] = ' ';
    out[k] = '\0';
    printf("    |%s|\n", out);
}

static void render(const int *starts, int lines, int width, Align a) {
    for (int l = 0; l < lines; l++) render_line(starts[l], starts[l + 1] - 1, width, a, l == lines - 1);
}

static void ruler(int width) {
    printf("     ");
    for (int c = 1; c <= width; c++) putchar(c % 10 == 0 ? '0' + (c / 10) % 10 : (c % 5 == 0 ? '+' : '-'));
    printf("\n");
}

static const char *TEXT =
    "The quick brown fox jumps over the lazy dog while the cybersecurity laboratory students at the "
    "university analyse decompiled binaries, compare reexecutability scores and write careful reports. "
    "Supercalifragilisticexpialidocious words must be hyphenated when they exceed the line width.";

static void layout(int width) {
    int g[MAXW + 1], o[MAXW + 1];
    tokenize(TEXT, width);
    int lg = greedy_breaks(width, g);
    int lo = optimal_breaks(width, o);
    long bg = badness(g, lg, width), bo = badness(o, lo, width);
    printf("width %d: %d words; greedy %d lines badness %ld, optimal %d lines badness %ld\n", width, nwords, lg, bg,
           lo, bo);
    int differ = 0;
    for (int l = 0; l <= lg && l <= lo; l++)
        if (g[l] != o[l]) differ = 1;
    printf("  break points %s\n", differ || lg != lo ? "differ" : "are identical");
}


/* builds the text of line l (justified) into out without printing */
static void line_text(const int *starts, int lines, int l, int width, char *out) {
    int i = starts[l], j = starts[l + 1] - 1;
    int slack = width - line_length(i, j), gaps = j - i, k = 0;
    int last = l == lines - 1;
    for (int w = i; w <= j; w++) {
        memcpy(out + k, words[w], wlen[w]);
        k += wlen[w];
        if (w == j) break;
        int spaces = 1;
        if (!last && gaps > 0) spaces += slack / gaps + (w - i < slack % gaps ? 1 : 0);
        for (int s = 0; s < spaces; s++) out[k++] = ' ';
    }
    while (k < width) out[k++] = ' ';
    out[k] = '\0';
}

/* newspaper layout: the optimal line breaks are poured into two balanced columns */
static void two_columns(int col_width, int gutter) {
    int o[MAXW + 1];
    tokenize(TEXT, col_width);
    int lines = optimal_breaks(col_width, o);
    int left_rows = (lines + 1) / 2;
    printf("two balanced columns of width %d (%d lines)\n", col_width, lines);
    for (int r = 0; r < left_rows; r++) {
        char a[128], b[128];
        line_text(o, lines, r, col_width, a);
        if (r + left_rows < lines) line_text(o, lines, r + left_rows, col_width, b);
        else b[0] = '\0';
        printf("    %s%*s%s\n", a, gutter, "", b);
    }
}

/* bullet list with a hanging indent: continuation lines align with the text, not the bullet */
static void hanging_list(int width) {
    const char *items[] = {
        "Compile every program at four optimisation levels and keep the assembly of each function.",
        "Ask the model to decompile, then recompile its output and rerun the original tests.",
        "Report re-executability per level together with typical failure causes.",
    };
    printf("hanging-indent list at width %d\n", width);
    for (int it = 0; it < 3; it++) {
        int indent = 4;
        tokenize(items[it], width - indent);
        int st[MAXW + 1];
        int lines = greedy_breaks(width - indent, st);
        for (int l = 0; l < lines; l++) {
            char buf[128];
            int k = 0;
            for (int w = st[l]; w < st[l + 1]; w++) {
                if (w > st[l]) buf[k++] = ' ';
                memcpy(buf + k, words[w], wlen[w]);
                k += wlen[w];
            }
            buf[k] = '\0';
            if (l == 0) printf("    %d.  %s\n", it + 1, buf);   /* "1.  " is exactly the indent */
            else printf("    %*s%s\n", indent, "", buf);
        }
    }
}

int main(void) {
    printf("Text justification [%s]\n", NEPTUN);
    int g[MAXW + 1], o[MAXW + 1];
    int width = 36;
    tokenize(TEXT, width);
    int lines = greedy_breaks(width, g);
    printf("greedy, left aligned (width %d)\n", width);
    ruler(width);
    render(g, lines, width, LEFT);
    printf("greedy, fully justified\n");
    render(g, lines, width, JUSTIFY);
    int olines = optimal_breaks(width, o);
    printf("minimum raggedness, fully justified\n");
    render(o, olines, width, JUSTIFY);
    printf("minimum raggedness, right aligned\n");
    render(o, olines, width, RIGHT);
    printf("minimum raggedness, centred\n");
    render(o, olines, width, CENTRE);
    printf("badness (sum of squared slack, last line excluded): greedy %ld, optimal %ld\n", badness(g, lines, width),
           badness(o, olines, width));
    int narrow = 14;
    tokenize(TEXT, narrow);
    lines = optimal_breaks(narrow, o);
    printf("narrow column of %d with hyphenated long words\n", narrow);
    ruler(narrow);
    render(o, lines, narrow, JUSTIFY);
    int widths[] = {20, 28, 40, 50, 64, 80};
    for (int i = 0; i < 6; i++) layout(widths[i]);
    two_columns(30, 4);
    hanging_list(44);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
