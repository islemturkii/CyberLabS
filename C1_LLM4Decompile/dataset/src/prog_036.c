/* prog_036 - Bank ledger simulation (WYEM7U)
 * Accounts with integer cent balances, deposits, withdrawals with
 * overdraft limits, transfers, a transaction journal, monthly interest
 * compounding, fee rules, statement printing and a double-entry audit
 * that verifies the total money supply is conserved. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXACC 8
#define MAXTX 128

typedef enum { CHECKING, SAVINGS } Kind;

typedef enum { TX_DEPOSIT, TX_WITHDRAW, TX_TRANSFER, TX_INTEREST, TX_FEE, TX_REJECTED } TxType;

typedef struct {
    int id;
    char owner[24];
    Kind kind;
    long long balance;
    long long overdraft;
    int rate_bp;
    int tx_count;
} Account;

typedef struct {
    int seq;
    TxType type;
    int from;
    int to;
    long long amount;
    long long balance_after;
} Tx;

static Account accounts[MAXACC];
static int naccounts;
static Tx journal[MAXTX];
static int ntx;
static long long external_in;
static long long external_out;

static const char *tx_name(TxType t) {
    switch (t) {
        case TX_DEPOSIT: return "deposit";
        case TX_WITHDRAW: return "withdraw";
        case TX_TRANSFER: return "transfer";
        case TX_INTEREST: return "interest";
        case TX_FEE: return "fee";
        case TX_REJECTED: return "REJECTED";
    }
    return "?";
}

static void money(long long cents, char *out) {
    long long a = cents < 0 ? -cents : cents;
    snprintf(out, 32, "%s%lld.%02lld", cents < 0 ? "-" : "", a / 100, a % 100);
}

static int open_account(const char *owner, Kind kind, long long overdraft, int rate_bp) {
    Account *a = &accounts[naccounts];
    a->id = 1000 + naccounts;
    strncpy(a->owner, owner, sizeof(a->owner) - 1);
    a->owner[sizeof(a->owner) - 1] = '\0';
    a->kind = kind;
    a->balance = 0;
    a->overdraft = overdraft;
    a->rate_bp = rate_bp;
    a->tx_count = 0;
    return naccounts++;
}

static void record(TxType type, int from, int to, long long amount, long long after) {
    if (ntx >= MAXTX) return;
    journal[ntx].seq = ntx + 1;
    journal[ntx].type = type;
    journal[ntx].from = from;
    journal[ntx].to = to;
    journal[ntx].amount = amount;
    journal[ntx].balance_after = after;
    ntx++;
}

static int deposit(int acc, long long cents) {
    if (cents <= 0) {
        record(TX_REJECTED, -1, acc, cents, accounts[acc].balance);
        return 0;
    }
    accounts[acc].balance += cents;
    accounts[acc].tx_count++;
    external_in += cents;
    record(TX_DEPOSIT, -1, acc, cents, accounts[acc].balance);
    return 1;
}

static int can_debit(int acc, long long cents) {
    return accounts[acc].balance - cents >= -accounts[acc].overdraft;
}

static int withdraw(int acc, long long cents) {
    if (cents <= 0 || !can_debit(acc, cents)) {
        record(TX_REJECTED, acc, -1, cents, accounts[acc].balance);
        return 0;
    }
    accounts[acc].balance -= cents;
    accounts[acc].tx_count++;
    external_out += cents;
    record(TX_WITHDRAW, acc, -1, cents, accounts[acc].balance);
    return 1;
}

static int transfer(int from, int to, long long cents) {
    if (from == to || cents <= 0 || !can_debit(from, cents)) {
        record(TX_REJECTED, from, to, cents, accounts[from].balance);
        return 0;
    }
    accounts[from].balance -= cents;
    accounts[to].balance += cents;
    accounts[from].tx_count++;
    accounts[to].tx_count++;
    record(TX_TRANSFER, from, to, cents, accounts[from].balance);
    return 1;
}

/* monthly interest on positive savings balances, rounded half up */
static void apply_interest(void) {
    for (int i = 0; i < naccounts; i++) {
        Account *a = &accounts[i];
        if (a->kind != SAVINGS || a->balance <= 0) continue;
        long long interest = (a->balance * a->rate_bp + 60000) / 120000;
        if (interest <= 0) continue;
        a->balance += interest;
        external_in += interest;
        record(TX_INTEREST, -1, i, interest, a->balance);
    }
}

/* fee: checking accounts below zero, or with more than 5 transactions */
static void apply_fees(void) {
    for (int i = 0; i < naccounts; i++) {
        Account *a = &accounts[i];
        if (a->kind != CHECKING) continue;
        long long fee = 0;
        if (a->balance < 0) fee += 1500;
        if (a->tx_count > 5) fee += 50 * (a->tx_count - 5);
        if (fee == 0) continue;
        a->balance -= fee;
        external_out += fee;
        record(TX_FEE, i, -1, fee, a->balance);
        a->tx_count = 0;
    }
}

static long long total_balances(void) {
    long long t = 0;
    for (int i = 0; i < naccounts; i++) t += accounts[i].balance;
    return t;
}

static int audit(void) {
    return total_balances() == external_in - external_out;
}

static void statement(int acc) {
    char buf[32];
    Account *a = &accounts[acc];
    money(a->balance, buf);
    printf("statement %d %-8s (%s) balance %s\n", a->id, a->owner, a->kind == SAVINGS ? "savings" : "checking", buf);
    for (int t = 0; t < ntx; t++) {
        Tx *x = &journal[t];
        if (x->from != acc && x->to != acc) continue;
        char amt[32];
        money(x->amount, amt);
        printf("   #%-3d %-9s %10s %s\n", x->seq, tx_name(x->type), amt,
               x->type == TX_TRANSFER ? (x->from == acc ? "out" : "in") : "");
    }
}

static int count_rejected(void) {
    int c = 0;
    for (int t = 0; t < ntx; t++) c += journal[t].type == TX_REJECTED;
    return c;
}

static int richest(void) {
    int best = 0;
    for (int i = 1; i < naccounts; i++)
        if (accounts[i].balance > accounts[best].balance) best = i;
    return best;
}

static void ranking(void) {
    int order[MAXACC];
    for (int i = 0; i < naccounts; i++) order[i] = i;
    for (int i = 1; i < naccounts; i++) {
        int k = order[i];
        int j = i - 1;
        while (j >= 0 && accounts[order[j]].balance < accounts[k].balance) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = k;
    }
    printf("ranking by balance:");
    for (int i = 0; i < naccounts; i++) {
        char buf[32];
        money(accounts[order[i]].balance, buf);
        printf(" %s=%s", accounts[order[i]].owner, buf);
    }
    printf("\n");
}

static int largest_transaction(void) {
    int best = -1;
    for (int t = 0; t < ntx; t++) {
        if (journal[t].type == TX_REJECTED) continue;
        if (best < 0 || journal[t].amount > journal[best].amount) best = t;
    }
    return best;
}

int main(void) {
    printf("Bank ledger simulation [%s]\n", NEPTUN);
    int alice = open_account("alice", CHECKING, 20000, 0);
    int bob = open_account("bob", CHECKING, 0, 0);
    int carol = open_account("carol", SAVINGS, 0, 350);
    int dave = open_account("dave", SAVINGS, 0, 500);

    deposit(alice, 150000);
    deposit(bob, 32050);
    deposit(carol, 1000000);
    deposit(dave, 250075);
    withdraw(bob, 50000);
    transfer(alice, bob, 45099);
    withdraw(bob, 50000);
    transfer(carol, alice, 120000);
    withdraw(alice, 260000);
    deposit(dave, -500);
    transfer(dave, dave, 100);
    for (int i = 0; i < 6; i++) withdraw(bob, 1000 + i * 250);

    char buf[32];
    for (int month = 1; month <= 3; month++) {
        apply_interest();
        apply_fees();
        money(total_balances(), buf);
        printf("end of month %d: total deposits %s, audit %s\n", month, buf, audit() ? "balanced" : "MISMATCH");
    }
    for (int i = 0; i < naccounts; i++) statement(i);
    printf("transactions %d, rejected %d\n", ntx, count_rejected());
    printf("richest account: %s\n", accounts[richest()].owner);
    ranking();
    int big = largest_transaction();
    money(journal[big].amount, buf);
    printf("largest transaction: #%d %s of %s\n", journal[big].seq, tx_name(journal[big].type), buf);
    money(external_in, buf);
    printf("external inflow %s, ", buf);
    money(external_out, buf);
    printf("outflow %s\n", buf);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
