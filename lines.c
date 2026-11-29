/*
 * lines.c - Looking at the board one line or one box at a time.
 */
#include "lines.h"

int isLineDrawn(const Board *board, int line) {
    if (line < H_LINES) {
        return board->hLines[line / BOX_COLS][line % BOX_COLS];
    }
    line -= H_LINES;
    return board->vLines[line / DOT_COLS][line % DOT_COLS];
}

static void setLine(Board *board, int line) {
    if (line < H_LINES) {
        board->hLines[line / BOX_COLS][line % BOX_COLS] = 1;
    } else {
        line -= H_LINES;
        board->vLines[line / DOT_COLS][line % DOT_COLS] = 1;
    }
}

void boxesOfLine(int line, int boxes[2]) {
    int r, c;
    if (line < H_LINES) {
        r = line / BOX_COLS;
        c = line % BOX_COLS;
        boxes[0] = (r > 0) ? (r - 1) * BOX_COLS + c : NO_BOX;    /* box above */
        boxes[1] = (r < BOX_ROWS) ? r * BOX_COLS + c : NO_BOX;   /* box below */
    } else {
        r = (line - H_LINES) / DOT_COLS;
        c = (line - H_LINES) % DOT_COLS;
        boxes[0] = (c > 0) ? r * BOX_COLS + c - 1 : NO_BOX;      /* box on the left */
        boxes[1] = (c < BOX_COLS) ? r * BOX_COLS + c : NO_BOX;   /* box on the right */
    }
}

int otherBox(int line, int box) {
    int boxes[2];
    boxesOfLine(line, boxes);
    return (boxes[0] == box) ? boxes[1] : boxes[0];
}

void linesOfBox(int box, int lines[4]) {
    int r = box / BOX_COLS;
    int c = box % BOX_COLS;
    lines[0] = r * BOX_COLS + c;                   /* top */
    lines[1] = (r + 1) * BOX_COLS + c;             /* bottom */
    lines[2] = H_LINES + r * DOT_COLS + c;         /* left */
    lines[3] = H_LINES + r * DOT_COLS + c + 1;     /* right */
}

int sidesDrawn(const Board *board, int box) {
    int lines[4], i, count = 0;
    linesOfBox(box, lines);
    for (i = 0; i < 4; i++) {
        count += isLineDrawn(board, lines[i]);
    }
    return count;
}

int isBoxOwned(const Board *board, int box) {
    return board->owner[box / BOX_COLS][box % BOX_COLS] != NO_OWNER;
}

int drawLine(Board *board, int line, char player) {
    int boxes[2], i, completed = 0;
    setLine(board, line);
    boxesOfLine(line, boxes);
    for (i = 0; i < 2; i++) {
        if (boxes[i] != NO_BOX && !isBoxOwned(board, boxes[i])
                && sidesDrawn(board, boxes[i]) == 4) {
            board->owner[boxes[i] / BOX_COLS][boxes[i] % BOX_COLS] = player;
            completed++;
        }
    }
    return completed;
}

int completesBox(const Board *board, int line) {
    int boxes[2], i;
    boxesOfLine(line, boxes);
    for (i = 0; i < 2; i++) {
        if (boxes[i] != NO_BOX && sidesDrawn(board, boxes[i]) == 3) {
            return 1;
        }
    }
    return 0;
}

int isSafeLine(const Board *board, int line) {
    int boxes[2], i;
    if (isLineDrawn(board, line)) {
        return 0;
    }
    boxesOfLine(line, boxes);
    for (i = 0; i < 2; i++) {
        /* A box with 2 sides would get its 3rd side, and one with 3 would be completed. */
        if (boxes[i] != NO_BOX && sidesDrawn(board, boxes[i]) >= 2) {
            return 0;
        }
    }
    return 1;
}

Move lineToMove(int line) {
    Move move;
    if (line < H_LINES) {
        move.row1 = line / BOX_COLS;
        move.col1 = line % BOX_COLS;
        move.row2 = move.row1;
        move.col2 = move.col1 + 1;
    } else {
        line -= H_LINES;
        move.row1 = line / DOT_COLS;
        move.col1 = line % DOT_COLS;
        move.row2 = move.row1 + 1;
        move.col2 = move.col1;
    }
    return move;
}
