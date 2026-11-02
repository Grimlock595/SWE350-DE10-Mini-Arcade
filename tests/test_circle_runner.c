/*
 * File: test_circle_runner.c
 * Project: DE10 Mini Arcade
 * Purpose: Automated Circle Runner gameplay tests.
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "circle_runner.h"

/**
 * main - Exercise initialization, hazard collision, jumping, scoring,
 * scrolling, deterministic generation, and game reset.
 *
 * Returns: 0 if all tests pass.
 */
int main(void)
{
    CircleRunner game;
    CircleRunner other;
    unsigned int i;

    // Test initial game state.
    circle_runner_init(&game, 123U);

    assert(circle_runner_is_alive(&game));
    assert(game.score == 0U && game.turns == 0U);
    assert(strlen(game.terrain) == CR_WIDTH);
    assert(game.terrain[CR_PLAYER_X] == '.');

    // Test collision with an obstacle.
    game.terrain[CR_PLAYER_X + 1] = '#';

    circle_runner_step(&game, 0);

    assert(!circle_runner_is_alive(&game));
    assert(game.score == 0U);

    // Verify that finished games do not advance.
    circle_runner_step(&game, 1);

    assert(game.turns == 1U);

    // Test collision with a gap.
    circle_runner_init(&game, 123U);

    game.terrain[CR_PLAYER_X + 1] = ' ';

    circle_runner_step(&game, 0);

    assert(!circle_runner_is_alive(&game));

    // Test jumping over an obstacle.
    circle_runner_init(&game, 123U);

    game.terrain[CR_PLAYER_X + 1] = '#';

    circle_runner_step(&game, 1);

    assert(circle_runner_is_alive(&game));
    assert(game.airborne_ticks == CR_JUMP_TICKS - 1);
    assert(game.score == 10U);

    // Test that a second jump cannot begin in midair.
    circle_runner_step(&game, 1);

    assert(game.airborne_ticks == CR_JUMP_TICKS - 2);

    // Test landing after the jump timer expires.
    circle_runner_step(&game, 0);

    assert(game.airborne_ticks == 0);
    assert(game.score == 30U);

    // Test jumping again after landing.
    circle_runner_step(&game, 1);

    assert(game.airborne_ticks == CR_JUMP_TICKS - 1);

    // Test deterministic terrain generation.
    circle_runner_init(&game, 7U);
    circle_runner_init(&other, 7U);

    for (i = 0U; i < 70U; ++i) {

        // Keep both players airborne for terrain generation testing.
        game.terrain[CR_PLAYER_X] = '.';
        other.terrain[CR_PLAYER_X] = '.';

        game.airborne_ticks = CR_JUMP_TICKS;
        other.airborne_ticks = CR_JUMP_TICKS;

        circle_runner_step(&game, 0);
        circle_runner_step(&other, 0);

        assert(strcmp(game.terrain, other.terrain) == 0);
    }

    assert(game.score == 700U);

    // Test game reset.
    circle_runner_init(&game, 0U);

    assert(game.score == 0U && game.turns == 0U);
    assert(game.rng_state == 1U);
    assert(circle_runner_is_alive(&game));

    // Test null pointer handling.
    assert(!circle_runner_is_alive(NULL));

    circle_runner_step(NULL, 1);
    circle_runner_init(NULL, 1U);

    puts("PASS: Circle Runner initialization, collision, "
         "jumping, scrolling, scoring and reset tests");

    return 0;
}