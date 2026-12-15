#ifndef GAME_H
#define GAME_H

#include "snake.h"

// Board configuration
#define COLUMNS 20
#define ROWS 15
#define CELL_SIZE 40
#define HUD_HEIGHT 60

#define SCREEN_WIDTH (COLUMNS * CELL_SIZE)
#define SCREEN_HEIGHT (ROWS * CELL_SIZE + HUD_HEIGHT)

// Speed settings (seconds per step)
#define START_MOVE_INTERVAL 0.15f
#define SPEED_STEP 0.005f
#define MIN_MOVE_INTERVAL 0.06f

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

// Options of the main menu
typedef enum
{
    MENU_START,
    MENU_QUIT

} MenuOption;

// Main game state
typedef struct
{
    Snake *snake;
    Food food;

    GameStatus status;

    // Highlighted option in the main menu
    MenuOption menuChoice;

    // Set to true when the player chooses Quit
    bool quit;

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
