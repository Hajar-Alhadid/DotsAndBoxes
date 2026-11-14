/*
 * input.c - Reading a player's move from the keyboard.
 */
#include <stdio.h>
#include <string.h>
#include "input.h"

#define LINE_SIZE 128

/*
 * The whole line is read with fgets and then parsed with sscanf.
 * With scanf directly, bad input such as letters would stay stuck in the
 * input and be read again forever.
 */
InputStatus readMove(char player, Move *move) {
    char line[LINE_SIZE];
    char extra;

    printf("Player %c's turn. Enter the row and column of the first dot "
           "(e.g., A0 -> 0 0) and second dot:\n", player);
    fflush(stdout);

    if (fgets(line, sizeof line, stdin) == NULL) {
        return INPUT_END;
    }

    /* If the line was longer than the buffer, throw away the rest of it. */
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    /* Exactly 4 numbers: anything else on the line makes the input invalid. */
    if (sscanf(line, "%d %d %d %d %c", &move->row1, &move->col1,
               &move->row2, &move->col2, &extra) != 4) {
        return INPUT_BAD_FORMAT;
    }
    return INPUT_OK;
}
