/* Minotaur's Labyrinth: portable C99 maze and pursuit interface. */
#ifndef MINOTAUR_H
#define MINOTAUR_H

#include <time.h>

#define MAZE_SIZE 15
#define MAZE_CENTER 7
#define MAZE_COUNTDOWN_SECONDS 10
#define MAZE_FLAG_CENTER (1U << 0)
#define MAZE_FLAG_CHASING (1U << 1)
#define MAZE_FLAG_WON (1U << 2)
#define MAZE_FLAG_CAUGHT (1U << 3)

typedef struct {
    char cells[MAZE_SIZE][MAZE_SIZE + 1];
    int player_x, player_y;
    int monster_x, monster_y;
    unsigned int flags;
    unsigned int moves;
    unsigned int rng;
    time_t center_time;
} MazeGame;

void minotaur_init(MazeGame *game, unsigned int seed);
int minotaur_move(MazeGame *game, char direction, time_t now);
void minotaur_update(MazeGame *game, time_t now);
int minotaur_is_finished(const MazeGame *game);
void minotaur_render(const MazeGame *game, time_t now);
void minotaur_start(void);

#endif