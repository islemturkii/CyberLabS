/* prog_044 - Connect Four with bitboards (WYEM7U)
 * Represents the 7x6 board as two 64-bit bitboards, detects four in a row
 * with shift-and masks, evaluates positions with a window heuristic and
 * searches with depth-limited negamax plus alpha-beta and centre-first
 * move ordering. Plays engine matches and solves small puzzles. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static const char NEPTUN[] = "WYEM7U";

#define WIDTH 7
#define HEIGHT 6
#define H1 (HEIGHT + 1)

typedef struct {
    uint64_t mine;
    uint64_t mask;
    int moves;
} Position;

static long long searched;
static const int ORDER[WIDTH] = {3, 2, 4, 1, 5, 0, 6};

static uint64_t bottom_mask(int col) {
    return (uint64_t)1 << (col * H1);
}

static uint64_t top_mask(int col) {
    return (uint64_t)1 << (HEIGHT - 1 + col * H1);
}

static int can_play(const Position *p, int col) {
    return (p->mask & top_mask(col)) == 0;
}

static void play(Position *p, int col) {
    p->mine ^= p->mask;
    p->mask |= p->mask + bottom_mask(col);
    p->moves++;
}

static int aligned(uint64_t b) {
    uint64_t m = b & (b >> H1);
    if (m & (m >> (2 * H1))) return 1;
    m = b & (b >> (H1 - 1));
    if (m & (m >> (2 * (H1 - 1)))) return 1;
    m = b & (b >> (H1 + 1));
    if (m & (m >> (2 * (H1 + 1)))) return 1;
    m = b & (b >> 1);
    if (m & (m >> 2)) return 1;
    return 0;
}

/* would playing col make the side to move win immediately? */
static int wins_now(const Position *p, int col) {
    uint64_t pos = p->mine;   /* stones of the side to move */
    pos |= (p->mask + bottom_mask(col)) & ((uint64_t)0x3F << (col * H1));
    return aligned(pos);
}

static int cell(const Position *p, int col, int row, int *owner) {
    uint64_t bit = (uint64_t)1 << (row + col * H1);
    if (!(p->mask & bit)) return 0;
    uint64_t side_to_move = p->mine;
    /* player 1 moves on even move counts */
    int owned_by_mover = (side_to_move & bit) != 0;
    int mover = (p->moves % 2 == 0) ? 1 : 2;
    *owner = owned_by_mover ? mover : 3 - mover;
    return 1;
}

static void show(const Position *p) {
    for (int row = HEIGHT - 1; row >= 0; row--) {
        printf("  |");
        for (int col = 0; col < WIDTH; col++) {
            int owner;
            printf("%c", cell(p, col, row, &owner) ? (owner == 1 ? 'X' : 'O') : '.');
        }
        printf("|\n");
    }
    printf("   0123456\n");
}

static int window_score(int mine, int theirs) {
    if (mine && theirs) return 0;
    if (mine == 3) return 5;
    if (mine == 2) return 2;
    if (theirs == 3) return -4;
    return 0;
}

/* heuristic from the point of view of the side to move */
static int evaluate(const Position *p) {
    uint64_t me = p->mine;
    uint64_t opp = p->mine ^ p->mask;
    int score = 0;
    const int dirs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (int col = 0; col < WIDTH; col++) {
        for (int row = 0; row < HEIGHT; row++) {
            for (int d = 0; d < 4; d++) {
                int ec = col + 3 * dirs[d][0];
                int er = row + 3 * dirs[d][1];
                if (ec < 0 || ec >= WIDTH || er < 0 || er >= HEIGHT) continue;
                int a = 0;
                int b = 0;
                for (int k = 0; k < 4; k++) {
                    uint64_t bit = (uint64_t)1 << ((row + k * dirs[d][1]) + (col + k * dirs[d][0]) * H1);
                    if (me & bit) a++;
                    if (opp & bit) b++;
                }
                score += window_score(a, b);
            }
        }
    }
    uint64_t centre = (uint64_t)0x3F << (3 * H1);
    score += 3 * __builtin_popcountll(me & centre) - 3 * __builtin_popcountll(opp & centre);
    return score;
}

static int negamax(const Position *p, int depth, int alpha, int beta) {
    searched++;
    if (p->moves == WIDTH * HEIGHT) return 0;
    for (int c = 0; c < WIDTH; c++)
        if (can_play(p, c) && wins_now(p, c)) return 1000 - p->moves;
    if (depth == 0) return evaluate(p);
    int best = -100000;
    for (int k = 0; k < WIDTH; k++) {
        int c = ORDER[k];
        if (!can_play(p, c)) continue;
        Position q = *p;
        play(&q, c);
        int v = -negamax(&q, depth - 1, -beta, -alpha);
        if (v > best) best = v;
        if (v > alpha) alpha = v;
        if (alpha >= beta) break;
    }
    return best;
}

static int best_move(const Position *p, int depth, int *score) {
    int best = -1;
    int best_v = -1000000;
    for (int k = 0; k < WIDTH; k++) {
        int c = ORDER[k];
        if (!can_play(p, c)) continue;
        if (wins_now(p, c)) {
            *score = 1000;
            return c;
        }
        Position q = *p;
        play(&q, c);
        int v = -negamax(&q, depth - 1, -1000000, 1000000);
        if (v > best_v) {
            best_v = v;
            best = c;
        }
    }
    *score = best_v;
    return best;
}

static int play_sequence(Position *p, const char *seq) {
    memset(p, 0, sizeof(*p));
    for (const char *s = seq; *s; s++) {
        int c = *s - '0';
        if (c < 0 || c >= WIDTH || !can_play(p, c) || wins_now(p, c)) return 0;
        play(p, c);
    }
    return 1;
}

static int match(int depth_x, int depth_o, int show_final) {
    Position p;
    memset(&p, 0, sizeof(p));
    while (p.moves < WIDTH * HEIGHT) {
        int depth = p.moves % 2 == 0 ? depth_x : depth_o;
        int score;
        int c = best_move(&p, depth, &score);
        if (wins_now(&p, c)) {
            int winner = p.moves % 2 == 0 ? 1 : 2;
            play(&p, c);
            if (show_final) show(&p);
            return winner;
        }
        play(&p, c);
    }
    if (show_final) show(&p);
    return 0;
}

/* perft: count legal move sequences of a given length; a winning move ends the game */
static long long perft(const Position *p, int depth, long long *wins_found) {
    if (depth == 0) return 1;
    long long total = 0;
    for (int c = 0; c < WIDTH; c++) {
        if (!can_play(p, c)) continue;
        if (wins_now(p, c)) {
            (*wins_found)++;
            if (depth == 1) total++;
            continue;
        }
        Position q = *p;
        play(&q, c);
        total += perft(&q, depth - 1, wins_found);
    }
    return total;
}

/* distinct positions after n plies, using a small open-addressing hash set */
#define HSIZE (1 << 20)
static uint64_t hset[HSIZE];

static int hset_insert(uint64_t key) {
    uint64_t h = (key * 0x9E3779B97F4A7C15ULL) >> 44;
    while (hset[h]) {
        if (hset[h] == key) return 0;
        h = (h + 1) & (HSIZE - 1);
    }
    hset[h] = key;
    return 1;
}

static long long distinct_positions(const Position *p, int depth) {
    if (depth == 0) return hset_insert((p->mine + p->mask) | ((uint64_t)1 << 63));
    long long added = 0;
    for (int c = 0; c < WIDTH; c++) {
        if (!can_play(p, c)) continue;
        Position q = *p;
        play(&q, c);
        added += distinct_positions(&q, depth - 1);
    }
    return added;
}

int main(void) {
    printf("Connect Four bitboards [%s]\n", NEPTUN);
    Position p;
    const char *puzzles[] = {"3344", "33224455", "0101010", "3232", "334455"};
    for (int i = 0; i < 5; i++) {
        if (!play_sequence(&p, puzzles[i])) {
            printf("sequence %s is invalid or already finished\n", puzzles[i]);
            continue;
        }
        searched = 0;
        int score;
        int c = best_move(&p, 6, &score);
        printf("position after %s (%d moves): best column %d score %d (%lld nodes)\n", puzzles[i], p.moves, c,
               score, searched);
        show(&p);
    }
    Position empty;
    memset(&empty, 0, sizeof(empty));
    printf("perft (move sequences by depth):");
    for (int d = 1; d <= 7; d++) {
        long long w = 0;
        printf(" %lld", perft(&empty, d, &w));
    }
    printf("\ndistinct positions by ply:");
    for (int d = 1; d <= 6; d++) {
        memset(hset, 0, sizeof(hset));
        printf(" %lld", distinct_positions(&empty, d));
    }
    printf("\n");
    printf("engine matches (depth X vs depth O):\n");
    int depths[][2] = {{2, 2}, {4, 2}, {2, 4}, {5, 3}, {6, 6}};
    for (int i = 0; i < 5; i++) {
        searched = 0;
        int w = match(depths[i][0], depths[i][1], i == 4);
        printf("  depth %d vs %d -> %s (%lld nodes)\n", depths[i][0], depths[i][1],
               w == 1 ? "X wins" : (w == 2 ? "O wins" : "draw"), searched);
    }
    printf("done [%s]\n", NEPTUN);
    return 0;
}
