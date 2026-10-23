/* prog_046 - Stack-based bytecode virtual machine (WYEM7U)
 * A small VM with an operand stack, call frames, local variables and
 * conditional jumps. Programs are assembled from an instruction table,
 * disassembled for inspection and executed with an instruction counter.
 * Sample programs: factorial, gcd, iterative Fibonacci, prime sieve
 * count, recursive Ackermann (small arguments) and an error trap. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

typedef enum {
    OP_HALT, OP_PUSH, OP_POP, OP_DUP, OP_SWAP, OP_OVER,
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD, OP_NEG,
    OP_EQ, OP_LT, OP_GT, OP_NOT,
    OP_JMP, OP_JZ, OP_JNZ,
    OP_LOAD, OP_STORE, OP_GLOAD, OP_GSTORE,
    OP_CALL, OP_RET, OP_PRINT, NUM_OPS
} Opcode;

typedef struct {
    const char *name;
    int has_arg;
} OpInfo;

static const OpInfo OPS[NUM_OPS] = {
    {"HALT", 0}, {"PUSH", 1}, {"POP", 0}, {"DUP", 0}, {"SWAP", 0}, {"OVER", 0},
    {"ADD", 0}, {"SUB", 0}, {"MUL", 0}, {"DIV", 0}, {"MOD", 0}, {"NEG", 0},
    {"EQ", 0}, {"LT", 0}, {"GT", 0}, {"NOT", 0},
    {"JMP", 1}, {"JZ", 1}, {"JNZ", 1},
    {"LOAD", 1}, {"STORE", 1}, {"GLOAD", 1}, {"GSTORE", 1},
    {"CALL", 2}, {"RET", 0}, {"PRINT", 0}
};

#define STACK_MAX 1024
#define FRAMES_MAX 256
#define LOCALS 8
#define GLOBALS 16

typedef struct {
    int return_pc;
    int base;            /* index of first argument on the stack */
    int nargs;
    long locals[LOCALS];
} Frame;

typedef enum { VM_OK, VM_STACK_OVERFLOW, VM_STACK_UNDERFLOW, VM_DIV_ZERO, VM_BAD_OPCODE, VM_STEP_LIMIT } VmStatus;

static const char *STATUS_NAME[] = {"ok", "stack overflow", "stack underflow", "division by zero",
                                    "bad opcode", "step limit"};

typedef struct {
    const int *code;
    int code_len;
    int pc;
    long stack[STACK_MAX];
    int sp;
    Frame frames[FRAMES_MAX];
    int fp;
    long globals[GLOBALS];
    long steps;
    long max_depth;
    int quiet;
} Vm;

static void vm_init(Vm *vm, const int *code, int len) {
    memset(vm, 0, sizeof(*vm));
    vm->code = code;
    vm->code_len = len;
    vm->fp = 0;
    vm->frames[0].return_pc = -1;
}

static VmStatus push(Vm *vm, long v) {
    if (vm->sp >= STACK_MAX) return VM_STACK_OVERFLOW;
    vm->stack[vm->sp++] = v;
    return VM_OK;
}

static VmStatus pop(Vm *vm, long *v) {
    if (vm->sp <= 0) return VM_STACK_UNDERFLOW;
    *v = vm->stack[--vm->sp];
    return VM_OK;
}

static VmStatus binary(Vm *vm, Opcode op) {
    long b, a;
    VmStatus s = pop(vm, &b);
    if (s != VM_OK) return s;
    s = pop(vm, &a);
    if (s != VM_OK) return s;
    long r = 0;
    switch (op) {
    case OP_ADD: r = a + b; break;
    case OP_SUB: r = a - b; break;
    case OP_MUL: r = a * b; break;
    case OP_DIV:
        if (b == 0) return VM_DIV_ZERO;
        r = a / b;
        break;
    case OP_MOD:
        if (b == 0) return VM_DIV_ZERO;
        r = a % b;
        break;
    case OP_EQ: r = a == b; break;
    case OP_LT: r = a < b; break;
    case OP_GT: r = a > b; break;
    default: return VM_BAD_OPCODE;
    }
    return push(vm, r);
}

static VmStatus vm_run(Vm *vm, long step_limit) {
    while (vm->pc < vm->code_len) {
        if (++vm->steps > step_limit) return VM_STEP_LIMIT;
        int op = vm->code[vm->pc++];
        if (op < 0 || op >= NUM_OPS) return VM_BAD_OPCODE;
        int arg = OPS[op].has_arg ? vm->code[vm->pc++] : 0;
        int arg2 = OPS[op].has_arg == 2 ? vm->code[vm->pc++] : 0;
        long a, b;
        VmStatus s = VM_OK;
        Frame *f = &vm->frames[vm->fp];
        switch ((Opcode)op) {
        case OP_HALT: return VM_OK;
        case OP_PUSH: s = push(vm, arg); break;
        case OP_POP: s = pop(vm, &a); break;
        case OP_DUP:
            if ((s = pop(vm, &a)) == VM_OK && (s = push(vm, a)) == VM_OK) s = push(vm, a);
            break;
        case OP_SWAP:
            if ((s = pop(vm, &b)) == VM_OK && (s = pop(vm, &a)) == VM_OK && (s = push(vm, b)) == VM_OK)
                s = push(vm, a);
            break;
        case OP_OVER:
            if (vm->sp < 2) s = VM_STACK_UNDERFLOW;
            else s = push(vm, vm->stack[vm->sp - 2]);
            break;
        case OP_NEG:
            if ((s = pop(vm, &a)) == VM_OK) s = push(vm, -a);
            break;
        case OP_NOT:
            if ((s = pop(vm, &a)) == VM_OK) s = push(vm, !a);
            break;
        case OP_JMP: vm->pc = arg; break;
        case OP_JZ:
            if ((s = pop(vm, &a)) == VM_OK && a == 0) vm->pc = arg;
            break;
        case OP_JNZ:
            if ((s = pop(vm, &a)) == VM_OK && a != 0) vm->pc = arg;
            break;
        case OP_LOAD: s = push(vm, f->locals[arg]); break;
        case OP_STORE: s = pop(vm, &f->locals[arg]); break;
        case OP_GLOAD: s = push(vm, vm->globals[arg]); break;
        case OP_GSTORE: s = pop(vm, &vm->globals[arg]); break;
        case OP_CALL: {
            /* arg = target address, arg2 = argument count; args move into locals */
            if (vm->fp + 1 >= FRAMES_MAX) return VM_STACK_OVERFLOW;
            if (vm->sp < arg2) return VM_STACK_UNDERFLOW;
            Frame *nf = &vm->frames[++vm->fp];
            memset(nf, 0, sizeof(*nf));
            nf->return_pc = vm->pc;
            nf->nargs = arg2;
            nf->base = vm->sp - arg2;
            for (int i = 0; i < arg2; i++) nf->locals[i] = vm->stack[nf->base + i];
            vm->sp = nf->base;
            if (vm->fp > vm->max_depth) vm->max_depth = vm->fp;
            vm->pc = arg;
            break;
        }
        case OP_RET:
            if (vm->fp == 0) return VM_OK;
            vm->pc = f->return_pc;
            vm->fp--;
            break;
        case OP_PRINT:
            if ((s = pop(vm, &a)) == VM_OK && !vm->quiet) printf("    out: %ld\n", a);
            break;
        default: s = binary(vm, (Opcode)op); break;
        }
        if (s != VM_OK) return s;
    }
    return VM_OK;
}

static void disassemble(const char *title, const int *code, int len) {
    printf("  -- %s (%d words) --\n", title, len);
    int pc = 0;
    while (pc < len) {
        int op = code[pc];
        printf("    %3d  %-6s", pc, OPS[op].name);
        if (OPS[op].has_arg >= 1) printf(" %d", code[pc + 1]);
        if (OPS[op].has_arg == 2) printf(", %d", code[pc + 2]);
        printf("\n");
        pc += 1 + OPS[op].has_arg;
    }
}

static long run_program(const char *title, const int *code, int len, int show_code, int quiet) {
    Vm vm;
    vm_init(&vm, code, len);
    vm.quiet = quiet;
    printf("program %s\n", title);
    if (show_code) disassemble(title, code, len);
    VmStatus s = vm_run(&vm, 5000000);
    long top = vm.sp > 0 ? vm.stack[vm.sp - 1] : 0;
    printf("  status=%s steps=%ld max_call_depth=%ld top=%ld\n", STATUS_NAME[s], vm.steps, vm.max_depth, top);
    return top;
}

/* ---- tiny assembler with symbolic labels and back-patching ---- */
#define CODE_MAX 512
#define LABELS 32
#define FIXUPS 64

typedef struct {
    int code[CODE_MAX];
    int len;
    char label_name[LABELS][16];
    int label_addr[LABELS];
    int n_labels;
    char fix_name[FIXUPS][16];
    int fix_pos[FIXUPS];
    int n_fix;
} Asm;

static void asm_init(Asm *a) { memset(a, 0, sizeof(*a)); }

static void emit(Asm *a, Opcode op) { a->code[a->len++] = op; }

static void emit_arg(Asm *a, Opcode op, int arg) {
    a->code[a->len++] = op;
    a->code[a->len++] = arg;
}

static void label(Asm *a, const char *name) {
    snprintf(a->label_name[a->n_labels], 16, "%s", name);
    a->label_addr[a->n_labels++] = a->len;
}

static void emit_jump(Asm *a, Opcode op, const char *target) {
    a->code[a->len++] = op;
    snprintf(a->fix_name[a->n_fix], 16, "%s", target);
    a->fix_pos[a->n_fix++] = a->len;
    a->code[a->len++] = -1;
}

static void emit_call(Asm *a, const char *target, int nargs) {
    emit_jump(a, OP_CALL, target);
    a->code[a->len++] = nargs;
}

static int asm_link(Asm *a) {
    int unresolved = 0;
    for (int i = 0; i < a->n_fix; i++) {
        int found = -1;
        for (int j = 0; j < a->n_labels; j++)
            if (strcmp(a->fix_name[i], a->label_name[j]) == 0) found = a->label_addr[j];
        if (found < 0) unresolved++;
        else a->code[a->fix_pos[i]] = found;
    }
    return unresolved;
}

/* iterative factorial of 12: local0 = n, local1 = acc */
static void build_fact(Asm *a) {
    emit_arg(a, OP_PUSH, 12);
    emit_arg(a, OP_STORE, 0);
    emit_arg(a, OP_PUSH, 1);
    emit_arg(a, OP_STORE, 1);
    label(a, "loop");
    emit_arg(a, OP_LOAD, 0);
    emit_jump(a, OP_JZ, "done");
    emit_arg(a, OP_LOAD, 1);
    emit_arg(a, OP_LOAD, 0);
    emit(a, OP_MUL);
    emit_arg(a, OP_STORE, 1);
    emit_arg(a, OP_LOAD, 0);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_SUB);
    emit_arg(a, OP_STORE, 0);
    emit_jump(a, OP_JMP, "loop");
    label(a, "done");
    emit_arg(a, OP_LOAD, 1);
    emit(a, OP_HALT);
}

/* gcd(1071, 462) via Euclid using SWAP/OVER/MOD on the stack: (a b) -> (b a%b) */
static void build_gcd(Asm *a) {
    emit_arg(a, OP_PUSH, 1071);
    emit_arg(a, OP_PUSH, 462);
    label(a, "loop");
    emit(a, OP_DUP);
    emit_jump(a, OP_JZ, "done");
    emit(a, OP_SWAP);
    emit(a, OP_OVER);
    emit(a, OP_MOD);
    emit_jump(a, OP_JMP, "loop");
    label(a, "done");
    emit(a, OP_POP);
    emit(a, OP_HALT);
}

/* prints the first 15 Fibonacci numbers; globals 0,1 hold the pair, 2 the counter */
static void build_fib(Asm *a) {
    emit_arg(a, OP_PUSH, 0);
    emit_arg(a, OP_GSTORE, 0);
    emit_arg(a, OP_PUSH, 1);
    emit_arg(a, OP_GSTORE, 1);
    emit_arg(a, OP_PUSH, 15);
    emit_arg(a, OP_GSTORE, 2);
    label(a, "loop");
    emit_arg(a, OP_GLOAD, 2);
    emit_jump(a, OP_JZ, "done");
    emit_arg(a, OP_GLOAD, 0);
    emit(a, OP_PRINT);
    emit_arg(a, OP_GLOAD, 0);
    emit_arg(a, OP_GLOAD, 1);
    emit(a, OP_ADD);
    emit_arg(a, OP_GLOAD, 1);
    emit_arg(a, OP_GSTORE, 0);
    emit_arg(a, OP_GSTORE, 1);
    emit_arg(a, OP_GLOAD, 2);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_SUB);
    emit_arg(a, OP_GSTORE, 2);
    emit_jump(a, OP_JMP, "loop");
    label(a, "done");
    emit(a, OP_HALT);
}

/* recursive fact(n); main calls fact(10) */
static void build_rfact(Asm *a) {
    emit_arg(a, OP_PUSH, 10);
    emit_call(a, "fact", 1);
    emit(a, OP_HALT);
    label(a, "fact");
    emit_arg(a, OP_LOAD, 0);
    emit_arg(a, OP_PUSH, 2);
    emit(a, OP_LT);
    emit_jump(a, OP_JZ, "rec");
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_RET);
    label(a, "rec");
    emit_arg(a, OP_LOAD, 0);
    emit_arg(a, OP_LOAD, 0);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_SUB);
    emit_call(a, "fact", 1);
    emit(a, OP_MUL);
    emit(a, OP_RET);
}

/* Ackermann A(m, n); main computes A(2, 3) */
static void build_ackermann(Asm *a) {
    emit_arg(a, OP_PUSH, 2);
    emit_arg(a, OP_PUSH, 3);
    emit_call(a, "ack", 2);
    emit(a, OP_HALT);
    label(a, "ack");
    emit_arg(a, OP_LOAD, 0);
    emit_jump(a, OP_JNZ, "m_pos");
    emit_arg(a, OP_LOAD, 1);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_ADD);
    emit(a, OP_RET);
    label(a, "m_pos");
    emit_arg(a, OP_LOAD, 1);
    emit_jump(a, OP_JNZ, "n_pos");
    emit_arg(a, OP_LOAD, 0);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_SUB);
    emit_arg(a, OP_PUSH, 1);
    emit_call(a, "ack", 2);
    emit(a, OP_RET);
    label(a, "n_pos");
    emit_arg(a, OP_LOAD, 0);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_SUB);
    emit_arg(a, OP_LOAD, 0);
    emit_arg(a, OP_LOAD, 1);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_SUB);
    emit_call(a, "ack", 2);
    emit_call(a, "ack", 2);
    emit(a, OP_RET);
}

/* counts primes below 200 by trial division; globals: 0 candidate, 1 divisor, 2 count */
static void build_primes(Asm *a) {
    emit_arg(a, OP_PUSH, 2);
    emit_arg(a, OP_GSTORE, 0);
    emit_arg(a, OP_PUSH, 0);
    emit_arg(a, OP_GSTORE, 2);
    label(a, "outer");
    emit_arg(a, OP_GLOAD, 0);
    emit_arg(a, OP_PUSH, 200);
    emit(a, OP_LT);
    emit_jump(a, OP_JZ, "finish");
    emit_arg(a, OP_PUSH, 2);
    emit_arg(a, OP_GSTORE, 1);
    label(a, "inner");
    emit_arg(a, OP_GLOAD, 1);
    emit_arg(a, OP_GLOAD, 1);
    emit(a, OP_MUL);
    emit_arg(a, OP_GLOAD, 0);
    emit(a, OP_GT);
    emit_jump(a, OP_JNZ, "prime");
    emit_arg(a, OP_GLOAD, 0);
    emit_arg(a, OP_GLOAD, 1);
    emit(a, OP_MOD);
    emit_jump(a, OP_JZ, "next");
    emit_arg(a, OP_GLOAD, 1);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_ADD);
    emit_arg(a, OP_GSTORE, 1);
    emit_jump(a, OP_JMP, "inner");
    label(a, "prime");
    emit_arg(a, OP_GLOAD, 2);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_ADD);
    emit_arg(a, OP_GSTORE, 2);
    label(a, "next");
    emit_arg(a, OP_GLOAD, 0);
    emit_arg(a, OP_PUSH, 1);
    emit(a, OP_ADD);
    emit_arg(a, OP_GSTORE, 0);
    emit_jump(a, OP_JMP, "outer");
    label(a, "finish");
    emit_arg(a, OP_GLOAD, 2);
    emit(a, OP_HALT);
}

/* deliberately divides by zero after a few operations */
static void build_trap(Asm *a) {
    emit_arg(a, OP_PUSH, 7);
    emit_arg(a, OP_PUSH, 3);
    emit(a, OP_SUB);
    emit_arg(a, OP_PUSH, 0);
    emit(a, OP_DIV);
    emit(a, OP_HALT);
}

/* a reference to a label that never gets defined is reported by the linker */
static void build_broken(Asm *a) {
    emit_jump(a, OP_JMP, "nowhere");
    emit(a, OP_HALT);
}

static long ackermann_ref(long m, long n) {
    if (m == 0) return n + 1;
    if (n == 0) return ackermann_ref(m - 1, 1);
    return ackermann_ref(m - 1, ackermann_ref(m, n - 1));
}

typedef void (*Builder)(Asm *);

static long assemble_and_run(const char *title, Builder build, int show_code, Asm *keep) {
    Asm a;
    asm_init(&a);
    build(&a);
    int bad = asm_link(&a);
    if (bad) {
        printf("program %s\n  link error: %d unresolved label(s)\n", title, bad);
        return 0;
    }
    if (keep) *keep = a;
    return run_program(title, a.code, a.len, show_code, 0);
}

static void opcode_histogram(const int *code, int len) {
    int hist[NUM_OPS] = {0};
    int pc = 0;
    while (pc < len) {
        hist[code[pc]]++;
        pc += 1 + OPS[code[pc]].has_arg;
    }
    printf("  static opcode use:");
    for (int i = 0; i < NUM_OPS; i++)
        if (hist[i]) printf(" %s=%d", OPS[i].name, hist[i]);
    printf("\n");
}

int main(void) {
    printf("Bytecode VM [%s]\n", NEPTUN);
    long r = assemble_and_run("factorial(12)", build_fact, 1, NULL);
    printf("  expected 479001600 -> %s\n", r == 479001600L ? "match" : "MISMATCH");
    r = assemble_and_run("gcd(1071,462)", build_gcd, 1, NULL);
    printf("  expected 21 -> %s\n", r == 21 ? "match" : "MISMATCH");
    assemble_and_run("fibonacci x15", build_fib, 0, NULL);
    r = assemble_and_run("recursive fact(10)", build_rfact, 1, NULL);
    printf("  expected 3628800 -> %s\n", r == 3628800L ? "match" : "MISMATCH");
    long ref = ackermann_ref(2, 3);
    r = assemble_and_run("ackermann(2,3)", build_ackermann, 0, NULL);
    printf("  expected %ld -> %s\n", ref, r == ref ? "match" : "MISMATCH");
    Asm primes;
    r = assemble_and_run("primes below 200", build_primes, 0, &primes);
    printf("  expected 46 -> %s\n", r == 46 ? "match" : "MISMATCH");
    opcode_histogram(primes.code, primes.len);
    assemble_and_run("divide-by-zero trap", build_trap, 1, NULL);
    assemble_and_run("broken jump", build_broken, 0, NULL);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
