/*
 * input.c - Reading the player's choices and moves from the keyboard.
 */
#include <stdio.h>
#include <string.h>
#include "input.h"

#define LINE_SIZE 128

/*
 * The whole line is read with fgets and then parsed with sscanf.
 * With scanf directly, bad input such as letters would stay stuck in the
 * input and be read again forever.
 * Returns 0 at the end of the input.
 */
static int readLine(char line[], int size) {
    if (fgets(line, size, stdin) == NULL) {
        return 0;
    }
    /* If the line was longer than the buffer, throw away the rest of it. */
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    return 1;
}

InputStatus readMove(char player, Move *move) {
    char line[LINE_SIZE];
    char extra;

    printf("Player %c's turn. Enter the row and column of the first dot "
           "(e.g., A0 -> 0 0) and second dot:\n", player);
    fflush(stdout);

    if (!readLine(line, sizeof line)) {
        return INPUT_END;
    }

    /* Exactly 4 numbers: anything else on the line makes the input invalid. */
    if (sscanf(line, "%d %d %d %d %c", &move->row1, &move->col1,
               &move->row2, &move->col2, &extra) != 4) {
        return INPUT_BAD_FORMAT;
    }
    return INPUT_OK;
}

InputStatus readChoice(const char *prompt, int min, int max, int *choice) {
    char line[LINE_SIZE];
    char extra;

    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!readLine(line, sizeof line)) {
            return INPUT_END;
        }
        if (sscanf(line, "%d %c", choice, &extra) == 1
                && *choice >= min && *choice <= max) {
            return INPUT_OK;
        }
        printf("Please enter a number from %d to %d.\n", min, max);
    }
}

InputStatus readWord(const char *prompt, char text[], int size) {
    char line[LINE_SIZE];
    char format[16];

    /* Builds a format like "%63s" so sscanf can't write past the end of text. */
    snprintf(format, sizeof format, "%%%ds", size - 1);
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!readLine(line, sizeof line)) {
            return INPUT_END;
        }
        if (sscanf(line, format, text) == 1) {
            return INPUT_OK;
        }
    }
}
