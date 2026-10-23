/* prog_045 - Poker hand evaluation (WYEM7U)
 * Evaluates five-card hands into categories with tie-breaking ranks,
 * picks the best five of seven cards, enumerates all C(52,5) hands to
 * reproduce the classic category frequencies, and runs a deterministic
 * Monte Carlo equity estimate for Texas hold'em starting hands. */
#include <stdio.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

typedef enum {
    HIGH_CARD, ONE_PAIR, TWO_PAIR, THREE_KIND, STRAIGHT, FLUSH, FULL_HOUSE, FOUR_KIND, STRAIGHT_FLUSH, NUM_CATS
} Category;

static const char *CAT_NAME[NUM_CATS] = {"high card", "one pair", "two pair", "three of a kind", "straight",
                                         "flush", "full house", "four of a kind", "straight flush"};
static const char RANK_CHAR[13] = {'2', '3', '4', '5', '6', '7', '8', '9', 'T', 'J', 'Q', 'K', 'A'};
static const char SUIT_CHAR[4] = {'c', 'd', 'h', 's'};

/* card = rank * 4 + suit, rank 0 = deuce .. 12 = ace */
static int card_rank(int c) { return c / 4; }
static int card_suit(int c) { return c % 4; }

static int parse_card(const char *s) {
    int r = -1;
    int su = -1;
    for (int i = 0; i < 13; i++) if (RANK_CHAR[i] == s[0]) r = i;
    for (int i = 0; i < 4; i++) if (SUIT_CHAR[i] == s[1]) su = i;
    return (r < 0 || su < 0) ? -1 : r * 4 + su;
}

static void card_name(int c, char *out) {
    out[0] = RANK_CHAR[card_rank(c)];
    out[1] = SUIT_CHAR[card_suit(c)];
    out[2] = '\0';
}

/* returns a comparable score: category in the top bits, then up to 5 tie-break ranks */
static long evaluate5(const int *cards) {
    int count[13] = {0};
    int suits[4] = {0};
    for (int i = 0; i < 5; i++) {
        count[card_rank(cards[i])]++;
        suits[card_suit(cards[i])]++;
    }
    int flush = 0;
    for (int s = 0; s < 4; s++) if (suits[s] == 5) flush = 1;
    int straight_high = -1;
    for (int hi = 12; hi >= 4; hi--) {
        int ok = 1;
        for (int k = 0; k < 5; k++) if (!count[hi - k]) ok = 0;
        if (ok) {
            straight_high = hi;
            break;
        }
    }
    if (straight_high < 0 && count[12] && count[0] && count[1] && count[2] && count[3]) straight_high = 3;
    int order[5];
    int n = 0;
    for (int freq = 4; freq >= 1; freq--)
        for (int r = 12; r >= 0; r--)
            if (count[r] == freq) order[n++] = r;
    int pattern = count[order[0]] * 10 + (n > 1 ? count[order[1]] : 0);
    Category cat;
    if (straight_high >= 0 && flush) cat = STRAIGHT_FLUSH;
    else if (pattern == 41) cat = FOUR_KIND;
    else if (pattern == 32) cat = FULL_HOUSE;
    else if (flush) cat = FLUSH;
    else if (straight_high >= 0) cat = STRAIGHT;
    else if (pattern == 31) cat = THREE_KIND;
    else if (pattern == 22) cat = TWO_PAIR;
    else if (pattern == 21) cat = ONE_PAIR;
    else cat = HIGH_CARD;
    long score = (long)cat;
    if (cat == STRAIGHT || cat == STRAIGHT_FLUSH) {
        score = score * 16 + straight_high;
        for (int i = 1; i < 5; i++) score *= 16;
        return score;
    }
    for (int i = 0; i < 5; i++) score = score * 16 + (i < n ? order[i] : 0);
    return score;
}

static Category category_of(long score) {
    return (Category)(score >> 20);
}

static long best_of_seven(const int *seven, int *best5) {
    long best = -1;
    int pick[5];
    for (int a = 0; a < 7; a++)
        for (int b = a + 1; b < 7; b++) {
            int k = 0;
            for (int i = 0; i < 7; i++) if (i != a && i != b) pick[k++] = seven[i];
            long s = evaluate5(pick);
            if (s > best) {
                best = s;
                if (best5) memcpy(best5, pick, sizeof(pick));
            }
        }
    return best;
}

static void enumerate_all(long long *freq) {
    int h[5];
    for (int a = 0; a < 52; a++)
        for (int b = a + 1; b < 52; b++)
            for (int c = b + 1; c < 52; c++)
                for (int d = c + 1; d < 52; d++)
                    for (int e = d + 1; e < 52; e++) {
                        h[0] = a; h[1] = b; h[2] = c; h[3] = d; h[4] = e;
                        freq[category_of(evaluate5(h))]++;
                    }
}

static unsigned int rng = 99991u;

static int rand_below(int n) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (int)(rng % (unsigned)n);
}

/* heads-up equity of hole cards a,b against a random hand */
static double equity(int a, int b, int trials) {
    double wins = 0.0;
    for (int t = 0; t < trials; t++) {
        int used[52] = {0};
        used[a] = used[b] = 1;
        int draw[7];
        for (int k = 0; k < 7; k++) {
            int c;
            do { c = rand_below(52); } while (used[c]);
            used[c] = 1;
            draw[k] = c;
        }
        int mine[7] = {a, b, draw[0], draw[1], draw[2], draw[3], draw[4]};
        int theirs[7] = {draw[5], draw[6], draw[0], draw[1], draw[2], draw[3], draw[4]};
        long m = best_of_seven(mine, NULL);
        long o = best_of_seven(theirs, NULL);
        if (m > o) wins += 1.0;
        else if (m == o) wins += 0.5;
    }
    return wins / trials;
}


/* counts the unseen cards that lift a hand to at least the target category */
static int count_outs(const int *known, int n_known, Category target, int *outs_list) {
    int used[52] = {0};
    for (int i = 0; i < n_known; i++) used[known[i]] = 1;
    int n_outs = 0;
    for (int c = 0; c < 52; c++) {
        if (used[c]) continue;
        int seven[7];
        int k = 0;
        for (int i = 0; i < n_known; i++) seven[k++] = known[i];
        seven[k++] = c;
        long best = -1;
        if (k == 6) {
            /* six cards: best of the six five-card subsets */
            for (int skip = 0; skip < 6; skip++) {
                int five[5];
                int m = 0;
                for (int i = 0; i < 6; i++) if (i != skip) five[m++] = seven[i];
                long s = evaluate5(five);
                if (s > best) best = s;
            }
        } else if (k == 7) {
            best = best_of_seven(seven, NULL);
        } else {
            best = evaluate5(seven);
        }
        if (category_of(best) >= target) outs_list[n_outs++] = c;
    }
    return n_outs;
}

typedef struct {
    const char *name;
    int hole[2];
    long score;
} Player;

/* multi-way showdown on a fixed board, reporting split pots */
static void showdown(Player *pl, int n, const int *board) {
    long top = -1;
    for (int i = 0; i < n; i++) {
        int seven[7] = {pl[i].hole[0], pl[i].hole[1], board[0], board[1], board[2], board[3], board[4]};
        pl[i].score = best_of_seven(seven, NULL);
        if (pl[i].score > top) top = pl[i].score;
    }
    int winners = 0;
    for (int i = 0; i < n; i++) if (pl[i].score == top) winners++;
    char a[3], b[3];
    for (int i = 0; i < n; i++) {
        card_name(pl[i].hole[0], a);
        card_name(pl[i].hole[1], b);
        printf("  %-6s %s %s  %-16s %s\n", pl[i].name, a, b, CAT_NAME[category_of(pl[i].score)],
               pl[i].score == top ? (winners > 1 ? "splits" : "wins") : "");
    }
    printf("  pot share per winner: %.2f\n", 1.0 / winners);
}

static void show_hand(const char *label, const char **cards) {
    int h[5];
    char buf[3];
    for (int i = 0; i < 5; i++) h[i] = parse_card(cards[i]);
    long s = evaluate5(h);
    printf("  %-14s", label);
    for (int i = 0; i < 5; i++) {
        card_name(h[i], buf);
        printf(" %s", buf);
    }
    printf("  -> %-16s score %ld\n", CAT_NAME[category_of(s)], s);
}

int main(void) {
    printf("Poker hand evaluation [%s]\n", NEPTUN);
    const char *hands[][5] = {
        {"As", "Ks", "Qs", "Js", "Ts"}, {"5h", "4h", "3h", "2h", "Ah"}, {"9c", "9d", "9h", "9s", "2c"},
        {"Kd", "Kh", "Ks", "4c", "4d"}, {"2s", "7s", "9s", "Js", "Ks"}, {"5c", "4d", "3h", "2s", "Ad"},
        {"Qc", "Qd", "Qh", "8s", "3c"}, {"Jc", "Jd", "4h", "4s", "Ac"}, {"Tc", "Td", "7h", "5s", "2c"},
        {"Ac", "Qd", "9h", "6s", "3c"}
    };
    for (int i = 0; i < 10; i++) show_hand("hand", hands[i]);

    const char *seven_txt[7] = {"Ah", "Kh", "7d", "7c", "Qh", "Jh", "Th"};
    int seven[7];
    int best5[5];
    for (int i = 0; i < 7; i++) seven[i] = parse_card(seven_txt[i]);
    long s = best_of_seven(seven, best5);
    printf("best five of Ah Kh 7d 7c Qh Jh Th:");
    char buf[3];
    for (int i = 0; i < 5; i++) {
        card_name(best5[i], buf);
        printf(" %s", buf);
    }
    printf(" (%s)\n", CAT_NAME[category_of(s)]);


    const char *draw_txt[4] = {"9h", "8h", "7c", "2h"};
    const char *board_draw[5] = {"9h", "8h", "7c", "2h", "Kd"};
    int known[6];
    int outs[52];
    for (int i = 0; i < 4; i++) known[i] = parse_card(draw_txt[i]);
    known[4] = parse_card(board_draw[4]);
    known[5] = parse_card("Th");
    int n_outs = count_outs(known, 6, STRAIGHT, outs);
    printf("outs to a straight or better for Th 9h | 8h 7c 2h Kd: %d (", n_outs);
    for (int i = 0; i < n_outs; i++) {
        card_name(outs[i], buf);
        printf("%s%s", i ? " " : "", buf);
    }
    printf(")\n  river hit probability %.1f%%\n", 100.0 * n_outs / 46);

    const char *board_txt[5] = {"Ac", "Kd", "7h", "7s", "2c"};
    int board[5];
    for (int i = 0; i < 5; i++) board[i] = parse_card(board_txt[i]);
    Player table[4] = {
        {"north", {parse_card("Ah"), parse_card("Qs")}, 0},
        {"east", {parse_card("As"), parse_card("Qd")}, 0},
        {"south", {parse_card("Kh"), parse_card("Kc")}, 0},
        {"west", {parse_card("7c"), parse_card("3d")}, 0},
    };
    printf("showdown on Ac Kd 7h 7s 2c:\n");
    showdown(table, 4, board);
    Player table2[3] = {
        {"north", {parse_card("Ah"), parse_card("Qs")}, 0},
        {"east", {parse_card("As"), parse_card("Qd")}, 0},
        {"south", {parse_card("Ad"), parse_card("Js")}, 0},
    };
    printf("showdown (board kicker decides nothing: AA77K for all):\n");
    showdown(table2, 3, board);

    long long freq[NUM_CATS] = {0};
    enumerate_all(freq);
    long long total = 0;
    for (int c = 0; c < NUM_CATS; c++) total += freq[c];
    printf("all %lld five-card hands:\n", total);
    for (int c = NUM_CATS - 1; c >= 0; c--)
        printf("  %-16s %8lld  (%.4f%%)\n", CAT_NAME[c], freq[c], 100.0 * freq[c] / total);

    const char *starts[][2] = {{"As", "Ad"}, {"Ks", "Kd"}, {"As", "Ks"}, {"7h", "2c"}, {"Jh", "Th"}};
    printf("heads-up equity vs random hand (4000 deals each):\n");
    for (int i = 0; i < 5; i++)
        printf("  %s%s  %.1f%%\n", starts[i][0], starts[i][1],
               100.0 * equity(parse_card(starts[i][0]), parse_card(starts[i][1]), 4000));
    printf("done [%s]\n", NEPTUN);
    return 0;
}
