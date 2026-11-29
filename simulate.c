/*
 * simulate.c - Automatic tests for the bot (not part of the game itself).
 *
 *   1. The bot plays many games against a random player and a greedy
 *      player, going first and second. Every bot move is checked with
 *      validateMove, so an invalid or repeated move is reported.
 *   2. The bot plays against itself.
 *   3. Endgame check: in random positions with few lines left, the bot's
 *      move is compared with a brute-force search that knows the exact
 *      best result.
 *
 * Usage: ./simulate [games] [seed]
 * Exit status is 1 if the bot ever made an invalid move.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "game.h"
#include "lines.h"
#include "bot.h"

typedef enum { OPP_RANDOM, OPP_GREEDY, OPP_BOT } Opponent;

static const char *opponentName[] = { "random", "greedy", "bot" };

static int invalidMoves = 0;
static double maxMoveMs = 0, totalMoveMs = 0;
static long botMoves = 0;

/* ------------------------------------------------------------ opponents */

static int randomLine(const Board *board) {
    int lines[TOTAL_LINES], count = 0, line;
    for (line = 0; line < TOTAL_LINES; line++) {
        if (!isLineDrawn(board, line)) {
            lines[count++] = line;
        }
    }
    return lines[rand() % count];
}

/* Greedy ("medium") player: takes a box if it can, otherwise plays a random
   safe line, otherwise a random line. */
static int greedyLine(const Board *board) {
    int lines[TOTAL_LINES], count = 0, line;
    for (line = 0; line < TOTAL_LINES; line++) {
        if (!isLineDrawn(board, line) && completesBox(board, line)) {
            return line;
        }
    }
    for (line = 0; line < TOTAL_LINES; line++) {
        if (isSafeLine(board, line)) {
            lines[count++] = line;
        }
    }
    if (count > 0) {
        return lines[rand() % count];
    }
    return randomLine(board);
}

/* Asks the bot for a move and times it. */
static Move timedBotMove(const Board *board) {
    clock_t start = clock();
    Move move = chooseBotMove(board);
    double ms = 1000.0 * (double) (clock() - start) / CLOCKS_PER_SEC;
    if (ms > maxMoveMs) {
        maxMoveMs = ms;
    }
    totalMoveMs += ms;
    botMoves++;
    if (validateMove(board, move) != MOVE_OK) {
        invalidMoves++;
    }
    return move;
}

/* Plays one game; returns (bot's boxes) - (opponent's boxes). */
static int playGame(Opponent opponent, int botFirst) {
    Game game;
    char bot = botFirst ? 'A' : 'B';

    initGame(&game);
    while (!isGameOver(&game)) {
        Move move;
        if (game.currentPlayer == bot || opponent == OPP_BOT) {
            move = timedBotMove(&game.board);
            if (validateMove(&game.board, move) != MOVE_OK) {
                return 0;   /* already counted as invalid; stop this game */
            }
        } else if (opponent == OPP_RANDOM) {
            move = lineToMove(randomLine(&game.board));
        } else {
            move = lineToMove(greedyLine(&game.board));
        }
        playMove(&game, move);
    }
    return (bot == 'A') ? game.scoreA - game.scoreB : game.scoreB - game.scoreA;
}

/* -------------------------------------------- exact brute-force solver */

#define TABLE_BITS 21
#define TABLE_SIZE (1u << TABLE_BITS)
static uint64_t tableKey[TABLE_SIZE];     /* drawn-lines mask + 1 (0 = empty) */
static signed char tableValue[TABLE_SIZE];
static unsigned tableUsed = 0;

static uint64_t lineMask(const Board *board) {
    uint64_t mask = 0;
    int line;
    for (line = 0; line < TOTAL_LINES; line++) {
        if (isLineDrawn(board, line)) {
            mask |= (uint64_t) 1 << line;
        }
    }
    return mask;
}

/* Exact (my boxes - opponent's boxes) from here on for the player to move.
   The result only depends on which lines are drawn, so it is cached by that. */
static int exactValue(const Board *board) {
    uint64_t key = lineMask(board) + 1;
    unsigned slot = (unsigned) ((key * 0x9E3779B97F4A7C15ULL) >> (64 - TABLE_BITS));
    int line, best = -100, any = 0;

    while (tableKey[slot] != 0) {
        if (tableKey[slot] == key) {
            return tableValue[slot];
        }
        slot = (slot + 1) & (TABLE_SIZE - 1);
    }
    for (line = 0; line < TOTAL_LINES; line++) {
        Board next;
        int gained, value;
        if (isLineDrawn(board, line)) {
            continue;
        }
        any = 1;
        next = *board;
        gained = drawLine(&next, line, 'x');
        value = gained > 0 ? gained + exactValue(&next) : -exactValue(&next);
        if (value > best) {
            best = value;
        }
    }
    if (!any) {
        best = 0;
    }
    if (tableUsed > TABLE_SIZE / 2) {   /* keep the table from filling up */
        memset(tableKey, 0, sizeof tableKey);
        tableUsed = 0;
    }
    /* Find the slot again (the recursion may have filled the old one). */
    slot = (unsigned) ((key * 0x9E3779B97F4A7C15ULL) >> (64 - TABLE_BITS));
    while (tableKey[slot] != 0 && tableKey[slot] != key) {
        slot = (slot + 1) & (TABLE_SIZE - 1);
    }
    if (tableKey[slot] == 0) {
        tableUsed++;
    }
    tableKey[slot] = key;
    tableValue[slot] = (signed char) best;
    return best;
}

/* Value of playing `move` for the player who plays it. */
static int moveValue(const Board *board, Move move) {
    Game game;
    int gained;
    game.board = *board;
    game.scoreA = game.scoreB = 0;
    game.currentPlayer = 'A';
    gained = playMove(&game, move);
    return gained > 0 ? gained + exactValue(&game.board) : -exactValue(&game.board);
}

static int undrawnLines(const Board *board) {
    return TOTAL_LINES - __builtin_popcountll(lineMask(board));
}

/* ----------------------------------------------------------------- main */

int main(int argc, char *argv[]) {
    int games = (argc > 1) ? atoi(argv[1]) : 100;
    unsigned seed = (argc > 2) ? (unsigned) atoi(argv[2]) : (unsigned) time(NULL);
    int opp, first, i;
    int tests = 0, optimal = 0, lost = 0;

    srand(seed);
    printf("Seed %u, %d games per match-up\n\n", seed, games);
    printf("%-8s %-10s %6s %6s %6s %10s\n", "Opponent", "Bot plays", "Wins", "Losses", "Ties", "Avg margin");

    for (opp = OPP_RANDOM; opp <= OPP_GREEDY; opp++) {
        for (first = 1; first >= 0; first--) {
            int wins = 0, losses = 0, ties = 0, margin = 0;
            for (i = 0; i < games; i++) {
                int diff = playGame((Opponent) opp, first);
                margin += diff;
                if (diff > 0) wins++;
                else if (diff < 0) losses++;
                else ties++;
            }
            printf("%-8s %-10s %6d %6d %6d %10.2f\n", opponentName[opp],
                   first ? "first" : "second", wins, losses, ties, (double) margin / games);
        }
    }

    {   /* Bot against itself: count wins of the player who starts. */
        int firstWins = 0, secondWins = 0, ties = 0;
        for (i = 0; i < games; i++) {
            int diff = playGame(OPP_BOT, 1);
            if (diff > 0) firstWins++;
            else if (diff < 0) secondWins++;
            else ties++;
        }
        printf("%-8s %-10s %6d %6d %6d   (first player's wins/losses)\n",
               opponentName[OPP_BOT], "both", firstWins, secondWins, ties);
    }

    /* Endgame check: random games stopped when 12 to 16 lines are left. */
    for (i = 0; i < games; i++) {
        Game game;
        int stopAt = 12 + rand() % 5, best = -100, line, got;
        Move move;

        initGame(&game);
        while (!isGameOver(&game) && undrawnLines(&game.board) > stopAt) {
            playMove(&game, lineToMove(greedyLine(&game.board)));
        }
        if (isGameOver(&game)) {
            continue;
        }
        for (line = 0; line < TOTAL_LINES; line++) {
            if (!isLineDrawn(&game.board, line)) {
                int value = moveValue(&game.board, lineToMove(line));
                if (value > best) {
                    best = value;
                }
            }
        }
        move = timedBotMove(&game.board);
        got = moveValue(&game.board, move);
        tests++;
        if (got == best) {
            optimal++;
        } else {
            lost += best - got;
        }
    }
    printf("\nEndgame check: the bot's move was perfect in %d of %d positions"
           " (boxes lost in the others: %d)\n", optimal, tests, lost);

    printf("Bot moves: %ld, invalid: %d, average time %.3f ms, slowest %.1f ms\n",
           botMoves, invalidMoves, botMoves ? totalMoveMs / botMoves : 0.0, maxMoveMs);
    return invalidMoves > 0 ? 1 : 0;
}
