/*
 * File: circle_runner.c
 * Project: DE10 Mini Arcade - SWE-350 Milestone 2, Phase 2
 * Purpose: Turn-based terminal runner; no FPGA registers required.
 */

#include <ctype.h>
#include <stdio.h>
#include <time.h>
#include "circle_runner.h"

/**
 * circle_runner_is_alive - Return 1 while a valid game is still active.
 * game: Pointer to current game; NULL is considered inactive.
 */
int circle_runner_is_alive(const CircleRunner *game)
{
    return game != NULL && (game->flags & CR_FLAG_ALIVE) != 0U;
}

/**
 * circle_runner_init - Reset all game state using a deterministic seed.
 * game: Pointer to writable game state; NULL is ignored.
 * seed: Nonzero pseudorandom seed (zero is replaced with one).
 */
void circle_runner_init(CircleRunner *game, unsigned int seed)
{
    int i;

    if (game == NULL) {
        return;
    }

    // Start with a safe stretch to allow the player to learn the controls.
    for (i = 0; i < CR_WIDTH; ++i) {
        game->terrain[i] = '.';
    }

    game->terrain[CR_WIDTH] = '\0';
    game->score = 0U;
    game->turns = 0U;
    game->rng_state = seed ? seed : 1U;
    game->flags = CR_FLAG_ALIVE;
    game->airborne_ticks = 0;
    game->hazard_cooldown = CR_MIN_HAZARD_SPACING;
}

/**
 * cr_next_tile - Produce a ground, obstacle, or gap tile.
 * game: Valid writable game pointer.
 * Returns: Character representing the next column.
 */
static char cr_next_tile(CircleRunner *game)
{
    unsigned int choice;

    // Use unsigned arithmetic so overflow is defined by C99.
    game->rng_state = game->rng_state * 1664525U + 1013904223U;
    choice = (game->rng_state >> 16) % 10U;

    if (game->hazard_cooldown > 0) {
        --game->hazard_cooldown;
        return '.';
    }

    if (choice == 0U || choice == 1U) {
        game->hazard_cooldown = CR_MIN_HAZARD_SPACING;
        return choice == 0U ? '#' : ' ';
    }

    return '.';
}

/**
 * circle_runner_step - Advance exactly one turn with optional jump input.
 * game: Writable state; NULL or finished games are ignored.
 * jump: Nonzero starts a jump if the player is grounded.
 * Rules: Shift terrain left, append a generated tile, check the player
 *        column, then consume one airborne tick. Each safe turn scores 10.
 */
void circle_runner_step(CircleRunner *game, int jump)
{
    int i;

    if (!circle_runner_is_alive(game)) {
        return;
    }

    // Jump lasts three turns and cannot be refreshed in midair.
    if (jump && game->airborne_ticks == 0) {
        game->airborne_ticks = CR_JUMP_TICKS;
    }

    // Move the terrain toward the player.
    for (i = 0; i < CR_WIDTH - 1; ++i) {
        game->terrain[i] = game->terrain[i + 1];
    }

    game->terrain[CR_WIDTH - 1] = cr_next_tile(game);

    ++game->turns;

    // Both obstacles and gaps are lethal when the player is on the ground.
    if (game->terrain[CR_PLAYER_X] != '.' &&
        game->airborne_ticks == 0) {
        game->flags &= ~CR_FLAG_ALIVE;
    } else {
        game->score += 10U;
    }

    if (game->airborne_ticks > 0) {
        --game->airborne_ticks;
    }
}

/**
 * circle_runner_render - Print the current terrain and player location.
 * game: Pointer to a game state; NULL is ignored.
 */
void circle_runner_render(const CircleRunner *game)
{
    char sky[CR_WIDTH + 1];
    int i;

    if (game == NULL) {
        return;
    }

    for (i = 0; i < CR_WIDTH; ++i) {
        sky[i] = ' ';
    }

    sky[CR_WIDTH] = '\0';

    // Draw player above hazards when airborne.
    if (game->airborne_ticks > 0) {
        sky[CR_PLAYER_X] = 'O';
    }

    printf("\n=== CIRCLE RUNNER ===  Score: %u  Turn: %u\n",
           game->score, game->turns);

    puts(sky);

    sky[CR_PLAYER_X] = game->airborne_ticks > 0 ? ' ' : 'O';

    puts(sky);
    puts(game->terrain);

    puts("Legend: # obstacle, space gap, . ground, O player");
    puts("Controls: J + Enter jump, Enter advance, Q + Enter menu");

    if (!circle_runner_is_alive(game)) {
        puts("GAME OVER - collision with obstacle or gap.");
    }
}

/**
 * circle_runner_start - Run interactive gameplay until quit or EOF.
 *
 * Pseudocode:
 * INITIALIZE game state
 * REPEAT
 *     RENDER game
 *     READ player input
 *     IF game over:
 *         OFFER restart or return to menu
 *     ELSE IF quit:
 *         RETURN to menu
 *     ELSE:
 *         ADVANCE game state
 * UNTIL game ends or player quits
 */
void circle_runner_start(void)
{
    CircleRunner game;
    char input[64];
    int ch;
    int jump;

    circle_runner_init(&game, (unsigned int)time(NULL));

    puts("\n[Circle Runner] Turn-based first playable release.");

    for (;;) {
        circle_runner_render(&game);

        if (!circle_runner_is_alive(&game)) {
            fputs("R + Enter restart, or Enter/Q return to menu: ",
                  stdout);
            fflush(stdout);

            if (fgets(input, sizeof(input), stdin) == NULL) {
                return;
            }

            if (tolower((unsigned char)input[0]) == 'r') {
                circle_runner_init(
                    &game,
                    (unsigned int)time(NULL) + game.turns
                );
                continue;
            }

            return;
        }

        fputs("Move> ", stdout);
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            return;
        }

        // Check for oversized commands.
        for (ch = 0;
             input[ch] != '\0' && ch < (int)sizeof(input) - 1;
             ++ch) {
            if (input[ch] == '\n') {
                break;
            }
        }

        // Flush leftover characters from oversized input.
        if (ch == (int)sizeof(input) - 1 &&
            input[ch - 1] != '\n') {

            int next;

            do {
                next = getchar();
            } while (next != '\n' && next != EOF);

            puts("Command too long. Use J, Q, or Enter.");
            continue;
        }

        ch = tolower((unsigned char)input[0]);

        if (ch == 'q') {
            game.flags |= CR_FLAG_QUIT;
            puts("Returning to the arcade menu.");
            return;
        }

        if (ch != 'j' && ch != '\n') {
            puts("Invalid command. Use J, Q, or Enter.");
            continue;
        }

        jump = (ch == 'j');

        circle_runner_step(&game, jump);
    }
} 