/*
 * bot.h - the hard level bot.
 *
 * What the bot does each turn (more details in bot.c):
 * 1. If it can take boxes it takes them. Near the end it may leave the
 *    last 2 boxes (4 for a loop) to keep control (double-dealing).
 * 2. If there are safe lines it plays one. When only a few are left it
 *    tries all orders of them (minimax with alpha-beta) so the opponent
 *    runs out of safe lines first.
 * 3. If there are no safe lines it opens the chain or loop that loses
 *    the least, using the endgame solver in chains.c.
 */
#ifndef BOT_H
#define BOT_H

#include "game.h"

/* Chooses the bot's next move. The move is always valid (an undrawn line
   between two neighboring dots). The board must have at least one undrawn line. */
Move chooseBotMove(const Board *board);

#endif
