/* File: tetris.h | SWE-350 DE10 Mini Arcade | C99 public interface. */

#ifndef TETRIS_H
#define TETRIS_H

#define TETRIS_WIDTH 10
#define TETRIS_HEIGHT 20
#define TETRIS_PIECE_SIZE 4

#define TETRIS_FLAG_OVER (1U << 0)

typedef struct {
    unsigned char board[TETRIS_HEIGHT][TETRIS_WIDTH];

    int piece_x;
    int piece_y;

    unsigned int score;
    unsigned int lines;
    unsigned int pieces_locked;
    unsigned int flags;

} TetrisGame;

/* Function declarations */

void tetris_init(TetrisGame *game);

int tetris_can_place(const TetrisGame *game, int x, int y);

int tetris_move(TetrisGame *game, int dx);

int tetris_tick(TetrisGame *game);

void tetris_hard_drop(TetrisGame *game);

int tetris_clear_lines(TetrisGame *game);

int tetris_is_over(const TetrisGame *game);

void tetris_render(const TetrisGame *game);

void tetris_start(void);

#endif