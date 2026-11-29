/*
 * bot.h - The hard-level bot.
 *
 * Strategy, in order (see bot.c for details):
 *   1. Boxes to take   -> take them, but keep control near the end of the
 *                         game by leaving the last 2 (or 4) boxes when that
 *                         wins more ("double-dealing").
 *   2. Safe lines left -> play a safe line. When few are left, search all
 *                         orders of the remaining safe lines (minimax with
 *                         alpha-beta) so that the OPPONENT runs out first.
 *   3. No safe lines   -> open the chain or loop that loses the least,
 *                         using the exact endgame solver in chains.c.
 */
#ifndef BOT_H
#define BOT_H

#include "game.h"

/* Chooses the bot's next move. The move is always valid (an undrawn line
   between two neighboring dots). The board must have at least one undrawn line. */
Move chooseBotMove(const Board *board);

#endif
