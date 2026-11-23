
/* Minotaur's Labyrinth: C99/ARM HPS interface, Release 2. */
#ifndef MINOTAUR_H
#define MINOTAUR_H

#include <time.h>

#define MAZE_SIZE 15
#define MAZE_CENTER 7

#define MAZE_SHORT_ROUTE_LIMIT 15
#define MAZE_LONG_ROUTE_LIMIT 20

#define MAZE_SHORT_COUNTDOWN 5
#define MAZE_NORMAL_COUNTDOWN 10
#define MAZE_LONG_COUNTDOWN 15

#define MAZE_CHASE_STEPS 2
#define MAZE_CHASE_INTERVAL_SECONDS 1
#define MAZE_INPUT_POLL_MS 100

#define MAZE_FLAG_CENTER (1U << 0)
#define MAZE_FLAG_CHASING (1U << 1)
#define MAZE_FLAG_WON (1U << 2)
#define MAZE_FLAG_CAUGHT (1U << 3)

typedef struct {
    char cells[MAZE_SIZE][MAZE_SIZE + 1];

    int player_x, player_y;
    int start_x, start_y;
    int monster_x, monster_y;
    int exit_x, exit_y;

    int exit_distance, countdown_seconds;

    unsigned int flags, moves, rng;
    time_t center_time, last_chase_time;
} MazeGame;

void minotaur_init(MazeGame *game, unsigned int seed);
int minotaur_move(MazeGame *game, char direction, time_t now);
void minotaur_update(MazeGame *game, time_t now);
int minotaur_is_finished(const MazeGame *game);
void minotaur_render(const MazeGame *game, time_t now);
void minotaur_start(void);

#endif
