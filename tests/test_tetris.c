/*
 * File: test_tetris.c
 * Project: SWE-350 DE10 Mini Arcade
 *
 * Purpose:
 * Automated testing for the square-piece Tetris prototype.
 */

#include <assert.h>
#include <stdio.h>

#include "tetris.h"


/*
 * Function: main
 *
 * Purpose:
 * Validate initialization, movement, collision detection,
 * falling, locking, line clearing, scoring, and resetting.
 *
 * Returns:
 * 0 if all test assertions pass.
 */

int main(void)
{
    TetrisGame g;

    int i;
    int x;

    // Test 1: Initialize Tetris.
    tetris_init(&g);

    assert(!tetris_is_over(&g));

    assert(g.piece_y == -1);

    assert(g.score == 0U);

    assert(g.lines == 0U);

    // Test 2: Verify the starting position.
    assert(
        tetris_can_place(
            &g,
            g.piece_x,
            g.piece_y
        )
    );

    // Test 3: Reject invalid movement.
    assert(!tetris_move(&g, 2));

    // Test 4: Move left until reaching the boundary.
    for (i = 0; i < 10; ++i) {

        tetris_move(&g, -1);
    }

    assert(g.piece_x == -1);

    assert(!tetris_move(&g, -1));

    // Test 5: Move right until reaching the boundary.
    for (i = 0; i < 10; ++i) {

        tetris_move(&g, 1);
    }

    assert(g.piece_x == TETRIS_WIDTH - 3);

    assert(!tetris_move(&g, 1));

    // Test 6: Reset and move downward.
    tetris_init(&g);

    assert(tetris_tick(&g) == 1);

    assert(g.piece_y == 0);

    // Test 7: Hard drop.
    tetris_hard_drop(&g);

    assert(g.pieces_locked == 1U);

    // Verify block placement at bottom.
    assert(g.board[19][4]);
    assert(g.board[19][5]);

    assert(g.board[18][4]);
    assert(g.board[18][5]);

    assert(!g.board[17][4]);

    assert(g.score == 0U);

    // Test 8: Prepare two nearly complete rows.
    tetris_init(&g);

    for (x = 0; x < TETRIS_WIDTH; ++x) {

        if (x != 4 && x != 5) {

            g.board[18][x] = 1U;
            g.board[19][x] = 1U;
        }
    }

    // Drop the square to complete both rows.
    tetris_hard_drop(&g);

    // Test 9: Verify line clearing and scoring.
    assert(g.lines == 2U);

    assert(g.score == 200U);

    assert(g.pieces_locked == 1U);

    // Verify both rows were cleared.
    for (x = 0; x < TETRIS_WIDTH; ++x) {

        assert(g.board[18][x] == 0U);
        assert(g.board[19][x] == 0U);
    }

    // Test 10: Game-over detection.
    tetris_init(&g);

    // Block the next spawn position.
    g.board[2][4] = 1U;

    tetris_hard_drop(&g);

    assert(tetris_is_over(&g));

    assert(g.pieces_locked == 1U);

    // Movement must stop after game over.
    assert(!tetris_move(&g, -1));

    // Test 11: Reset after game over.
    tetris_init(&g);

    assert(!tetris_is_over(&g));

    assert(g.pieces_locked == 0U);

    // Test 12: NULL pointer handling.
    assert(tetris_is_over(NULL));

    assert(!tetris_can_place(NULL, 0, 0));

    assert(!tetris_tick(NULL));

    tetris_hard_drop(NULL);

    tetris_init(NULL);

    puts(
        "PASS: Tetris square spawn, movement, walls, "
        "falling, locking, line clearing, scoring and reset tests"
    );

    return 0;
}