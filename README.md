# DotsAndBoxes

CMPS 241 course project: Dots and Boxes in C, played in the terminal.

## Sprint 1: two players

Players A and B take turns drawing a line between two neighboring dots on a grid of
4 x 5 boxes (5 rows and 6 columns of dots). A player who completes a box gets it, their
letter appears inside it, and they play again. When all 20 boxes are claimed, the player
with more boxes wins (a 10-10 result is a tie).

## Build and run

```
make            # builds ./dotsandboxes
./dotsandboxes  # or: make run
make valgrind   # runs the game under Valgrind
make clean      # removes the object files and the program
```

## Entering a move

Type the row and column of the first dot, then the row and column of the second dot,
separated by spaces. For example, `0 0 0 1` draws the top line of the top-left box.
The dots can be given in either order. Invalid input (letters, missing numbers, dots
outside the grid, dots that are not neighbors, or a line that already exists) is rejected
with a message, and the same player is asked again.

## Files

| File | Contents |
|---|---|
| `board.h`, `board.c` | Board storage (horizontal lines, vertical lines, box owners) and printing |
| `game.h`, `game.c` | Rules: validating moves, drawing lines, claiming boxes, scores, winner |
| `input.h`, `input.c` | Reading and parsing a move from the keyboard |
| `main.c` | The game loop |
| `Makefile` | Builds the program |
| `tests/` | Input files for testing: `./dotsandboxes < tests/full_game.txt` |
| `alpine/` | The script that starts the game when the Alpine Linux VM boots, and how it is set up |

## Running on Alpine Linux

The game runs in an Alpine Linux VM with no graphical interface, and it starts automatically
when the VM boots, without a username or password. See [`alpine/README.md`](alpine/README.md).

## Complexity

Checking whether a move completes a square is **O(1)**: a line touches at most 2 boxes,
and each box is checked by looking at its 4 sides. The whole board is never scanned.
