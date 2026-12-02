# cscb07-chess

A text-based chess game written in C++ for CSCB07 at the University of Toronto Scarborough.

## About

This is the final group project (Assignment 4) for **CSCB07H3: Software Design** at the **University of Toronto Scarborough**, Fall 2026. The goal of the project is to build a complete program using object-oriented design: inheritance and polymorphism for the pieces and players, design patterns such as Strategy, Observer and Factory, separate compilation, and memory managed entirely with smart pointers.

Two players can play each other, play against the computer, or watch two computer players face off. The game follows the full rules of chess, including castling, en passant, pawn promotion, check, checkmate and stalemate. Computer opponents come in five difficulty levels, from random moves up to a search-based engine whose position judgement comes from a small neural network trained on Lichess positions. Games can also be played on a clock (bullet, blitz or classical).

## Build and run

```
make
./chess            # standard text board
./chess -colour    # coloured board with chess symbols
./chess --undo     # enable unlimited undos
```

## Commands

| Command | What it does |
|---|---|
| `game <white> <black>` | starts a game. Each player is `human` or `computer1` to `computer5` |
| `bullet <white> <black>` | starts a timed game, 3 minutes each |
| `blitz <white> <black>` | starts a timed game, 10 minutes each |
| `classical <white> <black>` | starts a timed game, 90 minutes each |
| `move e2 e4` | moves a piece (human turn) |
| `move e7 e8 Q` | moves a pawn and promotes it |
| `move e1 g1` | castles (the king moves two squares) |
| `move` | the computer makes its move (computer turn) |
| `undo` | with `--undo`, takes back one move and restores the turn to whoever played it |
| `history` | prints the game's moves in order, including computer moves and promotion choices |
| `hint` | uses the level 4 search to suggest a legal move for the side to play |
| `resign` | the current player gives up |
| `setup` | builds a custom position before a game (`+ K e1`, `- e1`, `= white`, `done`) |
| `display colour` / `display text` | switches the board style at any time |

Press ctrl-D to quit and see the final score.

Repeat `undo` to return to the starting position, including in games against the computer. You can undo after a game ends until you start another game, enter `setup`, or quit. If you undo the last move of a finished game, play resumes and that result is discarded.

`history` works with or without `--undo`. It lists the moves still in play after any undos, one per line, for example `1. White e2 e4`. You can print the finished game's history until you start another game, enter `setup`, or quit.

`hint` prints a suggested command such as `move e2 e4`. On a human turn, enter that command to play the suggestion.

In a timed game both clocks are printed after every move. A player's time is checked when their move arrives: if they have used it all, the move is not played and the other side wins on time. Undo is disabled in timed games, and the clock is only used for games that start from the normal starting position (not after `setup`).

The game prints a threefold-repetition alert the third time a position occurs and play continues. Positions match when the pieces, side to move, castling rights, and legal en passant capture agree. The starting position counts, and `undo` removes the position it takes back from the count.

## Computer levels

| Level | How it plays |
|---|---|
| 1 | random legal moves |
| 2 | prefers captures and checks |
| 3 | weighs what it wins against what it could lose |
| 4 | looks 3 moves ahead with alpha-beta search, judging positions by material |
| 5 | the same search, judging positions with material plus a neural network correction |

## Design overview

| Part | Classes | Pattern |
|---|---|---|
| Pieces | `Piece` (abstract), `King`, `Queen`, `Rook`, `Bishop`, `Knight`, `Pawn` | inheritance and polymorphism |
| Rules engine | `Board`, `Move`, `Position` | legal move generation with apply and undo |
| Computer players | `Strategy` (abstract), `Level1` to `Level4` | Strategy |
| Position scoring | `Evaluator` (abstract), `MaterialEvaluator`, `NeuralEvaluator` | Strategy (swappable evaluation for the search) |
| Players | `Player` (abstract), `HumanPlayer`, `ComputerPlayer` | polymorphism |
| Game flow | `Controller`, `Game`, `ScoreBoard`, `Clock` | |
| Displays | `Observer`, `Subject`, `TextDisplay`, `ColourDisplay` | Observer |
| Piece creation | `makePiece` | Factory |

All memory is managed with `std::unique_ptr`. There is no `new` or `delete` anywhere in the code, and valgrind reports no leaks.

## Level 5: the neural network

Level 5 reuses the Level 4 search and swaps in a `NeuralEvaluator`. It scores a position as exact material plus a correction from a small network (768 inputs, one per piece type and square, then 64 hidden units with ReLU, then 1 output). The network was trained in PyTorch on about 2 million quiet positions from the Lichess evaluation database, labelled with Stockfish's scores. The trained weights are compiled into the program as `neuralWeights.h`, so the program needs no libraries and no data files at run time.

On 200,000 held-out positions the network cut the error of material counting alone by about half. In a 50-game match against Level 4 it scored 45% (16 wins, 21 losses, 13 unfinished), and it beat Level 1 in 20 of 20 games.

## Testing

Test input files live in `tests/`. Run one by feeding it to the program:

```
./chess < tests/valgrind.txt
valgrind --leak-check=full ./chess < tests/valgrind.txt
```

The training scripts for Level 5 are in [`ml/`](ml/README.md).
