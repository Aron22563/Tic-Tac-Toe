# Tic-Tac-Toe

Two-player command-line Tic-Tac-Toe built using ncurses.

This project started as a way to learn ncurses and improve my C/C++ knowledge.

## Features

- Two players taking turns on the same keyboard (X and O)
- Win and draw detection, with the winning line highlighted
- Running score across rounds; the starting player alternates
- Colors, and handling of terminal resizing

## Build & run

Requires a C++20 compiler, CMake and ncurses (needs at least an 80x24 terminal).

```sh
cmake -S . -B build
cmake --build build
./build/tic-tac-toe
```

## Controls

| Key                      | Action        |
| ------------------------ | ------------- |
| Arrows / WASD / hjkl     | Move cursor   |
| Enter / Space            | Place sign    |
| r                        | New round     |
| q                        | Quit          |

## Tests

```sh
ctest --test-dir build --output-on-failure
```

## Project layout

```
include/ttt/   public headers of the game core (board, game rules)
src/board.cpp  board state and win detection
src/game.cpp   turns, rounds and scoring
src/ui.*       ncurses front end (the only code that touches the terminal)
src/main.cpp   entry point
tests/         unit tests for the core (no external dependencies)
```

The core (`ttt_core`) has no ncurses dependency, so the rules can be tested
and reused with a different front end.
