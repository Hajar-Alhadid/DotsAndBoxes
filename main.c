/*
 * main.c - Dots and Boxes on a 4 x 5 grid of boxes.
 *   Sprint 1: two players (A and B) take turns until every box is claimed.
 *   Sprint 2: one player (A) can also play against the hard-level bot (B).
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "board.h"
#include "game.h"
#include "input.h"
#include "bot.h"

#define BOT_PLAYER 'B'
#define NO_BOT ' '

int main(void) {
    Game game;
    char bot = NO_BOT;   /* the bot's letter, or NO_BOT in a two-player game */
    int choice;

    srand((unsigned) time(NULL));
    initGame(&game);

    printf("Welcome to Dots and Boxes!\n");
    if (readChoice("Choose a mode:\n"
                   "  1. Two players\n"
                   "  2. Play against the bot\n"
                   "Your choice (1 or 2): ", 1, 2, &choice) == INPUT_END) {
        printf("\nNo more input. Exiting the game.\n");
        return 0;
    }
    if (choice == 2) {
        bot = BOT_PLAYER;
        printf("You are Player A and the bot is Player B.\n");
        if (readChoice("Who plays first?\n"
                       "  1. You\n"
                       "  2. The bot\n"
                       "Your choice (1 or 2): ", 1, 2, &choice) == INPUT_END) {
            printf("\nNo more input. Exiting the game.\n");
            return 0;
        }
        if (choice == 2) {
            game.currentPlayer = BOT_PLAYER;
        }
    }

    while (!isGameOver(&game)) {
        Move move;
        MoveStatus status;

        printBoard(&game.board);

        if (game.currentPlayer == bot) {
            move = chooseBotMove(&game.board);
            printf("Player %c's turn (bot). The bot plays: %d %d %d %d\n",
                   bot, move.row1, move.col1, move.row2, move.col2);
            /* The bot only picks undrawn lines, but check it like any move. */
            status = validateMove(&game.board, move);
            if (status != MOVE_OK) {
                printf("Bot error: %s\n", moveStatusMessage(status));
                return 1;
            }
        } else {
            InputStatus input = readMove(game.currentPlayer, &move);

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
        }

        playMove(&game, move);
        printSeparator();
        printScores(&game);
        printSeparator();
    }

    printBoard(&game.board);
    printSeparator();
    printResult(&game);
    if (bot != NO_BOT) {
        if (game.scoreA > game.scoreB) {
            printf("Congratulations, you beat the bot!\n");
        } else if (game.scoreB > game.scoreA) {
            printf("The bot wins this time.\n");
        }
    }
    printSeparator();
    return 0;
}
