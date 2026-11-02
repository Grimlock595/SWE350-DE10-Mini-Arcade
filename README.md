# DE10 Mini Arcade — SWE-350 Milestone 2

## Phase 1 status
This is the **first framework release**, not a complete three-game arcade.
The interactive menu, input validation, state tracking, and game dispatch work.
Circle Runner, Minotaur's Labyrinth, and Tetris are currently **documented stubs**.
Their messages confirm module routing but do not constitute playable games.

## Native build on the ARM HPS
Transfer the project folder to `/home/root/DE10-Mini-Arcade/` and run:

```sh
cd /home/root/DE10-Mini-Arcade
make clean
make CC=gcc
make test CC=gcc
./arcade
```

Menu selections: `1`, `2`, `3`, or `0` to exit. Invalid inputs are rejected.
EOF (Ctrl+D on an empty line) exits normally.

## Transfer example (run on macOS, replace BOARD_IP)
```sh
scp -r DE10-Mini-Arcade root@BOARD_IP:/home/root/
ssh root@BOARD_IP
```

## Development notes
- Only native C99 and standard C library calls are used in Phase 1.
- The software is intended for the ARM HPS; compiling directly on the board avoids architecture mismatch.
- No framebuffer, FPGA memory-mapped I/O, LEDs or VGA output are accessed yet.
- The `include/` and `src/` folders can be imported into an Eclipse C project; an Eclipse IDE build has not yet been verified.
- `make test` exercises the implemented framework, **not** future gameplay logic.

## Milestone submission links (fill in before submitting)
- Git repository: TODO
- Screencast: TODO
