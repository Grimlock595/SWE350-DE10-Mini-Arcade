
/*
 * File: circle_runner.c
 * Project: DE10 Mini Arcade - SWE-350 Milestone 4, Release 4
 * Purpose: Real-time runner with 4+3 jumps, six-tick descents,
 *          ten-second glide ability, and at least eight clear
 *          columns between ALL hazard groups.
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <sys/select.h>
#include <sys/time.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "circle_runner.h"
#include "score_display.h"
#include "button_input.h"

/**
 * circle_runner_is_alive - Check the current game state.
 * game: Pointer to game state.
 * Returns: 1 if alive, otherwise 0.
 */
int circle_runner_is_alive(const CircleRunner *game)
{
    return game != NULL && (game->flags & CR_FLAG_ALIVE) != 0U;
}

/**
 * circle_runner_init - Initialize or reset the game.
 * game: Writable game state.
 * seed: Random seed, with zero replaced by one.
 */
void circle_runner_init(CircleRunner *game, unsigned int seed)
{
    int i;

    if (game == NULL) {
        return;
    }

    // Start with safe terrain and no obstacles.
    for (i = 0; i < CR_WIDTH; ++i) {
        game->terrain[i] = '.';
        game->obstacle_heights[i] = 0U;
    }

    game->terrain[CR_WIDTH] = '\0';
    game->score = 0U;
    game->turns = 0U;
    game->rng_state = seed ? seed : 1U;
    game->flags = CR_FLAG_ALIVE;

    // Reset player physics.
    game->height = 0;
    game->vertical_velocity = 0;
    game->jumps_used = 0;
    game->fall_start_height = 0;
    game->fall_ticks_remaining = 0;

    // Reset glide ability.
    game->is_gliding = 0;
    game->glide_used = 0;
    game->glide_start_ms = 0LL;

    // Reset obstacle generation.
    game->hazard_cooldown = CR_GROUP_SPACING;
    game->run_remaining = 0;
    game->run_tile = '.';
    game->run_height = 0U;
}

/**
 * circle_runner_toggle_glide - Activate or deactivate gliding.
 * game: Writable game state.
 * now_ms: Current time in milliseconds.
 * Returns: 1 if the glide state changed, otherwise 0.
 */
int circle_runner_toggle_glide(CircleRunner *game, long long now_ms)
{
    if (!circle_runner_is_alive(game)) {
        return 0;
    }

    // Pressing glide again stops the current glide.
    if (game->is_gliding) {
        game->is_gliding = 0;
        return 1;
    }

    // Glide can only activate after the first jump.
    if (game->jumps_used == 0 ||
        game->glide_used ||
        game->height <= 0) {
        return 0;
    }

    game->is_gliding = 1;
    game->glide_used = 1;
    game->glide_start_ms = now_ms;

    return 1;
}

/**
 * circle_runner_update_glide - Stop gliding when its timer expires.
 * game: Writable game state.
 * now_ms: Current time in milliseconds.
 */
void circle_runner_update_glide(CircleRunner *game, long long now_ms)
{
    if (game == NULL || !game->is_gliding) {
        return;
    }

    // Automatically end glide after ten seconds.
    if (now_ms - game->glide_start_ms >= CR_GLIDE_DURATION_MS) {
        game->is_gliding = 0;
    }
}

/**
 * cr_random - Generate a deterministic pseudorandom number.
 * game: Valid writable game state.
 * Returns: Unsigned pseudorandom value.
 */
static unsigned int cr_random(CircleRunner *game)
{
    // Unsigned overflow is defined in C99.
    game->rng_state =
        game->rng_state * 1664525U + 1013904223U;

    return game->rng_state >> 16;
}

/**
 * cr_next_tile - Generate one terrain column.
 * game: Writable game state.
 * height: Receives the obstacle height.
 * Returns: '.', ' ', '*' or '#'.
 *
 * Pseudocode:
 *
 * IF a hazard group is active:
 *     GENERATE its next column
 *
 * ELSE IF the spacing cooldown is active:
 *     GENERATE one clear ground column
 *
 * ELSE:
 *     RANDOMLY select a new hazard group
 *     GENERATE its first column
 *     SET cooldown to eight clear columns
 *
 * The cooldown begins only after the complete group
 * has been generated.
 */
static char cr_next_tile(CircleRunner *game,
                         unsigned char *height)
{
    unsigned int choice;
    int width = 1;

    char tile = '.';
    unsigned char obstacle = 0U;

    *height = 0U;

    // Continue generating the current obstacle group.
    if (game->run_remaining > 0) {

        --game->run_remaining;

        // Adjacent common stacks may have different heights.
        if (game->run_tile == '#') {
            game->run_height = (unsigned char)(
                CR_COMMON_STACK_MIN_HEIGHT +
                cr_random(game) % 2U
            );
        }

        *height = game->run_height;

        return game->run_tile;
    }

    // Enforce eight safe columns between obstacle groups.
    if (game->hazard_cooldown > 0) {

        --game->hazard_cooldown;

        return '.';
    }

    // Randomly choose what to generate next.
    choice = cr_random(game) % 12U;

    if (choice <= 2U) {

        // Pits have a width of two, three, or four.
        tile = ' ';

        width = CR_PIT_MIN_WIDTH +
            (int)(
                cr_random(game) %
                (unsigned int)(
                    CR_PIT_MAX_WIDTH -
                    CR_PIT_MIN_WIDTH + 1
                )
            );

    } else if (choice <= 5U) {

        // Bush groups contain one to three bushes.
        tile = '*';
        obstacle = 1U;

        width = CR_BUSH_MIN_WIDTH +
            (int)(
                cr_random(game) %
                (unsigned int)(
                    CR_BUSH_MAX_WIDTH -
                    CR_BUSH_MIN_WIDTH + 1
                )
            );

    } else if (choice == 6U) {

        // Tall stacks consist of one four-high column.
        tile = '#';
        obstacle = CR_TALL_STACK_HEIGHT;

    } else if (choice <= 9U) {

        // Common stacks form groups of one to three columns.
        // Each column can be two or three blocks high.
        tile = '#';

        width = CR_STACK_MIN_WIDTH +
            (int)(
                cr_random(game) %
                (unsigned int)(
                    CR_STACK_MAX_WIDTH -
                    CR_STACK_MIN_WIDTH + 1
                )
            );

        obstacle = (unsigned char)(
            CR_COMMON_STACK_MIN_HEIGHT +
            cr_random(game) % 2U
        );

    } else {

        // Extra ground can make gaps longer than eight.
        return '.';
    }

    // Save this group's state.
    game->run_tile = tile;
    game->run_height = obstacle;
    game->run_remaining = width - 1;

    // The next group must wait for eight clear columns.
    game->hazard_cooldown = CR_GROUP_SPACING;

    *height = obstacle;

    return tile;
}

/**
 * circle_runner_step - Advance the game by one tick.
 * game: Writable game state.
 * jump: Nonzero requests the first or second jump.
 * now_ms: Current time in milliseconds.
 *
 * Pseudocode:
 *
 * CHECK whether the glide timer has expired
 *
 * IF an available jump is requested:
 *     ADD four or three rows to player height
 *     RESET the six-tick falling timer
 *     REFRESH glide timer if already gliding and double jumping
 *
 * ELSE IF airborne and not gliding:
 *     UPDATE descent over six ticks
 *
 * MOVE terrain left
 * GENERATE a new terrain column
 * CHECK obstacles and pits
 *
 * IF player survives:
 *     INCREASE score by ten
 *
 * IF player safely lands:
 *     RESTORE both jumps and glide availability
 */
void circle_runner_step(CircleRunner *game, int jump, long long now_ms)
{
    int i;
    int jumped = 0;
    int obstacle_height;

    if (!circle_runner_is_alive(game)) {
        return;
    }

    // Automatically stop glide when its ten-second timer expires.
    circle_runner_update_glide(game, now_ms);

    // Process a first jump or double jump.
    if (jump &&
        game->jumps_used < CR_MAX_JUMPS &&
        (game->jumps_used == 0 || game->height > 0)) {

        game->height +=
            game->jumps_used == 0
            ? CR_FIRST_JUMP
            : CR_SECOND_JUMP;

        if (game->height > CR_MAX_HEIGHT) {
            game->height = CR_MAX_HEIGHT;
        }

        ++game->jumps_used;

        // Every jump begins a fresh six-tick descent.
        game->fall_start_height = game->height;
        game->fall_ticks_remaining = CR_FALL_TICKS;

        // A second jump refreshes the glide timer without ending glide.
        if (game->is_gliding && game->jumps_used == 2) {
            game->glide_start_ms = now_ms;
        }

        jumped = 1;
    }

    // Descend proportionally over exactly six ticks unless gliding.
    if (!jumped && game->height > 0 && !game->is_gliding) {

        if (game->fall_ticks_remaining > 0) {
            --game->fall_ticks_remaining;
        }

        game->height =
            (
                game->fall_start_height *
                game->fall_ticks_remaining +
                CR_FALL_TICKS - 1
            ) / CR_FALL_TICKS;

        if (game->fall_ticks_remaining == 0) {
            game->height = 0;
        }
    }

    game->vertical_velocity =
        game->height > 0 ? -1 : 0;

    // Shift terrain left while preserving obstacle heights.
    for (i = 0; i < CR_WIDTH - 1; ++i) {

        game->terrain[i] = game->terrain[i + 1];

        game->obstacle_heights[i] =
            game->obstacle_heights[i + 1];
    }

    // Generate the next rightmost column.
    game->terrain[CR_WIDTH - 1] =
        cr_next_tile(
            game,
            &game->obstacle_heights[CR_WIDTH - 1]
        );

    ++game->turns;

    // Check the terrain at the player's current column.
    obstacle_height =
        (int)game->obstacle_heights[CR_PLAYER_X];

    if (
        (obstacle_height > 0 &&
         game->height <= obstacle_height) ||

        (game->terrain[CR_PLAYER_X] == ' ' &&
         game->height == 0)
    ) {

        // Touching or landing on an obstacle is fatal.
        game->flags &= ~CR_FLAG_ALIVE;
        return;
    }

    // Award ten points for each successfully survived tick.
    game->score += 10U;

    // Landing safely restores both jumps and glide availability.
    if (game->height == 0 &&
        game->terrain[CR_PLAYER_X] == '.') {

        game->jumps_used = 0;
        game->fall_start_height = 0;
        game->fall_ticks_remaining = 0;

        game->is_gliding = 0;
        game->glide_used = 0;
        game->glide_start_ms = 0LL;
    }
}

/**
 * circle_runner_render - Draw the current game in the terminal.
 * game: Pointer to game state.
 */
void circle_runner_render(const CircleRunner *game)
{
    char line[CR_WIDTH + 1];
    int row;
    int col;

    if (game == NULL) {
        return;
    }

    // Clear the display.
    printf("\033[H\033[J");

    puts("=== DINO RUNNER - RELEASE 4 ===");

    printf(
        "Score: %u   Tick: %u   Height: %d   Jumps: %d/%d\n",
        game->score,
        game->turns,
        game->height,
        game->jumps_used,
        CR_MAX_JUMPS
    );

    printf(
        "Glide: %s\n\n",
        game->is_gliding ? "ACTIVE" :
        game->glide_used ? "USED" : "READY"
    );

    // Draw the sky and obstacle stacks.
    for (row = CR_MAX_HEIGHT; row >= 1; --row) {

        for (col = 0; col < CR_WIDTH; ++col) {

            line[col] =
                (int)game->obstacle_heights[col] >= row
                ? game->terrain[col]
                : ' ';
        }

        if (game->height == row) {
            line[CR_PLAYER_X] = 'O';
        }

        line[CR_WIDTH] = '\0';
        puts(line);
    }

    // Render ground and empty pits.
    for (col = 0; col < CR_WIDTH; ++col) {

        line[col] =
            game->terrain[col] == ' '
            ? ' '
            : '.';
    }

    if (game->height == 0) {
        line[CR_PLAYER_X] = 'O';
    }

    line[CR_WIDTH] = '\0';
    puts(line);

    puts("------------------------------------");
    puts("J / KEY0: jump / double jump");
    puts("G / KEY3: glide   Q: arcade menu");
    puts("#: 2-4 high stacks   *: bushes   gaps: pits");
    puts("Glide lasts 10 seconds and can be stopped with G or KEY3.");
    puts("At least 8 clear ground columns between EVERY group.");

    if (!circle_runner_is_alive(game)) {
        puts("GAME OVER! R + Enter: restart; Enter/Q: menu");
    }

    fflush(stdout);
}

/**
 * cr_now_ms - Read the current time in milliseconds.
 * Returns: Current wall-clock time.
 */
static long long cr_now_ms(void)
{
    struct timeval tv;

    gettimeofday(&tv, NULL);

    return (long long)tv.tv_sec * 1000LL +
           tv.tv_usec / 1000;
}

/**
 * cr_read_key - Wait for one keypress or timeout.
 * timeout_ms: Maximum time to wait.
 *
 * Returns:
 * Character code on success.
 * -1 on timeout or interrupted wait.
 * -2 on error or EOF.
 */
static int cr_read_key(int timeout_ms)
{
    fd_set fds;
    struct timeval tv;
    unsigned char c;
    int ready;

    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);

    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;

    ready = select(
        STDIN_FILENO + 1,
        &fds,
        NULL,
        NULL,
        &tv
    );

    if (ready == 0 ||
        (ready < 0 && errno == EINTR)) {
        return -1;
    }

    if (ready < 0 ||
        read(STDIN_FILENO, &c, 1) != 1) {
        return -2;
    }

    return tolower((unsigned char)c);
}

/**
 * circle_runner_start - Run the real-time terminal game.
 *
 * Pseudocode:
 *
 * SAVE terminal settings
 * ENABLE immediate keyboard input
 * INITIALIZE game and physical pushbuttons
 * ACTIVATE seven-segment display
 *
 * WHILE player is alive:
 *     COLLECT keyboard and physical button inputs
 *     QUEUE up to two jump requests
 *     ACTIVATE OR DEACTIVATE glide
 *     EXIT if Q is pressed
 *     ADVANCE simulation
 *     UPDATE physical score display
 *     RENDER game
 *
 * RESTORE terminal settings
 * OFFER restart or return to menu
 * RELEASE hardware mappings on exit
 */
void circle_runner_start(void)
{
    CircleRunner game;
    struct termios saved;
    struct termios raw;

    char answer[32];

    int key;
    int queued_jumps;
    int buttons_available;

    unsigned int buttons;
    unsigned int previous_buttons = 0U;

    long long deadline;
    long long remaining;

    if (!isatty(STDIN_FILENO) ||
        tcgetattr(STDIN_FILENO, &saved) != 0) {

        puts("Dino Runner requires an interactive terminal.");
        return;
    }

    raw = saved;

    // Disable canonical input and keyboard echo.
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);

    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) {
        perror("Failed to configure terminal");
        return;
    }

    // Start the HEX driver for Dino Runner only.
    if (!score_display_start()) {
        fprintf(
            stderr,
            "Dino HEX display unavailable; "
            "terminal game continues.\n"
        );
    }

    // Initialize physical pushbutton input.
    buttons_available = button_input_start();

    if (!buttons_available) {
        fprintf(
            stderr,
            "Physical buttons unavailable; "
            "keyboard controls remain active.\n"
        );
    } else {
        previous_buttons = button_input_read();
    }

    for (;;) {

        circle_runner_init(
            &game,
            (unsigned int)time(NULL)
        );

        // Reset HEX display when starting or restarting.
        score_display_show(game.score);

        queued_jumps = 0;

        if (buttons_available) {
            previous_buttons = button_input_read();
        }

        deadline = cr_now_ms() + CR_FRAME_MS;

        circle_runner_render(&game);

        while (circle_runner_is_alive(&game)) {

            // Input processing does not accelerate the game clock.
            while (
                (remaining = deadline - cr_now_ms()) > 0
            ) {

                // Poll keyboard without delaying physical button checks.
                key = cr_read_key(
                    remaining > 10LL ? 10 : (int)remaining
                );

                if (key == -2 || key == 'q') {
                    game.flags |= CR_FLAG_QUIT;
                    break;
                }

                if (key == 'j' &&
                    queued_jumps < CR_MAX_JUMPS) {

                    ++queued_jumps;
                }

                // G toggles glide during an airborne sequence.
                if (key == 'g') {
                    circle_runner_toggle_glide(
                        &game,
                        cr_now_ms()
                    );
                }

                // Read physical pushbuttons when hardware is available.
                if (buttons_available) {

                    buttons = button_input_read();

                    // Detect buttons that have just transitioned to pressed.
                    if ((buttons & BUTTON_KEY0) != 0U &&
                        (previous_buttons & BUTTON_KEY0) == 0U &&
                        queued_jumps < CR_MAX_JUMPS) {

                        ++queued_jumps;
                    }

                    // KEY3 performs the same action as G.
                    if ((buttons & BUTTON_KEY3) != 0U &&
                        (previous_buttons & BUTTON_KEY3) == 0U) {

                        circle_runner_toggle_glide(
                            &game,
                            cr_now_ms()
                        );
                    }

                    // Save the complete button state for the next poll.
                    previous_buttons = buttons;
                }
            }

            if ((game.flags & CR_FLAG_QUIT) != 0U) {
                break;
            }

            // Advance gameplay on the scheduled tick.
            circle_runner_step(
                &game,
                queued_jumps > 0,
                cr_now_ms()
            );

            if (queued_jumps > 0) {
                --queued_jumps;
            }

            // Show the current score after each tick.
            score_display_show(game.score);

            circle_runner_render(&game);

            deadline += CR_FRAME_MS;

            // Prevent accumulated delays from speeding up the game.
            if (deadline < cr_now_ms()) {
                deadline = cr_now_ms() + CR_FRAME_MS;
            }
        }

        // Restore normal terminal input for the restart menu.
        tcsetattr(
            STDIN_FILENO,
            TCSANOW,
            &saved
        );

        if ((game.flags & CR_FLAG_QUIT) != 0U) {
            break;
        }

        fputs(
            "R + Enter to restart; Enter/Q to return: ",
            stdout
        );

        fflush(stdout);

        if (fgets(answer, sizeof(answer), stdin) == NULL ||
            tolower((unsigned char)answer[0]) != 'r') {
            break;
        }

        // Reactivate immediate keyboard input on restart.
        if (tcsetattr(
                STDIN_FILENO,
                TCSANOW,
                &raw
            ) != 0) {
            break;
        }
    }

    // Release physical button mapping.
    if (buttons_available) {
        button_input_stop();
    }

    // Clear HEX0-HEX5 and release the FPGA memory mapping.
    score_display_stop();
}
