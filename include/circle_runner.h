
/*
 * File: circle_runner.h
 * Project: DE10 Mini Arcade - SWE-350 Milestone 4
 * Purpose: Real-time Dino Runner public interface and configuration.
 * Platform: ARM HPS with Angstrom Linux (C99/POSIX).
 */
#ifndef CIRCLE_RUNNER_H
#define CIRCLE_RUNNER_H

#define CR_WIDTH 36
#define CR_PLAYER_X 4
#define CR_MAX_HEIGHT 12
#define CR_FRAME_MS 120

#define CR_FIRST_JUMP 4
#define CR_SECOND_JUMP 3
#define CR_MAX_JUMPS 2
#define CR_FALL_TICKS 6
/* Glide ability configuration. */
#define CR_GLIDE_DURATION_MS 10000

#define CR_PIT_MIN_WIDTH 2
#define CR_PIT_MAX_WIDTH 4
#define CR_BUSH_MIN_WIDTH 1
#define CR_BUSH_MAX_WIDTH 3
#define CR_STACK_MIN_WIDTH 1
#define CR_STACK_MAX_WIDTH 3
#define CR_COMMON_STACK_MIN_HEIGHT 2
#define CR_COMMON_STACK_MAX_HEIGHT 3
#define CR_TALL_STACK_HEIGHT 4

/* Eight guaranteed clear columns after EVERY obstacle group. */
#define CR_GROUP_SPACING 8

#define CR_FLAG_ALIVE (1U << 0)
#define CR_FLAG_QUIT  (1U << 1)

/* '.' = ground; ' ' = pit; '*' = bush; '#' = stacked obstacle. */
typedef struct {
    char terrain[CR_WIDTH + 1];
    unsigned char obstacle_heights[CR_WIDTH];
    unsigned int score;
    unsigned int turns;
    unsigned int rng_state;
    unsigned int flags;

    /* Player physics. */
    int height;
    int vertical_velocity;
    int jumps_used;
    int fall_start_height;
    int fall_ticks_remaining;

    /* Glide ability state. */
    int is_gliding;
    int glide_used;
    long long glide_start_ms;

    /* Group generator: remaining columns and following clear ground. */
    int hazard_cooldown;
    int run_remaining;
    char run_tile;
    unsigned char run_height;
} CircleRunner;

void circle_runner_init(CircleRunner *game, unsigned int seed);
void circle_runner_step(CircleRunner *game, int jump, long long now_ms);
int circle_runner_toggle_glide(CircleRunner *game, long long now_ms);
void circle_runner_update_glide(CircleRunner *game, long long now_ms);
void circle_runner_render(const CircleRunner *game);
int circle_runner_is_alive(const CircleRunner *game);
void circle_runner_start(void);

#endif
