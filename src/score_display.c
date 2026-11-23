
/*
 * File: score_display.c
 * SWE-350 DE10 Mini Arcade, shared HEX score driver.
 * Memory map: swe350_mm.dts and Bill Hughes seven-segment example.
 * Dino Runner and Tetris each activate this module during gameplay.
 */

#define _POSIX_C_SOURCE 200809L

#include <stdint.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "score_display.h"

#define LW_BRIDGE_BASE 0xFF200000UL
#define LW_BRIDGE_SPAN 0x00200000UL
#define HEX3_HEX0_OFFSET 0x6000UL
#define HEX5_HEX4_OFFSET 0x7000UL

/* Active-low segment patterns from the class example. */
static const uint8_t digits[10] = {
    0xC0U, 0xF9U, 0xA4U, 0xB0U, 0x99U,
    0x92U, 0x82U, 0xF8U, 0x80U, 0x90U
};

static int memory_fd = -1;
static void *mapped_base = MAP_FAILED;
static volatile uint32_t *hex3_0 = NULL;
static volatile uint32_t *hex5_4 = NULL;

/**
 * score_display_encode - Pack a decimal score into six active-low HEX bytes.
 * score: Numeric score; values above 999999 show the final six digits.
 * hex3_0: Receives HEX3..HEX0 packed into a uint32_t (optional).
 * hex5_4: Receives HEX5..HEX4 packed into low 16 bits (optional).
 */
void score_display_encode(
    unsigned int score,
    uint32_t *hex3_0_out,
    uint32_t *hex5_4_out
)
{
    uint32_t low = 0U;
    uint32_t high = 0U;
    int i;

    score %= (SCORE_DISPLAY_MAX + 1U);

    for (i = 0; i < 6; ++i) {
        uint32_t pattern = digits[score % 10U];
        score /= 10U;

        if (i < 4) {
            low |= pattern << (8 * i);
        } else {
            high |= pattern << (8 * (i - 4));
        }
    }

    if (hex3_0_out != NULL) {
        *hex3_0_out = low;
    }

    if (hex5_4_out != NULL) {
        *hex5_4_out = high;
    }
}

/**
 * score_display_start - Map HEX registers for the selected game.
 * Returns 1 on success, otherwise 0.
 */
int score_display_start(void)
{
    volatile uint8_t *base;

    if (mapped_base != MAP_FAILED) {
        return 1;
    }

    memory_fd = open("/dev/mem", O_RDWR | O_SYNC);

    if (memory_fd < 0) {
        perror("score_display: open /dev/mem");
        return 0;
    }

    mapped_base = mmap(
        NULL,
        LW_BRIDGE_SPAN,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        memory_fd,
        (off_t)LW_BRIDGE_BASE
    );

    if (mapped_base == MAP_FAILED) {
        perror("score_display: mmap LW bridge");

        close(memory_fd);
        memory_fd = -1;

        return 0;
    }

    base = (volatile uint8_t *)mapped_base;

    hex3_0 = (volatile uint32_t *)(
        base + HEX3_HEX0_OFFSET
    );

    hex5_4 = (volatile uint32_t *)(
        base + HEX5_HEX4_OFFSET
    );

    score_display_show(0U);

    return 1;
}

/**
 * score_display_show - Write the numeric score to HEX0 through HEX5.
 */
void score_display_show(unsigned int score)
{
    uint32_t low;
    uint32_t high;

    // Ignore writes when the hardware is inactive.
    if (hex3_0 == NULL || hex5_4 == NULL) {
        return;
    }

    score_display_encode(score, &low, &high);

    *hex3_0 = low;
    *hex5_4 = high;
}

/**
 * score_display_stop - Blank HEX digits and release resources.
 */
void score_display_stop(void)
{
    if (mapped_base != MAP_FAILED) {
        // All seven-segment bits off (active-low).
        *hex3_0 = 0xFFFFFFFFU;
        *hex5_4 = 0x0000FFFFU;

        munmap(mapped_base, LW_BRIDGE_SPAN);
    }

    if (memory_fd >= 0) {
        close(memory_fd);
    }

    mapped_base = MAP_FAILED;
    memory_fd = -1;
    hex3_0 = NULL;
    hex5_4 = NULL;
}
