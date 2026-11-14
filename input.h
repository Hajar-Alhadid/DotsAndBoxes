/*
 * input.h - Reading a player's move from the keyboard.
 */
#ifndef INPUT_H
#define INPUT_H

#include "game.h"

typedef enum {
    INPUT_OK,          /* 4 numbers were read into the move */
    INPUT_BAD_FORMAT,  /* the line was not exactly 4 numbers */
    INPUT_END          /* no more input (end of file or read error) */
} InputStatus;

/* Asks the player for a move and reads one line: row1 col1 row2 col2. */
InputStatus readMove(char player, Move *move);

#endif
