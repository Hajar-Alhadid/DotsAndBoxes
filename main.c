/*
 * main.c - Dots and Boxes on a 4 x 5 grid of boxes.
 *   Sprint 1: two players (A and B) take turns until every box is claimed.
 *   Sprint 2: one player (A) can also play against the hard-level bot (B).
 *   Sprint 3: two players can play on two different machines over the network.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "board.h"
#include "game.h"
#include "input.h"
#include "bot.h"
#include "net.h"

#define BOT_PLAYER 'B'
#define NO_BOT ' '
#define IP_SIZE 64

/*
 * Reads moves from the keyboard until a valid one is entered.
 * Returns 1 with the move, or 0 if the input ended.
 */
static int readValidMove(const Game *game, Move *move) {
    for (;;) {
        InputStatus input = readMove(game->currentPlayer, move);
        MoveStatus status;

        if (input == INPUT_END) {
            return 0;
        }
        if (input == INPUT_BAD_FORMAT) {
            printf("Invalid input: enter four numbers separated by spaces, e.g. 0 0 0 1\n");
            continue;
        }
        status = validateMove(&game->board, *move);
        if (status != MOVE_OK) {
            printf("Invalid move: %s Try again.\n", moveStatusMessage(status));
            continue;
        }
        return 1;
    }
}

static void printTurnResult(const Game *game) {
    printSeparator();
    printScores(game);
    printSeparator();
}

/*
 * Sprint 3: a two-player game where each player is on a different machine.
 * The host is Player A and the player who joins is Player B. Both programs
 * keep their own copy of the board and play every move on it, so the two
 * boards stay the same. A move from the network is checked with
 * validateMove too, like any other move.
 */
static int playOverNetwork(void) {
    Connection conn;
    Game game;
    char me, other;
    int choice;

    initGame(&game);
    if (readChoice("Do you want to:\n"
                   "  1. Host a game (you will be Player A)\n"
                   "  2. Join a game (you will be Player B)\n"
                   "Your choice (1 or 2): ", 1, 2, &choice) == INPUT_END) {
        printf("\nNo more input. Exiting the game.\n");
        return 0;
    }

    if (choice == 1) {
        me = 'A';
        if (netHost(&conn, NET_PORT) != 0) {
            return 1;
        }
    } else {
        char ip[IP_SIZE];
        me = 'B';
        do {
            if (readWord("Enter the host's IP address: ", ip, IP_SIZE) == INPUT_END) {
                printf("\nNo more input. Exiting the game.\n");
                return 0;
            }
        } while (netJoin(&conn, ip, NET_PORT) != 0);
    }
    other = (me == 'A') ? 'B' : 'A';
    printf("Connected! You are Player %c. Player A plays first.\n", me);

    while (!isGameOver(&game)) {
        Move move;

        printBoard(&game.board);

        if (game.currentPlayer == me) {
            if (!readValidMove(&game, &move)) {
                printf("\nNo more input. Leaving the game.\n");
                netClose(&conn);
                return 0;
            }
            if (netSendMove(&conn, move) != 0) {
                printf("Lost the connection to Player %c.\n", other);
                netClose(&conn);
                return 1;
            }
        } else {
            printf("Waiting for Player %c to play...\n", other);
            fflush(stdout);
            if (netReceiveMove(&conn, &move) != 0) {
                printf("Player %c left the game.\n", other);
                netClose(&conn);
                return 0;
            }
            if (validateMove(&game.board, move) != MOVE_OK) {
                printf("Player %c sent a move that is not valid. Ending the game.\n", other);
                netClose(&conn);
                return 1;
            }
            printf("Player %c plays: %d %d %d %d\n", other,
                   move.row1, move.col1, move.row2, move.col2);
        }

        playMove(&game, move);
        printTurnResult(&game);
    }

    printBoard(&game.board);
    printSeparator();
    printResult(&game);
    if ((me == 'A' && game.scoreA > game.scoreB) || (me == 'B' && game.scoreB > game.scoreA)) {
        printf("You win!\n");
    } else if (game.scoreA != game.scoreB) {
        printf("You lose. Better luck next time.\n");
    }
    printSeparator();
    netClose(&conn);
    return 0;
}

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
                   "  3. Two players over the network\n"
                   "Your choice (1, 2 or 3): ", 1, 3, &choice) == INPUT_END) {
        printf("\nNo more input. Exiting the game.\n");
        return 0;
    }
    if (choice == 3) {
        return playOverNetwork();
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

        printBoard(&game.board);

        if (game.currentPlayer == bot) {
            MoveStatus status;

            move = chooseBotMove(&game.board);
            printf("Player %c's turn (bot). The bot plays: %d %d %d %d\n",
                   bot, move.row1, move.col1, move.row2, move.col2);
            /* The bot only picks undrawn lines, but check it like any move. */
            status = validateMove(&game.board, move);
            if (status != MOVE_OK) {
                printf("Bot error: %s\n", moveStatusMessage(status));
                return 1;
            }
        } else if (!readValidMove(&game, &move)) {
            printf("\nNo more input. Exiting the game.\n");
            return 0;
        }

        playMove(&game, move);
        printTurnResult(&game);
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
