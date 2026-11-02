# ============================================================
# SWE-350 DE10 MINI ARCADE
# ============================================================
#
# Target Hardware:
# Terasic DE10-Standard ARM HPS
#
# Operating System:
# Angstrom Linux
#
# Compiler:
# GCC 4.9.3
#
# Language:
# C99
#
# ============================================================

CC ?= gcc

CPPFLAGS += -Iinclude

CFLAGS += -std=c99 -O2 -Wall -Wextra -pedantic

SRC = src/arcade.c src/circle_runner.c src/minotaur.c src/tetris.c

.PHONY: all clean test

# ============================================================
# MAIN APPLICATION
# ============================================================

all: arcade

arcade: src/main.c $(SRC) include/arcade.h include/circle_runner.h include/minotaur.h include/tetris.h
	$(CC) $(CPPFLAGS) $(CFLAGS) src/main.c $(SRC) -o $@

# ============================================================
# ARCADE FRAMEWORK TEST
# ============================================================

test_arcade: tests/test_arcade.c $(SRC) include/arcade.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_arcade.c $(SRC) -o $@

# ============================================================
# CIRCLE RUNNER TEST
# ============================================================

test_circle_runner: tests/test_circle_runner.c src/circle_runner.c include/circle_runner.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_circle_runner.c src/circle_runner.c -o $@

# ============================================================
# MINOTAUR LABYRINTH TEST
# ============================================================

test_minotaur: tests/test_minotaur.c src/minotaur.c include/minotaur.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_minotaur.c src/minotaur.c -o $@

# ============================================================
# TETRIS TEST
# ============================================================

test_tetris: tests/test_tetris.c src/tetris.c include/tetris.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_tetris.c src/tetris.c -o $@

# ============================================================
# RUN ALL TESTS
# ============================================================

test: test_arcade test_circle_runner test_minotaur test_tetris
	./test_arcade
	./test_circle_runner
	./test_minotaur
	./test_tetris

# ============================================================
# CLEAN PROJECT
# ============================================================

clean:
	rm -f arcade test_arcade test_circle_runner test_minotaur test_tetris