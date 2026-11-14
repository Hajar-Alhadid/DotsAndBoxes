/*
 * board.h - The Dots and Boxes board: where the lines and box owners are
 * stored, and how the board is printed.
 *
 * The grid has 4 x 5 boxes, so it has 5 rows x 6 columns of dots.
 * Dots are named by (row, column), starting from (0, 0) at the top left.
 */
#ifndef BOARD_H
#define BOARD_H

#define BOX_ROWS 4                        /* boxes from top to bottom */
#define BOX_COLS 5                        /* boxes from left to right */
#define DOT_ROWS (BOX_ROWS + 1)           /* 5 rows of dots: 0..4 */
#define DOT_COLS (BOX_COLS + 1)           /* 6 columns of dots: 0..5 */
#define TOTAL_BOXES (BOX_ROWS * BOX_COLS) /* 20 boxes */
#define NO_OWNER ' '                      /* a box nobody has closed yet */

typedef struct {
    /* hLines[r][c] is 1 when the line from dot (r,c) to dot (r,c+1) is drawn. */
    int hLines[DOT_ROWS][BOX_COLS];
    /* vLines[r][c] is 1 when the line from dot (r,c) to dot (r+1,c) is drawn. */
    int vLines[BOX_ROWS][DOT_COLS];
    /* owner[r][c] is 'A' or 'B' once box (r,c) is closed, NO_OWNER before. */
    char owner[BOX_ROWS][BOX_COLS];
} Board;

/* Empties the board: no lines and no owners. */
void initBoard(Board *board);

/* Prints the board in the format shown in the project's sample output. */
void printBoard(const Board *board);

/* Returns 1 if all 4 sides of box (row, col) are drawn, 0 otherwise. */
int isBoxComplete(const Board *board, int row, int col);

#endif
