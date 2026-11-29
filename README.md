# DotsAndBoxes

CMPS 241 course project: Dots and Boxes in C, played in the terminal.

## Sprint 1: two players

Players A and B take turns drawing a line between two neighboring dots on a grid of
4 x 5 boxes (5 rows and 6 columns of dots). A player who completes a box gets it, their
letter appears inside it, and they play again. When all 20 boxes are claimed, the player
with more boxes wins (a 10-10 result is a tie).

## Sprint 2: playing against the bot

When the game starts, choose a mode:

```
Choose a mode:
  1. Two players
  2. Play against the bot
```

In mode 2 you are Player A and the bot is Player B, and you choose who plays first.
The bot follows the same rules as a person: it only draws lines that are not drawn yet,
it plays again after completing a box, and the board and both scores are shown after
every move.

### The bot's strategy

The bot looks at the board in this order:

| Situation | What the bot does |
|---|---|
| A box can be completed | Takes it. Near the end it may take all but the last 2 boxes of a chain (4 of a loop) and leave them to the opponent, so that the opponent must open the next chain ("double-dealing"). It does this only when the exact endgame calculation says it wins more. |
| Safe lines are left (lines that do not give any box its 3rd side) | Plays a safe line. When 16 or fewer are left, it searches every order of the remaining safe lines (minimax with alpha-beta pruning and a transposition table) so that the opponent is the first to run out of safe lines. |
| No safe lines are left | The board is now made of chains and loops. The bot computes the exact best result for every choice and opens the chain or loop that loses the least. A 2-box chain is opened in the middle so the opponent cannot double-deal it. |
| Anything else (rare shapes) | Draws the line that gives away the fewest boxes. |

The exact endgame value (`chains.c`) uses this rule: when a chain of `n` boxes is opened,
the opponent either takes all of it (`n + rest`) or keeps control by leaving 2 boxes
(`n - 4 - rest`; for a loop, 4 boxes: `n - 8 - rest`), where `rest` is the value of the
remaining chains for whoever must open next.

## Build and run

```
make                # builds ./dotsandboxes and ./simulate
./dotsandboxes      # or: make run
make test           # plays 200 automatic games per match-up to test the bot
make valgrind       # runs the game under Valgrind
make valgrind-test  # runs a short bot test under Valgrind
make clean          # removes the object files and the programs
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
| `input.h`, `input.c` | Reading the menu choice and a move from the keyboard |
| `lines.h`, `lines.c` | Line and box numbering for the bot: sides of a box, safe lines, drawing on a copy |
| `chains.h`, `chains.c` | Splitting the board into chains and loops, and the exact endgame solver |
| `bot.h`, `bot.c` | The hard-level bot |
| `main.c` | The menu and the game loop |
| `simulate.c` | Automatic tests for the bot (not part of the game) |
| `Makefile` | Builds the game and the test program |
| `tests/` | Input files: `./dotsandboxes < tests/full_game.txt` (two players), `tests/vs_bot.txt` (against the bot) |
| `alpine/` | The script that starts the game when the Alpine Linux VM boots, and how it is set up |

## Running on Alpine Linux

The game runs in an Alpine Linux VM with no graphical interface, and it starts automatically
when the VM boots, without a username or password. See [`alpine/README.md`](alpine/README.md).

## Complexity

L = number of lines (49), B = number of boxes (20), s = safe lines left, k = chains and loops.

| Operation | Complexity |
|---|---|
| Checking whether a move completes a square | O(1): a line touches at most 2 boxes with 4 sides each |
| Finding the safe lines | O(L) |
| Following a chain of boxes that can be taken | O(B) |
| Splitting the board into chains and loops | O(B): each box is visited once |
| Exact endgame value | O(2^k * k) in the worst case; equal chains are tried only once, so it is much less in practice |
| Safe-line search | O(s!) orders without the table; with the transposition table each set of drawn lines is solved once, so O(2^s * L). Capped at 200,000 positions |
| Least damaging line | O(L * B) |

In practice a bot move takes about 0.35 ms on average and at most about 150 ms.

## Testing

`./simulate [games] [seed]` checks every bot move with `validateMove` and reports the
results. With `./simulate 300 7`:

| Opponent | Bot plays | Wins | Losses | Ties |
|---|---|---|---|---|
| random | first | 300 | 0 | 0 |
| random | second | 300 | 0 | 0 |
| greedy (takes boxes, else a safe line) | first | 288 | 12 | 0 |
| greedy | second | 296 | 0 | 4 |

- Invalid bot moves: 0 out of 52,949.
- Endgame check against a brute-force search: the bot's move was perfect in 289 of 300 positions.
- Valgrind: 0 errors and no leaks for the game (all test inputs) and for `simulate`.
