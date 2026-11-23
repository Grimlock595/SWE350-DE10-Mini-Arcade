
/*
 * File: minotaur.c
 * Project: DE10 Mini Arcade - SWE-350 Milestone 2, Release 2
 * Purpose: Random starting corner before DFS, border exit revealed on
 *          reaching center, adaptive countdown and two-step timed pursuit.
 */
#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "minotaur.h"

static const int dx[4] = {0, 1, 0, -1};
static const int dy[4] = {-1, 0, 1, 0};

static const int corner_x[4] = {
    1, MAZE_SIZE - 2, 1, MAZE_SIZE - 2
};

static const int corner_y[4] = {
    1, 1, MAZE_SIZE - 2, MAZE_SIZE - 2
};

/**
 * maze_random - Advance deterministic unsigned RNG.
 * game: Valid writable game state.
 * Returns: Pseudorandom unsigned value.
 */
static unsigned int maze_random(MazeGame *game)
{
    game->rng = game->rng * 1664525U + 1013904223U;
    return game->rng;
}

/**
 * maze_carve - Generate a connected maze from the selected start.
 *
 * Pseudocode:
 * PUSH selected starting corner onto stack
 * RANDOMLY VISIT unvisited cells two tiles away
 * REMOVE the walls between neighboring cells
 * BACKTRACK when no unvisited neighbors remain
 * CONTINUE until the stack is empty
 */
static void maze_carve(MazeGame *game)
{
    int sx[MAZE_SIZE * MAZE_SIZE];
    int sy[MAZE_SIZE * MAZE_SIZE];

    int top = 0;

    sx[0] = game->start_x;
    sy[0] = game->start_y;

    game->cells[game->start_y][game->start_x] = ' ';

    while (top >= 0) {
        int candidates[4];
        int count = 0;
        int d;

        int x = sx[top];
        int y = sy[top];

        // Locate unvisited maze cells.
        for (d = 0; d < 4; ++d) {
            int nx = x + 2 * dx[d];
            int ny = y + 2 * dy[d];

            if (nx > 0 && nx < MAZE_SIZE - 1 &&
                ny > 0 && ny < MAZE_SIZE - 1 &&
                game->cells[ny][nx] == '#') {

                candidates[count++] = d;
            }
        }

        if (count == 0) {
            // Backtrack through the DFS stack.
            --top;
        } else {
            d = candidates[
                maze_random(game) % (unsigned int)count
            ];

            // Carve a corridor between connected cells.
            game->cells[
                y + dy[d]
            ][
                x + dx[d]
            ] = ' ';

            x += 2 * dx[d];
            y += 2 * dy[d];

            game->cells[y][x] = ' ';

            ++top;
            sx[top] = x;
            sy[top] = y;
        }
    }
}

/**
 * maze_bfs - Find shortest corridor distance and optional next step.
 *
 * game: Read-only maze.
 * sx, sy: Starting cell.
 * tx, ty: Destination cell.
 * first_step: Optional output for the first movement.
 *
 * Returns: Shortest route length or -1 if unreachable.
 *
 * Pseudocode:
 * INITIALIZE visited cells and queue
 * ENQUEUE the starting cell
 * WHILE queue contains cells:
 *     REMOVE the next cell
 *     INSPECT its walkable neighbors
 *     SAVE each unvisited neighbor's predecessor
 *     ENQUEUE unvisited neighbors
 * STOP when destination is discovered
 * RECONSTRUCT first step when requested
 */
static int maze_bfs(
    const MazeGame *game,
    int sx,
    int sy,
    int tx,
    int ty,
    int *first_step
)
{
    int queue[MAZE_SIZE * MAZE_SIZE];
    int prev[MAZE_SIZE * MAZE_SIZE];
    int dist[MAZE_SIZE * MAZE_SIZE];

    int front = 0;
    int back = 0;
    int i;

    int start = sy * MAZE_SIZE + sx;
    int goal = ty * MAZE_SIZE + tx;

    if (sx < 0 || sx >= MAZE_SIZE ||
        sy < 0 || sy >= MAZE_SIZE ||
        tx < 0 || tx >= MAZE_SIZE ||
        ty < 0 || ty >= MAZE_SIZE) {

        return -1;
    }

    // Reset BFS bookkeeping.
    for (i = 0; i < MAZE_SIZE * MAZE_SIZE; ++i) {
        prev[i] = -1;
        dist[i] = -1;
    }

    prev[start] = start;
    dist[start] = 0;

    queue[back++] = start;

    // Search neighboring cells by increasing distance.
    while (front < back && dist[goal] < 0) {
        int v = queue[front++];
        int x = v % MAZE_SIZE;
        int y = v / MAZE_SIZE;
        int d;

        for (d = 0; d < 4; ++d) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            int next;

            if (nx < 0 || nx >= MAZE_SIZE ||
                ny < 0 || ny >= MAZE_SIZE ||
                game->cells[ny][nx] == '#') {

                continue;
            }

            next = ny * MAZE_SIZE + nx;

            if (dist[next] != -1) {
                continue;
            }

            prev[next] = v;
            dist[next] = dist[v] + 1;

            queue[back++] = next;
        }
    }

    if (dist[goal] < 0) {
        return -1;
    }

    // Trace the route backward to determine the first step.
    if (first_step != NULL) {
        int v = goal;

        while (v != start && prev[v] != start) {
            v = prev[v];
        }

        *first_step = v;
    }

    return dist[goal];
}

/**
 * minotaur_init - Initialize the randomized labyrinth.
 *
 * game: Writable game state.
 * seed: Deterministic random seed.
 *
 * Pseudocode:
 * FILL the maze with walls
 * CHOOSE the player starting corner
 * CARVE the maze starting from that selected corner
 * CHOOSE a different corner for the border exit
 * KEEP the border exit sealed
 * MEASURE shortest center-to-exit path
 * CHOOSE a 5, 10 or 15-second countdown
 * RESET player, monster and timers
 */
void minotaur_init(MazeGame *game, unsigned int seed)
{
    int x;
    int y;
    int start_corner;
    int exit_corner;
    int inner_x;
    int inner_y;

    if (game == NULL) {
        return;
    }

    // Fill every cell with a wall.
    for (y = 0; y < MAZE_SIZE; ++y) {
        for (x = 0; x < MAZE_SIZE; ++x) {
            game->cells[y][x] = '#';
        }

        game->cells[y][MAZE_SIZE] = '\0';
    }

    game->rng = seed ? seed : 1U;

    // Choose the starting corner BEFORE maze generation.
    start_corner = (int)(maze_random(game) % 4U);

    game->start_x = corner_x[start_corner];
    game->start_y = corner_y[start_corner];

    // Generate a connected maze from the randomized start.
    maze_carve(game);

    // Choose a different corner for the exit.
    exit_corner = (
        start_corner + 1 +
        (int)(maze_random(game) % 3U)
    ) % 4;

    inner_x = corner_x[exit_corner];
    inner_y = corner_y[exit_corner];

    // Place the eventual exit on the left or right border.
    game->exit_x = (
        inner_x == 1
    ) ? 0 : MAZE_SIZE - 1;

    game->exit_y = inner_y;

    // The exit starts SEALED as a border wall.
    game->cells[game->exit_y][game->exit_x] = '#';

    // Measure the route to the adjacent interior corner.
    // Add one for stepping through the border exit.
    game->exit_distance = maze_bfs(
        game,
        MAZE_CENTER,
        MAZE_CENTER,
        inner_x,
        inner_y,
        NULL
    ) + 1;

    // Set countdown according to actual route length.
    if (game->exit_distance <= MAZE_SHORT_ROUTE_LIMIT) {
        game->countdown_seconds = MAZE_SHORT_COUNTDOWN;
    } else if (
        game->exit_distance > MAZE_LONG_ROUTE_LIMIT
    ) {
        game->countdown_seconds = MAZE_LONG_COUNTDOWN;
    } else {
        game->countdown_seconds = MAZE_NORMAL_COUNTDOWN;
    }

    // Place the player at the selected starting corner.
    game->player_x = game->start_x;
    game->player_y = game->start_y;

    // The Minotaur begins at the center.
    game->monster_x = MAZE_CENTER;
    game->monster_y = MAZE_CENTER;

    game->moves = 0U;
    game->flags = 0U;

    game->center_time = (time_t)0;
    game->last_chase_time = (time_t)0;
}

/**
 * minotaur_is_finished - Check whether the player won or was caught.
 * game: Pointer to game state.
 * Returns: Nonzero if the game has ended.
 */
int minotaur_is_finished(const MazeGame *game)
{
    return game != NULL &&
           (
               game->flags &
               (MAZE_FLAG_WON | MAZE_FLAG_CAUGHT)
           ) != 0U;
}

/**
 * maze_chase - Move the Minotaur along the shortest route.
 *
 * game: Writable game state.
 *
 * Pseudocode:
 * REPEAT two movements:
 *     CHECK whether the player has already been caught
 *     FIND the shortest path to the player
 *     MOVE one tile along that path
 *     CHECK capture again
 */
static void maze_chase(MazeGame *game)
{
    int step;

    for (step = 0; step < MAZE_CHASE_STEPS; ++step) {
        int next;
        int distance;

        // Check for capture before movement.
        if (
            game->monster_x == game->player_x &&
            game->monster_y == game->player_y
        ) {
            game->flags |= MAZE_FLAG_CAUGHT;
            return;
        }

        // Compute a new BFS route toward the player.
        distance = maze_bfs(
            game,
            game->monster_x,
            game->monster_y,
            game->player_x,
            game->player_y,
            &next
        );

        if (distance <= 0) {
            return;
        }

        // Advance one tile along the shortest route.
        game->monster_x = next % MAZE_SIZE;
        game->monster_y = next / MAZE_SIZE;

        // Capture must be checked after each movement.
        if (
            game->monster_x == game->player_x &&
            game->monster_y == game->player_y
        ) {
            game->flags |= MAZE_FLAG_CAUGHT;
            return;
        }
    }
}

/**
 * minotaur_update - Update the countdown and Minotaur pursuit.
 *
 * game: Writable state.
 * now: Current time, injectable for unit testing.
 *
 * Pseudocode:
 * IF center not reached or game finished:
 *     RETURN
 * IF countdown still running:
 *     RETURN
 * IF countdown just expired:
 *     ACTIVATE pursuit
 * ELSE IF pursuit interval has not elapsed:
 *     RETURN
 * MOVE Minotaur two cells
 */
void minotaur_update(MazeGame *game, time_t now)
{
    if (
        game == NULL ||
        minotaur_is_finished(game) ||
        !(game->flags & MAZE_FLAG_CENTER)
    ) {
        return;
    }

    if (!(game->flags & MAZE_FLAG_CHASING)) {
        if (
            difftime(now, game->center_time) <
            (double)game->countdown_seconds
        ) {
            return;
        }

        // Activate pursuit when the timer expires.
        game->flags |= MAZE_FLAG_CHASING;
        game->last_chase_time = now;
    } else {
        // Only advance once per second.
        if (
            difftime(now, game->last_chase_time) <
            MAZE_CHASE_INTERVAL_SECONDS
        ) {
            return;
        }

        game->last_chase_time = now;
    }

    // Check whether the player reached the open exit.
    if (
        game->player_x == game->exit_x &&
        game->player_y == game->exit_y
    ) {
        game->flags |= MAZE_FLAG_WON;
        return;
    }

    maze_chase(game);
}

/**
 * minotaur_move - Attempt one player movement.
 *
 * game: Writable state.
 * direction: WASD keyboard command.
 * now: Current time.
 *
 * Returns:
 * 1 for successful movement.
 * 0 for blocked/invalid movement.
 *
 * Pseudocode:
 * PROCESS elapsed timers
 * VALIDATE movement direction
 * REJECT walls or off-board moves
 * MOVE player
 * IF player reaches center for first time:
 *     START countdown
 *     REPLACE one border wall with an open exit
 * IF player reaches open exit:
 *     WIN
 * IF player enters active Minotaur location:
 *     LOSE
 */
int minotaur_move(
    MazeGame *game,
    char direction,
    time_t now
)
{
    int mx = 0;
    int my = 0;
    int nx;
    int ny;

    if (
        game == NULL ||
        minotaur_is_finished(game)
    ) {
        return 0;
    }

    switch (tolower((unsigned char)direction)) {
        case 'w':
            my = -1;
            break;
        case 's':
            my = 1;
            break;
        case 'a':
            mx = -1;
            break;
        case 'd':
            mx = 1;
            break;
        default:
            return 0;
    }

    // Process pending Minotaur activity before player movement.
    minotaur_update(game, now);

    if (minotaur_is_finished(game)) {
        return 0;
    }

    nx = game->player_x + mx;
    ny = game->player_y + my;

    // Reject walls and movement outside the maze.
    if (
        nx < 0 || nx >= MAZE_SIZE ||
        ny < 0 || ny >= MAZE_SIZE ||
        game->cells[ny][nx] == '#'
    ) {
        return 0;
    }

    game->player_x = nx;
    game->player_y = ny;
    ++game->moves;

    // First center visit permanently opens the border exit.
    if (
        !(game->flags & MAZE_FLAG_CENTER) &&
        nx == MAZE_CENTER &&
        ny == MAZE_CENTER
    ) {
        game->flags |= MAZE_FLAG_CENTER;
        game->center_time = now;

        // Replace exactly ONE border wall with a passage.
        game->cells[game->exit_y][game->exit_x] = ' ';
    }

    // Entering the now-open border exit wins.
    if (
        (game->flags & MAZE_FLAG_CENTER) &&
        nx == game->exit_x &&
        ny == game->exit_y
    ) {
        game->flags |= MAZE_FLAG_WON;
    } else if (
        (game->flags & MAZE_FLAG_CHASING) &&
        nx == game->monster_x &&
        ny == game->monster_y
    ) {
        game->flags |= MAZE_FLAG_CAUGHT;
    }

    return 1;
}

/**
 * minotaur_render - Display the current maze.
 *
 * game: Read-only game state.
 * now: Current time.
 *
 * C = center
 * P = player
 * E = opened exit
 * M = active Minotaur
 */
void minotaur_render(const MazeGame *game, time_t now)
{
    int x;
    int y;

    if (game == NULL) {
        return;
    }

    printf(
        "\033[H\033[J"
        "=== MINOTAUR'S LABYRINTH === Moves: %u\n",
        game->moves
    );

    printf(
        "Start: (%d,%d)  Center-to-exit: %d moves  Timer: %d s\n",
        game->start_x,
        game->start_y,
        game->exit_distance,
        game->countdown_seconds
    );

    for (y = 0; y < MAZE_SIZE; ++y) {
        for (x = 0; x < MAZE_SIZE; ++x) {
            char c = game->cells[y][x];

            // E is displayed only after reaching the center.
            if (
                (game->flags & MAZE_FLAG_CENTER) &&
                x == game->exit_x &&
                y == game->exit_y
            ) {
                c = 'E';
            }

            if (
                x == MAZE_CENTER &&
                y == MAZE_CENTER
            ) {
                c = 'C';
            }

            if (
                (game->flags & MAZE_FLAG_CHASING) &&
                x == game->monster_x &&
                y == game->monster_y
            ) {
                c = 'M';
            }

            if (
                x == game->player_x &&
                y == game->player_y
            ) {
                c = 'P';
            }

            putchar(c);
        }

        putchar('\n');
    }

    if (!(game->flags & MAZE_FLAG_CENTER)) {
        puts(
            "Find C. The border exit is sealed "
            "until you reach it!"
        );
    } else if (!(game->flags & MAZE_FLAG_CHASING)) {
        double left =
            game->countdown_seconds -
            difftime(now, game->center_time);

        printf(
            "Border exit OPEN! "
            "Minotaur awakens in %.0f seconds.\n",
            left > 0 ? left : 0
        );
    } else {
        puts(
            "Minotaur moves TWO cells every second. "
            "Reach border E!"
        );
    }

    if (game->flags & MAZE_FLAG_WON) {
        puts("YOU ESCAPED!");
    }

    if (game->flags & MAZE_FLAG_CAUGHT) {
        puts("CAUGHT BY THE MINOTAUR!");
    }

    puts(
        "W/A/S/D: move (no Enter)   "
        "R: restart   Q: menu"
    );

    fflush(stdout);
}

/**
 * maze_read_key - Poll for immediate keyboard input.
 * milliseconds: Maximum time to wait.
 *
 * Returns:
 * Character code on success.
 * -1 for timeout or interrupted wait.
 * -2 for input error or EOF.
 */
static int maze_read_key(int milliseconds)
{
    fd_set fds;
    struct timeval timeout;
    unsigned char key;
    int ready;

    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);

    timeout.tv_sec = milliseconds / 1000;
    timeout.tv_usec =
        (milliseconds % 1000) * 1000;

    ready = select(
        STDIN_FILENO + 1,
        &fds,
        NULL,
        NULL,
        &timeout
    );

    if (
        ready == 0 ||
        (ready < 0 && errno == EINTR)
    ) {
        return -1;
    }

    if (
        ready < 0 ||
        read(STDIN_FILENO, &key, 1) != 1
    ) {
        return -2;
    }

    return tolower((unsigned char)key);
}

/**
 * minotaur_start - Run real-time maze gameplay.
 *
 * Pseudocode:
 * SAVE terminal configuration
 * INITIALIZE randomized maze
 * ENABLE immediate input
 * WHILE running:
 *     READ input with a short timeout
 *     HANDLE movement, restart or quit
 *     ADVANCE countdown and pursuit
 *     RENDER the maze
 * RESTORE terminal settings before return
 */
void minotaur_start(void)
{
    MazeGame game;
    struct termios saved;
    struct termios raw;

    unsigned int seed = (unsigned int)time(NULL);
    int running = 1;

    if (
        !isatty(STDIN_FILENO) ||
        tcgetattr(STDIN_FILENO, &saved) != 0
    ) {
        puts(
            "Minotaur requires an interactive terminal."
        );
        return;
    }

    raw = saved;

    // Disable canonical input and echo.
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);

    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (
        tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0
    ) {
        perror("Unable to configure terminal");
        return;
    }

    minotaur_init(&game, seed);
    minotaur_render(&game, time(NULL));

    while (running) {
        int key = maze_read_key(MAZE_INPUT_POLL_MS);
        time_t now = time(NULL);

        if (key == -2 || key == 'q') {
            break;
        }

        if (key == 'r') {
            minotaur_init(&game, ++seed);
        } else if (
            !minotaur_is_finished(&game) &&
            (
                key == 'w' ||
                key == 'a' ||
                key == 's' ||
                key == 'd'
            )
        ) {
            minotaur_move(
                &game,
                (char)key,
                now
            );
        }

        // The chase runs even if no keys are pressed.
        minotaur_update(&game, now);
        minotaur_render(&game, now);
    }

    // Restore input settings for the arcade menu.
    tcsetattr(STDIN_FILENO, TCSANOW, &saved);
}
