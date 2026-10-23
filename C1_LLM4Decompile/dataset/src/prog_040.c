/* prog_040 - Vending machine finite state machine (WYEM7U)
 * An event-driven FSM with explicit states and a transition function.
 * Handles coin insertion, product selection, change making with a
 * limited coin float, sold-out and exact-change-only modes, refunds,
 * maintenance mode, and logs every transition for an audit trail. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

typedef enum { ST_IDLE, ST_COLLECTING, ST_DISPENSING, ST_CHANGE, ST_MAINTENANCE, ST_COUNT } State;
typedef enum { EV_COIN, EV_SELECT, EV_CANCEL, EV_DONE, EV_SERVICE_ON, EV_SERVICE_OFF } EventType;

typedef struct {
    EventType type;
    int value;
} Event;

typedef struct {
    const char *name;
    int price;
    int stock;
    int sold;
} Slot;

static const char *STATE_NAME[ST_COUNT] = {"IDLE", "COLLECTING", "DISPENSING", "CHANGE", "MAINTENANCE"};
static const int COINS[4] = {200, 100, 50, 20};

typedef struct {
    State state;
    int credit;
    int selected;
    int float_count[4];
    int cash_taken;
    Slot slots[5];
    int transitions;
    int refunds;
    int rejected_coins;
} Machine;

static void init_machine(Machine *m) {
    memset(m, 0, sizeof(*m));
    m->state = ST_IDLE;
    m->selected = -1;
    int start_float[4] = {2, 3, 3, 4};
    memcpy(m->float_count, start_float, sizeof(start_float));
    Slot s[5] = {{"water", 150, 3, 0}, {"cola", 220, 2, 0}, {"chips", 170, 1, 0},
                 {"coffee", 260, 4, 0}, {"gum", 70, 5, 0}};
    memcpy(m->slots, s, sizeof(s));
}

static int coin_index(int value) {
    for (int i = 0; i < 4; i++)
        if (COINS[i] == value) return i;
    return -1;
}

/* greedy change from the float; with these denominations greedy is optimal when feasible */
static int make_change(Machine *m, int amount, int *used) {
    int remaining = amount;
    for (int i = 0; i < 4; i++) {
        used[i] = 0;
        while (remaining >= COINS[i] && used[i] < m->float_count[i]) {
            remaining -= COINS[i];
            used[i]++;
        }
    }
    return remaining == 0;
}

static int exact_change_only(Machine *m) {
    int used[4];
    return !make_change(m, 130, used);
}

static void log_transition(Machine *m, State from, State to, const char *why) {
    m->transitions++;
    if (from != to) printf("    [%-11s -> %-11s] %s\n", STATE_NAME[from], STATE_NAME[to], why);
}

static int refund(Machine *m) {
    if (m->credit <= 0) return 1;
    int used[4];
    if (!make_change(m, m->credit, used)) {
        printf("    cannot refund %d from the float, credit kept\n", m->credit);
        return 0;
    }
    for (int i = 0; i < 4; i++) m->float_count[i] -= used[i];
    printf("    refund %d\n", m->credit);
    m->credit = 0;
    m->refunds++;
    return 1;
}

static void handle(Machine *m, Event e) {
    State from = m->state;
    switch (m->state) {
        case ST_MAINTENANCE:
            if (e.type == EV_SERVICE_OFF) {
                m->state = ST_IDLE;
                log_transition(m, from, m->state, "service finished");
            }
            return;
        case ST_IDLE:
        case ST_COLLECTING:
            if (e.type == EV_SERVICE_ON) {
                refund(m);
                m->state = ST_MAINTENANCE;
                log_transition(m, from, m->state, "service key turned");
                return;
            }
            if (e.type == EV_COIN) {
                int idx = coin_index(e.value);
                if (idx < 0) {
                    m->rejected_coins++;
                    printf("    coin %d rejected\n", e.value);
                    return;
                }
                m->float_count[idx]++;
                m->credit += e.value;
                m->state = ST_COLLECTING;
                log_transition(m, from, m->state, "coin accepted");
                return;
            }
            if (e.type == EV_CANCEL) {
                refund(m);
                m->state = ST_IDLE;
                log_transition(m, from, m->state, "cancelled");
                return;
            }
            if (e.type == EV_SELECT) {
                Slot *s = &m->slots[e.value];
                if (s->stock == 0) {
                    printf("    %s sold out\n", s->name);
                    return;
                }
                if (m->credit < s->price) {
                    printf("    %s costs %d, credit %d\n", s->name, s->price, m->credit);
                    return;
                }
                int used[4];
                int change = m->credit - s->price;
                if (change > 0 && !make_change(m, change, used)) {
                    printf("    cannot make %d change for %s\n", change, s->name);
                    return;
                }
                m->selected = e.value;
                m->state = ST_DISPENSING;
                log_transition(m, from, m->state, s->name);
            }
            return;
        case ST_DISPENSING:
            if (e.type == EV_DONE) {
                Slot *s = &m->slots[m->selected];
                s->stock--;
                s->sold++;
                m->credit -= s->price;
                m->cash_taken += s->price;
                printf("    dispensed %s\n", s->name);
                m->state = m->credit > 0 ? ST_CHANGE : ST_IDLE;
                log_transition(m, from, m->state, "product delivered");
            }
            return;
        case ST_CHANGE:
            if (e.type == EV_DONE) {
                int used[4];
                make_change(m, m->credit, used);
                printf("    change %d:", m->credit);
                for (int i = 0; i < 4; i++) {
                    if (used[i]) printf(" %dx%d", used[i], COINS[i]);
                    m->float_count[i] -= used[i];
                }
                printf("\n");
                m->credit = 0;
                m->state = ST_IDLE;
                log_transition(m, from, m->state, "change returned");
            }
            return;
        default:
            return;
    }
}

static void run_script(Machine *m, const Event *script, int n) {
    for (int i = 0; i < n; i++) {
        handle(m, script[i]);
        if (m->state == ST_DISPENSING || m->state == ST_CHANGE) {
            Event done = {EV_DONE, 0};
            handle(m, done);
            if (m->state == ST_CHANGE) handle(m, done);
        }
    }
}

static int float_total(const Machine *m) {
    int t = 0;
    for (int i = 0; i < 4; i++) t += m->float_count[i] * COINS[i];
    return t;
}

static void restock(Machine *m, int slot, int qty) {
    m->slots[slot].stock += qty;
    printf("    restocked %s +%d (now %d)\n", m->slots[slot].name, qty, m->slots[slot].stock);
}

static void collect_cash(Machine *m, int keep_each) {
    int taken = 0;
    for (int i = 0; i < 4; i++) {
        if (m->float_count[i] > keep_each) {
            taken += (m->float_count[i] - keep_each) * COINS[i];
            m->float_count[i] = keep_each;
        }
    }
    printf("    collected %d from the cash box\n", taken);
}

static int best_seller(const Machine *m) {
    int best = 0;
    for (int i = 1; i < 5; i++)
        if (m->slots[i].sold * m->slots[i].price > m->slots[best].sold * m->slots[best].price) best = i;
    return best;
}

int main(void) {
    printf("Vending machine FSM [%s]\n", NEPTUN);
    Machine m;
    init_machine(&m);
    int start_float = float_total(&m);
    printf("start float %d, exact change only: %d\n", start_float, exact_change_only(&m));
    Event script[] = {
        {EV_COIN, 200}, {EV_SELECT, 0},
        {EV_COIN, 100}, {EV_COIN, 100}, {EV_COIN, 20}, {EV_SELECT, 1},
        {EV_COIN, 5}, {EV_COIN, 100}, {EV_SELECT, 2}, {EV_COIN, 50}, {EV_COIN, 20}, {EV_SELECT, 2},
        {EV_COIN, 200}, {EV_SELECT, 2}, {EV_CANCEL, 0},
        {EV_COIN, 50}, {EV_SERVICE_ON, 0}, {EV_COIN, 100}, {EV_SERVICE_OFF, 0},
        {EV_COIN, 200}, {EV_COIN, 100}, {EV_SELECT, 3},
        {EV_COIN, 50}, {EV_COIN, 20}, {EV_SELECT, 4},
        {EV_COIN, 200}, {EV_SELECT, 4}
    };
    run_script(&m, script, (int)(sizeof(script) / sizeof(script[0])));
    printf("sales:\n");
    for (int i = 0; i < 5; i++)
        printf("  %-7s price %3d sold %d stock %d\n", m.slots[i].name, m.slots[i].price, m.slots[i].sold, m.slots[i].stock);
    printf("cash taken %d, float now %d (start %d)\n", m.cash_taken, float_total(&m), start_float);
    printf("outstanding customer credit %d\n", m.credit);
    printf("float check (start + takings + credit): %s\n",
           float_total(&m) == start_float + m.cash_taken + m.credit ? "consistent" : "MISMATCH");
    printf("transitions %d, refunds %d, rejected coins %d, final state %s\n", m.transitions, m.refunds,
           m.rejected_coins, STATE_NAME[m.state]);
    printf("exact change only now: %d\n", exact_change_only(&m));
    printf("best seller by revenue: %s\n", m.slots[best_seller(&m)].name);
    Event svc_on = {EV_SERVICE_ON, 0};
    Event svc_off = {EV_SERVICE_OFF, 0};
    handle(&m, svc_on);
    restock(&m, 2, 4);
    collect_cash(&m, 3);
    handle(&m, svc_off);
    printf("after service: float %d, state %s\n", float_total(&m), STATE_NAME[m.state]);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
