/* prog_038 - Library lending system (WYEM7U)
 * Catalogue of titles with multiple copies, member records with borrowing
 * limits, loans with due dates, renewals, holds queues, overdue fines with
 * a cap, and reports on popularity and member standing. Days are integers. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define MAXT 8
#define MAXM 6
#define MAXL 64
#define MAXQ 6

typedef struct {
    char isbn[16];
    char title[32];
    int copies;
    int available;
    int times_loaned;
    int holds[MAXQ];
    int nholds;
} Title;

typedef struct {
    char name[16];
    int limit;
    int active;
    int fines_cents;
    int returned_late;
} Member;

typedef struct {
    int title;
    int member;
    int out_day;
    int due_day;
    int renewals;
    int returned_day;
} Loan;

static Title titles[MAXT];
static int ntitles;
static Member members[MAXM];
static int nmembers;
static Loan loans[MAXL];
static int nloans;

#define LOAN_DAYS 14
#define FINE_PER_DAY 25
#define FINE_CAP 500
#define MAX_RENEWALS 2

static int add_title(const char *isbn, const char *title, int copies) {
    Title *t = &titles[ntitles];
    memset(t, 0, sizeof(*t));
    strncpy(t->isbn, isbn, sizeof(t->isbn) - 1);
    strncpy(t->title, title, sizeof(t->title) - 1);
    t->copies = copies;
    t->available = copies;
    return ntitles++;
}

static int add_member(const char *name, int limit) {
    Member *m = &members[nmembers];
    memset(m, 0, sizeof(*m));
    strncpy(m->name, name, sizeof(m->name) - 1);
    m->limit = limit;
    return nmembers++;
}

static int blocked(int member) {
    return members[member].fines_cents >= 1000;
}

static int checkout(int title, int member, int day) {
    Title *t = &titles[title];
    Member *m = &members[member];
    if (blocked(member) || m->active >= m->limit) return -1;
    if (t->available == 0) return -2;
    if (t->nholds > 0 && t->holds[0] != member) return -3;
    if (t->nholds > 0) {
        memmove(t->holds, t->holds + 1, sizeof(int) * (size_t)(t->nholds - 1));
        t->nholds--;
    }
    Loan *l = &loans[nloans];
    l->title = title;
    l->member = member;
    l->out_day = day;
    l->due_day = day + LOAN_DAYS;
    l->renewals = 0;
    l->returned_day = -1;
    t->available--;
    t->times_loaned++;
    m->active++;
    return nloans++;
}

static int place_hold(int title, int member) {
    Title *t = &titles[title];
    if (t->nholds >= MAXQ) return 0;
    for (int i = 0; i < t->nholds; i++)
        if (t->holds[i] == member) return 0;
    t->holds[t->nholds++] = member;
    return 1;
}

static int renew(int loan, int day) {
    Loan *l = &loans[loan];
    if (l->returned_day >= 0 || l->renewals >= MAX_RENEWALS) return 0;
    if (titles[l->title].nholds > 0) return 0;
    if (day > l->due_day) return 0;
    l->due_day += LOAN_DAYS;
    l->renewals++;
    return 1;
}

static int fine_for(const Loan *l, int day) {
    int late = day - l->due_day;
    if (late <= 0) return 0;
    int fine = late * FINE_PER_DAY;
    return fine > FINE_CAP ? FINE_CAP : fine;
}

static int checkin(int loan, int day) {
    Loan *l = &loans[loan];
    if (l->returned_day >= 0) return 0;
    l->returned_day = day;
    titles[l->title].available++;
    members[l->member].active--;
    int fine = fine_for(l, day);
    if (fine > 0) {
        members[l->member].fines_cents += fine;
        members[l->member].returned_late++;
    }
    return fine;
}

static void pay(int member, int cents) {
    members[member].fines_cents -= cents;
    if (members[member].fines_cents < 0) members[member].fines_cents = 0;
}

static void outstanding(int day) {
    printf("outstanding loans on day %d:\n", day);
    for (int i = 0; i < nloans; i++) {
        Loan *l = &loans[i];
        if (l->returned_day >= 0) continue;
        printf("  %-10s %-24s due %3d%s\n", members[l->member].name, titles[l->title].title, l->due_day,
               day > l->due_day ? "  OVERDUE" : "");
    }
}

static void member_report(void) {
    printf("members:\n");
    for (int i = 0; i < nmembers; i++) {
        Member *m = &members[i];
        printf("  %-10s active %d/%d fines %d.%02d late returns %d %s\n", m->name, m->active, m->limit,
               m->fines_cents / 100, m->fines_cents % 100, m->returned_late, blocked(i) ? "[BLOCKED]" : "");
    }
}

static void popularity(void) {
    int order[MAXT];
    for (int i = 0; i < ntitles; i++) order[i] = i;
    for (int i = 1; i < ntitles; i++) {
        int k = order[i];
        int j = i - 1;
        while (j >= 0 && titles[order[j]].times_loaned < titles[k].times_loaned) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = k;
    }
    printf("popularity:\n");
    for (int i = 0; i < ntitles; i++) {
        Title *t = &titles[order[i]];
        printf("  %2d loans  %d/%d available  holds %d  %s\n", t->times_loaned, t->available, t->copies, t->nholds,
               t->title);
    }
}

static double average_loan_length(void) {
    int total = 0;
    int count = 0;
    for (int i = 0; i < nloans; i++) {
        if (loans[i].returned_day < 0) continue;
        total += loans[i].returned_day - loans[i].out_day;
        count++;
    }
    return count ? (double)total / count : 0.0;
}

static int overdue_count(int day) {
    int c = 0;
    for (int i = 0; i < nloans; i++)
        if (loans[i].returned_day < 0 && day > loans[i].due_day) c++;
    return c;
}

static int total_fines(void) {
    int t = 0;
    for (int i = 0; i < nmembers; i++) t += members[i].fines_cents;
    return t;
}

int main(void) {
    printf("Library lending system [%s]\n", NEPTUN);
    int sicp = add_title("0262510871", "SICP", 2);
    int clrs = add_title("0262046305", "Introduction to Algorithms", 1);
    int tcp = add_title("0201633469", "TCP/IP Illustrated", 1);
    int crypto = add_title("0470474246", "Cryptography Engineering", 3);
    int ghidra = add_title("1718501021", "The Ghidra Book", 1);

    int ana = add_member("ana", 3);
    int ben = add_member("ben", 2);
    int csilla = add_member("csilla", 4);
    int dani = add_member("dani", 1);

    int l1 = checkout(clrs, ana, 1);
    int l2 = checkout(sicp, ben, 1);
    int l3 = checkout(crypto, csilla, 2);
    int l4 = checkout(ghidra, csilla, 2);
    printf("dani borrows CLRS while out: %d\n", checkout(clrs, dani, 3));
    int hold_dani = place_hold(clrs, dani);
    int hold_ben = place_hold(clrs, ben);
    printf("dani holds CLRS: %d, ben holds CLRS: %d (queue order: dani, ben)\n", hold_dani, hold_ben);
    int l5 = checkout(tcp, dani, 3);
    printf("dani second book (limit 1): %d\n", checkout(sicp, dani, 4));
    printf("renew ana CLRS with holds queued: %d\n", renew(l1, 10));
    int r1 = renew(l4, 12);
    int r2 = renew(l4, 20);
    int r3 = renew(l4, 40);
    printf("renew csilla ghidra on day 12: %d, day 20: %d, day 40 (after due): %d\n", r1, r2, r3);
    outstanding(20);

    printf("ana returns CLRS on day 25, fine %d cents\n", checkin(l1, 25));
    printf("ben tries CLRS (dani is first in queue): %d\n", checkout(clrs, ben, 25));
    printf("dani returns TCP/IP on day 30, fine %d cents\n", checkin(l5, 30));
    int l6 = checkout(clrs, dani, 30);
    printf("dani gets CLRS: loan %d\n", l6);
    printf("ben returns SICP on day 70, fine %d cents (capped)\n", checkin(l2, 70));
    int fine3 = checkin(l3, 45);
    int fine4 = checkin(l4, 45);
    printf("csilla returns both on day 45: %d + %d cents\n", fine3, fine4);
    printf("ben tries another book while fines are %d: %d\n", members[ben].fines_cents, checkout(sicp, ben, 71));
    pay(ben, 500);
    printf("after paying 5.00, ben borrows: %d\n", checkout(sicp, ben, 72));
    outstanding(72);
    printf("overdue on day 72: %d, total unpaid fines: %d cents\n", overdue_count(72), total_fines());
    member_report();
    popularity();
    printf("average completed loan length: %.1f days\n", average_loan_length());
    printf("done [%s]\n", NEPTUN);
    return 0;
}
