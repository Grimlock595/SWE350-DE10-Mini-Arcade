
/*
 * File: test_tetris.c
 * Project: SWE-350 DE10 Mini Arcade - Release 4
 *
 * Purpose:
 * Automated testing for all seven Tetrominoes,
 * rotation, movement, collisions, falling,
 * soft drop, line clearing, scoring, and game-over behavior.
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "tetris.h"

/**
 * test_shapes - Validate all seven Tetrominoes.
 *
 * Pseudocode:
 * INITIALIZE two games using identical seeds
 * VERIFY matching shape sequences
 * VERIFY every type occurs once in the first bag
 * TEST rotations and legal placement
 * HARD DROP each piece
 * VERIFY locked blocks
 */
static void test_shapes(void)
{
    TetrisGame a;
    TetrisGame b;

    int seen[TETRIS_TYPES] = {0};

    int i;
    int r;
    int c;

    tetris_init_seed(&a, 123U);
    tetris_init_seed(&b, 123U);

    // Test every piece in the first shuffled bag.
    for (i = 0; i < TETRIS_TYPES; ++i) {

        int count = 0;

        // Identical seeds must select identical shapes.
        assert(a.piece_type == b.piece_type);

        assert(a.piece_type >= 0);
        assert(a.piece_type < TETRIS_TYPES);

        // Each type appears only once per bag.
        assert(!seen[a.piece_type]);

        seen[a.piece_type] = 1;

        assert(
            tetris_can_place(
                &a,
                a.piece_x,
                a.piece_y
            )
        );

        // Test four clockwise rotations.
        for (r = 0; r < 4; ++r) {

            (void)tetris_rotate(&a);

            assert(
                tetris_can_place(
                    &a,
                    a.piece_x,
                    a.piece_y
                )
            );
        }

        // Lock the current piece.
        tetris_hard_drop(&a);
        tetris_hard_drop(&b);

        // Count all locked blocks.
        for (r = 0; r < TETRIS_HEIGHT; ++r) {
            for (c = 0; c < TETRIS_WIDTH; ++c) {

                if (a.board[r][c]) {
                    ++count;
                }
            }
        }

        assert(count >= 4);

        // Clear locked cells while preserving
        // the random bag and next piece.
        memset(
            a.board,
            0,
            sizeof(a.board)
        );

        memset(
            b.board,
            0,
            sizeof(b.board)
        );

        assert(!tetris_is_over(&a));
        assert(!tetris_is_over(&b));
    }

    // Confirm that all seven shapes appeared.
    for (i = 0; i < TETRIS_TYPES; ++i) {
        assert(seen[i]);
    }
}

/**
 * test_board - Verify the core board mechanics.
 *
 * Tests:
 * Invalid movements
 * Left and right boundaries
 * Gravity
 * Soft drop
 * Hard drop
 * Line clearing
 * Score updates
 * Game Over
 */
static void test_board(void)
{
    TetrisGame g;

    int i;
    int x;
    int original_y;

    // TEST 1: Initialize game.
    tetris_init_seed(&g, 9U);

    assert(!tetris_is_over(&g));

    // TEST 2: Reject invalid horizontal movements.
    assert(!tetris_move(&g, 2));
    assert(!tetris_move(&g, 0));

    // TEST 3: Move left until blocked.
    for (i = 0; i < 15; ++i) {
        tetris_move(&g, -1);
    }

    assert(!tetris_move(&g, -1));

    // TEST 4: Move right until blocked.
    for (i = 0; i < 15; ++i) {
        tetris_move(&g, 1);
    }

    assert(!tetris_move(&g, 1));

    // TEST 5: Automatic gravity.
    tetris_init_seed(&g, 42U);

    assert(tetris_tick(&g) == 1);
    assert(g.piece_y == 0);

    // TEST 6: Soft drop moves the piece down one cell.
    tetris_init_seed(&g, 42U);

    original_y = g.piece_y;

    assert(tetris_tick(&g) == 1);
    assert(g.piece_y == original_y + 1);

    // TEST 7: Hard drop and locking.
    tetris_init_seed(&g, 42U);

    tetris_hard_drop(&g);

    assert(g.pieces_locked == 1U);

    // TEST 8: Line clearing.
    tetris_init_seed(&g, 9U);

    for (x = 0; x < TETRIS_WIDTH; ++x) {
        g.board[19][x] = 1U;
    }

    assert(tetris_clear_lines(&g) == 1);

    assert(g.score == 100U);
    assert(g.lines == 1U);

    // Verify the completed row was removed.
    for (x = 0; x < TETRIS_WIDTH; ++x) {
        assert(g.board[19][x] == 0U);
    }

    // TEST 9: Blocked placement.
    tetris_init_seed(&g, 7U);

    for (i = 0; i < TETRIS_WIDTH; ++i) {
        g.board[0][i] = 1U;
    }

    assert(
        !tetris_can_place(
            &g,
            g.piece_x,
            0
        )
    );

    // TEST 10: Game Over prevents movement.
    g.flags |= TETRIS_FLAG_OVER;

    assert(!tetris_move(&g, 1));
    assert(!tetris_rotate(&g));
    assert(!tetris_tick(&g));

    tetris_hard_drop(&g);

    assert(tetris_is_over(&g));
}

/**
 * main - Execute Tetris regression tests.
 *
 * Returns: 0 when every assertion passes.
 */
int main(void)
{
    // Test the seven Tetromino shapes.
    test_shapes();

    puts(
        "PASS: Seven Tetrominoes, "
        "seven-bag determinism and rotation"
    );

    // Test board mechanics.
    test_board();

    puts(
        "PASS: Boundaries, movement, gravity, "
        "soft drop, line clearing, score and game over"
    );

    // Verify NULL pointer handling.
    assert(tetris_is_over(NULL));

    assert(!tetris_can_place(NULL, 0, 0));

    assert(!tetris_move(NULL, -1));

    assert(!tetris_rotate(NULL));

    assert(!tetris_tick(NULL));

    assert(tetris_clear_lines(NULL) == 0);

    tetris_init(NULL);
    tetris_hard_drop(NULL);
    tetris_render(NULL);

    puts("PASS: NULL handling");

    puts("ALL TETRIS TESTS PASSED!");

    return 0;
}
