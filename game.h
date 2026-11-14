/*
 * game.h - The rules of Dots and Boxes: checking moves, drawing lines,
 * giving completed boxes to players, keeping score and choosing the winner.
 */
#ifndef GAME_H
#define GAME_H

#include "board.h"

/* A move connects two dots: (row1, col1) and (row2, col2). */
typedef struct {
    int row1, col1;
    int row2, col2;
} Move;

/* The result of checking a move. */
typedef enum {
    MOVE_OK,            /* the move can be played */
    MOVE_OUT_OF_RANGE,  /* a dot is outside the grid */
    MOVE_NOT_ADJACENT,  /* the dots are not neighbors (same dot, diagonal or too far) */
    MOVE_ALREADY_DRAWN  /* the line between the two dots already exists */
} MoveStatus;

typedef struct {
    Board board;
    int scoreA;          /* boxes closed by player A */
    int scoreB;          /* boxes closed by player B */
    char currentPlayer;  /* 'A' or 'B' */
} Game;

/* Starts a new game: empty board, scores 0, player A plays first. */
void initGame(Game *game);

/* Checks a move without changing anything. */
MoveStatus validateMove(const Board *board, Move move);

/* A short explanation of why a move was rejected. */
const char *moveStatusMessage(MoveStatus status);

/*
 * Plays a move that already passed validateMove: draws the line, gives every
 * box it completes to the current player, and passes the turn to the other
 * player only if no box was completed.
 * Returns the number of boxes completed (0, 1 or 2).
 */
int playMove(Game *game, Move move);

/* Returns 1 when all boxes have been claimed. */
int isGameOver(const Game *game);

void printSeparator(void);
void printScores(const Game *game);
void printResult(const Game *game);

#endif
