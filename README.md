# SWE-350 DE10 Mini Arcade – Release 4

**Student:** James Hohn  
**Course:** SWE-350 – Embedded Systems  
**Platform:** Terasic DE10-Standard  
**Processor:** ARM HPS  
**Operating System:** Angstrom Linux  
**Programming Language:** C (C99)

## Project Repository

[GitHub – SWE350-DE10-Mini-Arcade](https://github.com/Grimlock595/SWE350-DE10-Mini-Arcade)

## Release 4 Video Demonstrations

**Code Walkthrough:**  
[Watch the Code Walkthrough](https://youtube.com/shorts/GQfdlf4PRfA?feature=share)

**Hardware Demonstration:**  
[Watch the DE10 Hardware Demonstration](https://youtu.be/o3Y1dU_eq9w)

## Project Overview

The DE10 Mini Arcade is a C-based arcade application designed to run on the ARM HPS processor of the Terasic DE10-Standard development board.

The application includes three playable games:

1. **Circle Runner** – A side-scrolling obstacle avoidance game.
2. **Minotaur's Labyrinth** – A maze navigation game where the player must reach the exit while avoiding the Minotaur.
3. **Tetris** – A block-stacking puzzle game.

Release 4 focuses on integrating the physical pushbuttons on the DE10-Standard board into all three games while preserving the existing keyboard controls.

## Release 4 Improvements

The main addition in Release 4 is a shared physical button input module.

New files:

- `include/button_input.h`
- `src/button_input.c`

The module provides shared functionality for initializing button input, reading physical button states, detecting button presses, and shutting down button input.

Physical button controls:

| Game | Physical Button | Function |
|---|---|---|
| Circle Runner | KEY0 | Jump / Double Jump |
| Circle Runner | KEY3 | Glide |
| Minotaur's Labyrinth | KEY0 | Move Right |
| Minotaur's Labyrinth | KEY1 | Move Down |
| Minotaur's Labyrinth | KEY2 | Move Up |
| Minotaur's Labyrinth | KEY3 | Move Left |
| Tetris | KEY0 | Move Right |
| Tetris | KEY1 | Soft Drop |
| Tetris | KEY2 | Rotate Clockwise |
| Tetris | KEY3 | Move Left |

The original keyboard controls remain available.

## Project Structure

```text
DE10-Mini-Arcade/
├── include/
│   ├── arcade.h
│   ├── button_input.h
│   ├── circle_runner.h
│   ├── minotaur.h
│   ├── score_display.h
│   └── tetris.h
├── src/
│   ├── arcade.c
│   ├── button_input.c
│   ├── circle_runner.c
│   ├── main.c
│   ├── minotaur.c
│   ├── score_display.c
│   └── tetris.c
├── tests/
│   ├── test_arcade.c
│   ├── test_circle_runner.c
│   ├── test_minotaur.c
│   ├── test_score_display.c
│   └── test_tetris.c
├── Makefile
└── README.md
```

## Building the Project

The project uses a Makefile for command-line compilation and testing.

From the project directory, run:

```bash
make clean
make
```

To run the automated tests:

```bash
make test
```

## Testing Results

Release 4 was built and tested on the development environment and the DE10-Standard board.

The following five test suites passed:

- Arcade controller tests
- Circle Runner tests
- Minotaur's Labyrinth tests
- Tetris tests
- Score display tests

The full application also built successfully, and the physical pushbuttons were tested on the DE10-Standard hardware.

## Running on the DE10-Standard

Connect to the board from the Mac Terminal:

```bash
ssh root@192.168.1.2
```

Navigate to the Release 4 project directory:

```bash
cd /home/root/DE10-Mini-Arcade-Release4
```

Run the application:

```bash
./arcade
```

## Hardware Information

- **Board:** Terasic DE10-Standard
- **Processor:** ARM HPS
- **Operating System:** Angstrom Linux
- **Compiler:** GCC 4.9.3
- **Architecture:** ARM

The application uses the HPS for game execution and hardware interaction.

## Known Limitations

- VGA output is not implemented in this release.
- Audio functionality is not implemented in this release.
- The demonstrated game interface runs in the Linux terminal.

## Release 4 Summary

Release 4 adds physical pushbutton support to Circle Runner, Minotaur's Labyrinth, and Tetris.

The implementation introduces a shared button input module, integrates it into the existing games, preserves keyboard functionality, and includes the new source file in the Makefile build process.

The project was verified through automated testing, successful compilation, and physical testing on the DE10-Standard board.

**Latest Release 4 code commit:** `d99af4e` – Complete Release 4 physical button integration.