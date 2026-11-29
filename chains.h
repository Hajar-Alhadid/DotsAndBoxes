/*
 * chains.h - Endgame analysis: splitting the board into chains and loops,
 * and finding the exact best way to play them.
 *
 * Near the end of a game there are no safe lines left: every unclaimed box
 * already has exactly 2 sides drawn. The boxes then form
 *   - chains: a row of boxes open at both ends (to the edge of the grid), and
 *   - loops:  a ring of boxes with no ends.
 * Whoever draws a line inside a chain or loop "opens" it, and the opponent
 * can take all its boxes. The player who is forced to open first usually
 * loses, unless the chains are short.
 */
#ifndef CHAINS_H
#define CHAINS_H

#include "board.h"

#define MAX_COMPONENTS TOTAL_BOXES   /* at most one component per box */

typedef struct {
    int length;    /* number of boxes in the chain or loop */
    int isLoop;    /* 1 for a loop, 0 for a chain */
    int openLine;  /* the best line to draw when this component has to be opened */
} Component;

/*
 * Splits the unclaimed boxes into chains and loops.
 * Returns the number of components (0 if every box is claimed), or -1 if the
 * board is not a "simple endgame", i.e. some unclaimed box does not have
 * exactly 2 sides drawn.
 * Complexity: O(B), B = number of boxes; each box is visited once.
 */
int findComponents(const Board *board, Component comps[]);

/*
 * The exact result of the endgame for the player who must open the next
 * component: (that player's boxes) - (opponent's boxes) from now on, if both
 * sides play perfectly. *bestIndex is set to the component to open
 * (or -1 if there are none).
 * Complexity: O(2^k * k) in the worst case for k components; because equal
 * components are only tried once, it is much smaller in practice.
 */
int endgameValue(const Component comps[], int count, int *bestIndex);

#endif
