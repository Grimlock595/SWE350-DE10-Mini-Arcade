/*
 * File: minotaur.c
 * Project: DE10 Mini Arcade - SWE-350 Milestone 2
 * Purpose: Terminal maze exploration, countdown, and BFS pursuit.
 * Compatible with C99 / ARM GCC 4.9.3; no FPGA peripherals required.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "minotaur.h"

/*
 * maze_random - Advance the deterministic unsigned random number generator.
 * Parameters: game is a valid game-state pointer.
 * Returns: Pseudorandom unsigned value.
 */
static unsigned int maze_random(MazeGame *game)
{
    game->rng = game->rng * 1664525U + 1013904223U;
    return game->rng;
}

/*
 * maze_carve - Create a perfect connected maze by iterative DFS.
 * Parameters: game is initialized with walls and a seed.
 * Pseudocode: Start at (1,1), randomize unvisited two-cell neighbors,
 * carve a corridor, backtrack when none remain, until the stack is empty.
 */
static void maze_carve(MazeGame *game)
{
    int sx[MAZE_SIZE * MAZE_SIZE], sy[MAZE_SIZE * MAZE_SIZE];
    int top = 0;
    const int dx[4] = {0, 1, 0, -1};
    const int dy[4] = {-1, 0, 1, 0};
    sx[0] = 1; sy[0] = 1;
    game->cells[1][1] = ' ';
    while (top >= 0) {
        int choices[4], count = 0, i;
        int x = sx[top], y = sy[top];
        for (i = 0; i < 4; ++i) {
            int nx = x + 2 * dx[i], ny = y + 2 * dy[i];
            if (nx > 0 && nx < MAZE_SIZE - 1 && ny > 0 &&
                ny < MAZE_SIZE - 1 && game->cells[ny][nx] == '#') {
                choices[count++] = i;
            }
        }
        if (count == 0) {
            --top;
        } else {
            int dir = choices[maze_random(game) % (unsigned int)count];
            int nx = x + 2 * dx[dir], ny = y + 2 * dy[dir];
            game->cells[y + dy[dir]][x + dx[dir]] = ' ';
            game->cells[ny][nx] = ' ';
            ++top;
            sx[top] = nx; sy[top] = ny;
        }
    }
}

/*
 * minotaur_init - Reset maze, player, countdown and pursuit state.
 * Parameters: game points to writable state; seed controls the maze.
 */
void minotaur_init(MazeGame *game, unsigned int seed)
{
    int x, y;
    if (game == NULL) return;
    for (y = 0; y < MAZE_SIZE; ++y) {
        for (x = 0; x < MAZE_SIZE; ++x) game->cells[y][x] = '#';
        game->cells[y][MAZE_SIZE] = '\0';
    }
    game->rng = seed ? seed : 1U;
    maze_carve(game);
    game->player_x = 1; game->player_y = 1;
    game->monster_x = MAZE_CENTER; game->monster_y = MAZE_CENTER;
    game->flags = 0U;
    game->moves = 0U;
    game->center_time = (time_t)0;
}

/*
 * minotaur_is_finished - Check for either terminal outcome.
 * Returns: Nonzero for escape or capture.
 */
int minotaur_is_finished(const MazeGame *game)
{
    return game != NULL &&
        (game->flags & (MAZE_FLAG_WON | MAZE_FLAG_CAUGHT)) != 0U;
}

/*
 * maze_chase - Move the Minotaur one square along a shortest route.
 * Pseudocode: Breadth-first search from monster to player; reconstruct
 * first step; move one square, then check for capture.
 */
static void maze_chase(MazeGame *game)
{
    int qx[MAZE_SIZE * MAZE_SIZE], qy[MAZE_SIZE * MAZE_SIZE];
    int prev[MAZE_SIZE * MAZE_SIZE];
    int front = 0, back = 0, i, target, start, current;
    const int dx[4] = {0, 1, 0, -1};
    const int dy[4] = {-1, 0, 1, 0};
    for (i = 0; i < MAZE_SIZE * MAZE_SIZE; ++i) prev[i] = -1;
    start = game->monster_y * MAZE_SIZE + game->monster_x;
    target = game->player_y * MAZE_SIZE + game->player_x;
    prev[start] = start;
    qx[back] = game->monster_x;
    qy[back++] = game->monster_y;
    while (front < back && prev[target] == -1) {
        int x = qx[front], y = qy[front], dir;
        ++front;
        for (dir = 0; dir < 4; ++dir) {
            int nx = x + dx[dir], ny = y + dy[dir], idx;
            if (nx < 0 || nx >= MAZE_SIZE || ny < 0 || ny >= MAZE_SIZE ||
                game->cells[ny][nx] == '#') continue;
            idx = ny * MAZE_SIZE + nx;
            if (prev[idx] != -1) continue;
            prev[idx] = y * MAZE_SIZE + x;
            qx[back] = nx; qy[back++] = ny;
        }
    }
    if (prev[target] == -1) return;
    current = target;
    while (prev[current] != start && current != start) current = prev[current];
    if (current != start) {
        game->monster_x = current % MAZE_SIZE;
        game->monster_y = current / MAZE_SIZE;
    }
    if (game->monster_x == game->player_x &&
        game->monster_y == game->player_y) game->flags |= MAZE_FLAG_CAUGHT;
}

/*
 * minotaur_update - Process an expired countdown and pursuit tick.
 * Parameters: now is time(NULL), injectable for repeatable unit tests.
 * Pseudocode: If center visited and ten seconds elapsed, activate chase;
 * on an active chase tick, move monster one tile and check capture.
 * Note: Call once per player command; this is not real-time animation.
 */
void minotaur_update(MazeGame *game, time_t now)
{
    if (game == NULL || minotaur_is_finished(game) ||
        !(game->flags & MAZE_FLAG_CENTER)) return;
    if (!(game->flags & MAZE_FLAG_CHASING)) {
        if (difftime(now, game->center_time) < MAZE_COUNTDOWN_SECONDS) return;
        game->flags |= MAZE_FLAG_CHASING;
    }
    // Reaching the exit before the chase begins does not count yet.
    if (game->player_x == 1 && game->player_y == 1) {
        game->flags |= MAZE_FLAG_WON;
        return;
    }
    if (game->player_x == game->monster_x &&
        game->player_y == game->monster_y) {
        game->flags |= MAZE_FLAG_CAUGHT;
        return;
    }
    maze_chase(game);
}

/*
 * minotaur_move - Attempt a WASD move and advance chase as appropriate.
 * Returns: 1 for a successful player move, 0 for blocked/invalid move.
 * Pseudocode: Convert input to direction, validate passage, move player;
 * trigger center countdown; win if returned to entrance after chase starts;
 * otherwise update monster.
 */
int minotaur_move(MazeGame *game, char direction, time_t now)
{
    int dx = 0, dy = 0, nx, ny;
    if (game == NULL || minotaur_is_finished(game)) return 0;
    switch (tolower((unsigned char)direction)) {
        case 'w': dy = -1; break;
        case 's': dy = 1; break;
        case 'a': dx = -1; break;
        case 'd': dx = 1; break;
        default: return 0;
    }
    nx = game->player_x + dx; ny = game->player_y + dy;
    if (nx < 0 || nx >= MAZE_SIZE || ny < 0 || ny >= MAZE_SIZE ||
        game->cells[ny][nx] == '#') return 0;
    game->player_x = nx; game->player_y = ny;
    ++game->moves;
    if (!(game->flags & MAZE_FLAG_CENTER) && nx == MAZE_CENTER &&
        ny == MAZE_CENTER) {
        game->flags |= MAZE_FLAG_CENTER;
        game->center_time = now;
    }
    if ((game->flags & MAZE_FLAG_CHASING) && nx == 1 && ny == 1) {
        game->flags |= MAZE_FLAG_WON;
        return 1;
    }
    minotaur_update(game, now);
    return 1;
}

/*
 * minotaur_render - Show maze and overlay active entities.
 * Parameters: current game and current clock time.
 */
void minotaur_render(const MazeGame *game, time_t now)
{
    int x, y;
    if (game == NULL) return;
    printf("\033[H\033[J\n=== MINOTAUR'S LABYRINTH === Moves: %u\n", game->moves);
    for (y = 0; y < MAZE_SIZE; ++y) {
        for (x = 0; x < MAZE_SIZE; ++x) {
            char symbol = game->cells[y][x];
            if (x == 1 && y == 1) symbol = 'E';
            if (x == MAZE_CENTER && y == MAZE_CENTER) symbol = 'C';
            if (game->flags & MAZE_FLAG_CHASING) {
                if (x == game->monster_x && y == game->monster_y) symbol = 'M';
            }
            if (x == game->player_x && y == game->player_y) symbol = 'P';
            putchar(symbol);
        }
        putchar('\n');
    }
    if (!(game->flags & MAZE_FLAG_CENTER)) {
        puts("Find C at the center. E is the exit (your start).");
    } else if (!(game->flags & MAZE_FLAG_CHASING)) {
        double left = MAZE_COUNTDOWN_SECONDS - difftime(now, game->center_time);
        printf("Center found! Minotaur awakens in %.0f seconds.\n",
               left > 0 ? left : 0);
    } else {
        puts("The Minotaur (M) is chasing you! Return to E!");
    }
    if (game->flags & MAZE_FLAG_WON) puts("YOU ESCAPED!");
    if (game->flags & MAZE_FLAG_CAUGHT) puts("CAUGHT BY THE MINOTAUR!");
    puts("Controls: W/A/S/D + Enter move, Enter wait, R restart, Q menu");
}

/*
 * minotaur_start - Run the playable turn-based maze module.
 * Pseudocode: Initialize random maze; render; read command; restart/quit;
 * update game on movement or wait; offer restart after win or capture.
 */
void minotaur_start(void)
{
    MazeGame game;
    char line[64];
    unsigned int seed = (unsigned int)time(NULL);
    minotaur_init(&game, seed);
    for (;;) {
        int ch, next;
        time_t now = time(NULL);
        minotaur_render(&game, now);
        if (minotaur_is_finished(&game))
            fputs("R + Enter restart, or Q/Enter return to menu: ", stdout);
        else
            fputs("Move> ", stdout);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        /* Reject truncated commands instead of accidentally accepting them. */
        for (ch = 0; line[ch] != '\0'; ++ch) {
            if (line[ch] == '\n') break;
        }
        if (line[ch] != '\n' && ch != 0) {
            do { next = getchar(); } while (next != '\n' && next != EOF);
            puts("Command too long.");
            continue;
        }
        ch = tolower((unsigned char)line[0]);
        if (ch == 'q' || (minotaur_is_finished(&game) && ch == '\n')) return;
        if (ch == 'r') { minotaur_init(&game, ++seed); continue; }
        if (minotaur_is_finished(&game)) continue;
        now = time(NULL);
        if (ch == '\n') minotaur_update(&game, now);
        else if (!minotaur_move(&game, (char)ch, now)) {
            puts("Wall or invalid input; try W, A, S, D, Enter, R or Q.");
        }
    }
}