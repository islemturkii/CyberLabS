/* prog_092 - Two-pass assembler for a tiny register machine (WYEM7U)
 * Source text is tokenised line by line: labels, mnemonics, register
 * operands (r0..r7), immediates (#n, hex #0x..), memory operands [rB+off]
 * and label references. Pass one builds the symbol table and checks for
 * duplicates; pass two encodes 16-bit words (4-bit opcode, register
 * fields, 6-bit signed immediates or 8-bit branch offsets) and reports
 * range errors with line numbers. A listing, a disassembler and an
 * emulator with flags run the assembled programs. */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdint.h>

static const char NEPTUN[] = "WYEM7U";

typedef enum { OP_HALT, OP_LDI, OP_ADD, OP_SUB, OP_ADDI, OP_LD, OP_ST, OP_CMP, OP_BEQ, OP_BNE, OP_BLT, OP_JMP,
               OP_MUL, OP_OUT, NOPS } Op;

static const char *MNEM[NOPS] = {"halt", "ldi", "add", "sub", "addi", "ld", "st", "cmp", "beq", "bne", "blt",
                                 "jmp", "mul", "out"};

/* operand shapes: R = register, I = small immediate, M = [reg+off], L = label (pc relative) */
static const char *SHAPE[NOPS] = {"", "RI8", "RRR", "RRR", "RRI", "RM", "RM", "RR", "L", "L", "L", "L", "RRR", "R"};

#define MAXLINES 64
#define MAXSYM 32

typedef struct {
    char name[16];
    int addr;
    int line;
} Symbol;

typedef struct {
    Symbol sym[MAXSYM];
    int nsym;
    uint16_t code[MAXLINES];
    int src_line[MAXLINES];
    int ncode;
    int errors;
} Assembly;

static int find_symbol(const Assembly *as, const char *name) {
    for (int i = 0; i < as->nsym; i++)
        if (strcmp(as->sym[i].name, name) == 0) return as->sym[i].addr;
    return -1;
}

static void error(Assembly *as, int line, const char *msg, const char *what) {
    printf("    error line %d: %s '%s'\n", line, msg, what);
    as->errors++;
}

/* splits "label: mnem a, b, c ; comment" into fields; returns field count after the mnemonic */
static int split(char *text, char **label, char **mnem, char **ops) {
    char *semi = strchr(text, ';');
    if (semi) *semi = '\0';
    *label = NULL;
    *mnem = NULL;
    char *colon = strchr(text, ':');
    if (colon) {
        *colon = '\0';
        *label = text;
        while (isspace((unsigned char)**label)) (*label)++;
        text = colon + 1;
    }
    char *tok = strtok(text, " \t,");
    if (!tok) return -1;
    *mnem = tok;
    int n = 0;
    while ((tok = strtok(NULL, " \t,")) && n < 3) ops[n++] = tok;
    return n;
}

static int parse_reg(const char *s) {
    if ((s[0] == 'r' || s[0] == 'R') && s[1] >= '0' && s[1] <= '7' && s[2] == '\0') return s[1] - '0';
    return -1;
}

static int parse_imm(const char *s, int *v) {
    if (*s != '#') return 0;
    char *end;
    long x = strtol(s + 1, &end, 0);
    if (*end) return 0;
    *v = (int)x;
    return 1;
}

/* [rB+off] or [rB-off] or [rB] */
static int parse_mem(const char *s, int *base, int *off) {
    char reg[4] = {0};
    if (s[0] != '[' || strlen(s) < 4) return 0;
    reg[0] = s[1];
    reg[1] = s[2];
    *base = parse_reg(reg);
    if (*base < 0) return 0;
    const char *p = s + 3;
    *off = 0;
    if (*p == '+' || *p == '-') {
        char *end;
        *off = (int)strtol(p, &end, 0);
        p = end;
    }
    return *p == ']' && p[1] == '\0';
}

static int lookup_mnemonic(const char *m) {
    for (int i = 0; i < NOPS; i++)
        if (strcasecmp(m, MNEM[i]) == 0) return i;
    return -1;
}

static int assemble(const char *const *src, int nlines, Assembly *as) {
    memset(as, 0, sizeof(*as));
    char buf[96];
    /* pass 1: addresses of labels */
    int pc = 0;
    for (int i = 0; i < nlines; i++) {
        snprintf(buf, sizeof(buf), "%s", src[i]);
        char *label, *mnem, *ops[3];
        int n = split(buf, &label, &mnem, ops);
        if (label && *label) {
            if (find_symbol(as, label) >= 0) error(as, i + 1, "duplicate label", label);
            else if (as->nsym < MAXSYM) {
                snprintf(as->sym[as->nsym].name, 16, "%s", label);
                as->sym[as->nsym].addr = pc;
                as->sym[as->nsym++].line = i + 1;
            }
        }
        if (n >= 0) pc++;
    }
    /* pass 2: encoding */
    for (int i = 0; i < nlines; i++) {
        snprintf(buf, sizeof(buf), "%s", src[i]);
        char *label, *mnem, *ops[3];
        int n = split(buf, &label, &mnem, ops);
        if (n < 0) continue;
        int op = lookup_mnemonic(mnem);
        int addr = as->ncode;
        as->src_line[addr] = i + 1;
        as->ncode++;
        if (op < 0) {
            error(as, i + 1, "unknown mnemonic", mnem);
            continue;
        }
        const char *shape = SHAPE[op];
        int want = (int)strlen(shape) - (strstr(shape, "I8") ? 1 : 0);
        if (n != want) {
            error(as, i + 1, "wrong operand count for", mnem);
            continue;
        }
        uint16_t w = (uint16_t)(op << 12);
        int ok = 1;
        int errors_before = as->errors;
        if (strcmp(shape, "RI8") == 0) {
            int r = parse_reg(ops[0]), v;
            if (r < 0 || !parse_imm(ops[1], &v)) ok = 0;
            else if (v < -128 || v > 255) error(as, i + 1, "immediate out of 8-bit range", ops[1]), ok = 0;
            else w |= (uint16_t)(r << 9 | (v & 0xFF));
        } else if (strcmp(shape, "RRR") == 0 || strcmp(shape, "RR") == 0 || strcmp(shape, "R") == 0) {
            for (int k = 0; k < n; k++) {
                int r = parse_reg(ops[k]);
                if (r < 0) ok = 0;
                else w |= (uint16_t)(r << (9 - 3 * k));
            }
        } else if (strcmp(shape, "RRI") == 0) {
            int a = parse_reg(ops[0]), b = parse_reg(ops[1]), v;
            if (a < 0 || b < 0 || !parse_imm(ops[2], &v)) ok = 0;
            else if (v < -32 || v > 31) error(as, i + 1, "immediate out of 6-bit range", ops[2]), ok = 0;
            else w |= (uint16_t)(a << 9 | b << 6 | (v & 0x3F));
        } else if (strcmp(shape, "RM") == 0) {
            int a = parse_reg(ops[0]), base, off;
            if (a < 0 || !parse_mem(ops[1], &base, &off)) ok = 0;
            else if (off < -32 || off > 31) error(as, i + 1, "memory offset out of range", ops[1]), ok = 0;
            else w |= (uint16_t)(a << 9 | base << 6 | (off & 0x3F));
        } else if (strcmp(shape, "L") == 0) {
            int target = find_symbol(as, ops[0]);
            if (target < 0) error(as, i + 1, "undefined label", ops[0]), ok = 0;
            else {
                int rel = target - (addr + 1);
                if (rel < -128 || rel > 127) error(as, i + 1, "branch too far", ops[0]), ok = 0;
                else w |= (uint16_t)(rel & 0xFF);
            }
        }
        if (!ok && as->errors == errors_before) error(as, i + 1, "bad operands for", mnem);
        as->code[addr] = w;
    }
    return as->errors == 0;
}

static int sext(int v, int bits) { return (v ^ (1 << (bits - 1))) - (1 << (bits - 1)); }

static void disassemble(uint16_t w, int addr, char *out) {
    int op = w >> 12, a = (w >> 9) & 7, b = (w >> 6) & 7, c = (w >> 3) & 7;
    switch (op) {
    case OP_HALT: sprintf(out, "halt"); break;
    case OP_LDI: sprintf(out, "ldi r%d, #%d", a, sext(w & 0xFF, 8)); break;
    case OP_ADD: case OP_SUB: case OP_MUL: sprintf(out, "%s r%d, r%d, r%d", MNEM[op], a, b, c); break;
    case OP_ADDI: sprintf(out, "addi r%d, r%d, #%d", a, b, sext(w & 0x3F, 6)); break;
    case OP_LD: case OP_ST: sprintf(out, "%s r%d, [r%d%+d]", MNEM[op], a, b, sext(w & 0x3F, 6)); break;
    case OP_CMP: sprintf(out, "cmp r%d, r%d", a, b); break;
    case OP_OUT: sprintf(out, "out r%d", a); break;
    default: sprintf(out, "%s %d", MNEM[op], addr + 1 + sext(w & 0xFF, 8)); break;
    }
}

static long run(const Assembly *as, int quiet) {
    int16_t r[8] = {0}, mem[64] = {0};
    int pc = 0, zf = 0, nf = 0;
    long steps = 0;
    while (pc >= 0 && pc < as->ncode && steps < 100000) {
        uint16_t w = as->code[pc++];
        steps++;
        int op = w >> 12, a = (w >> 9) & 7, b = (w >> 6) & 7, c = (w >> 3) & 7;
        int rel = sext(w & 0xFF, 8);
        switch (op) {
        case OP_HALT: return steps;
        case OP_LDI: r[a] = (int16_t)rel; break;
        case OP_ADD: r[a] = (int16_t)(r[b] + r[c]); break;
        case OP_SUB: r[a] = (int16_t)(r[b] - r[c]); break;
        case OP_MUL: r[a] = (int16_t)(r[b] * r[c]); break;
        case OP_ADDI: r[a] = (int16_t)(r[b] + sext(w & 0x3F, 6)); break;
        case OP_LD: r[a] = mem[(r[b] + sext(w & 0x3F, 6)) & 63]; break;
        case OP_ST: mem[(r[b] + sext(w & 0x3F, 6)) & 63] = r[a]; break;
        case OP_CMP: zf = r[a] == r[b]; nf = r[a] < r[b]; break;
        case OP_BEQ: if (zf) pc += rel; break;
        case OP_BNE: if (!zf) pc += rel; break;
        case OP_BLT: if (nf) pc += rel; break;
        case OP_JMP: pc += rel; break;
        case OP_OUT: if (!quiet) printf(" %d", r[a]); break;
        }
    }
    return steps;
}

static void build(const char *title, const char *const *src, int n) {
    Assembly as;
    printf("== %s ==\n", title);
    if (!assemble(src, n, &as)) {
        printf("  assembly failed with %d error(s)\n", as.errors);
        return;
    }
    printf("  symbols:");
    for (int i = 0; i < as.nsym; i++) printf(" %s=%d", as.sym[i].name, as.sym[i].addr);
    printf("\n  listing:\n");
    for (int i = 0; i < as.ncode; i++) {
        char dis[40];
        disassemble(as.code[i], i, dis);
        printf("    %02d  %04X  %-22s  ; line %d\n", i, as.code[i], dis, as.src_line[i]);
    }
    printf("  output:");
    long steps = run(&as, 0);
    printf("\n  executed %ld instructions\n", steps);
}

int main(void) {
    printf("Two-pass assembler [%s]\n", NEPTUN);
    const char *squares[] = {
        "        ldi r1, #1        ; i = 1",
        "        ldi r2, #11       ; limit",
        "loop:   mul r3, r1, r1",
        "        out r3",
        "        addi r1, r1, #1",
        "        cmp r1, r2",
        "        blt loop",
        "        halt",
    };
    build("squares 1..10", squares, 8);
    const char *sum_array[] = {
        "        ldi r0, #0       ; base address",
        "        ldi r1, #7",
        "        st r1, [r0+0]",
        "        ldi r1, #-3",
        "        st r1, [r0+1]",
        "        ldi r1, #0x2A",
        "        st r1, [r0+2]",
        "        ldi r1, #19",
        "        st r1, [r0+3]",
        "        ldi r2, #0       ; sum",
        "        ldi r3, #4       ; count",
        "next:   ld r4, [r0+0]",
        "        add r2, r2, r4",
        "        addi r0, r0, #1",
        "        addi r3, r3, #-1",
        "        ldi r5, #0",
        "        cmp r3, r5",
        "        bne next",
        "        out r2",
        "        halt",
    };
    build("sum of an array in memory", sum_array, 20);
    const char *broken[] = {
        "start:  ldi r1, #300",
        "        addi r2, r9, #1",
        "        jmp nowhere",
        "start:  halt",
        "        frob r1",
        "        addi r1, r1, #40",
        "        ld r1, [r2+99]",
    };
    build("program with errors", broken, 7);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
