#ifndef GAME_H
#define GAME_H

#include "snake.h"

// Board configuration
#define COLUMNS 30
#define ROWS 30
#define CELL_SIZE 20
#define HUD_HEIGHT 60

#define SCREEN_WIDTH (COLUMNS * CELL_SIZE)
#define SCREEN_HEIGHT (ROWS * CELL_SIZE + HUD_HEIGHT)

// Food entity
typedef struct
{
    Position position;
    bool active;

} Food;

// Possible game states
typedef enum
{
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER,
    WON,
    GAME_ERROR

} GameStatus;

// Main game state
typedef struct
{
    Snake *snake;
    Food food;

    GameStatus status;

    int score;
    int highScore;

    float timer;
    float moveInterval;

} Game;

// Memory management
Game *game_create(void);

void game_destroy(Game *game);

// Game loop functions
void game_input(Game *game);

void game_update(Game *game, float deltaTime);

void game_draw(const Game *game);

#endif
