
/*
 * File: tetris.c
 * Project: SWE-350 DE10 Mini Arcade - Release 4
 *
 * Purpose:
 * Seven Tetromino shapes, clockwise rotation,
 * real-time gravity, collision detection,
 * line clearing, scoring, and seven-segment output.
 *
 * Physical Controls:
 * KEY0 = Move right
 * KEY1 = Soft drop
 * KEY2 = Rotate clockwise
 * KEY3 = Move left
 *
 * Keyboard Controls:
 * A/D = Move left/right
 * W = Rotate clockwise
 * S = Soft drop
 * Space = Hard drop
 * R = Restart
 * Q = Return to arcade menu
 *
 * Platform:
 * C99 / POSIX Linux on ARM HPS.
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/time.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "tetris.h"
#include "score_display.h"
#include "button_input.h"

/*
 * Seven Tetromino shapes.
 *
 * Each shape is represented by a 4x4 matrix.
 * Rotations are calculated dynamically.
 */
static const unsigned char
shapes[TETRIS_TYPES][4][4] = {

    /* I */
    {
        {0, 0, 0, 0},
        {1, 1, 1, 1},
        {0, 0, 0, 0},
        {0, 0, 0, 0}
    },

    /* O */
    {
        {0, 0, 0, 0},
        {0, 1, 1, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0}
    },

    /* T */
    {
        {0, 1, 0, 0},
        {1, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0}
    },

    /* S */
    {
        {0, 1, 1, 0},
        {1, 1, 0, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0}
    },

    /* Z */
    {
        {1, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0}
    },

    /* J */
    {
        {1, 0, 0, 0},
        {1, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0}
    },

    /* L */
    {
        {0, 0, 1, 0},
        {1, 1, 1, 0},
        {0, 0, 0, 0},
        {0, 0, 0, 0}
    }
};

static const char names[] = "IOTSZJL";

/**
 * occupied - Check a shape cell after rotation.
 *
 * type: Tetromino type.
 * rot: Rotation state, 0 through 3.
 * row: Local matrix row.
 * col: Local matrix column.
 *
 * Returns: 1 if occupied, otherwise 0.
 */
static int occupied(int type, int rot, int row, int col)
{
    int r = row;
    int c = col;
    int k;

    // Rotating a square has no visible effect.
    if (type == TETRIS_O) {
        rot = 0;
    }

    // Apply clockwise matrix transformations.
    for (k = 0; k < (rot & 3); ++k) {
        int old_r = r;

        r = 3 - c;
        c = old_r;
    }

    return shapes[type][r][c] != 0;
}

/**
 * tetris_is_over - Check the game's current status.
 *
 * game: Current game state.
 *
 * Returns:
 * 1 if game is over or NULL.
 * 0 if active.
 */
int tetris_is_over(const TetrisGame *game)
{
    return game == NULL ||
           (game->flags & TETRIS_FLAG_OVER) != 0U;
}

/**
 * can_place_rot - Validate a rotated shape's position.
 *
 * g: Current game state.
 * x, y: Proposed piece position.
 * rot: Proposed rotation.
 *
 * Returns: 1 if placement is legal.
 */
static int can_place_rot(
    const TetrisGame *g,
    int x,
    int y,
    int rot
)
{
    int r;
    int c;

    if (g == NULL ||
        g->piece_type < 0 ||
        g->piece_type >= TETRIS_TYPES) {

        return 0;
    }

    for (r = 0; r < 4; ++r) {
        for (c = 0; c < 4; ++c) {

            int bx;
            int by;

            // Ignore empty cells in the matrix.
            if (!occupied(g->piece_type, rot, r, c)) {
                continue;
            }

            bx = x + c;
            by = y + r;

            // Reject movement outside the board.
            if (bx < 0 ||
                bx >= TETRIS_WIDTH ||
                by >= TETRIS_HEIGHT) {

                return 0;
            }

            // Cells above the board are allowed
            // while a piece is spawning.
            if (by >= 0 && g->board[by][bx]) {
                return 0;
            }
        }
    }

    return 1;
}

/**
 * tetris_can_place - Validate active piece placement.
 *
 * game: Current game state.
 * x, y: Proposed position.
 *
 * Returns: 1 if placement is legal.
 */
int tetris_can_place(
    const TetrisGame *game,
    int x,
    int y
)
{
    return game != NULL &&
           can_place_rot(game, x, y, game->rotation);
}

/**
 * next_random - Update the game's random generator.
 *
 * g: Writable game state.
 *
 * Returns: Pseudorandom unsigned integer.
 */
static unsigned int next_random(TetrisGame *g)
{
    // Unsigned overflow is defined in C99.
    g->rng = g->rng * 1664525U + 1013904223U;

    return g->rng;
}

/**
 * next_piece - Select a shape using a shuffled bag.
 *
 * g: Writable game state.
 *
 * Returns: Next Tetromino type.
 *
 * Pseudocode:
 * IF bag empty:
 *     INSERT all seven piece types
 *     SHUFFLE bag
 *
 * REMOVE next piece from bag
 * RETURN selected type
 */
static int next_piece(TetrisGame *g)
{
    int i;

    if (g->bag_left == 0) {

        // Refill with one of every Tetromino.
        for (i = 0; i < TETRIS_TYPES; ++i) {
            g->bag[i] = (unsigned char)i;
        }

        // Shuffle the seven pieces.
        for (i = TETRIS_TYPES - 1; i > 0; --i) {

            int j = (int)(
                next_random(g) % (unsigned int)(i + 1)
            );

            unsigned char temp = g->bag[i];

            g->bag[i] = g->bag[j];
            g->bag[j] = temp;
        }

        g->bag_left = TETRIS_TYPES;
    }

    return g->bag[--g->bag_left];
}

/**
 * spawn - Spawn the next Tetromino.
 *
 * g: Writable game state.
 *
 * Sets Game Over if the new shape cannot spawn.
 */
static void spawn(TetrisGame *g)
{
    // Select a shape from the seven-piece bag.
    g->piece_type = next_piece(g);

    g->rotation = 0;
    g->piece_x = TETRIS_WIDTH / 2 - 2;
    g->piece_y = -1;

    // Detect overlap with existing locked blocks.
    if (!tetris_can_place(
            g,
            g->piece_x,
            g->piece_y
        )) {

        g->flags |= TETRIS_FLAG_OVER;
    }
}

/**
 * tetris_init_seed - Initialize with deterministic seed.
 *
 * game: Writable game state.
 * seed: Nonzero seed, with zero replaced by one.
 */
void tetris_init_seed(TetrisGame *game, unsigned int seed)
{
    if (game == NULL) {
        return;
    }

    // Clear all fields, including the board.
    memset(game, 0, sizeof(*game));

    game->rng = seed ? seed : 1U;

    spawn(game);
}

/**
 * tetris_init - Initialize using the current time.
 *
 * game: Writable game state.
 */
void tetris_init(TetrisGame *game)
{
    tetris_init_seed(
        game,
        (unsigned int)time(NULL)
    );
}

/**
 * tetris_move - Move a piece horizontally.
 *
 * game: Writable game state.
 * dx: -1 for left or +1 for right.
 *
 * Returns: 1 if movement succeeds.
 */
int tetris_move(TetrisGame *game, int dx)
{
    if (tetris_is_over(game) ||
        (dx != -1 && dx != 1) ||
        !tetris_can_place(
            game,
            game->piece_x + dx,
            game->piece_y
        )) {

        return 0;
    }

    // Apply legal horizontal movement.
    game->piece_x += dx;

    return 1;
}

/**
 * tetris_rotate - Rotate the active shape clockwise.
 *
 * game: Writable game state.
 *
 * Returns: 1 on successful rotation.
 *
 * Pseudocode:
 * CALCULATE next rotation
 * TRY rotation at current position
 * TRY small horizontal offsets if blocked
 * ACCEPT first valid placement
 * OTHERWISE reject rotation
 */
int tetris_rotate(TetrisGame *game)
{
    static const int kicks[] = {
        0, -1, 1, -2, 2
    };

    int next;
    int i;

    if (tetris_is_over(game)) {
        return 0;
    }

    // O-piece rotation is visually unchanged.
    if (game->piece_type == TETRIS_O) {
        return 1;
    }

    next = (game->rotation + 1) & 3;

    // Try modest horizontal wall kicks.
    for (i = 0; i < 5; ++i) {

        if (can_place_rot(
                game,
                game->piece_x + kicks[i],
                game->piece_y,
                next
            )) {

            game->piece_x += kicks[i];
            game->rotation = next;

            return 1;
        }
    }

    return 0;
}

/**
 * tetris_clear_lines - Remove completed board rows.
 *
 * game: Writable game state.
 *
 * Returns: Number of lines cleared.
 *
 * Awards 100 points per completed line.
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

        // Check whether the entire row is filled.
        for (x = 0; x < TETRIS_WIDTH; ++x) {

            if (!game->board[y][x]) {
                full = 0;
                break;
            }
        }

        if (!full) {
            continue;
        }

        ++cleared;

        // Shift rows downward after a clear.
        for (above = y; above > 0; --above) {

            memcpy(
                game->board[above],
                game->board[above - 1],
                sizeof(game->board[above])
            );
        }

        // Clear the new top row.
        memset(
            game->board[0],
            0,
            sizeof(game->board[0])
        );

        // Examine this row again after shifting.
        ++y;
    }

    game->lines += (unsigned int)cleared;

    game->score += (unsigned int)cleared * 100U;

    return cleared;
}

/**
 * lock_piece - Lock the active Tetromino into the board.
 *
 * g: Writable game state.
 *
 * Pseudocode:
 * COPY active piece into locked board
 * DETECT any blocks above the board
 * INCREMENT locked piece count
 * CLEAR completed rows
 * IF overflow:
 *     SET Game Over
 * ELSE:
 *     SPAWN next piece
 */
static void lock_piece(TetrisGame *g)
{
    int r;
    int c;
    int overflow = 0;

    for (r = 0; r < 4; ++r) {
        for (c = 0; c < 4; ++c) {

            int x;
            int y;

            if (!occupied(
                    g->piece_type,
                    g->rotation,
                    r,
                    c
                )) {
                continue;
            }

            x = g->piece_x + c;
            y = g->piece_y + r;

            // A locked block above the board
            // causes Game Over.
            if (y < 0) {

                overflow = 1;

            } else {

                g->board[y][x] =
                    (unsigned char)(g->piece_type + 1);
            }
        }
    }

    ++g->pieces_locked;

    // Clear rows and update the score.
    tetris_clear_lines(g);

    if (overflow) {

        g->flags |= TETRIS_FLAG_OVER;

    } else {

        spawn(g);
    }
}

/**
 * tetris_tick - Apply one gravity update.
 *
 * game: Writable game state.
 *
 * Returns:
 * 1 if the active piece moved downward.
 * 0 if it locked or the game ended.
 */
int tetris_tick(TetrisGame *game)
{
    if (tetris_is_over(game)) {
        return 0;
    }

    // Try descending by one cell.
    if (tetris_can_place(
            game,
            game->piece_x,
            game->piece_y + 1
        )) {

        ++game->piece_y;
        return 1;
    }

    // Lock the piece when downward movement is blocked.
    lock_piece(game);

    return 0;
}

/**
 * tetris_hard_drop - Drop the active piece immediately.
 *
 * game: Writable game state.
 */
void tetris_hard_drop(TetrisGame *game)
{
    if (tetris_is_over(game)) {
        return;
    }

    // Continue descending until the piece locks.
    while (tetris_tick(game)) {
        // Descent is handled by tetris_tick().
    }
}

/**
 * tetris_render - Display the board and active shape.
 *
 * game: Current game state.
 *
 * Board:
 * '#' = locked block
 * 'O' = active Tetromino block
 * '.' = empty cell
 */
void tetris_render(const TetrisGame *game)
{
    int x;
    int y;
    int r;
    int c;

    if (game == NULL) {
        return;
    }

    // Clear terminal before rendering.
    printf("\033[H\033[J");

    puts("=== TETRIS - RELEASE 4 ===");

    printf(
        "Score: %u   Lines: %u   Locked: %u   Piece: %c\n",
        game->score,
        game->lines,
        game->pieces_locked,
        names[game->piece_type]
    );

    puts("+----------+");

    // Draw all twenty board rows.
    for (y = 0; y < TETRIS_HEIGHT; ++y) {

        char row[TETRIS_WIDTH + 1];

        // Draw existing locked pieces.
        for (x = 0; x < TETRIS_WIDTH; ++x) {

            row[x] = game->board[y][x] ? '#' : '.';
        }

        // Overlay the current moving piece.
        if (!tetris_is_over(game)) {

            for (r = 0; r < 4; ++r) {
                for (c = 0; c < 4; ++c) {

                    if (occupied(
                            game->piece_type,
                            game->rotation,
                            r,
                            c
                        ) &&
                        game->piece_y + r == y) {

                        int bx = game->piece_x + c;

                        if (bx >= 0 && bx < TETRIS_WIDTH) {
                            row[bx] = 'O';
                        }
                    }
                }
            }
        }

        row[TETRIS_WIDTH] = '\0';

        printf("|%s|\n", row);
    }

    puts("+----------+");

    puts("A/D: Move left/right");
    puts("W: Rotate clockwise");
    puts("S: Soft drop");
    puts("Space: Hard drop");
    puts("KEY0: Right | KEY1: Soft drop");
    puts("KEY2: Rotate | KEY3: Left");
    puts("R: Restart | Q: Arcade menu");
    puts("Gravity is automatic. No Enter required.");

    if (tetris_is_over(game)) {
        puts("GAME OVER - press R to restart or Q for menu.");
    }

    fflush(stdout);
}

/**
 * now_ms - Read monotonic elapsed time in milliseconds.
 *
 * Returns: Milliseconds on the monotonic clock.
 */
static long long now_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000LL +
           ts.tv_nsec / 1000000LL;
}

/**
 * read_key - Read a keyboard character without Enter.
 *
 * timeout_ms: Maximum waiting time.
 *
 * Returns:
 * Character code if input received.
 * -1 if timeout or interrupted.
 * -2 if EOF or input error.
 */
static int read_key(int timeout_ms)
{
    fd_set fds;
    struct timeval tv;
    unsigned char key;
    int result;

    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);

    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;

    // Wait for input or the timeout.
    result = select(
        STDIN_FILENO + 1,
        &fds,
        NULL,
        NULL,
        &tv
    );

    if (result == 0 ||
        (result < 0 && errno == EINTR)) {
        return -1;
    }

    if (result < 0 ||
        read(STDIN_FILENO, &key, 1) != 1) {
        return -2;
    }

    return tolower((unsigned char)key);
}

/**
 * tetris_start - Run the real-time Tetris game.
 *
 * Pseudocode:
 *
 * SAVE terminal settings
 * ENABLE immediate keyboard input
 * INITIALIZE physical pushbuttons
 * INITIALIZE Tetris
 * ACTIVATE seven-segment display
 * SCHEDULE first gravity tick
 *
 * WHILE running:
 *     READ keyboard with timeout
 *     READ physical pushbuttons
 *
 *     IF A/D or KEY3/KEY0:
 *         MOVE piece horizontally
 *     IF W or KEY2:
 *         ROTATE piece
 *     IF S or KEY1:
 *         SOFT DROP
 *     IF SPACE:
 *         HARD DROP
 *     IF R:
 *         RESTART and reset physical score
 *     IF Q:
 *         EXIT
 *
 *     IF gravity deadline reached:
 *         ADVANCE piece downward
 *
 *     UPDATE physical score display
 *     RENDER changes
 *
 * DEACTIVATE seven-segment display
 * RELEASE physical pushbuttons
 * RESTORE terminal settings
 */
void tetris_start(void)
{
    TetrisGame game;

    struct termios saved;
    struct termios raw;

    long long deadline;

    unsigned int previous_buttons = 0U;

    int buttons_ready = 0;
    int running = 1;

    // Require an interactive terminal.
    if (!isatty(STDIN_FILENO) ||
        tcgetattr(STDIN_FILENO, &saved) != 0) {

        puts("Tetris requires an interactive terminal.");
        return;
    }

    raw = saved;

    // Disable canonical input and keyboard echo.
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);

    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) {

        perror("Tetris terminal setup failed");
        return;
    }

    /*
     * Initialize physical pushbuttons.
     * Keyboard controls remain available if initialization fails.
     */
    buttons_ready = (button_input_start() == 1);

    if (buttons_ready) {
        previous_buttons = button_input_read();
    } else {
        fprintf(
            stderr,
            "Tetris physical buttons unavailable; "
            "keyboard controls remain active.\n"
        );
    }

    // Activate HEX hardware only while Tetris is playing.
    if (!score_display_start()) {
        fprintf(
            stderr,
            "Tetris HEX display unavailable; "
            "terminal game continues.\n"
        );
    }

    // Initialize the game and falling clock.
    tetris_init(&game);

    // Every new game starts with score zero.
    score_display_show(game.score);

    deadline = now_ms() + TETRIS_FALL_MS;

    tetris_render(&game);

    while (running) {

        long long remaining = deadline - now_ms();

        unsigned int buttons = 0U;
        unsigned int pressed = 0U;

        int key;
        int changed = 0;

        // Poll regularly so input stays responsive.
        if (remaining < 0) {
            remaining = 0;
        }

        if (remaining > 100) {
            remaining = 100;
        }

        key = read_key((int)remaining);

        /*
         * Read physical buttons and detect new presses.
         * A held button does not repeatedly trigger actions.
         */
        if (buttons_ready) {

            buttons = button_input_read();

            pressed = buttons & ~previous_buttons;

            previous_buttons = buttons;
        }

        // Quit on Q or terminal disconnection.
        if (key == 'q' || key == -2) {
            running = 0;
            break;
        }

        if (key == 'r') {

            // Start a new game.
            tetris_init(&game);

            // Reset the physical score to zero.
            score_display_show(game.score);

            changed = 1;
            deadline = now_ms() + TETRIS_FALL_MS;

        } else if (!tetris_is_over(&game)) {

            // Process keyboard gameplay controls.
            switch (key) {

                case 'a':
                    changed = tetris_move(&game, -1);
                    break;

                case 'd':
                    changed = tetris_move(&game, 1);
                    break;

                case 'w':
                    changed = tetris_rotate(&game);
                    break;

                case 's':
                    (void)tetris_tick(&game);
                    changed = 1;
                    break;

                case ' ':
                    tetris_hard_drop(&game);
                    changed = 1;
                    break;

                default:
                    break;
            }

            // Process physical gameplay controls.
            if (pressed & BUTTON_KEY0) {
                changed |= tetris_move(&game, 1);
            }

            if (pressed & BUTTON_KEY1) {
                (void)tetris_tick(&game);
                changed = 1;
            }

            if (pressed & BUTTON_KEY2) {
                changed |= tetris_rotate(&game);
            }

            if (pressed & BUTTON_KEY3) {
                changed |= tetris_move(&game, -1);
            }
        }

        // Apply gravity independently of keyboard input.
        if (!tetris_is_over(&game) &&
            now_ms() >= deadline) {

            (void)tetris_tick(&game);

            changed = 1;

            deadline += TETRIS_FALL_MS;

            // Avoid rapid catch-up frames after delays.
            if (deadline < now_ms()) {
                deadline = now_ms() + TETRIS_FALL_MS;
            }
        }

        // Redraw only after the game changes.
        if (changed) {

            // Send the current score to the physical displays.
            score_display_show(game.score);

            tetris_render(&game);
        }
    }

    // Blank HEX0-HEX5 and release hardware.
    score_display_stop();

    // Release physical pushbutton mapping.
    if (buttons_ready) {
        button_input_stop();
    }

    // Restore normal terminal behavior.
    (void)tcsetattr(
        STDIN_FILENO,
        TCSANOW,
        &saved
    );
}
