/*
 * File: main.c
 * Project: DE10 Mini Arcade - SWE-350 Milestone 2, Phase 1
 * Purpose: ARM HPS console entry point and arcade control loop.
 */
#include <stdio.h>
#include "arcade.h"

/**
 * main - Initialize the arcade and dispatch menu selections until exit.
 * Returns: EXIT_SUCCESS (0) for a normal exit, nonzero for input failure.
 */
int main(void)
{
    ArcadeContext context;
    ArcadeSelection selection;

    arcade_initialize(&context);

    while (1) {
        arcade_display_menu();
        if (!arcade_read_selection(&selection)) {
            // EOF or an input failure: exit gracefully instead of hanging.
            break;
        }
        if (selection == ARCADE_EXIT) {
            break;
        }
        arcade_dispatch(&context, selection);
    }

    arcade_shutdown(&context);
    puts("Goodbye from the DE10 Mini Arcade!");
    return 0;
}
