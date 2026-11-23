
/*
 * File: tetris.h
 * Project: SWE-350 DE10 Mini Arcade - Release 2
 * Purpose: Public interface for seven-piece Tetris.
 * Platform: C99, ARM HPS / Linux.
 */

#ifndef TETRIS_H
#define TETRIS_H

#define TETRIS_WIDTH 10
#define TETRIS_HEIGHT 20
#define TETRIS_PIECE_SIZE 4
#define TETRIS_TYPES 7

/* Automatic falling interval in milliseconds. */
#define TETRIS_FALL_MS 500

#define TETRIS_FLAG_OVER (1U << 0)

/* All seven Tetromino types. */
typedef enum {
    TETRIS_I = 0,
    TETRIS_O,
    TETRIS_T,
    TETRIS_S,
    TETRIS_Z,
    TETRIS_J,
    TETRIS_L
} TetrisPiece;

typedef struct {
    /* Locked board cells. */
    unsigned char board[TETRIS_HEIGHT][TETRIS_WIDTH];

    /* Current piece position and orientation. */
    int piece_x;
    int piece_y;
    int piece_type;
    int rotation;

    /* Gameplay statistics. */
    unsigned int score;
    unsigned int lines;
    unsigned int pieces_locked;
    unsigned int flags;

    /* Random generation using a seven-piece bag. */
    unsigned int rng;
    unsigned char bag[TETRIS_TYPES];
    int bag_left;

} TetrisGame;

/* Public function declarations. */
void tetris_init(TetrisGame *game);

void tetris_init_seed(
    TetrisGame *game,
    unsigned int seed
);

int tetris_can_place(
    const TetrisGame *game,
    int x,
    int y
);

int tetris_move(TetrisGame *game, int dx);

int tetris_rotate(TetrisGame *game);

int tetris_tick(TetrisGame *game);

void tetris_hard_drop(TetrisGame *game);

int tetris_clear_lines(TetrisGame *game);

int tetris_is_over(const TetrisGame *game);

void tetris_render(const TetrisGame *game);

void tetris_start(void);

#endif
