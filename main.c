/*
 * main.c - Dots and Boxes, Sprint 1: two players (A and B) take turns on a
 * 4 x 5 grid of boxes until every box is claimed.
 */
#include <stdio.h>
#include "board.h"
#include "game.h"
#include "input.h"

int main(void) {
    Game game;
    initGame(&game);

    while (!isGameOver(&game)) {
        Move move;
        InputStatus input;
        MoveStatus status;

        printBoard(&game.board);
        input = readMove(game.currentPlayer, &move);

        if (input == INPUT_END) {
            printf("\nNo more input. Exiting the game.\n");
            return 0;
        }
        if (input == INPUT_BAD_FORMAT) {
            printf("Invalid input: enter four numbers separated by spaces, e.g. 0 0 0 1\n");
            continue;
        }

        status = validateMove(&game.board, move);
        if (status != MOVE_OK) {
            printf("Invalid move: %s Try again.\n", moveStatusMessage(status));
            continue;
        }

        playMove(&game, move);
        printSeparator();
        printScores(&game);
        printSeparator();
    }

    printBoard(&game.board);
    printSeparator();
    printResult(&game);
    printSeparator();
    return 0;
}
