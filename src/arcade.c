
/*
 * File: arcade.c
 * Project: DE10 Mini Arcade - SWE-350 Milestone 2, Release 2
 * Purpose: Menu handling, state management, and game dispatch.
 */
#include <ctype.h>
#include <stdio.h>
#include "arcade.h"
#include "circle_runner.h"
#include "minotaur.h"
#include "tetris.h"

/**
 * arcade_initialize - Initialize the shared arcade context.
 * context: Pointer to writable context (must not be NULL).
 */
void arcade_initialize(ArcadeContext *context)
{
    if (context == NULL) {
        return;
    }

    context->selected_game = ARCADE_EXIT;
    context->state = GAME_READY;
    context->sessions_started = 0U;
    context->status_flags = ARCADE_FLAG_INITIALIZED;
}

/**
 * arcade_display_menu - Print the available game selections.
 */
void arcade_display_menu(void)
{
    puts("\n====================================");
    puts("          " ARCADE_NAME);
    puts("====================================");
    puts("1. Circle Runner");
    puts("2. Minotaur's Labyrinth");
    puts("3. Tetris");
    puts("0. Exit");
    fputs("Select a game: ", stdout);
    fflush(stdout);
}

/**
 * arcade_parse_selection - Validate a complete menu input string.
 * input: A null-terminated string, possibly containing whitespace.
 * selection: Receives a valid selection when the function returns 1.
 * Returns: 1 for inputs 0-3; 0 for malformed or unsupported inputs.
 */
int arcade_parse_selection(const char *input, ArcadeSelection *selection)
{
    const unsigned char *cursor;
    unsigned char value;

    if (input == NULL || selection == NULL) {
        return 0;
    }

    cursor = (const unsigned char *)input;

    // Ignore whitespace preceding the single allowed menu digit.
    while (isspace(*cursor)) {
        ++cursor;
    }

    value = *cursor;

    if (value < (unsigned char)'0' || value > (unsigned char)'3') {
        return 0;
    }

    ++cursor;

    // Reject extra characters, including a second digit.
    while (isspace(*cursor)) {
        ++cursor;
    }

    if (*cursor != '\0') {
        return 0;
    }

    *selection = (ArcadeSelection)(value - (unsigned char)'0');

    return 1;
}

/**
 * arcade_read_selection - Read and validate menu input from stdin.
 * selection: Receives the validated menu choice.
 * Returns: 1 when a choice is available; 0 on EOF/input failure.
 */
int arcade_read_selection(ArcadeSelection *selection)
{
    char buffer[MENU_INPUT_SIZE];
    int ch;

    while (1) {
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            return 0;
        }

        // A line longer than the buffer must not be parsed in pieces.
        if (buffer[0] != '\0') {
            size_t n = 0U;

            while (buffer[n] != '\0') {
                ++n;
            }

            if (n > 0U && buffer[n - 1U] != '\n' && !feof(stdin)) {
                // If there is no newline, consume the rest of the line.
                do {
                    ch = getchar();
                } while (ch != '\n' && ch != EOF);

                puts("Invalid selection. Enter 0, 1, 2, or 3.");
                fputs("Select a game: ", stdout);
                fflush(stdout);
                continue;
            }
        }

        if (arcade_parse_selection(buffer, selection)) {
            return 1;
        }

        puts("Invalid selection. Enter 0, 1, 2, or 3.");
        fputs("Select a game: ", stdout);
        fflush(stdout);
    }
}

/**
 * arcade_dispatch - Mark a session active and run the chosen game module.
 * context: Initialized shared arcade context.
 * selection: One of the three valid game selections.
 */
void arcade_dispatch(ArcadeContext *context, ArcadeSelection selection)
{
    if (context == NULL ||
        !(context->status_flags & ARCADE_FLAG_INITIALIZED)) {
        return;
    }

    if (selection < ARCADE_CIRCLE_RUNNER ||
        selection > ARCADE_TETRIS) {
        return;
    }

    context->selected_game = selection;
    context->state = GAME_RUNNING;
    ++context->sessions_started;

    // Each game owns its own hardware resources.
    switch (selection) {
        case ARCADE_CIRCLE_RUNNER:
            circle_runner_start();
            break;

        case ARCADE_MINOTAUR:
            minotaur_start();
            break;

        case ARCADE_TETRIS:
            tetris_start();
            break;

        default:
            break;
    }

    // The next iteration returns to the shared menu.
    context->selected_game = ARCADE_EXIT;
    context->state = GAME_READY;
}

/**
 * arcade_shutdown - Mark the shared application state as uninitialized.
 * context: Initialized arcade context.
 */
void arcade_shutdown(ArcadeContext *context)
{
    if (context != NULL) {
        context->status_flags &= ~ARCADE_FLAG_INITIALIZED;
    }
}
