# Dots and Boxes

Our CMPS 241 project: the classic Dots and Boxes game in C, played in the terminal.
The board is 4 x 5 boxes (5 rows and 6 columns of dots).

- **Sprint 1:** two players (A and B) take turns on the same keyboard.
- **Sprint 2:** you can also play against a bot, and the bot is meant to be hard to beat.
- **Sprint 3:** two players can play on two different machines over the network.

## Building and running

You need `gcc` and `make`.

```
make                # builds the game (./dotsandboxes) and the test program (./simulate)
./dotsandboxes      # start the game (or: make run)
make clean          # delete the .o files and the programs
```

When the game starts it asks for a mode:

```
Choose a mode:
  1. Two players
  2. Play against the bot
  3. Two players over the network
```

If you pick 2, you are Player A and the bot is Player B, and you choose who goes first.
If you pick 3, see "Playing over the network" below.

## How to enter a move

Type the row and column of one dot, then the row and column of the dot next to it.
For example `0 0 0 1` draws the top line of the top-left box. The order of the two dots
doesn't matter.

Bad input is rejected and you get asked again: letters, too few numbers, dots outside the
grid, dots that aren't neighbors, or a line that's already drawn.

If you complete a box, your letter goes inside it and you play again. The game ends when
all 20 boxes are taken, and whoever has more boxes wins (10-10 is a tie).

## How the bot plays

The bot goes through these checks every turn:

1. **Can it take a box?** Then it takes it. Near the end of the game it might take all
   but the last 2 boxes of a chain and leave those 2 to you on purpose. You get 2 boxes,
   but then you have to open the next chain for the bot. It only does this when it
   calculated that it wins more that way.
2. **Are there safe lines left?** (A safe line is one that doesn't give any box its 3rd
   side.) It plays one. Once 16 or fewer are left, it tries every order of the remaining
   safe lines (negamax with alpha-beta pruning and a transposition table) so that you're
   the one who runs out of safe lines first.
3. **No safe lines?** At that point the board is just chains and loops of boxes. The bot
   works out the exact best result and opens the chain that costs it the least. A 2-box
   chain gets opened in the middle so you can't play the same 2-box trick back.
4. **Weird shapes** that aren't plain chains or loops: it draws the line that gives away
   the fewest boxes.

The bot never touches the real board. It copies the board, tries moves on the copy, and
returns one move. That move then goes through the same `validateMove` check as a human move.

## Playing over the network

Both players run the game on their own machine and pick mode 3.

1. One player picks **Host a game**. They are Player A. The game prints their IP address
   and waits for the other player on port 5050.
2. The other player picks **Join a game** and types the host's IP address. They are
   Player B.
3. Player A plays first. On your turn you type your move like normal. On the other
   player's turn you see "Waiting for Player X to play..." until their move arrives.

Each move is sent as one line of text, `MOVE r1 c1 r2 c2`. Both programs keep their own
board and play every move on it, so the two boards stay the same. A move that comes from
the network is checked with `validateMove` too, the same as a move typed on the keyboard.
If the other player quits or the connection drops, the game tells you and ends.

### Where the threads are

After connecting, the game starts a second thread, the receiver. It keeps reading from
the socket and puts each move it gets into a small queue. The main thread takes moves out
of the queue when it's the other player's turn.

Both threads use the queue, so it's protected by a mutex (`pthread_mutex_t`). When the
queue is empty the main thread waits on a condition variable (`pthread_cond_t`), and the
receiver signals it when a move arrives or when the connection closes. At the end,
`netClose` shuts down the socket so the receiver's `recv` returns, and then joins the
thread.

### Two VMs

We tested this with our Ubuntu VM and our Alpine VM. In VirtualBox we put both VMs on the
same NAT Network (File > Tools > Network Manager > NAT Networks), so they get addresses like
10.0.5.3 and 10.0.5.4 and can reach each other. With the normal "NAT" setting each VM is
alone and they can't connect.

## Files

| File | What's in it |
|---|---|
| `board.h`, `board.c` | Stores the lines and who owns each box, and prints the board |
| `game.h`, `game.c` | The rules: checking a move, drawing it, giving boxes, scores, winner |
| `input.h`, `input.c` | Reads the menu choice and the moves from the keyboard |
| `lines.h`, `lines.c` | Helpers for the bot: numbering lines and boxes, safe lines |
| `chains.h`, `chains.c` | Finds the chains and loops, and solves the endgame |
| `bot.h`, `bot.c` | The bot itself |
| `net.h`, `net.c` | Sprint 3: hosting, joining, sending moves, and the receiver thread |
| `main.c` | The menu and the game loops (same keyboard, against the bot, over the network) |
| `simulate.c` | Our test program for the bot (not part of the game) |
| `tests/` | Input files you can pipe into the game |
| `alpine/` | The script that starts the game when the Alpine VM boots (see `alpine/README.md`) |

## Complexity

L = number of lines (49), B = number of boxes (20), s = safe lines left.

| What | Time |
|---|---|
| Checking if a move completes a box | O(1), a line only touches 2 boxes |
| Finding the safe lines | O(L) |
| Splitting the board into chains and loops | O(B) |
| Exact endgame value for k chains | O(k * 2^k) at worst, usually tiny |
| Safe-line search | O(s!) without the table, O(2^s * L) with it, capped at 200,000 positions |

In practice a bot move takes about 0.35 ms on average and around 150 ms at worst.

## Testing

The input files in `tests/` start with the mode choice:

```
./dotsandboxes < tests/full_game.txt       # two players, ends 10-10
./dotsandboxes < tests/invalid_moves.txt   # all the kinds of bad input
./dotsandboxes < tests/vs_bot.txt          # a full game against the bot
```

`make net-test` plays a whole network game on one machine. It starts a host with
`tests/net_host.txt` in the background, then joins it on 127.0.0.1 with
`tests/net_join.txt`, and prints the end of both outputs. Both sides should show the same
final score.

`simulate` plays lots of games against a random player and a "greedy" player (takes a box
if it can, otherwise plays a safe line), and checks every single bot move with
`validateMove`:

```
./simulate 300 7      # 300 games per match-up, seed 7 (or: make test)
```

Our last run with `./simulate 300 7`:

| Opponent | Bot plays | Wins | Losses | Ties |
|---|---|---|---|---|
| random | first | 300 | 0 | 0 |
| random | second | 300 | 0 | 0 |
| greedy | first | 288 | 12 | 0 |
| greedy | second | 296 | 0 | 4 |

The bot made 0 invalid moves out of 52,949. In 289 of 300 endgame positions its move
matched a brute-force search.

## Debugging

The Makefile builds with `-g`, so you can run the game under GDB directly. For memory checks:

```
make valgrind        # the game under Valgrind
make valgrind-test   # a short bot test under Valgrind
```

Valgrind reports 0 errors and no leaks for all three test inputs and for `simulate`.

For the network game we ran both sides under Valgrind at the same time (host and join on 127.0.0.1): 0 errors and no leaks on both. We also ran both sides under Helgrind (valgrind --tool=helgrind), which looks for data races between threads, and it found 0 errors.

## Running on Alpine Linux

The game also runs in an Alpine Linux VM with no GUI, and it starts by itself when the VM
boots (no username or password). See [`alpine/README.md`](alpine/README.md) for the setup.
