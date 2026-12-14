/*
 * File: button_input.c
 * Project: DE10 Mini Arcade - SWE-350 Release 4
 * Purpose: Read the DE10-Standard physical pushbuttons.
 */

#define _POSIX_C_SOURCE 200809L

#include <stdint.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "button_input.h"

#define BUTTON_LW_BRIDGE_BASE 0xFF200000UL
#define BUTTON_LW_BRIDGE_SPAN 0x00200000UL
#define BUTTON_PIO_OFFSET     0x00005000UL

static int button_memory_fd = -1;
static void *button_mapped_base = MAP_FAILED;
static volatile uint32_t *button_register = NULL;

/**
 * button_input_start - Map the physical KEY pushbutton register.
 * Returns 1 on success, otherwise 0.
 */
int button_input_start(void)
{
    volatile uint8_t *base;

    if (button_mapped_base != MAP_FAILED) {
        return 1;
    }

    button_memory_fd = open("/dev/mem", O_RDWR | O_SYNC);

    if (button_memory_fd < 0) {
        perror("button_input: open /dev/mem");
        return 0;
    }

    button_mapped_base = mmap(
        NULL,
        BUTTON_LW_BRIDGE_SPAN,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        button_memory_fd,
        (off_t)BUTTON_LW_BRIDGE_BASE
    );

    if (button_mapped_base == MAP_FAILED) {
        perror("button_input: mmap LW bridge");
        close(button_memory_fd);
        button_memory_fd = -1;
        return 0;
    }

    base = (volatile uint8_t *)button_mapped_base;
    button_register = (volatile uint32_t *)(
        base + BUTTON_PIO_OFFSET
    );

    return 1;
}

/**
 * button_input_read - Read the currently pressed pushbuttons.
 * Returns a bitmask where a set bit means that button is pressed.
 */
unsigned int button_input_read(void)
{
    uint32_t raw_value;

    if (button_register == NULL) {
        return 0U;
    }

    /* DE10 pushbuttons are active-low. */
    raw_value = *button_register;

    return (unsigned int)(~raw_value) & 0x0FU;
}

/**
 * button_input_stop - Release the pushbutton hardware mapping.
 */
void button_input_stop(void)
{
    if (button_mapped_base != MAP_FAILED) {
        munmap(button_mapped_base, BUTTON_LW_BRIDGE_SPAN);
    }

    if (button_memory_fd >= 0) {
        close(button_memory_fd);
    }

    button_mapped_base = MAP_FAILED;
    button_memory_fd = -1;
    button_register = NULL;
}
