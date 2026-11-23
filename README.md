# DE10 Mini Arcade — SWE-350 Milestone 2, Release 2

**Student:** James Hohn  
**Course:** SWE-350 Embedded Systems, Grand Canyon University  
**Platform:** Terasic DE10-Standard (Cyclone V SoC / ARM HPS)  
**Operating system:** Angstrom Linux  
**Language and build tools:** C99, GCC, GNU Make

## Submission links

- **GitHub repository:** https://github.com/Grimlock595/SWE350-DE10-Mini-Arcade
- **Release 2 demonstration screencast:** https://www.loom.com/share/619119f1f0104bae837b1e056003b907

## Project overview

The DE10 Mini Arcade is a terminal-based embedded application running on the DE10-Standard's ARM Hard Processor System (HPS). Release 2 builds upon the original arcade framework and provides three playable games, five automated C test suites, and memory-mapped FPGA seven-segment scoring for two of the games.

## Games and controls

| Selection | Game | Release 2 functionality | Controls |
| --- | --- | --- | --- |
| `1` | **Dino Runner / Circle Runner** | 120 ms game ticks; randomized pits, bushes, and stacked hazards; at least eight clear columns between hazard groups; 4-row first jump, 3-row second jump, six-tick descent; +10 points per survived tick | `J` jump/double jump, `Q` return to menu, `R` restart after game over |
| `2` | **Minotaur's Labyrinth** | Randomized 15×15 DFS maze; random interior-corner starting point; center objective opens a border exit; route-based 5/10/15-second countdown; BFS Minotaur pursuit at two cells per second | `W/A/S/D` movement, `R` restart, `Q` menu |
| `3` | **Tetris** | 10×20 field; seven standard Tetrominoes; shuffled seven-piece bag; clockwise rotations with limited horizontal wall kicks; gravity every 500 ms; line clearing; +100 points per completed row | `A/D` left/right, `W` rotate, `S` soft drop, `Space` hard drop, `R` restart, `Q` menu |

The games use keyboard input through an interactive terminal. Dino Runner and Tetris display their scores on **HEX0–HEX5**; Minotaur's Labyrinth tracks progress without a hardware score display.

## FPGA seven-segment display integration

The shared `src/score_display.c` module provides score display encoding and direct FPGA register access. Dino Runner and Tetris independently call `score_display_start()`, `score_display_show(game.score)`, and `score_display_stop()` during their game lifecycles.

- Lightweight HPS-to-FPGA bridge base: `0xFF200000`; mapped span: `0x00200000` bytes.
- HEX3–HEX0 register offset: `0x6000` (physical `0xFF206000`).
- HEX5–HEX4 register offset: `0x7000` (physical `0xFF207000`).
- Active-low seven-segment encoding represents six decimal digits; scores over 999999 wrap to the final six digits.
- The device is accessed using `/dev/mem` and `mmap()` on the target board, with the appropriate FPGA configuration loaded.

The physical board demonstration showed Dino Runner's terminal score matching `001470` on the HEX displays and Tetris's score matching `000500`.

## Project files

```text
SWE350-DE10-Mini-Arcade/
├── Makefile
├── README.md
├── src/
│   ├── main.c
│   ├── arcade.c
│   ├── circle_runner.c
│   ├── minotaur.c
│   ├── tetris.c
│   └── score_display.c
├── include/
│   ├── arcade.h
│   ├── circle_runner.h
│   ├── minotaur.h
│   ├── tetris.h
│   └── score_display.h
├── tests/
│   ├── test_arcade.c
│   ├── test_circle_runner.c
│   ├── test_minotaur.c
│   ├── test_tetris.c
│   └── test_score_display.c
└── docs/
    ├── Release2_Technical_Design.docx
    ├── Release2_Test_Plan.docx
    └── Release2_Submission_Links.docx
```

## Build, test, and run

Connect to the DE10-Standard over Ethernet:

```sh
ssh root@192.168.7.2
```

On the DE10 ARM HPS:

```sh
cd /home/root/DE10-Mini-Arcade
make clean
make CC=gcc
make test CC=gcc
./arcade
```

The five test programs are `test_arcade`, `test_circle_runner`, `test_minotaur`, `test_tetris`, and `test_score_display`. The score-display unit test checks digit encoding independently of physical hardware; actual FPGA output was verified separately on the DE10 board.

## Technical documentation

- [Release 2 Technical Design Specification](docs/Release2_Technical_Design.docx)
- [Release 2 Test Plan](docs/Release2_Test_Plan.docx)
- [Professor submission links (Word)](docs/Release2_Submission_Links.docx)

## Known limitations and future work

The application currently renders game screens in the terminal rather than through VGA, and it uses terminal keyboard input rather than the board's physical pushbuttons. Physical seven-segment score output is implemented for Dino Runner and Tetris only. Future development may add VGA graphics, FPGA pushbutton input, and audio.

## Demonstration video

**Release 2 technical walkthrough and DE10 functional demonstration:**  
https://www.loom.com/share/619119f1f0104bae837b1e056003b907
