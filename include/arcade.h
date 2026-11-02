#ifndef ARCADE_H
#define ARCADE_H

#define ARCADE_NAME "DE10 Mini Arcade"
#define MENU_INPUT_SIZE 64

typedef enum {
    ARCADE_EXIT = 0,
    ARCADE_CIRCLE_RUNNER = 1,
    ARCADE_MINOTAUR = 2,
    ARCADE_TETRIS = 3
} ArcadeSelection;

typedef enum {
    GAME_READY = 0,
    GAME_RUNNING,
    GAME_PAUSED,
    GAME_WON,
    GAME_OVER
} GameState;

typedef struct {
    ArcadeSelection selected_game;
    GameState state;
    unsigned int sessions_started;
    unsigned int status_flags;
} ArcadeContext;

#define ARCADE_FLAG_INITIALIZED (1U << 0)

void arcade_initialize(ArcadeContext *context);
void arcade_display_menu(void);
int arcade_parse_selection(const char *input, ArcadeSelection *selection);
int arcade_read_selection(ArcadeSelection *selection);
void arcade_dispatch(ArcadeContext *context, ArcadeSelection selection);
void arcade_shutdown(ArcadeContext *context);

#endif
