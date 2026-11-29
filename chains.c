/*
 * chains.c - Endgame analysis with chains and loops.
 */
#include <string.h>
#include "chains.h"
#include "lines.h"

int findComponents(const Board *board, Component comps[]) {
    int visited[TOTAL_BOXES] = {0};
    int stack[TOTAL_BOXES];
    int count = 0, box;

    /* A simple endgame needs every unclaimed box to have exactly 2 sides. */
    for (box = 0; box < TOTAL_BOXES; box++) {
        if (!isBoxOwned(board, box) && sidesDrawn(board, box) != 2) {
            return -1;
        }
    }

    for (box = 0; box < TOTAL_BOXES; box++) {
        int top = 0, length = 0, ends = 0;
        int endLine = NO_LINE, innerLine = NO_LINE;

        if (isBoxOwned(board, box) || visited[box]) {
            continue;
        }
        /* Walk through all boxes joined to this one by undrawn lines. */
        visited[box] = 1;
        stack[top++] = box;
        while (top > 0) {
            int cur = stack[--top], lines[4], i;
            length++;
            linesOfBox(cur, lines);
            for (i = 0; i < 4; i++) {
                int next;
                if (isLineDrawn(board, lines[i])) {
                    continue;
                }
                next = otherBox(lines[i], cur);
                if (next == NO_BOX) {
                    ends++;                 /* an open end on the edge of the grid */
                    endLine = lines[i];
                } else {
                    innerLine = lines[i];   /* a line between two boxes of the component */
                    if (!visited[next]) {
                        visited[next] = 1;
                        stack[top++] = next;
                    }
                }
            }
        }

        comps[count].length = length;
        comps[count].isLoop = (ends == 0);
        if (ends == 0) {
            comps[count].openLine = innerLine;
        } else if (length == 2) {
            /* Open a 2-chain in the middle: this way the opponent cannot
               keep control by leaving us the 2 boxes (see openValue). */
            comps[count].openLine = innerLine;
        } else {
            comps[count].openLine = endLine;
        }
        count++;
    }
    return count;
}

/* ---- Exact endgame solver ---- */

/*
 * memo[mask] is the value of the set of components in `mask`. It is valid
 * only if stamp[mask] == gRound, so starting a new problem just means
 * gRound++ instead of clearing the whole table.
 */
static signed char memo[1 << MAX_COMPONENTS];
static unsigned short stamp[1 << MAX_COMPONENTS];
static unsigned short gRound = 0;
static const Component *gComps;                /* the components being solved */
static int gOrder[MAX_COMPONENTS];             /* their indexes, sorted by kind */
static int gCount;

static int sameKind(const Component *a, const Component *b) {
    return a->length == b->length && a->isLoop == b->isLoop;
}

static int maxInt(int a, int b) {
    return a > b ? a : b;
}

/*
 * Value for the opener when it opens component `c`, given that the rest of
 * the components are worth `rest` to whoever has to open next.
 * The opponent chooses the better of:
 *   - take all n boxes, then open the next component:   n + rest
 *   - keep control: take all but 2 boxes of a chain (or all but 4 of a loop),
 *     leaving them to us, so that WE must open next:     n - 4 - rest  (chain)
 *                                                         n - 8 - rest  (loop)
 *     This is not possible for chains of 1 or 2 boxes (a 2-chain is opened
 *     in the middle).
 */
static int openValue(const Component *c, int rest) {
    int n = c->length;
    int opponent = n + rest;
    if (c->isLoop) {
        opponent = maxInt(opponent, n - 8 - rest);
    } else if (n >= 3) {
        opponent = maxInt(opponent, n - 4 - rest);
    }
    return -opponent;
}

/* Best value for the player to open next, when `mask` says which components are left. */
static int solve(unsigned mask) {
    int i, best = -1000;
    if (mask == 0) {
        return 0;
    }
    if (stamp[mask] == gRound) {
        return memo[mask];
    }
    for (i = 0; i < gCount; i++) {
        int value;
        if (!(mask & (1u << i))) {
            continue;
        }
        /* Opening one of two equal components gives the same result: try only the first. */
        if (i > 0 && (mask & (1u << (i - 1)))
                && sameKind(&gComps[gOrder[i]], &gComps[gOrder[i - 1]])) {
            continue;
        }
        value = openValue(&gComps[gOrder[i]], solve(mask & ~(1u << i)));
        if (value > best) {
            best = value;
        }
    }
    memo[mask] = (signed char) best;
    stamp[mask] = gRound;
    return best;
}

/* Sort key: chains before loops, then shorter first, so equal kinds are neighbors. */
static int kindKey(const Component *c) {
    return c->isLoop * 100 + c->length;
}

int endgameValue(const Component comps[], int count, int *bestIndex) {
    int i, j, best = -1000;
    unsigned full;

    *bestIndex = -1;
    if (count <= 0) {
        return 0;
    }

    /* Insertion sort of the indexes (count is at most 20). */
    for (i = 0; i < count; i++) {
        int key = i;
        for (j = i - 1; j >= 0 && kindKey(&comps[gOrder[j]]) > kindKey(&comps[key]); j--) {
            gOrder[j + 1] = gOrder[j];
        }
        gOrder[j + 1] = key;
    }
    gComps = comps;
    gCount = count;
    gRound++;
    if (gRound == 0) {
        /* The counter wrapped around: clear the stamps once, then start at 1. */
        memset(stamp, 0, sizeof stamp);
        gRound = 1;
    }

    full = (1u << count) - 1;
    for (i = 0; i < count; i++) {
        int value = openValue(&comps[gOrder[i]], solve(full & ~(1u << i)));
        if (value > best) {
            best = value;
            *bestIndex = gOrder[i];
        }
    }
    return best;
}
