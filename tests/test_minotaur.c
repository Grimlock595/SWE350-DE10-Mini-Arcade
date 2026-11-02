/* File: test_minotaur.c | Automated maze and pursuit tests (C99). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "minotaur.h"

/*
 * route_to - Follow a shortest corridor route to a target, moving the player.
 * Test-only BFS ensures the generated maze is navigable.
 */
static int route_to(MazeGame *g, int tx, int ty, time_t now)
{
    int prev[MAZE_SIZE * MAZE_SIZE], queue[MAZE_SIZE * MAZE_SIZE];
    int directions[MAZE_SIZE * MAZE_SIZE], front = 0, back = 0, i;
    int goal = ty * MAZE_SIZE + tx;
    int start = g->player_y * MAZE_SIZE + g->player_x;
    int path[MAZE_SIZE * MAZE_SIZE], length = 0, pos;
    const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const char keys[4] = {'w', 'd', 's', 'a'};

    for (i = 0; i < MAZE_SIZE * MAZE_SIZE; ++i)
        prev[i] = -1;

    prev[start] = start;
    queue[back++] = start;

    while (front < back && prev[goal] == -1) {
        int v = queue[front++];
        int x = v % MAZE_SIZE;
        int y = v / MAZE_SIZE;

        for (i = 0; i < 4; ++i) {
            int nx = x + dx[i];
            int ny = y + dy[i];
            int id;

            if (nx < 0 || nx >= MAZE_SIZE ||
                ny < 0 || ny >= MAZE_SIZE ||
                g->cells[ny][nx] == '#')
                continue;

            id = ny * MAZE_SIZE + nx;

            if (prev[id] != -1)
                continue;

            prev[id] = v;
            directions[id] = i;
            queue[back++] = id;
        }
    }

    if (prev[goal] == -1)
        return 0;

    for (pos = goal; pos != start; pos = prev[pos])
        path[length++] = directions[pos];

    while (length > 0) {
        int dir = path[--length];
        assert(minotaur_move(g, keys[dir], now) == 1);
    }

    return 1;
}

/* Run deterministic checks of maze, movement, countdown and outcomes. */
int main(void)
{
    MazeGame a, b;
    int i;

    minotaur_init(&a, 11U);
    minotaur_init(&b, 11U);

    assert(a.player_x == 1 && a.player_y == 1 && a.moves == 0U);
    assert(a.cells[MAZE_CENTER][MAZE_CENTER] == ' ');

    for (i = 0; i < MAZE_SIZE; ++i)
        assert(strcmp(a.cells[i], b.cells[i]) == 0);

    assert(minotaur_move(&a, 'x', 100) == 0);
    assert(minotaur_move(&a, 'w', 100) == 0);
    assert(!minotaur_is_finished(&a));

    assert(route_to(&a, MAZE_CENTER, MAZE_CENTER, 100));
    assert((a.flags & MAZE_FLAG_CENTER) != 0U);
    assert((a.flags & MAZE_FLAG_CHASING) == 0U);
    assert(a.center_time == (time_t)100);

    minotaur_update(&a, 109);
    assert((a.flags & MAZE_FLAG_CHASING) == 0U);

    minotaur_update(&a, 110);
    assert((a.flags & MAZE_FLAG_CHASING) != 0U);
    assert((a.flags & MAZE_FLAG_CAUGHT) != 0U);

    /* At center when it wakes. */
    minotaur_init(&a, 11U);

    assert(route_to(&a, MAZE_CENTER, MAZE_CENTER, 100));

    /* Return before the countdown expires, then activate chase. */
    assert(route_to(&a, 1, 1, 100));
    assert(!minotaur_is_finished(&a));

    /* Wake Minotaur while player is at exit. */
    minotaur_update(&a, 110);

    assert((a.flags & MAZE_FLAG_CHASING) != 0U);
    assert((a.flags & MAZE_FLAG_WON) != 0U);

    minotaur_init(&a, 0U);
    assert(a.moves == 0U && a.rng != 0U);

    minotaur_init(NULL, 10U);
    minotaur_update(NULL, 100);

    assert(minotaur_move(NULL, 'w', 100) == 0);
    assert(!minotaur_is_finished(NULL));

    puts("PASS: Minotaur maze generation, navigation, "
         "countdown, pursuit, capture and escape tests");

    return 0;
}