#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define BOARD_SIZE 9

typedef enum { MODE_PVP = 1, MODE_PVC_EASY = 2, MODE_PVC_HARD = 3 } GameMode;

typedef struct {
  int x_wins;
  int o_wins;
  int draws;
} Scoreboard;

static const int WIN_LINES[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8}, /* Rows */
    {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, /* Columns */
    {0, 4, 8}, {2, 4, 6}             /* Diagonals */
};

/* Initializes the board cells with '1' through '9'. */
static void init_board(char board[BOARD_SIZE]) {
  for (int i = 0; i < BOARD_SIZE; i++) {
    board[i] = (char)('1' + i);
  }
}

/* Clears leftover characters on stdin after a partial read. */
static void clear_line_buffer(void) {
  int ch;
  while ((ch = getchar()) != '\n' && ch != EOF) {
  }
}

/* Reads an integer in [min, max] safely from stdin. Returns 0 on EOF. */
static int read_int_in_range(const char *prompt, int min, int max, int *out_value) {
  char buf[64];

  while (1) {
    printf("%s", prompt);
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
      return 0;
    }

    /* Discard trailing input if the line exceeded buf size. */
    int has_newline = 0;
    for (size_t i = 0; buf[i] != '\0'; i++) {
      if (buf[i] == '\n') {
        has_newline = 1;
        break;
      }
    }
    if (!has_newline) {
      clear_line_buffer();
    }

    char *endptr = NULL;
    long val = strtol(buf, &endptr, 10);

    while (endptr != NULL && isspace((unsigned char)*endptr)) {
      endptr++;
    }

    if (endptr == buf || (endptr != NULL && *endptr != '\0') || val < min || val > max) {
      printf("Invalid input. Please enter a number between %d and %d.\n", min, max);
      continue;
    }

    *out_value = (int)val;
    return 1;
  }
}

/* Prompts for a y/n answer. Returns 1 for yes, 0 for no (or EOF). */
static int ask_yes_no(const char *prompt) {
  char buf[64];

  while (1) {
    printf("%s", prompt);
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
      return 0;
    }

    for (size_t i = 0; buf[i] != '\0'; i++) {
      if (!isspace((unsigned char)buf[i])) {
        char ch = (char)tolower((unsigned char)buf[i]);
        if (ch == 'y') {
          return 1;
        }
        if (ch == 'n') {
          return 0;
        }
        break;
      }
    }
    printf("Please enter 'y' or 'n'.\n");
  }
}

/* Prints the 3x3 board to the console. */
static void print_board(const char board[BOARD_SIZE]) {
  printf("\n");
  for (int row = 0; row < 3; row++) {
    int i = row * 3;
    printf("  %c | %c | %c \n", board[i], board[i + 1], board[i + 2]);
    if (row < 2) {
      printf(" ---+---+---\n");
    }
  }
  printf("\n");
}

/* Returns 'X' or 'O' if a player has won, or '\0' otherwise. */
static char check_winner(const char board[BOARD_SIZE]) {
  for (int i = 0; i < 8; i++) {
    int a = WIN_LINES[i][0];
    int b = WIN_LINES[i][1];
    int c = WIN_LINES[i][2];
    if (board[a] == board[b] && board[b] == board[c]) {
      return board[a];
    }
  }
  return '\0';
}

/* Returns 1 if no empty cells remain, 0 otherwise. */
static int is_board_full(const char board[BOARD_SIZE]) {
  for (int i = 0; i < BOARD_SIZE; i++) {
    if (board[i] != 'X' && board[i] != 'O') {
      return 0;
    }
  }
  return 1;
}

static int is_cell_empty(const char board[BOARD_SIZE], int index) { return board[index] != 'X' && board[index] != 'O'; }

/* Prompts a human player for a valid move index (0-8). Returns -1 on EOF. */
static int get_human_move(const char board[BOARD_SIZE], char player) {
  char prompt[64];
  snprintf(prompt, sizeof(prompt), "Player %c, enter a position (1-9): ", player);

  while (1) {
    int choice = 0;
    if (!read_int_in_range(prompt, 1, 9, &choice)) {
      return -1;
    }
    int idx = choice - 1;
    if (!is_cell_empty(board, idx)) {
      printf("Position %d is already taken. Choose another.\n", choice);
      continue;
    }
    return idx;
  }
}

/* Minimax evaluation where computer ('O') maximizes and human ('X') minimizes.
 */
static int minimax(char board[BOARD_SIZE], int depth, int is_maximizing) {
  char winner = check_winner(board);
  if (winner == 'O') {
    return 10 - depth;
  }
  if (winner == 'X') {
    return depth - 10;
  }
  if (is_board_full(board)) {
    return 0;
  }

  int best = is_maximizing ? -100 : 100;
  char mark = is_maximizing ? 'O' : 'X';

  for (int i = 0; i < BOARD_SIZE; i++) {
    if (is_cell_empty(board, i)) {
      char saved = board[i];
      board[i] = mark;
      int score = minimax(board, depth + 1, !is_maximizing);
      board[i] = saved;

      if (is_maximizing ? (score > best) : (score < best)) {
        best = score;
      }
    }
  }
  return best;
}

/* Selects a move index (0-8) for the computer ('O'). */
static int get_computer_move(char board[BOARD_SIZE], GameMode mode) {
  if (mode == MODE_PVC_EASY) {
    int available[BOARD_SIZE];
    int count = 0;
    for (int i = 0; i < BOARD_SIZE; i++) {
      if (is_cell_empty(board, i)) {
        available[count++] = i;
      }
    }
    return available[rand() % count];
  }

  int best_score = -100;
  int best_move = -1;

  for (int i = 0; i < BOARD_SIZE; i++) {
    if (is_cell_empty(board, i)) {
      char saved = board[i];
      board[i] = 'O';
      int score = minimax(board, 0, 0);
      board[i] = saved;

      if (score > best_score) {
        best_score = score;
        best_move = i;
      }
    }
  }
  return best_move;
}

static void clear_screen(void) {
#ifdef _WIN32
  (void)system("cls");
#else
  (void)system("clear");
#endif
}

static void print_banner(void) {
  printf("=================================\n");
  printf("          TIC TAC TOE\n");
  printf("=================================\n\n");
}

static void print_scoreboard(const Scoreboard *scores, GameMode mode) {
  const char *o_label = (mode == MODE_PVP) ? "Player O" : "Computer (O)";
  printf("Scoreboard -> Player X: %d | %s: %d | Draws: %d\n", scores->x_wins, o_label, scores->o_wins, scores->draws);
}

static void print_last_moves(int last_x_move, int last_o_move, GameMode mode) {
  if (last_x_move == 0 && last_o_move == 0) {
    return;
  }

  const char *o_label = (mode == MODE_PVP) ? "Player O" : "Computer (O)";
  printf("Last selections -> Player X: ");
  if (last_x_move > 0) {
    printf("%d", last_x_move);
  } else {
    printf("-");
  }
  printf(" | %s: ", o_label);
  if (last_o_move > 0) {
    printf("%d", last_o_move);
  } else {
    printf("-");
  }
  printf("\n\n");
}

static void render_round_screen(const char board[BOARD_SIZE], const Scoreboard *scores, GameMode mode, int last_x_move,
                                int last_o_move) {
  clear_screen();
  print_banner();
  print_scoreboard(scores, mode);
  print_board(board);
  print_last_moves(last_x_move, last_o_move, mode);
}

/* Plays a single round and updates scores. Returns 0 if input ended early. */
static int play_round(GameMode mode, Scoreboard *scores) {
  char board[BOARD_SIZE];
  init_board(board);

  char current_player = 'X';
  int last_x_move = 0;
  int last_o_move = 0;

  while (1) {
    int move = -1;
    if (mode != MODE_PVP && current_player == 'O') {
      move = get_computer_move(board, mode);
    } else {
      render_round_screen(board, scores, mode, last_x_move, last_o_move);
      move = get_human_move(board, current_player);
      if (move < 0) {
        return 0;
      }
    }

    board[move] = current_player;
    if (current_player == 'X') {
      last_x_move = move + 1;
    } else {
      last_o_move = move + 1;
    }

    char winner = check_winner(board);
    if (winner != '\0') {
      if (winner == 'X') {
        scores->x_wins++;
      } else {
        scores->o_wins++;
      }
      render_round_screen(board, scores, mode, last_x_move, last_o_move);
      if (mode != MODE_PVP && winner == 'O') {
        printf("Computer (O) wins this round!\n\n");
      } else {
        printf("Player %c wins this round!\n\n", winner);
      }
      return 1;
    }

    if (is_board_full(board)) {
      scores->draws++;
      render_round_screen(board, scores, mode, last_x_move, last_o_move);
      printf("It's a draw!\n\n");
      return 1;
    }

    current_player = (current_player == 'X') ? 'O' : 'X';
  }
}

int main(void) {
  srand((unsigned int)time(NULL));

  int running = 1;
  while (running) {
    clear_screen();
    print_banner();

    printf("Select Game Mode:\n");
    printf("  1. Player vs Player\n");
    printf("  2. Player vs Computer (Easy)\n");
    printf("  3. Player vs Computer (Unbeatable)\n");
    printf("  4. Exit\n\n");

    int choice = 0;
    if (!read_int_in_range("Enter your choice (1-4): ", 1, 4, &choice)) {
      break;
    }
    if (choice == 4) {
      break;
    }

    GameMode mode = (GameMode)choice;
    Scoreboard scores = {0, 0, 0};

    do {
      if (!play_round(mode, &scores)) {
        running = 0;
        break;
      }
    } while (ask_yes_no("Play another round in this mode? (y/n): "));
  }

  printf("Thanks for playing!\n");
  return 0;
}
