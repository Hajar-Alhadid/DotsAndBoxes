/*
 * board.c - Storing and printing the Dots and Boxes board.
 */
#include <stdio.h>
#include <string.h>
#include "board.h"

void initBoard(Board *board) {
    memset(board->hLines, 0, sizeof board->hLines);
    memset(board->vLines, 0, sizeof board->vLines);
    memset(board->owner, NO_OWNER, sizeof board->owner);
}

/*
 * Box (row, col) has its corners at dots (row, col) and (row+1, col+1).
 * Its 4 sides are: top, bottom, left and right.
 * Complexity: O(1), because it always checks exactly 4 lines.
 */
int isBoxComplete(const Board *board, int row, int col) {
    return board->hLines[row][col]          /* top */
        && board->hLines[row + 1][col]      /* bottom */
        && board->vLines[row][col]          /* left */
        && board->vLines[row][col + 1];     /* right */
}

/* Prints a line without its trailing spaces, so an empty row is a blank line. */
static void printTrimmed(char *line) {
    size_t len = strlen(line);
    while (len > 0 && line[len - 1] == ' ') {
        line[--len] = '\0';
    }
    printf("%s\n", line);
}

/*
 * Example of the output:
 *
 *   0 1 2 3 4 5
 * 0 .-. . . . .
 *   |A|
 * 1 .-. . . . .
 */
void printBoard(const Board *board) {
    char line[2 * DOT_COLS + 4];  /* 2 label chars + 6 dots + 5 gaps + '\0' */
    int r, c, pos;

    /* Column numbers. */
    printf(" ");
    for (c = 0; c < DOT_COLS; c++) {
        printf(" %d", c);
    }
    printf("\n");

    for (r = 0; r < DOT_ROWS; r++) {
        /* A row of dots, with '-' wherever a horizontal line is drawn. */
        pos = sprintf(line, "%d ", r);
        for (c = 0; c < DOT_COLS; c++) {
            line[pos++] = '.';
            if (c < BOX_COLS) {
                line[pos++] = board->hLines[r][c] ? '-' : ' ';
            }
        }
        line[pos] = '\0';
        printTrimmed(line);

        /* The row between two rows of dots: '|' for vertical lines,
           and the owner's letter inside each closed box. */
        if (r < BOX_ROWS) {
            pos = sprintf(line, "  ");
            for (c = 0; c < DOT_COLS; c++) {
                line[pos++] = board->vLines[r][c] ? '|' : ' ';
                if (c < BOX_COLS) {
                    line[pos++] = board->owner[r][c];
                }
            }
            line[pos] = '\0';
            printTrimmed(line);
        }
    }
}
