
#ifndef SCORE_DISPLAY_H
#define SCORE_DISPLAY_H

#include <stdint.h>

#define SCORE_DISPLAY_MAX 999999U

/* Convert score into six seven-segment digit patterns. */
void score_display_encode(
    unsigned int score,
    uint32_t *hex3_0,
    uint32_t *hex5_4
);

/* Enable the physical display for a scoring game. */
int score_display_start(void);

/* Display the game's current numeric score. */
void score_display_show(unsigned int score);

/* Blank and disable the display. */
void score_display_stop(void);

#endif
