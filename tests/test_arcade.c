/*
 * File: test_arcade.c
 * Project: SWE-350 DE10 Mini Arcade
 *
 * Purpose:
 * Test arcade initialization, input parsing,
 * game dispatch, and shutdown.
 */

#include <assert.h>
#include <stdio.h>

#include "arcade.h"


/*
 * Function: main
 *
 * Purpose:
 * Verify application initialization, menu selection,
 * invalid input handling, dispatch, and shutdown.
 *
 * Returns:
 * 0 when all assertions pass.
 */

int main(void)
{
    ArcadeContext context;

    ArcadeSelection selected = ARCADE_EXIT;

    const char *valid[] = {
        "0",
        " 1\n",
        "2 ",
        "  3  "
    };

    const char *invalid[] = {
        "",
        "-1",
        "4",
        "11",
        "x",
        "1x",
        "2 3"
    };

    unsigned int i;

    // Test application initialization.
    arcade_initialize(&context);

    assert(context.state == GAME_READY);

    assert(context.sessions_started == 0U);

    assert(
        (context.status_flags & ARCADE_FLAG_INITIALIZED) != 0U
    );

    // Test valid menu selections.
    for (
        i = 0U;
        i < sizeof(valid) / sizeof(valid[0]);
        ++i
    ) {

        assert(
            arcade_parse_selection(
                valid[i],
                &selected
            ) == 1
        );

        assert((unsigned int)selected == i);
    }

    // Test invalid menu selections.
    for (
        i = 0U;
        i < sizeof(invalid) / sizeof(invalid[0]);
        ++i
    ) {

        assert(
            arcade_parse_selection(
                invalid[i],
                &selected
            ) == 0
        );
    }

    // Test NULL pointer handling.
    assert(
        arcade_parse_selection(NULL, &selected) == 0
    );

    assert(
        arcade_parse_selection("1", NULL) == 0
    );

    /*
     * All three games are interactive.
     *
     * Therefore, use an invalid dispatch selection
     * to verify that the application safely returns
     * to its ready state without waiting for input.
     */

    arcade_dispatch(
        &context,
        (ArcadeSelection)99
    );

    assert(context.state == GAME_READY);

    assert(context.selected_game == ARCADE_EXIT);

    assert(context.sessions_started == 0U);

    // Test exit dispatch.
    arcade_dispatch(
        &context,
        ARCADE_EXIT
    );

    assert(context.sessions_started == 0U);

    // Test application shutdown.
    arcade_shutdown(&context);

    assert(
        (context.status_flags & ARCADE_FLAG_INITIALIZED) == 0U
    );

    puts(
        "PASS: Phase 1 initialization, input parsing, "
        "dispatch and shutdown tests"
    );

    return 0;
}