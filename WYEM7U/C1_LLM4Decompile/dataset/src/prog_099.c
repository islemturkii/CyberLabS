/* prog_099 - Text adventure engine driven by a scripted walkthrough (WYEM7U)
 * Rooms form a graph with directional exits, some locked until a flag is
 * set. A two-word parser (verb + noun, with synonyms and articles
 * skipped) feeds a command dispatcher; items can be taken, dropped, used
 * and combined; an inventory has a weight limit; a few puzzles set flags
 * that unlock exits. The game state is checksummed after every command
 * so the scripted run is reproducible, and a BFS over the room graph
 * reports the shortest route between rooms with the current locks. */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static const char NEPTUN[] = "WYEM7U";

enum { NORTH, SOUTH, EAST, WEST, UP, DOWN, NDIRS };
static const char *DIRNAME[NDIRS] = {"north", "south", "east", "west", "up", "down"};

enum { R_LOBBY, R_CORRIDOR, R_LAB, R_SERVER, R_OFFICE, R_ROOF, R_BASEMENT, NROOMS };

typedef struct {
    const char *name;
    const char *desc;
    int exit[NDIRS];
    int lock_flag[NDIRS];          /* flag index that must be set, or -1 */
    int visited;
} Room;

enum { F_BADGE_ACTIVE, F_POWER_ON, F_SAFE_OPEN, F_HATCH_OPEN, NFLAGS };

typedef struct {
    const char *name;
    const char *alias;
    int weight;
    int location;                  /* room index, -1 = carried, -2 = gone */
} Item;

enum { I_BADGE, I_LAPTOP, I_CABLE, I_NOTE, I_KEY, I_FUSE, I_LADDER, NITEMS };

static Room rooms[NROOMS] = {
    {"lobby", "A quiet lobby with a badge reader by the corridor door.", {R_CORRIDOR, -1, -1, -1, -1, -1},
     {F_BADGE_ACTIVE, -1, -1, -1, -1, -1}, 0},
    {"corridor", "A long corridor. Doors lead east and west, stairs go up and down.",
     {-1, R_LOBBY, R_LAB, R_OFFICE, R_ROOF, R_BASEMENT}, {-1, -1, -1, -1, F_HATCH_OPEN, -1}, 0},
    {"lab", "The security lab. Workstations hum softly.", {R_SERVER, -1, -1, R_CORRIDOR, -1, -1},
     {F_POWER_ON, -1, -1, -1, -1, -1}, 0},
    {"server room", "Racks of servers. A safe is bolted to the floor.", {-1, R_LAB, -1, -1, -1, -1},
     {-1, -1, -1, -1, -1, -1}, 0},
    {"office", "The professor's office. Papers everywhere.", {-1, -1, R_CORRIDOR, -1, -1, -1},
     {-1, -1, -1, -1, -1, -1}, 0},
    {"roof", "A windy roof with a view over the campus.", {-1, -1, -1, -1, -1, R_CORRIDOR},
     {-1, -1, -1, -1, -1, -1}, 0},
    {"basement", "A damp basement with the fuse box.", {-1, -1, -1, -1, R_CORRIDOR, -1}, {-1, -1, -1, -1, -1, -1},
     0},
};

static Item items[NITEMS] = {
    {"badge", "card", 1, R_LOBBY}, {"laptop", "computer", 4, R_OFFICE}, {"cable", "wire", 1, R_LAB},
    {"note", "paper", 1, R_OFFICE}, {"key", "keys", 1, R_SERVER}, {"fuse", "fuses", 1, R_BASEMENT},
    {"ladder", "steps", 6, R_BASEMENT},
};

static int flags[NFLAGS];
static int here = R_LOBBY;
static int moves = 0;
static int score = 0;
static const int CAPACITY = 7;

static int carried_weight(void) {
    int w = 0;
    for (int i = 0; i < NITEMS; i++)
        if (items[i].location == -1) w += items[i].weight;
    return w;
}

static int find_item(const char *noun) {
    for (int i = 0; i < NITEMS; i++)
        if (strcmp(noun, items[i].name) == 0 || strcmp(noun, items[i].alias) == 0) return i;
    return -1;
}

static int find_dir(const char *w) {
    static const char *shortn[NDIRS] = {"n", "s", "e", "w", "u", "d"};
    for (int d = 0; d < NDIRS; d++)
        if (strcmp(w, DIRNAME[d]) == 0 || strcmp(w, shortn[d]) == 0) return d;
    return -1;
}

static void describe(void) {
    Room *r = &rooms[here];
    printf("    [%s] %s\n", r->name, r->visited ? "(you have been here)" : r->desc);
    r->visited = 1;
    int any = 0;
    for (int i = 0; i < NITEMS; i++)
        if (items[i].location == here) {
            printf(any ? ", %s" : "    You see: %s", items[i].name);
            any = 1;
        }
    if (any) printf(".\n");
}

static void go(int d) {
    Room *r = &rooms[here];
    if (r->exit[d] < 0) {
        printf("    You cannot go %s.\n", DIRNAME[d]);
        return;
    }
    if (r->lock_flag[d] >= 0 && !flags[r->lock_flag[d]]) {
        printf("    The way %s is blocked.\n", DIRNAME[d]);
        return;
    }
    here = r->exit[d];
    moves++;
    describe();
}

static void take(int it) {
    if (it < 0 || items[it].location != here) {
        printf("    That is not here.\n");
        return;
    }
    if (carried_weight() + items[it].weight > CAPACITY) {
        printf("    The %s is too heavy to carry with everything else (%d/%d).\n", items[it].name,
               carried_weight(), CAPACITY);
        return;
    }
    items[it].location = -1;
    printf("    Taken: %s.\n", items[it].name);
}

static void drop(int it) {
    if (it < 0 || items[it].location != -1) {
        printf("    You are not carrying that.\n");
        return;
    }
    items[it].location = here;
    printf("    Dropped: %s.\n", items[it].name);
}

static void use(int it) {
    if (it < 0 || items[it].location != -1) {
        printf("    You do not have that.\n");
        return;
    }
    if (it == I_BADGE && here == R_LOBBY && !flags[F_BADGE_ACTIVE]) {
        flags[F_BADGE_ACTIVE] = 1;
        score += 10;
        printf("    The reader beeps green. The corridor door unlocks.\n");
    } else if (it == I_FUSE && here == R_BASEMENT && !flags[F_POWER_ON]) {
        flags[F_POWER_ON] = 1;
        items[it].location = -2;
        score += 20;
        printf("    You replace the fuse. Somewhere above, the lab's inner door whirs open.\n");
    } else if (it == I_KEY && here == R_SERVER && !flags[F_SAFE_OPEN]) {
        flags[F_SAFE_OPEN] = 1;
        score += 30;
        printf("    The safe opens. Inside is a USB stick labelled %s.\n", NEPTUN);
    } else if (it == I_LADDER && here == R_CORRIDOR && !flags[F_HATCH_OPEN]) {
        flags[F_HATCH_OPEN] = 1;
        items[it].location = R_CORRIDOR;
        score += 10;
        printf("    You set up the ladder under the roof hatch.\n");
    } else if (it == I_NOTE) {
        printf("    The note reads: 'spare fuses are kept in the basement'.\n");
    } else {
        printf("    Nothing happens.\n");
    }
}

static void inventory(void) {
    printf("    Carrying (%d/%d):", carried_weight(), CAPACITY);
    int any = 0;
    for (int i = 0; i < NITEMS; i++)
        if (items[i].location == -1) {
            printf(" %s", items[i].name);
            any = 1;
        }
    printf("%s\n", any ? "" : " nothing");
}

/* splits a command into verb and noun, lower-casing and skipping articles */
static void parse(const char *line, char *verb, char *noun) {
    char words[4][16];
    int n = 0, k = 0;
    for (const char *p = line;; p++) {
        if (isalpha((unsigned char)*p) && k < 15) words[n][k++] = (char)tolower((unsigned char)*p);
        else if (k) {
            words[n][k] = '\0';
            if (strcmp(words[n], "the") && strcmp(words[n], "a") && strcmp(words[n], "an") && n < 3) n++;
            k = 0;
        }
        if (!*p) break;
    }
    strcpy(verb, n > 0 ? words[0] : "");
    strcpy(noun, n > 1 ? words[1] : "");
}

static unsigned long state_hash(void) {
    unsigned long h = 5381;
    h = h * 33 + (unsigned long)here;
    for (int f = 0; f < NFLAGS; f++) h = h * 33 + (unsigned long)flags[f];
    for (int i = 0; i < NITEMS; i++) h = h * 33 + (unsigned long)(items[i].location + 3);
    return h % 1000003;
}

static void route(int from, int to) {
    int prev[NROOMS], queue[NROOMS], head = 0, tail = 0;
    for (int r = 0; r < NROOMS; r++) prev[r] = -2;
    prev[from] = -1;
    queue[tail++] = from;
    while (head < tail) {
        int u = queue[head++];
        for (int d = 0; d < NDIRS; d++) {
            int v = rooms[u].exit[d];
            if (v < 0 || prev[v] != -2) continue;
            if (rooms[u].lock_flag[d] >= 0 && !flags[rooms[u].lock_flag[d]]) continue;
            prev[v] = u;
            queue[tail++] = v;
        }
    }
    printf("    route %s -> %s: ", rooms[from].name, rooms[to].name);
    if (prev[to] == -2) {
        printf("unreachable with current locks\n");
        return;
    }
    int path[NROOMS], n = 0;
    for (int v = to; v != -1; v = prev[v]) path[n++] = v;
    for (int i = n - 1; i >= 0; i--) printf("%s%s", rooms[path[i]].name, i ? " > " : "\n");
}

static int execute(const char *line) {
    char verb[16], noun[16];
    parse(line, verb, noun);
    printf("> %s\n", line);
    int d = find_dir(verb);
    if (d >= 0) go(d);
    else if (!strcmp(verb, "go") || !strcmp(verb, "walk")) {
        d = find_dir(noun);
        if (d >= 0) go(d);
        else printf("    Go where?\n");
    } else if (!strcmp(verb, "take") || !strcmp(verb, "get")) take(find_item(noun));
    else if (!strcmp(verb, "drop")) drop(find_item(noun));
    else if (!strcmp(verb, "use") || !strcmp(verb, "insert")) use(find_item(noun));
    else if (!strcmp(verb, "read")) use(find_item(noun));
    else if (!strcmp(verb, "look")) {
        rooms[here].visited = 0;
        describe();
    } else if (!strcmp(verb, "inventory") || !strcmp(verb, "i")) inventory();
    else if (!strcmp(verb, "route")) route(here, R_ROOF);
    else if (!strcmp(verb, "quit")) return 0;
    else printf("    I do not understand '%s'.\n", verb);
    return 1;
}

int main(void) {
    printf("Text adventure [%s]\n", NEPTUN);
    describe();
    const char *script[] = {
        "north", "take the badge", "use badge", "go north", "route", "east", "north", "west", "west",
        "take laptop", "take note", "read note", "inventory", "drop laptop", "east", "down", "take fuse",
        "take ladder", "use fuse", "take ladder", "drop note", "take ladder", "up", "use ladder", "route",
        "east", "north", "use key", "take key", "use key", "south", "west", "up", "dance", "look", "inventory",
        "quit", "north",
    };
    int n = sizeof(script) / sizeof(script[0]);
    unsigned long trail = 0;
    for (int i = 0; i < n; i++) {
        if (!execute(script[i])) {
            printf("    (quit after %d commands)\n", i + 1);
            break;
        }
        trail = (trail * 131 + state_hash()) % 1000000007UL;
    }
    int visited = 0;
    for (int r = 0; r < NROOMS; r++) visited += rooms[r].visited;
    printf("final: room %s, %d moves, score %d/70, %d of %d rooms visited, state trail %lu\n", rooms[here].name,
           moves, score, visited, NROOMS, trail);
    printf("done [%s]\n", NEPTUN);
    return 0;
}
