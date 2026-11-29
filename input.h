/*
 * input.h - Reading the player's choices and moves from the keyboard.
 */
#ifndef INPUT_H
#define INPUT_H

#include "game.h"

typedef enum {
    INPUT_OK,          /* the input was read */
    INPUT_BAD_FORMAT,  /* the line was not exactly 4 numbers */
    INPUT_END          /* no more input (end of file or read error) */
} InputStatus;

/* Asks the player for a move and reads one line: row1 col1 row2 col2. */
InputStatus readMove(char player, Move *move);

/* Shows `prompt` and reads a number from min to max, asking again until the
   answer is valid. Returns INPUT_OK or INPUT_END. */
InputStatus readChoice(const char *prompt, int min, int max, int *choice);

#endif
