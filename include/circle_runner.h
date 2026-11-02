/* Circle Runner public interface - portable C99, ARM HPS compatible. */
#ifndef CIRCLE_RUNNER_H
#define CIRCLE_RUNNER_H

#define CR_WIDTH 36
#define CR_PLAYER_X 4
#define CR_JUMP_TICKS 3
#define CR_MIN_HAZARD_SPACING 5

#define CR_FLAG_ALIVE (1U << 0)
#define CR_FLAG_QUIT  (1U << 1)

/* '.', '#', and ' ' represent ground, obstacle, and gap respectively. */
typedef struct {
    char terrain[CR_WIDTH + 1];
    unsigned int score;
    unsigned int turns;
    unsigned int rng_state;
    unsigned int flags;
    int airborne_ticks;
    int hazard_cooldown;
} CircleRunner;

void circle_runner_init(CircleRunner *game, unsigned int seed);
void circle_runner_step(CircleRunner *game, int jump);
void circle_runner_render(const CircleRunner *game);
int circle_runner_is_alive(const CircleRunner *game);
void circle_runner_start(void);

#endif