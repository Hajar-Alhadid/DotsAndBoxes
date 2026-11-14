/*
 * game.c - The rules of Dots and Boxes.
 */
#include <stdio.h>
#include <stdlib.h>
#include "game.h"

#define SEPARATOR_LENGTH 78

void initGame(Game *game) {
    initBoard(&game->board);
    game->scoreA = 0;
    game->scoreB = 0;
    game->currentPlayer = 'A';
}

static int dotInRange(int row, int col) {
    return row >= 0 && row < DOT_ROWS && col >= 0 && col < DOT_COLS;
}

static int smaller(int a, int b) {
    return a < b ? a : b;
}

/*
 * Two dots can be connected only if they are neighbors:
 *  - same row and columns differ by 1    -> horizontal line
 *  - same column and rows differ by 1    -> vertical line
 * The dots can be given in either order (0 3 0 4 and 0 4 0 3 are the same line).
 */
MoveStatus validateMove(const Board *board, Move move) {
    if (!dotInRange(move.row1, move.col1) || !dotInRange(move.row2, move.col2)) {
        return MOVE_OUT_OF_RANGE;
    }
    if (move.row1 == move.row2 && abs(move.col1 - move.col2) == 1) {
        int col = smaller(move.col1, move.col2);
        return board->hLines[move.row1][col] ? MOVE_ALREADY_DRAWN : MOVE_OK;
    }
    if (move.col1 == move.col2 && abs(move.row1 - move.row2) == 1) {
        int row = smaller(move.row1, move.row2);
        return board->vLines[row][move.col1] ? MOVE_ALREADY_DRAWN : MOVE_OK;
    }
    return MOVE_NOT_ADJACENT;
}

const char *moveStatusMessage(MoveStatus status) {
    switch (status) {
    case MOVE_OK:
        return "Valid move.";
    case MOVE_OUT_OF_RANGE:
        return "Rows must be between 0 and 4, and columns between 0 and 5.";
    case MOVE_NOT_ADJACENT:
        return "The two dots must be next to each other, horizontally or vertically.";
    case MOVE_ALREADY_DRAWN:
        return "That line is already drawn.";
    }
    return "Unknown error.";
}

/* Gives box (row, col) to the current player if the box exists,
   nobody owns it yet, and all 4 of its sides are now drawn. */
static int claimIfComplete(Game *game, int row, int col) {
    Board *board = &game->board;

    if (row < 0 || row >= BOX_ROWS || col < 0 || col >= BOX_COLS) {
        return 0;  /* the line is on the edge, so there is no box on this side */
    }
    if (board->owner[row][col] != NO_OWNER || !isBoxComplete(board, row, col)) {
        return 0;
    }
    board->owner[row][col] = game->currentPlayer;
    if (game->currentPlayer == 'A') {
        game->scoreA++;
    } else {
        game->scoreB++;
    }
    return 1;
}

/*
 * A line can only complete the (at most) 2 boxes it touches, so only those
 * are checked instead of the whole board.
 * Complexity: O(1), since it checks at most 2 boxes of 4 sides each.
 */
int playMove(Game *game, Move move) {
    int completed = 0;

    if (move.row1 == move.row2) {
        /* Horizontal line: the boxes above and below it. */
        int row = move.row1;
        int col = smaller(move.col1, move.col2);
        game->board.hLines[row][col] = 1;
        completed += claimIfComplete(game, row - 1, col);
        completed += claimIfComplete(game, row, col);
    } else {
        /* Vertical line: the boxes to its left and right. */
        int row = smaller(move.row1, move.row2);
        int col = move.col1;
        game->board.vLines[row][col] = 1;
        completed += claimIfComplete(game, row, col - 1);
        completed += claimIfComplete(game, row, col);
    }

    /* A player who completes a box plays again. */
    if (completed == 0) {
        game->currentPlayer = (game->currentPlayer == 'A') ? 'B' : 'A';
    }
    return completed;
}

int isGameOver(const Game *game) {
    return game->scoreA + game->scoreB == TOTAL_BOXES;
}

void printSeparator(void) {
    int i;
    for (i = 0; i < SEPARATOR_LENGTH; i++) {
        putchar('*');
    }
    putchar('\n');
}

void printScores(const Game *game) {
    printf("Player A score: %d\n", game->scoreA);
    printf("Player B score: %d\n", game->scoreB);
}

void printResult(const Game *game) {
    printf("Game over! All %d boxes have been claimed.\n", TOTAL_BOXES);
    printScores(game);
    if (game->scoreA > game->scoreB) {
        printf("Player A wins!\n");
    } else if (game->scoreB > game->scoreA) {
        printf("Player B wins!\n");
    } else {
        printf("It's a tie!\n");
    }
}
