/*
 * lines.h - Helpers that let the bot look at the board one line or one box
 * at a time.
 *
 * Every line gets a number from 0 to TOTAL_LINES - 1:
 *   0  .. 24  horizontal lines: line r*BOX_COLS + c joins dot (r,c) to (r,c+1)
 *   25 .. 48  vertical lines:   line H_LINES + r*DOT_COLS + c joins (r,c) to (r+1,c)
 * Every box gets a number from 0 to TOTAL_BOXES - 1: box (r,c) is r*BOX_COLS + c.
 *
 * All functions here are O(1): a line touches at most 2 boxes and a box has 4 sides.
 */
#ifndef LINES_H
#define LINES_H

#include "board.h"
#include "game.h"

#define H_LINES (DOT_ROWS * BOX_COLS)    /* 25 horizontal lines */
#define V_LINES (BOX_ROWS * DOT_COLS)    /* 24 vertical lines */
#define TOTAL_LINES (H_LINES + V_LINES)  /* 49 lines */
#define NO_BOX (-1)                      /* "there is no box on this side" */
#define NO_LINE (-1)

/* Returns 1 if the line is already drawn. */
int isLineDrawn(const Board *board, int line);

/* The 2 boxes touching a line (above/below or left/right). A line on the
   edge of the grid has only one box; the missing one is NO_BOX. */
void boxesOfLine(int line, int boxes[2]);

/* The box on the other side of `line` from `box`, or NO_BOX. */
int otherBox(int line, int box);

/* The 4 sides of a box, in the order top, bottom, left, right. */
void linesOfBox(int box, int lines[4]);

/* How many of the 4 sides of a box are drawn (0 to 4). */
int sidesDrawn(const Board *board, int box);

/* Returns 1 if somebody already owns the box. */
int isBoxOwned(const Board *board, int box);

/* Draws a line and gives every box it completes to `player`.
   Returns the number of boxes completed (0, 1 or 2). */
int drawLine(Board *board, int line, char player);

/* Returns 1 if drawing this (undrawn) line would complete a box. */
int completesBox(const Board *board, int line);

/* A "safe" line is undrawn, completes nothing, and does not give any box
   its third side (so the opponent cannot take a box right after it). */
int isSafeLine(const Board *board, int line);

/* Converts a line number to the two dots it joins. */
Move lineToMove(int line);

#endif
