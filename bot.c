/*
 * bot.c - The hard-level bot.
 *
 * Notation used in the complexity notes:
 *   L = number of lines (49), B = number of boxes (20),
 *   s = number of safe lines left, k = number of chains and loops.
 *
 * The bot never changes the real board: it works on copies (a Board is a
 * small struct, so copying it is cheap) and only returns the chosen move.
 */
#include <stdlib.h>
#include <stdint.h>
#include "bot.h"
#include "lines.h"
#include "chains.h"

#define SIM_PLAYER 'B'               /* owner letter used on the bot's scratch boards */
#define SEARCH_SAFE_LIMIT 16         /* search when at most this many safe lines are left */
#define SEARCH_NODE_LIMIT 200000L    /* give up the search after this many positions */
#define INF 1000

/* ---------------------------------------------------------------- helpers */

/* Puts every safe line in out[] and returns how many there are. O(L). */
static int collectSafeLines(const Board *board, int out[]) {
    int line, count = 0;
    for (line = 0; line < TOTAL_LINES; line++) {
        if (isSafeLine(board, line)) {
            out[count++] = line;
        }
    }
    return count;
}

/* Random order, so the bot does not always play the same game. O(n). */
static void shuffle(int a[], int n) {
    int i;
    for (i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = a[i];
        a[i] = a[j];
        a[j] = tmp;
    }
}

/* A line that completes a box right now, or NO_LINE. O(L). */
static int findCapturableLine(const Board *board) {
    int line;
    for (line = 0; line < TOTAL_LINES; line++) {
        if (!isLineDrawn(board, line) && completesBox(board, line)) {
            return line;
        }
    }
    return NO_LINE;
}

/*
 * On a scratch board with nothing to take, draws `line` and then lets the
 * opponent take every box that becomes takeable, one after the other.
 * Only boxes next to a newly drawn line can become takeable, so it follows
 * them with a small stack instead of scanning the whole board.
 * Returns the number of boxes the opponent takes. O(B).
 */
static int boxesGivenAway(Board *board, int line) {
    int stack[2 * TOTAL_BOXES + 2], top = 0, total = 0, boxes[2], i;

    drawLine(board, line, SIM_PLAYER);
    boxesOfLine(line, boxes);
    for (i = 0; i < 2; i++) {
        if (boxes[i] != NO_BOX) {
            stack[top++] = boxes[i];
        }
    }
    while (top > 0) {
        int box = stack[--top], sides[4], missing = NO_LINE, j;
        if (isBoxOwned(board, box) || sidesDrawn(board, box) != 3) {
            continue;
        }
        linesOfBox(box, sides);
        for (j = 0; j < 4; j++) {
            if (!isLineDrawn(board, sides[j])) {
                missing = sides[j];
            }
        }
        total += drawLine(board, missing, SIM_PLAYER);
        boxesOfLine(missing, boxes);
        for (j = 0; j < 2; j++) {
            if (boxes[j] != NO_BOX) {
                stack[top++] = boxes[j];
            }
        }
    }
    return total;
}

/*
 * When every line gives boxes away: the line after which the opponent can
 * take the fewest boxes. *given (if not NULL) gets that number.
 * Complexity: O(L) lines, each simulated in O(B)  ->  O(L * B).
 */
static int leastDamagingLine(const Board *board, int *given) {
    int line, best = NO_LINE, bestGiven = INF;
    for (line = 0; line < TOTAL_LINES; line++) {
        Board copy;
        int count;
        if (isLineDrawn(board, line)) {
            continue;
        }
        copy = *board;
        count = boxesGivenAway(&copy, line);
        if (count < bestGiven) {
            bestGiven = count;
            best = line;
        }
    }
    if (given != NULL) {
        *given = bestGiven;
    }
    return best;
}

/* ------------------------------------------------------- 1. taking boxes */

typedef enum {
    PATH_END,       /* ends at the edge of the grid (an opened chain) */
    PATH_LOOP,      /* both ends can be taken (an opened loop, or 2 boxes left to us) */
    PATH_JUNCTION   /* runs into a box with 0 or 1 sides drawn */
} PathType;

typedef struct {
    int length;              /* boxes that can be taken one after the other */
    int lineCount;           /* lines needed to take all of them */
    PathType type;
    int lines[TOTAL_BOXES];  /* lines[i] takes box number i of the path */
} CapturePath;

/*
 * Starting from a box with 3 sides, follows the boxes that become takeable
 * one after the other. O(B).
 */
static void tracePath(const Board *board, int start, CapturePath *path) {
    int cur = start, prevLine = NO_LINE;

    path->length = 0;
    path->lineCount = 0;
    for (;;) {
        int lines[4], i, line = NO_LINE, next, sides;

        /* The undrawn side of `cur` that we did not come from. */
        linesOfBox(cur, lines);
        for (i = 0; i < 4; i++) {
            if (!isLineDrawn(board, lines[i]) && lines[i] != prevLine) {
                line = lines[i];
                break;
            }
        }
        path->lines[path->lineCount++] = line;
        path->length++;

        next = otherBox(line, cur);
        if (next == NO_BOX) {
            path->type = PATH_END;
            return;
        }
        sides = sidesDrawn(board, next);
        if (sides == 3) {               /* the same line also takes `next` */
            path->length++;
            path->type = PATH_LOOP;
            return;
        }
        if (sides != 2) {
            path->type = PATH_JUNCTION;
            return;
        }
        prevLine = line;                /* `next` will have 3 sides: keep going */
        cur = next;
    }
}

/*
 * There are boxes to take. Usually the bot takes them all, but at the end
 * of a chain it may leave the last 2 boxes (4 for a loop) to the opponent by
 * drawing a different line. The opponent takes them and must then open the
 * next chain for us. This is worth it when the rest of the board is bad
 * for whoever has to open next.
 * Complexity: O(B) paths of O(B) each, plus findComponents and endgameValue.
 */
static int chooseCapture(const Board *board) {
    CapturePath path = {0}, shortest = {0};
    Component comps[MAX_COMPONENTS];
    Board after;
    int box, i, capturable = 0, found = 0, count, rest, unused;

    for (box = 0; box < TOTAL_BOXES; box++) {
        if (!isBoxOwned(board, box) && sidesDrawn(board, box) == 3) {
            capturable++;
            tracePath(board, box, &path);
            if (!found || path.length < shortest.length) {
                shortest = path;
                found = 1;
            }
        }
    }

    /* Several separate groups: take the smallest first and decide on the last one. */
    if (capturable > (shortest.type == PATH_LOOP ? 2 : 1)) {
        return shortest.lines[0];
    }

    /* One group left. What does the board look like once it is all taken? */
    after = *board;
    for (i = 0; i < shortest.lineCount; i++) {
        drawLine(&after, shortest.lines[i], SIM_PLAYER);
    }
    count = findComponents(&after, comps);
    if (count < 0) {
        return shortest.lines[0];   /* safe lines are still left: just take the boxes */
    }
    rest = endgameValue(comps, count, &unused);

    /*
     * With n boxes in the group:
     *   take all         -> n + rest          (then we must open the next chain)
     *   keep control     -> (n - 2) - 2 - rest  for a chain
     *                       (n - 4) - 4 - rest  for a loop
     * The keep-control line is drawn when exactly 2 (or 4) boxes are left.
     */
    if (shortest.type == PATH_END && shortest.length == 2 && -2 - rest > 2 + rest) {
        return shortest.lines[1];   /* the far side of the last box */
    }
    if (shortest.type == PATH_LOOP && shortest.length == 4 && -4 - rest > 4 + rest) {
        return shortest.lines[1];   /* the line in the middle of the 4 boxes */
    }
    return shortest.lines[0];
}

/* ------------------------------------------------ 2. safe-line search */

static long nodes;
static int searchAborted;

/* No safe lines left for the player to move: the endgame value for that player. */
static int terminalValue(const Board *board) {
    Component comps[MAX_COMPONENTS];
    int count = findComponents(board, comps), unused, given;

    if (count >= 0) {
        return endgameValue(comps, count, &unused);
    }
    /* Not a simple endgame: estimate by the fewest boxes we must give away. */
    leastDamagingLine(board, &given);
    return -given;
}

/*
 * Transposition table: drawing line a then b gives the same position as b
 * then a, so each position's result is saved and reused. A position is
 * identified by the set of drawn lines (a 49-bit mask), and its value does
 * not depend on how we got there. Because of alpha-beta, a saved value can
 * be exact or only a lower/upper bound.
 */
#define TT_BITS 18
#define TT_SIZE (1u << TT_BITS)

typedef enum { TT_EXACT, TT_LOWER, TT_UPPER } BoundType;

typedef struct {
    uint64_t key;          /* drawn-lines mask + 1 (0 means an empty slot) */
    signed char value;
    unsigned char bound;
} TableEntry;

static TableEntry table[TT_SIZE];

static TableEntry *tableSlot(uint64_t key) {
    return &table[(key * 0x9E3779B97F4A7C15ULL) >> (64 - TT_BITS)];
}

static uint64_t lineMask(const Board *board) {
    uint64_t mask = 0;
    int line;
    for (line = 0; line < TOTAL_LINES; line++) {
        if (isLineDrawn(board, line)) {
            mask |= (uint64_t) 1 << line;
        }
    }
    return mask;
}

/*
 * Minimax (negamax form) with alpha-beta pruning over the safe lines only.
 * Players take turns drawing safe lines; the one who has none left must
 * start giving boxes away, and terminalValue() says how bad that is.
 * `mask` is the set of drawn lines. Returns the value for the player to move.
 * Complexity: without the table O(s!) positions; with it at most O(2^s)
 * different positions (each costs O(L)), capped at SEARCH_NODE_LIMIT.
 */
static int negamax(const Board *board, uint64_t mask, int alpha, int beta) {
    int lines[TOTAL_LINES], count, i, best = -INF, alphaStart = alpha;
    uint64_t key = mask + 1;
    TableEntry *entry = tableSlot(key);

    if (entry->key == key) {
        if (entry->bound == TT_EXACT) {
            return entry->value;
        }
        if (entry->bound == TT_LOWER && entry->value > alpha) {
            alpha = entry->value;
        } else if (entry->bound == TT_UPPER && entry->value < beta) {
            beta = entry->value;
        }
        if (alpha >= beta) {
            return entry->value;
        }
    }
    if (++nodes > SEARCH_NODE_LIMIT) {
        searchAborted = 1;
        return 0;
    }

    count = collectSafeLines(board, lines);
    if (count == 0) {
        best = terminalValue(board);
        entry->key = key;
        entry->value = (signed char) best;
        entry->bound = TT_EXACT;
        return best;
    }
    for (i = 0; i < count; i++) {
        Board next = *board;
        int value;
        drawLine(&next, lines[i], SIM_PLAYER);
        value = -negamax(&next, mask | ((uint64_t) 1 << lines[i]), -beta, -alpha);
        if (searchAborted) {
            return 0;
        }
        if (value > best) {
            best = value;
        }
        if (best > alpha) {
            alpha = best;
        }
        if (alpha >= beta) {
            break;          /* the opponent will never allow this position */
        }
    }

    entry->key = key;
    entry->value = (signed char) best;
    if (best <= alphaStart) {
        entry->bound = TT_UPPER;     /* the real value may be even lower */
    } else if (best >= beta) {
        entry->bound = TT_LOWER;     /* the real value may be even higher */
    } else {
        entry->bound = TT_EXACT;
    }
    return best;
}

/* The best safe line according to the search, or NO_LINE if the search was too big. */
static int searchSafeLines(const Board *board, const int lines[], int count) {
    int i, best = -INF, bestLine = NO_LINE;
    uint64_t mask = lineMask(board);

    nodes = 0;
    searchAborted = 0;
    for (i = 0; i < count; i++) {
        Board next = *board;
        int value;
        drawLine(&next, lines[i], SIM_PLAYER);
        value = -negamax(&next, mask | ((uint64_t) 1 << lines[i]), -INF, -best);
        if (searchAborted) {
            return NO_LINE;
        }
        if (value > best) {
            best = value;
            bestLine = lines[i];
        }
    }
    return bestLine;
}

/* ------------------------------------------------------------ the bot */

static int chooseLine(const Board *board) {
    int lines[TOTAL_LINES], count, best;
    Component comps[MAX_COMPONENTS];

    /* 1. Boxes to take. */
    if (findCapturableLine(board) != NO_LINE) {
        return chooseCapture(board);
    }

    /* 2. Safe lines. */
    count = collectSafeLines(board, lines);
    if (count > 0) {
        shuffle(lines, count);
        if (count <= SEARCH_SAFE_LIMIT) {
            int line = searchSafeLines(board, lines, count);
            if (line != NO_LINE) {
                return line;
            }
        }
        return lines[0];
    }

    /* 3. No safe lines: open the best chain or loop. */
    count = findComponents(board, comps);
    if (count > 0) {
        endgameValue(comps, count, &best);
        return comps[best].openLine;
    }
    return leastDamagingLine(board, NULL);
}

Move chooseBotMove(const Board *board) {
    return lineToMove(chooseLine(board));
}
