/*
 * File: tetris.c
 * Project: SWE-350 DE10 Mini Arcade
 *
 * Purpose:
 * Terminal-based falling-square prototype using one 4x4 matrix.
 *
 * Platform:
 * Portable C99, including Linaro GCC 4.9.3 on ARM HPS.
 *
 * Future Features:
 * - Additional Tetromino pieces
 * - Rotation mechanics
 * - Timed falling
 * - VGA output
 */

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "tetris.h"


/*
 * Square Tetromino
 *
 * The O-piece occupies four cells inside a 4x4 matrix.
 *
 * 0000
 * 0110
 * 0110
 * 0000
 */

static const unsigned char
square[TETRIS_PIECE_SIZE][TETRIS_PIECE_SIZE] = {

    {0, 0, 0, 0},
    {0, 1, 1, 0},
    {0, 1, 1, 0},
    {0, 0, 0, 0}

};


/*
 * Function: tetris_is_over
 *
 * Purpose:
 * Determine whether the current Tetris game has ended.
 *
 * Parameters:
 * game - Pointer to the TetrisGame structure.
 *
 * Returns:
 * 1 if the game is over or the pointer is NULL.
 * 0 if the game is active.
 */

int tetris_is_over(const TetrisGame *game)
{
    return game == NULL ||
           (game->flags & TETRIS_FLAG_OVER) != 0U;
}


/*
 * Function: tetris_can_place
 *
 * Purpose:
 * Determine whether the active square piece can occupy
 * a specified location on the game board.
 *
 * Parameters:
 * game - Pointer to the game state.
 * x    - Proposed horizontal position.
 * y    - Proposed vertical position.
 *
 * Returns:
 * 1 if placement is valid.
 * 0 if placement is blocked.
 *
 * Pseudocode:
 * FOR each row in the 4x4 matrix
 *     FOR each column
 *         IF the matrix cell contains part of the piece
 *             Calculate board coordinates
 *             Check board boundaries
 *             Check for existing locked blocks
 *         END IF
 *     END FOR
 * END FOR
 * RETURN valid placement
 */

int tetris_can_place(const TetrisGame *game, int x, int y)
{
    int row;
    int col;

    if (game == NULL) {
        return 0;
    }

    for (row = 0; row < TETRIS_PIECE_SIZE; ++row) {

        for (col = 0; col < TETRIS_PIECE_SIZE; ++col) {

            int bx;
            int by;

            // Ignore empty cells in the piece matrix.
            if (!square[row][col]) {
                continue;
            }

            bx = x + col;
            by = y + row;

            // Reject coordinates outside the playing field.
            if (bx < 0 || bx >= TETRIS_WIDTH ||
                by < 0 || by >= TETRIS_HEIGHT ||
                game->board[by][bx]) {

                return 0;
            }
        }
    }

    return 1;
}


/*
 * Function: tetris_init
 *
 * Purpose:
 * Reset the playing field and initialize the active piece.
 *
 * Parameters:
 * game - Pointer to the game state.
 *
 * Pseudocode:
 * IF game pointer is valid
 *     Clear the game structure
 *     Position square at top-center
 *     Reset score, lines, and game flags
 * END IF
 */

void tetris_init(TetrisGame *game)
{
    if (game == NULL) {
        return;
    }

    // Reset the entire game structure.
    memset(game, 0, sizeof(*game));

    // Place the square near the center of the board.
    game->piece_x = TETRIS_WIDTH / 2 - 2;

    // Matrix row 1 appears at board row 0.
    game->piece_y = -1;
}


/*
 * Function: tetris_clear_lines
 *
 * Purpose:
 * Remove completed horizontal lines from the game board.
 *
 * Parameters:
 * game - Pointer to the game state.
 *
 * Returns:
 * Number of lines removed.
 *
 * Pseudocode:
 * FOR each row from bottom to top
 *     Check whether all cells are occupied
 *     IF row is complete
 *         Increase cleared-line count
 *         Shift all rows above downward
 *         Clear the top row
 *         Recheck the current row
 *     END IF
 * END FOR
 * Update score
 * RETURN number of cleared rows
 */

int tetris_clear_lines(TetrisGame *game)
{
    int y;
    int x;
    int above;
    int cleared = 0;

    if (game == NULL) {
        return 0;
    }

    for (y = TETRIS_HEIGHT - 1; y >= 0; --y) {

        int full = 1;

        // Check every column in the current row.
        for (x = 0; x < TETRIS_WIDTH; ++x) {

            if (!game->board[y][x]) {
                full = 0;
            }
        }

        if (!full) {
            continue;
        }

        ++cleared;

        // Move rows above the completed row downward.
        for (above = y; above > 0; --above) {

            memcpy(
                game->board[above],
                game->board[above - 1],
                sizeof(game->board[above])
            );
        }

        // Clear the newly exposed top row.
        memset(
            game->board[0],
            0,
            sizeof(game->board[0])
        );

        // Recheck this row after shifting.
        ++y;
    }

    // Update total completed lines.
    game->lines += (unsigned int)cleared;

    // Award 100 points for each completed line.
    game->score += (unsigned int)cleared * 100U;

    return cleared;
}


/*
 * Function: tetris_lock
 *
 * Purpose:
 * Lock the active square into the playing field and
 * create the next square piece.
 *
 * Parameters:
 * game - Pointer to the current game.
 *
 * Pseudocode:
 * FOR each occupied cell in the active square
 *     Copy the cell into the playing field
 * END FOR
 * Increase locked-piece counter
 * Check for completed rows
 * Spawn the next square
 * IF new square cannot spawn
 *     Set the game-over flag
 * END IF
 */

static void tetris_lock(TetrisGame *game)
{
    int row;
    int col;

    for (row = 0; row < TETRIS_PIECE_SIZE; ++row) {

        for (col = 0; col < TETRIS_PIECE_SIZE; ++col) {

            if (square[row][col]) {

                game->board
                    [game->piece_y + row]
                    [game->piece_x + col] = 1U;
            }
        }
    }

    // Record the newly locked piece.
    ++game->pieces_locked;

    // Remove any completed horizontal lines.
    tetris_clear_lines(game);

    // Spawn a new square at the top.
    game->piece_x = TETRIS_WIDTH / 2 - 2;
    game->piece_y = -1;

    // End the game if the new square cannot spawn.
    if (!tetris_can_place(
            game,
            game->piece_x,
            game->piece_y)) {

        game->flags |= TETRIS_FLAG_OVER;
    }
}


/*
 * Function: tetris_move
 *
 * Purpose:
 * Move the active square horizontally.
 *
 * Parameters:
 * game - Pointer to the game state.
 * dx   - Horizontal movement (-1 or +1).
 *
 * Returns:
 * 1 if movement succeeds.
 * 0 if movement is blocked.
 */

int tetris_move(TetrisGame *game, int dx)
{
    if (tetris_is_over(game) ||
        (dx != -1 && dx != 1)) {

        return 0;
    }

    // Check whether the proposed movement is valid.
    if (!tetris_can_place(
            game,
            game->piece_x + dx,
            game->piece_y)) {

        return 0;
    }

    // Apply movement.
    game->piece_x += dx;

    return 1;
}


/*
 * Function: tetris_tick
 *
 * Purpose:
 * Advance the active square down one row.
 *
 * Parameters:
 * game - Pointer to the game state.
 *
 * Returns:
 * 1 if the piece moved downward.
 * 0 if the piece locked or the game ended.
 */

int tetris_tick(TetrisGame *game)
{
    if (tetris_is_over(game)) {
        return 0;
    }

    // Attempt to move down one row.
    if (tetris_can_place(
            game,
            game->piece_x,
            game->piece_y + 1)) {

        ++game->piece_y;

        return 1;
    }

    // Lock the piece if it cannot fall farther.
    tetris_lock(game);

    return 0;
}


/*
 * Function: tetris_hard_drop
 *
 * Purpose:
 * Move the active square downward until it locks.
 *
 * Parameters:
 * game - Pointer to the game state.
 */

void tetris_hard_drop(TetrisGame *game)
{
    if (tetris_is_over(game)) {
        return;
    }

    // Continue falling until the piece reaches an obstacle.
    while (tetris_tick(game)) {

        // Descend until the next tick locks the square.
    }
}


/*
 * Function: tetris_render
 *
 * Purpose:
 * Display the playing field, active piece, and score.
 *
 * Parameters:
 * game - Pointer to the game state.
 */

void tetris_render(const TetrisGame *game)
{
    int y;
    int x;
    int row;
    int col;

    if (game == NULL) {
        return;
    }

    // Clear the terminal before redrawing.
    printf("\033[H\033[J");

    puts("=== TETRIS SQUARE PROTOTYPE ===");

    printf(
        "Score: %u  Lines: %u  Locked: %u\n",
        game->score,
        game->lines,
        game->pieces_locked
    );

    puts("+----------+");

    for (y = 0; y < TETRIS_HEIGHT; ++y) {

        char line[TETRIS_WIDTH + 1];

        // Draw locked blocks.
        for (x = 0; x < TETRIS_WIDTH; ++x) {

            line[x] = game->board[y][x] ? '#' : '.';
        }

        line[TETRIS_WIDTH] = '\0';

        // Draw the active square over the playing field.
        if (!tetris_is_over(game)) {

            for (row = 0; row < TETRIS_PIECE_SIZE; ++row) {

                for (col = 0; col < TETRIS_PIECE_SIZE; ++col) {

                    if (square[row][col] &&
                        game->piece_y + row == y) {

                        line[game->piece_x + col] = 'O';
                    }
                }
            }
        }

        printf("|%s|\n", line);
    }

    puts("+----------+");

    puts("A/D: Move left/right");
    puts("W: Rotate(rotation deferred)");
    puts("S/Enter/Any other key: Fall one row");
    puts("Space: Hard drop");
    puts("R: Restart | Q: Return to menu");
    puts("The Shape will fall with every move");

    if (tetris_is_over(game)) {

        puts("GAME OVER - R to restart, Q/Enter for menu");
    }
}


/*
 * Function: tetris_start
 *
 * Purpose:
 * Run the interactive Tetris prototype.
 *
 * Every gameplay command advances gravity by one row.
 *
 * Pseudocode:
 * INITIALIZE Tetris game
 * REPEAT
 *     DISPLAY board and score
 *     READ keyboard input
 *     IF quit command
 *         RETURN to main menu
 *     ELSE IF restart command
 *         RESET game
 *     ELSE IF game over
 *         WAIT for restart or quit
 *     ELSE
 *         PROCESS horizontal movement or rotation
 *         IF hard drop requested
 *             DROP piece to bottom
 *         ELSE
 *             MOVE active piece downward one row
 *         END IF
 *     END IF
 * UNTIL player quits
 */

void tetris_start(void)
{
    TetrisGame game;

    char line[64];

    tetris_init(&game);

    for (;;) {

        int ch;
        int c;
        int complete = 0;

        // Display the current game board.
        tetris_render(&game);

        fputs("Move> ", stdout);
        fflush(stdout);

        // Read keyboard input.
        if (fgets(line, sizeof(line), stdin) == NULL) {
            return;
        }

        // Check whether the input contains a newline.
        for (c = 0; line[c] != '\0'; ++c) {

            if (line[c] == '\n') {
                complete = 1;
            }
        }

        // Reject oversized commands.
        if (!complete && !feof(stdin)) {

            int extra;

            do {
                extra = getchar();
            } while (extra != '\n' && extra != EOF);

            puts("Command too long.");

            continue;
        }

        ch = tolower((unsigned char)line[0]);

        // Quit to main menu.
        if (ch == 'q' ||
            (tetris_is_over(&game) && ch == '\n')) {

            return;
        }

        // Restart game without advancing gravity.
        if (ch == 'r') {

            tetris_init(&game);

            continue;
        }

        // Ignore gameplay commands after game over.
        if (tetris_is_over(&game)) {
            continue;
        }

        /*
         * Process player input.
         *
         * Every gameplay command advances gravity.
         * Movement occurs before the automatic fall.
         */

        switch (ch) {

            case 'a':

                // Move left.
                tetris_move(&game, -1);
                break;

            case 'd':

                // Move right.
                tetris_move(&game, 1);
                break;

            case 'w':

                // Rotation is deferred for the square piece.
                puts("Square rotation has no visible effect.");
                break;

            case ' ':

                // Hard drop locks the square immediately.
                tetris_hard_drop(&game);

                // Do not apply an extra gravity tick.
                continue;

            case 's':

                // Downward movement handled by gravity.
                break;

            case '\n':

                // Empty input advances gravity.
                break;

            default:

                // Any other key also advances gravity.
                puts("Gravity advances one row.");
                break;
        }

        /*
         * Apply gravity after every gameplay command.
         *
         * If movement downward is blocked,
         * tetris_tick() locks the current square
         * and spawns the next piece.
         */

        tetris_tick(&game);
    }
}