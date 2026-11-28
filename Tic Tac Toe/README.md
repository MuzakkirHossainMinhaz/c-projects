# Tic Tac Toe

An interactive console-based Tic-Tac-Toe game written in C. Designed with a clean single-screen terminal interface, multi-mode gameplay (including an unbeatable Minimax AI), session scoreboard tracking, and safe input validation.

---

## Features

### 1. Game Modes

- **Player vs Player (PvP)**: Local two-player mode where `Player X` and `Player O` alternate turns.
- **Player vs Computer (Easy)**: Computer (`O`) selects randomly from available board positions.
- **Player vs Computer (Unbeatable)**: Computer (`O`) uses the **Minimax** algorithm with depth-aware scoring to play optimally.

### 2. Clean Single-Screen Terminal UI

- Clears the terminal between turns (`cls` on Windows, `clear` on POSIX) to keep one fixed board on screen instead of a scrolling history.
- Displays numbered cells (`1`–`9`) for empty positions and `X` / `O` for occupied cells.
- **Last-Move Summary**: Shows the last selected position for both `Player X` and `Player O` / `Computer (O)` right beneath the board (`Last selections -> Player X: 1 | Computer (O): 5`).

### 3. Session Scoreboard & Replay Loop

- Tracks `Player X` wins, `Player O` / `Computer (O)` wins, and `Draws` across rounds within the selected mode.
- Prompts to play another round (`y/n`) or return to the mode selection menu.

### 4. Robust Input Handling

- Reads input line-by-line via `fgets` and parses integers safely with `strtol` to prevent infinite-loop buffer issues.
- Rejects non-numeric entries, out-of-range numbers, and already-occupied positions while keeping validation messages visible above the re-prompt.
- Exits cleanly on `EOF`.

---

## Project Structure

```text
Tic Tac Toe/
├── TicTacToe.c    # Main C source file (game loop, UI rendering, Minimax AI)
├── TicTacToe.exe  # Compiled executable binary (Windows)
└── README.md      # Project documentation
```

---

## How to Compile and Run

### Prerequisites

- A C11-compatible compiler (`gcc`, `clang`, or MSVC)

### 1. Compile

Open your terminal in this directory and run:

```bash
gcc -Wall -Wextra -Werror -std=c11 TicTacToe.c -o TicTacToe.exe
```

*(On Linux/macOS, omit `.exe`.)*

### 2. Run

On Windows (PowerShell / Command Prompt):

```bash
.\TicTacToe.exe
```

On Linux/macOS:

```bash
./TicTacToe
```

---

## Visual Example

```text
=================================
          TIC TAC TOE
=================================

Scoreboard -> Player X: 0 | Computer (O): 0 | Draws: 0

  X | 2 | 3 
 ---+---+---
  4 | O | 6 
 ---+---+---
  7 | 8 | 9 

Last selections -> Player X: 1 | Computer (O): 5

Player X, enter a position (1-9):
```
