
/*
 * File: test_circle_runner.c
 * Project: DE10 Mini Arcade - SWE-350 Milestone 4, Release 4
 * Purpose: Test jump physics, glide ability, collisions,
 *          deterministic generation, and obstacle spacing.
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "circle_runner.h"

/**
 * set_incoming - Place a specified obstacle one column ahead.
 * g: Writable game state.
 * tile: Terrain character.
 * height: Obstacle height.
 */
static void set_incoming(CircleRunner *g,
                         char tile,
                         unsigned char height)
{
    g->terrain[CR_PLAYER_X + 1] = tile;
    g->obstacle_heights[CR_PLAYER_X + 1] = height;
}

/**
 * safe_step_at - Advance safely using a specified timestamp.
 * g: Writable game state.
 * jump: Nonzero requests a jump.
 * now_ms: Current time in milliseconds.
 */
static void safe_step_at(CircleRunner *g,
                         int jump,
                         long long now_ms)
{
    set_incoming(g, '.', 0U);

    circle_runner_step(g, jump, now_ms);

    assert(circle_runner_is_alive(g));
}

/**
 * safe_step - Advance safely using a zero timestamp.
 * g: Writable game state.
 * jump: Nonzero requests a jump.
 */
static void safe_step(CircleRunner *g, int jump)
{
    safe_step_at(g, jump, 0LL);
}

/**
 * test_falling - Verify first jump, second jump,
 * two-jump limit, and six-tick descent.
 */
static void test_falling(void)
{
    CircleRunner g;
    int i;

    circle_runner_init(&g, 123U);

    // First jump raises the player four rows.
    safe_step(&g, 1);

    assert(g.height == CR_FIRST_JUMP);
    assert(g.fall_ticks_remaining == CR_FALL_TICKS);

    // Descend over six ticks.
    for (i = 1; i <= CR_FALL_TICKS; ++i) {
        safe_step(&g, 0);

        if (i < CR_FALL_TICKS) {
            assert(g.height > 0);
            assert(g.fall_ticks_remaining == CR_FALL_TICKS - i);
        } else {
            assert(g.height == 0);
            assert(g.jumps_used == 0);
        }
    }

    // Verify the second jump adds three rows.
    circle_runner_init(&g, 123U);

    safe_step(&g, 1);
    safe_step(&g, 0);

    assert(g.height == 4);

    safe_step(&g, 1);

    assert(g.height == 7);
    assert(g.jumps_used == 2);
    assert(g.fall_ticks_remaining == CR_FALL_TICKS);

    // A third jump cannot be performed.
    safe_step(&g, 1);

    assert(g.height < 7);
    assert(g.jumps_used == 2);

    // Finish the remaining falling ticks.
    for (i = 1; i < CR_FALL_TICKS; ++i) {
        safe_step(&g, 0);
    }

    assert(g.height == 0);
    assert(g.jumps_used == 0);

    puts("PASS: 4+3 jumps, two-jump limit, six-tick descents");
}

/**
 * test_glide - Verify glide activation, movement,
 * manual cancellation, expiration, and jump timer refresh.
 */
static void test_glide(void)
{
    CircleRunner g;
    int i;

    // TEST 1: Glide cannot activate before jumping.
    circle_runner_init(&g, 123U);

    assert(circle_runner_toggle_glide(&g, 1000LL) == 0);
    assert(g.is_gliding == 0);
    assert(g.glide_used == 0);

    // TEST 2: Glide activates after the first jump.
    safe_step_at(&g, 1, 1000LL);

    assert(g.height == CR_FIRST_JUMP);
    assert(circle_runner_toggle_glide(&g, 1000LL) == 1);
    assert(g.is_gliding == 1);
    assert(g.glide_used == 1);

    // TEST 3: Player remains at the same height while gliding.
    safe_step_at(&g, 0, 2000LL);

    assert(g.height == CR_FIRST_JUMP);
    assert(g.is_gliding == 1);

    safe_step_at(&g, 0, 5000LL);

    assert(g.height == CR_FIRST_JUMP);
    assert(g.is_gliding == 1);

    puts("PASS: Glide activation and suspended falling");

    // TEST 4: Glide automatically expires after ten seconds.
    safe_step_at(&g, 0, 10999LL);

    assert(g.is_gliding == 1);
    assert(g.height == CR_FIRST_JUMP);

    safe_step_at(&g, 0, 11000LL);

    assert(g.is_gliding == 0);
    assert(g.glide_used == 1);
    assert(g.fall_ticks_remaining == CR_FALL_TICKS - 1);

    puts("PASS: Automatic ten-second glide expiration");

    // TEST 5: Pressing G again manually stops glide.
    circle_runner_init(&g, 123U);

    safe_step_at(&g, 1, 1000LL);

    assert(circle_runner_toggle_glide(&g, 1000LL) == 1);
    assert(g.is_gliding == 1);

    assert(circle_runner_toggle_glide(&g, 2000LL) == 1);
    assert(g.is_gliding == 0);

    assert(g.glide_used == 1);

    safe_step_at(&g, 0, 2000LL);

    assert(g.fall_ticks_remaining == CR_FALL_TICKS - 1);

    // Glide cannot be reused during the same jump sequence.
    assert(circle_runner_toggle_glide(&g, 3000LL) == 0);

    puts("PASS: Manual glide cancellation and one-use restriction");

    // TEST 6: A second jump refreshes the glide timer.
    circle_runner_init(&g, 123U);

    safe_step_at(&g, 1, 1000LL);

    assert(circle_runner_toggle_glide(&g, 1000LL) == 1);

    // The second jump occurs before the original timer expires.
    safe_step_at(&g, 1, 9000LL);

    assert(g.height == CR_FIRST_JUMP + CR_SECOND_JUMP);
    assert(g.jumps_used == 2);
    assert(g.is_gliding == 1);
    assert(g.glide_start_ms == 9000LL);

    // The refreshed timer remains active until its new deadline.
    safe_step_at(&g, 0, 18999LL);

    assert(g.is_gliding == 1);
    assert(g.height == 7);

    // It expires ten seconds after the second jump.
    safe_step_at(&g, 0, 19000LL);

    assert(g.is_gliding == 0);
    assert(g.glide_used == 1);

    puts("PASS: Second jump refreshes glide timer");

    // TEST 7: Safe landing restores glide availability.
    circle_runner_init(&g, 123U);

    safe_step_at(&g, 1, 1000LL);

    assert(circle_runner_toggle_glide(&g, 1000LL) == 1);

    // Manually stop glide and allow the player to land.
    assert(circle_runner_toggle_glide(&g, 2000LL) == 1);

    for (i = 0; i < CR_FALL_TICKS; ++i) {
        safe_step_at(&g, 0, 2000LL + (long long)i * CR_FRAME_MS);
    }

    assert(g.height == 0);
    assert(g.jumps_used == 0);
    assert(g.is_gliding == 0);
    assert(g.glide_used == 0);
    assert(g.glide_start_ms == 0LL);

    // A new jump sequence can use glide again.
    safe_step_at(&g, 1, 4000LL);

    assert(circle_runner_toggle_glide(&g, 4000LL) == 1);
    assert(g.is_gliding == 1);

    puts("PASS: Landing restores glide availability");
}

/**
 * test_generation - Verify generated obstacle groups.
 */
static void test_generation(void)
{
    enum { N = 15000 };

    static char tiles[N];
    static unsigned char heights[N];

    CircleRunner g;
    CircleRunner other;

    unsigned int i;
    int pos = 0;
    int groups = 0;

    int pits = 0;
    int bushes = 0;
    int commons = 0;
    int talls = 0;

    circle_runner_init(&g, 827U);
    circle_runner_init(&other, 827U);

    // Generate a long deterministic terrain sequence.
    for (i = 0U; i < N; ++i) {
        safe_step(&g, 0);
        safe_step(&other, 0);

        assert(strcmp(g.terrain, other.terrain) == 0);

        assert(memcmp(
            g.obstacle_heights,
            other.obstacle_heights,
            sizeof(g.obstacle_heights)
        ) == 0);

        tiles[i] = g.terrain[CR_WIDTH - 1];
        heights[i] = g.obstacle_heights[CR_WIDTH - 1];
    }

    // Examine the generated sequence.
    while (pos < N) {
        int clear = 0;
        int start;
        int width;

        // Count consecutive clear columns.
        while (pos < N && tiles[pos] == '.') {
            assert(heights[pos] == 0U);
            ++clear;
            ++pos;
        }

        if (pos == N) {
            break;
        }

        // Every group after the first requires eight clear columns.
        if (groups > 0) {
            assert(clear >= CR_GROUP_SPACING);
        }

        start = pos;

        if (tiles[pos] == ' ') {
            // Verify pit width.
            while (pos < N && tiles[pos] == ' ') {
                assert(heights[pos] == 0U);
                ++pos;
            }

            width = pos - start;

            if (pos < N) {
                assert(width >= CR_PIT_MIN_WIDTH);
                assert(width <= CR_PIT_MAX_WIDTH);
            }

            ++pits;

        } else if (tiles[pos] == '*') {
            // Verify bush group width.
            while (pos < N && tiles[pos] == '*') {
                assert(heights[pos] == 1U);
                ++pos;
            }

            width = pos - start;

            if (pos < N) {
                assert(width >= CR_BUSH_MIN_WIDTH);
                assert(width <= CR_BUSH_MAX_WIDTH);
            }

            ++bushes;

        } else {
            assert(tiles[pos] == '#');

            if (heights[pos] == CR_TALL_STACK_HEIGHT) {
                // Four-high stacks are individual columns.
                ++pos;
                ++talls;

            } else {
                // Common stacks may be two or three high.
                while (
                    pos < N &&
                    tiles[pos] == '#' &&
                    heights[pos] != CR_TALL_STACK_HEIGHT
                ) {
                    assert(heights[pos] >= CR_COMMON_STACK_MIN_HEIGHT);
                    assert(heights[pos] <= CR_COMMON_STACK_MAX_HEIGHT);
                    ++pos;
                }

                width = pos - start;

                if (pos < N) {
                    assert(width >= CR_STACK_MIN_WIDTH);
                    assert(width <= CR_STACK_MAX_WIDTH);
                }

                ++commons;
            }
        }

        ++groups;
    }

    // Ensure the generator produces every hazard category.
    assert(groups > 10);
    assert(pits > 0);
    assert(bushes > 0);
    assert(commons > 0);
    assert(talls > 0);

    puts("PASS: 15,000 deterministic generated columns");
    puts("PASS: Correct group sizes and every group separated by 8+ clear columns");
}

/**
 * main - Run all Dino Runner regression tests.
 * Returns: 0 when all assertions pass.
 */
int main(void)
{
    CircleRunner g;

    // TEST 1: Initialization.
    circle_runner_init(&g, 123U);

    assert(circle_runner_is_alive(&g));
    assert(g.score == 0U);
    assert(g.turns == 0U);
    assert(strlen(g.terrain) == CR_WIDTH);
    assert(g.height == 0);
    assert(g.jumps_used == 0);
    assert(g.fall_ticks_remaining == 0);
    assert(g.is_gliding == 0);
    assert(g.glide_used == 0);
    assert(g.glide_start_ms == 0LL);
    assert(g.hazard_cooldown == CR_GROUP_SPACING);

    puts("PASS: Initialization");

    // TEST 2: Four-high obstacle collision.
    set_incoming(&g, '#', 4U);

    circle_runner_step(&g, 0, 0LL);

    assert(!circle_runner_is_alive(&g));
    assert(g.score == 0U);

    // Finished games cannot advance.
    circle_runner_step(&g, 1, 0LL);

    assert(g.turns == 1U);

    // TEST 3: Bush collision.
    circle_runner_init(&g, 123U);
    set_incoming(&g, '*', 1U);

    circle_runner_step(&g, 0, 0LL);

    assert(!circle_runner_is_alive(&g));

    // TEST 4: Pit collision.
    circle_runner_init(&g, 123U);
    set_incoming(&g, ' ', 0U);

    circle_runner_step(&g, 0, 0LL);

    assert(!circle_runner_is_alive(&g));

    puts("PASS: Stack, bush and pit collisions");

    // TEST 5: Jump and falling physics.
    test_falling();

    // TEST 6: A four-high stack requires a double jump.
    circle_runner_init(&g, 123U);

    safe_step(&g, 1);
    set_incoming(&g, '#', 4U);

    circle_runner_step(&g, 0, 0LL);

    assert(!circle_runner_is_alive(&g));

    // Try again using both jumps.
    circle_runner_init(&g, 123U);

    safe_step(&g, 1);
    set_incoming(&g, '#', 4U);

    circle_runner_step(&g, 1, 0LL);

    assert(circle_runner_is_alive(&g));
    assert(g.height == 7);

    puts("PASS: Four-high stack needs double jump");

    // TEST 7: Landing on an obstacle ends the game.
    circle_runner_init(&g, 123U);

    g.height = 5;
    g.jumps_used = 2;
    g.fall_start_height = 5;
    g.fall_ticks_remaining = 1;

    set_incoming(&g, '#', 4U);

    circle_runner_step(&g, 0, 0LL);

    assert(!circle_runner_is_alive(&g));

    puts("PASS: Landing on obstacle ends game");

    // TEST 8: Glide functionality.
    test_glide();

    // TEST 9: Obstacle generation and spacing.
    test_generation();

    // TEST 10: Reset.
    circle_runner_init(&g, 0U);

    assert(g.rng_state == 1U);
    assert(g.turns == 0U);
    assert(g.is_gliding == 0);
    assert(g.glide_used == 0);

    // TEST 11: NULL pointer handling.
    assert(!circle_runner_is_alive(NULL));

    circle_runner_init(NULL, 1U);
    circle_runner_step(NULL, 1, 0LL);
    circle_runner_render(NULL);

    puts("PASS: Reset and NULL safety");
    puts("ALL DINO RUNNER TESTS PASSED!");

    return 0;
}
