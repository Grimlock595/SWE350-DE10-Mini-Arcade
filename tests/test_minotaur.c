
/*
 * File: test_minotaur.c
 * Project: DE10 Mini Arcade - SWE-350 Milestone 2, Release 2
 * Purpose: Test random DFS start, sealed/unsealed border exit,
 *          adaptive countdown, two-step chase and escape.
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "minotaur.h"

/**
 * route - Find a shortest BFS route through the maze.
 *
 * g: Read-only game state.
 * sx, sy: Starting coordinates.
 * tx, ty: Target coordinates.
 * path: Optional array to receive WASD movements.
 *
 * Returns: Path length, or -1 if unreachable.
 */
static int route(
    const MazeGame *g,
    int sx,
    int sy,
    int tx,
    int ty,
    char *path
)
{
    int q[MAZE_SIZE * MAZE_SIZE];
    int prev[MAZE_SIZE * MAZE_SIZE];
    int directions[MAZE_SIZE * MAZE_SIZE];

    const int dx[4] = {0, 1, 0, -1};
    const int dy[4] = {-1, 0, 1, 0};
    const char key[4] = {'w', 'd', 's', 'a'};

    int front = 0;
    int back = 0;
    int i;
    int count = 0;

    int start = sy * MAZE_SIZE + sx;
    int goal = ty * MAZE_SIZE + tx;

    for (i = 0; i < MAZE_SIZE * MAZE_SIZE; ++i) {
        prev[i] = -1;
    }

    prev[start] = start;
    q[back++] = start;

    while (front < back && prev[goal] == -1) {
        int v = q[front++];
        int x = v % MAZE_SIZE;
        int y = v / MAZE_SIZE;

        for (i = 0; i < 4; ++i) {
            int nx = x + dx[i];
            int ny = y + dy[i];
            int n;

            if (
                nx < 0 || nx >= MAZE_SIZE ||
                ny < 0 || ny >= MAZE_SIZE ||
                g->cells[ny][nx] == '#'
            ) {
                continue;
            }

            n = ny * MAZE_SIZE + nx;

            if (prev[n] != -1) {
                continue;
            }

            prev[n] = v;
            directions[n] = i;
            q[back++] = n;
        }
    }

    if (prev[goal] == -1) {
        return -1;
    }

    // Build the path backward from destination.
    for (i = goal; i != start; i = prev[i]) {
        if (path != NULL) {
            path[count] = key[directions[i]];
        }

        ++count;
    }

    // Reverse the path into forward movement order.
    if (path != NULL) {
        for (i = 0; i < count / 2; ++i) {
            char tmp = path[i];

            path[i] = path[count - 1 - i];
            path[count - 1 - i] = tmp;
        }
    }

    return count;
}

/**
 * move_route - Follow a valid route at a fixed simulated time.
 * g: Writable game state.
 * tx, ty: Destination coordinates.
 * now: Simulated time.
 */
static void move_route(
    MazeGame *g,
    int tx,
    int ty,
    time_t now
)
{
    char path[MAZE_SIZE * MAZE_SIZE];

    int len = route(
        g,
        g->player_x,
        g->player_y,
        tx,
        ty,
        path
    );

    int i;

    assert(len >= 0);

    for (i = 0; i < len; ++i) {
        assert(
            minotaur_move(g, path[i], now) == 1
        );
    }
}

/**
 * border_openings - Count walkable cells on the outer border.
 * g: Read-only maze state.
 *
 * Returns: Number of open border cells.
 */
static int border_openings(const MazeGame *g)
{
    int i;
    int count = 0;

    for (i = 0; i < MAZE_SIZE; ++i) {
        count += g->cells[0][i] != '#';

        count +=
            g->cells[MAZE_SIZE - 1][i] != '#';
    }

    for (i = 1; i < MAZE_SIZE - 1; ++i) {
        count += g->cells[i][0] != '#';

        count +=
            g->cells[i][MAZE_SIZE - 1] != '#';
    }

    return count;
}

/**
 * test_generation - Verify random corner starts and sealed exits.
 *
 * Pseudocode:
 * FOR many random seeds:
 *     GENERATE two identical mazes
 *     VERIFY deterministic results
 *     VERIFY starting corner is valid
 *     VERIFY player begins at chosen starting corner
 *     VERIFY border contains no openings
 *     VERIFY exit is a border wall
 *     VERIFY route-dependent countdown
 * VERIFY all four start corners are used
 * VERIFY all three countdown categories appear
 */
static void test_generation(void)
{
    MazeGame a;
    MazeGame b;

    int seen_start[4] = {0, 0, 0, 0};
    int seen_timer[3] = {0, 0, 0};

    unsigned int seed;

    for (seed = 1U; seed <= 1000U; ++seed) {
        int idx;
        int inside_x;
        int distance;
        int expected;

        minotaur_init(&a, seed);
        minotaur_init(&b, seed);

        // Identical seeds must produce identical mazes.
        assert(
            memcmp(
                a.cells,
                b.cells,
                sizeof(a.cells)
            ) == 0
        );

        assert(
            a.start_x == b.start_x &&
            a.start_y == b.start_y
        );

        assert(
            a.exit_x == b.exit_x &&
            a.exit_y == b.exit_y
        );

        // Start must be an interior corner.
        assert(
            (a.start_x == 1 ||
             a.start_x == MAZE_SIZE - 2) &&
            (a.start_y == 1 ||
             a.start_y == MAZE_SIZE - 2)
        );

        assert(
            a.player_x == a.start_x &&
            a.player_y == a.start_y
        );

        assert(
            a.cells[a.start_y][a.start_x] == ' '
        );

        assert(
            a.cells[MAZE_CENTER][MAZE_CENTER] == ' '
        );

        // No border walls may be open yet.
        assert(border_openings(&a) == 0);

        assert(
            a.cells[a.exit_y][a.exit_x] == '#'
        );

        // Exit must be on the outer border.
        assert(
            (a.exit_x == 0 ||
             a.exit_x == MAZE_SIZE - 1) &&
            (a.exit_y == 1 ||
             a.exit_y == MAZE_SIZE - 2)
        );

        inside_x =
            a.exit_x == 0 ? 1 : MAZE_SIZE - 2;

        // Exit must differ from the starting corner.
        assert(
            a.start_x != inside_x ||
            a.start_y != a.exit_y
        );

        idx =
            (a.start_x == MAZE_SIZE - 2) +
            2 * (a.start_y == MAZE_SIZE - 2);

        seen_start[idx] = 1;

        // Independently calculate route to border.
        distance = route(
            &a,
            MAZE_CENTER,
            MAZE_CENTER,
            inside_x,
            a.exit_y,
            NULL
        ) + 1;

        assert(distance == a.exit_distance);

        expected =
            distance <= 15
            ? 5
            : (distance > 20 ? 15 : 10);

        assert(
            a.countdown_seconds == expected
        );

        seen_timer[
            expected == 5
            ? 0
            : (expected == 10 ? 1 : 2)
        ] = 1;
    }

    // All four corners must occur across the seeds.
    for (seed = 0U; seed < 4U; ++seed) {
        assert(seen_start[seed]);
    }

    // All three countdown lengths must occur.
    for (seed = 0U; seed < 3U; ++seed) {
        assert(seen_timer[seed]);
    }

    puts(
        "PASS: Random starting corners, "
        "sealed border, routes and timers"
    );
}

/**
 * test_opening_and_escape - Verify opening the border exit.
 *
 * Pseudocode:
 * GENERATE maze
 * VERIFY border is entirely sealed
 * PLACE player beside the selected exit
 * VERIFY attempting to enter exit is blocked
 * MOVE player to center
 * VERIFY exactly one wall becomes an opening
 * MOVE player to that opening
 * VERIFY victory
 */
static void test_opening_and_escape(void)
{
    MazeGame g;
    int inside_x;

    minotaur_init(&g, 37U);

    inside_x =
        g.exit_x == 0 ? 1 : MAZE_SIZE - 2;

    assert(border_openings(&g) == 0);

    // Position beside the sealed exit before center visit.
    g.player_x = inside_x;
    g.player_y = g.exit_y;

    assert(border_openings(&g) == 0);

    // Attempting to pass through the border must fail.
    assert(
        minotaur_move(
            &g,
            g.exit_x == 0 ? 'a' : 'd',
            100
        ) == 0
    );

    // Reach the center and activate the exit.
    move_route(
        &g,
        MAZE_CENTER,
        MAZE_CENTER,
        100
    );

    assert(
        (g.flags & MAZE_FLAG_CENTER) != 0U
    );

    assert(g.center_time == 100);

    // Exactly one border wall has opened.
    assert(border_openings(&g) == 1);

    assert(
        g.cells[g.exit_y][g.exit_x] == ' '
    );

    // Countdown has begun, but chase is not active.
    assert(
        (g.flags & MAZE_FLAG_CHASING) == 0U
    );

    // The player can escape during the countdown.
    move_route(
        &g,
        inside_x,
        g.exit_y,
        100
    );

    assert(
        minotaur_move(
            &g,
            g.exit_x == 0 ? 'a' : 'd',
            100
        ) == 1
    );

    assert(
        (g.flags & MAZE_FLAG_WON) != 0U
    );

    puts(
        "PASS: Border opens only at C; "
        "one wall replaced; escape works"
    );
}

/**
 * test_chase - Verify Minotaur timing and pursuit speed.
 *
 * Pseudocode:
 * MOVE player to center
 * VERIFY countdown does not expire early
 * VERIFY capture at deadline if player stays at center
 * RESET
 * PLACE player far from center
 * ACTIVATE chase
 * VERIFY two BFS steps in one second
 * VERIFY no additional movement during same second
 */
static void test_chase(void)
{
    MazeGame g;

    int before;
    int after;
    int far_x;
    int far_y;

    minotaur_init(&g, 11U);

    // Reach center at simulated time 100.
    move_route(
        &g,
        MAZE_CENTER,
        MAZE_CENTER,
        100
    );

    minotaur_update(
        &g,
        100 + g.countdown_seconds - 1
    );

    assert(
        (g.flags & MAZE_FLAG_CHASING) == 0U
    );

    // Remaining at center causes capture when it awakens.
    minotaur_update(
        &g,
        100 + g.countdown_seconds
    );

    assert(
        (g.flags & MAZE_FLAG_CAUGHT) != 0U
    );

    // Reset for movement-speed testing.
    minotaur_init(&g, 11U);

    far_x =
        g.start_x == 1 ? MAZE_SIZE - 2 : 1;

    far_y =
        g.start_y == 1 ? MAZE_SIZE - 2 : 1;

    g.player_x = far_x;
    g.player_y = far_y;

    before = route(
        &g,
        MAZE_CENTER,
        MAZE_CENTER,
        far_x,
        far_y,
        NULL
    );

    assert(before > 4);

    // Activate chase directly for deterministic testing.
    g.flags =
        MAZE_FLAG_CENTER |
        MAZE_FLAG_CHASING;

    g.last_chase_time = 100;

    minotaur_update(&g, 100);

    assert(
        g.monster_x == MAZE_CENTER &&
        g.monster_y == MAZE_CENTER
    );

    // One pursuit update must advance two cells.
    minotaur_update(&g, 101);

    after = route(
        &g,
        g.monster_x,
        g.monster_y,
        far_x,
        far_y,
        NULL
    );

    assert(after == before - 2);

    // Repeated update in same second cannot advance again.
    minotaur_update(&g, 101);

    assert(
        route(
            &g,
            g.monster_x,
            g.monster_y,
            far_x,
            far_y,
            NULL
        ) == after
    );

    puts(
        "PASS: Adaptive countdown "
        "and two-step timed pursuit"
    );
}

/**
 * main - Execute all automated maze tests.
 * Returns: 0 if all tests pass.
 */
int main(void)
{
    MazeGame g;

    minotaur_init(&g, 0U);

    assert(g.rng != 0U);
    assert(g.moves == 0U);

    // Invalid command must not move the player.
    assert(
        minotaur_move(&g, 'x', 100) == 0
    );

    // Starting from the top edge prevents upward movement.
    assert(
        minotaur_move(&g, 'w', 100) == 0 ||
        g.start_y == MAZE_SIZE - 2
    );

    test_generation();
    test_opening_and_escape();
    test_chase();

    // NULL pointer safety.
    minotaur_init(NULL, 1U);
    minotaur_update(NULL, 100);

    assert(
        minotaur_move(NULL, 'w', 100) == 0
    );

    assert(!minotaur_is_finished(NULL));

    minotaur_render(NULL, 100);

    puts("PASS: NULL handling");
    puts("ALL MINOTAUR TESTS PASSED!");

    return 0;
}
