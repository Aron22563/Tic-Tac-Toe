# Tic-Tac-Toe

Two-player command-line Tic-Tac-Toe built using ncurses.

This project started as a way to learn ncurses and improve my C/C++ knowledge.

## Features

- Two players on one keyboard, or two players over the network (peer to peer)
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

## Playing over the network

One player hosts, the other joins. The host plays X, the joiner plays O.

```sh
./build/tic-tac-toe host [port]          # waits for the opponent (default port 7777)
./build/tic-tac-toe join <host> [port]   # e.g. join 192.168.1.20
```

The connection is a direct TCP link between the two machines. The host must be
reachable on the chosen port (open it in the firewall, or forward it on a
router; there is no NAT traversal). The connection is not encrypted or
authenticated, so use it on a trusted network or through a VPN/SSH tunnel.

Each side runs its own copy of the game and sends only its moves
(`MOVE <row> <col>`, `NEWROUND <n>`); the other side checks every message
against the rules and disconnects on anything illegal.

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
include/ttt/   public headers of the game core (board, rules, protocol)
src/board.cpp  board state and win detection
src/game.cpp   turns, rounds and scoring
src/protocol.cpp  wire format for network play (pure, unit tested)
src/net.*      POSIX TCP sockets and line framing
src/ui.*       ncurses front end (the only code that touches the terminal)
src/main.cpp   command-line parsing, entry point
tests/         unit tests for the core (no external dependencies)
```

The core (`ttt_core`) has no ncurses or socket dependency, so the rules can be tested
and reused with a different front end.
