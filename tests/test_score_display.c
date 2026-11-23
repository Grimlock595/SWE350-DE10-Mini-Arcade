
/*
 * File: test_score_display.c
 * Project: SWE-350 DE10 Mini Arcade - Release 2
 *
 * Purpose:
 * Test the seven-segment score display conversion.
 *
 * These tests do not access /dev/mem or FPGA hardware.
 * They only verify the score-to-segment conversion.
 */

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "score_display.h"

/*
 * Verify that a score converts into the correct
 * active-low seven-segment display patterns.
 */
static void test_score(
    unsigned int score,
    uint32_t expected_low,
    uint32_t expected_high
)
{
    uint32_t low = 0U;
    uint32_t high = 0U;

    score_display_encode(
        score,
        &low,
        &high
    );

    assert(low == expected_low);
    assert(high == expected_high);

    printf(
        "PASS: Score %u -> HEX3-0: 0x%08X, HEX5-4: 0x%08X\n",
        score,
        (unsigned int)low,
        (unsigned int)high
    );
}

/*
 * main - Test score conversion for multiple values.
 *
 * Returns:
 * 0 if every assertion passes.
 */
int main(void)
{
    /*
     * Active-low digit patterns:
     *
     * 0 = C0
     * 1 = F9
     * 2 = A4
     * 3 = B0
     * 4 = 99
     * 5 = 92
     * 6 = 82
     * 7 = F8
     * 8 = 80
     * 9 = 90
     */

    // TEST 1: Zero score -> 000000.
    test_score(
        0U,
        0xC0C0C0C0U,
        0x0000C0C0U
    );

    // TEST 2: Dino Runner score of 10 -> 000010.
    test_score(
        10U,
        0xC0C0F9C0U,
        0x0000C0C0U
    );

    // TEST 3: Tetris score of 100 -> 000100.
    test_score(
        100U,
        0xC0F9C0C0U,
        0x0000C0C0U
    );

    // TEST 4: Tetris score of 1250 -> 001250.
    test_score(
        1250U,
        0xF9A492C0U,
        0x0000C0C0U
    );

    // TEST 5: Six-digit score -> 123456.
    test_score(
        123456U,
        0xB0999282U,
        0x0000F9A4U
    );

    // TEST 6: Maximum six-digit score -> 999999.
    test_score(
        999999U,
        0x90909090U,
        0x00009090U
    );

    // TEST 7: Overflow wraps to last six digits.
    test_score(
        1000000U,
        0xC0C0C0C0U,
        0x0000C0C0U
    );

    // TEST 8: NULL output pointers must be safe.
    score_display_encode(123U, NULL, NULL);

    puts("PASS: NULL output pointer handling");

    puts(
        "ALL SEVEN-SEGMENT SCORE DISPLAY TESTS PASSED!"
    );

    return 0;
}
