#include "game.h"
#include "highscore.h"
#include "raylib.h"
#include <stdlib.h>

// Declared here so game_create can use it before its definition below
static bool place_food(Game *game);

// Full path of the high score file, in the same folder as Snake.exe
static const char *highscore_path(void)
{
    return TextFormat(
        "%s%s",
        GetApplicationDirectory(),
        HIGHSCORE_FILE
    );
}

// Create and initialize the game
Game *game_create(void)
{
    Game *game = calloc(1, sizeof(Game));

    if (game == NULL)
        return NULL;

    game->snake = snake_create(
        COLUMNS / 2,
        ROWS / 2
    );

    if (game->snake == NULL)
    {
        free(game);
        return NULL;
    }

    // Put the first food item on a random free cell
    place_food(game);

    game->status = MENU;

    // Start with "Start" highlighted in the main menu
    game->menuChoice = MENU_START;
    game->quit = false;

    game->score = 0;
    game->highScore = highscore_load(highscore_path());

    game->timer = 0.0f;
    game->moveInterval = START_MOVE_INTERVAL;

    return game;
}

// Release all game memory
void game_destroy(Game *game)
{
    if (game == NULL)
        return;

    snake_destroy(game->snake);

    free(game);
}

// Start a new game: new snake, score 0, starting speed and new food.
// The high score is kept.
static void game_reset(Game *game)
{
    // Create the new snake first, so the old one is still there
    // to be drawn if there is not enough memory for a new one
    Snake *newSnake = snake_create(
        COLUMNS / 2,
        ROWS / 2
    );

    if (newSnake == NULL)
    {
        game->status = GAME_ERROR;
        return;
    }

    // Free the old snake and use the new one
    snake_destroy(game->snake);
    game->snake = newSnake;

    // Back to the starting values
    game->score = 0;
    game->timer = 0.0f;
    game->moveInterval = START_MOVE_INTERVAL;

    // New food on a free cell of the new board
    place_food(game);

    game->status = PLAYING;
}

// Process keyboard input
void game_input(Game *game)
{
    // In the main menu: Up/Down choose an option, Enter confirms it
    if (game->status == MENU)
    {
        if (IsKeyPressed(KEY_UP) ||
            IsKeyPressed(KEY_W))
        {
            game->menuChoice = MENU_START;
        }

        if (IsKeyPressed(KEY_DOWN) ||
            IsKeyPressed(KEY_S))
        {
            game->menuChoice = MENU_QUIT;
        }

        if (IsKeyPressed(KEY_ENTER))
        {
            if (game->menuChoice == MENU_START)
            {
                game_reset(game);
            }
            else
            {
                game->quit = true;
            }
        }

        return;
    }

    // On an end screen: Enter starts a new game, ESC goes to the menu
    if (game->status == GAME_OVER ||
        game->status == WON ||
        game->status == GAME_ERROR)
    {
        if (IsKeyPressed(KEY_ENTER))
        {
            game_reset(game);
        }

        if (IsKeyPressed(KEY_ESCAPE))
        {
            game->status = MENU;
            game->menuChoice = MENU_START;
        }

        return;
    }

    // While paused: P resumes the game, ESC goes to the menu
    if (game->status == PAUSED)
    {
        if (IsKeyPressed(KEY_P))
        {
            game->status = PLAYING;
        }

        if (IsKeyPressed(KEY_ESCAPE))
        {
            game->status = MENU;
            game->menuChoice = MENU_START;
        }

        return;
    }

    if (game->status != PLAYING)
        return;

    // While playing: P or ESC pauses the game
    if (IsKeyPressed(KEY_P) ||
        IsKeyPressed(KEY_ESCAPE))
    {
        game->status = PAUSED;
        return;
    }

    if (IsKeyPressed(KEY_UP) ||
        IsKeyPressed(KEY_W))
    {
        snake_set_direction(game->snake, UP);
    }

    if (IsKeyPressed(KEY_DOWN) ||
        IsKeyPressed(KEY_S))
    {
        snake_set_direction(game->snake, DOWN);
    }

    if (IsKeyPressed(KEY_LEFT) ||
        IsKeyPressed(KEY_A))
    {
        snake_set_direction(game->snake, LEFT);
    }

    if (IsKeyPressed(KEY_RIGHT) ||
        IsKeyPressed(KEY_D))
    {
        snake_set_direction(game->snake, RIGHT);
    }
}

// Check whether the cell (x, y) is covered by the snake
static bool cell_on_snake(const Snake *snake, int x, int y)
{
    for (size_t i = 0; i < snake->length; i++)
    {
        Position p = snake->body[i].position;

        if (p.x == x && p.y == y)
        {
            return true;
        }
    }

    return false;
}

// Place the food on a random free cell.
// Returns false when the board has no free cell left.
static bool place_food(Game *game)
{
    // Count how many cells are not covered by the snake
    int freeCount = 0;

    for (int y = 0; y < ROWS; y++)
    {
        for (int x = 0; x < COLUMNS; x++)
        {
            if (!cell_on_snake(game->snake, x, y))
            {
                freeCount++;
            }
        }
    }

    // No free cell means there is nowhere to put the food
    if (freeCount == 0)
    {
        game->food.active = false;
        return false;
    }

    // Choose randomly which free cell gets the food
    int target = GetRandomValue(0, freeCount - 1);

    // Walk the board again, counting free cells until the chosen one
    int index = 0;

    for (int y = 0; y < ROWS; y++)
    {
        for (int x = 0; x < COLUMNS; x++)
        {
            if (!cell_on_snake(game->snake, x, y))
            {
                if (index == target)
                {
                    game->food.position = (Position){x, y};
                    game->food.active = true;
                    return true;
                }

                index++;
            }
        }
    }

    // Never reached, because the chosen free cell always exists
    game->food.active = false;
    return false;
}

// Perform one movement step
static void game_step(Game *game)
{
    Snake *snake = game->snake;

    Position nextHead = snake_next_head(snake);

    // Check whether the snake will eat food
    bool growing =
        game->food.active &&
        nextHead.x == game->food.position.x &&
        nextHead.y == game->food.position.y;

    // Check wall collision
    if (snake_hits_wall(nextHead, COLUMNS, ROWS))
    {
        game->status = GAME_OVER;
        return;
    }

    // Check self-collision
    if (snake_hits_body(snake, nextHead, growing))
    {
        game->status = GAME_OVER;
        return;
    }

    // Move or grow the snake
    if (!snake_move(snake, nextHead, growing))
    {
        game->status = GAME_ERROR;
        return;
    }

    // Update the game after eating food
    if (growing)
    {
        game->score++;

        // The higher the score, the faster the snake moves
        game->moveInterval =
            START_MOVE_INTERVAL - game->score * SPEED_STEP;

        if (game->moveInterval < MIN_MOVE_INTERVAL)
        {
            game->moveInterval = MIN_MOVE_INTERVAL;
        }

        // New record: remember it and save it to the file
        if (game->score > game->highScore)
        {
            game->highScore = game->score;

            // If saving fails the game simply continues
            highscore_save(highscore_path(), game->highScore);
        }

        // The board is full
        if (snake->length == (size_t)COLUMNS * ROWS)
        {
            game->food.active = false;
            game->status = WON;
            return;
        }

        // Place the next food item
        if (!place_food(game))
        {
            game->status = WON;
        }
    }
}

// Update the game using elapsed time
void game_update(Game *game, float deltaTime)
{
    if (game->status != PLAYING)
        return;

    game->timer += deltaTime;

    while (game->timer >= game->moveInterval &&
           game->status == PLAYING)
    {
        game->timer -= game->moveInterval;

        game_step(game);
    }
}

// Draw the board
static void draw_grid(void)
{
    for (int y = 0; y < ROWS; y++)
    {
        for (int x = 0; x < COLUMNS; x++)
        {
            Color color;

            if ((x + y) % 2 == 0)
            {
                color = (Color){30, 40, 35, 255};
            }
            else
            {
                color = (Color){35, 45, 40, 255};
            }

            DrawRectangle(
                x * CELL_SIZE,
                y * CELL_SIZE + HUD_HEIGHT,
                CELL_SIZE,
                CELL_SIZE,
                color
            );
        }
    }
}

// Draw the snake
static void draw_snake(const Snake *snake)
{
    for (size_t i = 0; i < snake->length; i++)
    {
        Position p = snake->body[i].position;

        Color color;

        if (i == 0)
        {
            color = LIME;
        }
        else
        {
            color = GREEN;
        }

        DrawRectangle(
            p.x * CELL_SIZE + 1,
            p.y * CELL_SIZE + HUD_HEIGHT + 1,
            CELL_SIZE - 2,
            CELL_SIZE - 2,
            color
        );
    }
}

// Draw the current food item
static void draw_food(const Food *food)
{
    if (!food->active)
        return;

    DrawCircle(
        food->position.x * CELL_SIZE + CELL_SIZE / 2,
        food->position.y * CELL_SIZE + HUD_HEIGHT
            + CELL_SIZE / 2,
        CELL_SIZE / 2.0f - 2,
        RED
    );
}

// Draw score and debug information
static void draw_hud(const Game *game)
{
    DrawRectangle(
        0, 0,
        SCREEN_WIDTH, HUD_HEIGHT,
        (Color){15, 20, 17, 255}
    );

    DrawText(
        TextFormat("Score: %d", game->score),
        10, 8, 22, WHITE
    );

    DrawText(
        TextFormat("Best: %d", game->highScore),
        440, 8, 22, WHITE
    );

    DrawText(
        TextFormat(
            "Length: %zu | Capacity: %zu",
            game->snake->length,
            game->snake->capacity
        ),
        10, 37, 16, LIGHTGRAY
    );

    // Remind the player how to pause, on the right side
    const char *pauseHint = "P - pause";

    DrawText(
        pauseHint,
        SCREEN_WIDTH - MeasureText(pauseHint, 16) - 10,
        37, 16, LIGHTGRAY
    );
}

// Draw the pause screen on top of the frozen game
static void draw_pause_screen(const Game *game)
{
    if (game->status != PAUSED)
        return;

    // Lighter overlay than the menu, so the board stays visible
    DrawRectangle(
        0, 0,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        Fade(BLACK, 0.6f)
    );

    const char *title = "PAUSED";

    DrawText(
        title,
        (SCREEN_WIDTH - MeasureText(title, 40)) / 2,
        SCREEN_HEIGHT / 2 - 40,
        40,
        YELLOW
    );

    const char *hintText = "P - resume    ESC - main menu";

    DrawText(
        hintText,
        (SCREEN_WIDTH - MeasureText(hintText, 18)) / 2,
        SCREEN_HEIGHT / 2 + 20,
        18,
        LIGHTGRAY
    );
}

// Draw end-of-game messages
static void draw_end_screen(const Game *game)
{
    if (game->status != GAME_OVER &&
        game->status != WON &&
        game->status != GAME_ERROR)
    {
        return;
    }

    DrawRectangle(
        0, 0,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        Fade(BLACK, 0.8f)
    );

    const char *message = "GAME OVER";

    Color messageColor = RED;

    if (game->status == WON)
    {
        message = "YOU WIN!";
        messageColor = LIME;
    }
    else if (game->status == GAME_ERROR)
    {
        message = "MEMORY ERROR";
    }

    DrawText(
        message,
        (SCREEN_WIDTH - MeasureText(message, 40)) / 2,
        SCREEN_HEIGHT / 2 - 60,
        40,
        messageColor
    );

    const char *scoreText =
        TextFormat("Final score: %d", game->score);

    DrawText(
        scoreText,
        (SCREEN_WIDTH - MeasureText(scoreText, 24)) / 2,
        SCREEN_HEIGHT / 2,
        24,
        WHITE
    );

    const char *exitText = "ENTER - play again    ESC - main menu";

    DrawText(
        exitText,
        (SCREEN_WIDTH - MeasureText(exitText, 18)) / 2,
        SCREEN_HEIGHT / 2 + 50,
        18,
        LIGHTGRAY
    );
}

// Draw the main menu with the title, best score and the options
static void draw_menu(const Game *game)
{
    if (game->status != MENU)
        return;

    // Darken the board behind the menu
    DrawRectangle(
        0, 0,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        Fade(BLACK, 0.8f)
    );

    const char *title = "SNAKE";

    DrawText(
        title,
        (SCREEN_WIDTH - MeasureText(title, 60)) / 2,
        SCREEN_HEIGHT / 2 - 170,
        60,
        LIME
    );

    const char *bestText =
        TextFormat("Best: %d", game->highScore);

    DrawText(
        bestText,
        (SCREEN_WIDTH - MeasureText(bestText, 22)) / 2,
        SCREEN_HEIGHT / 2 - 90,
        22,
        LIGHTGRAY
    );

    // The highlighted option is yellow and has arrows around it
    const char *startText = "Start";
    Color startColor = GRAY;

    const char *quitText = "Quit";
    Color quitColor = GRAY;

    if (game->menuChoice == MENU_START)
    {
        startText = "> Start <";
        startColor = YELLOW;
    }
    else
    {
        quitText = "> Quit <";
        quitColor = YELLOW;
    }

    DrawText(
        startText,
        (SCREEN_WIDTH - MeasureText(startText, 32)) / 2,
        SCREEN_HEIGHT / 2 - 20,
        32,
        startColor
    );

    DrawText(
        quitText,
        (SCREEN_WIDTH - MeasureText(quitText, 32)) / 2,
        SCREEN_HEIGHT / 2 + 30,
        32,
        quitColor
    );

    const char *hintText = "UP / DOWN to choose, ENTER to confirm";

    DrawText(
        hintText,
        (SCREEN_WIDTH - MeasureText(hintText, 18)) / 2,
        SCREEN_HEIGHT / 2 + 120,
        18,
        LIGHTGRAY
    );
}

// Main rendering function
void game_draw(const Game *game)
{
    ClearBackground(BLACK);

    draw_grid();

    draw_food(&game->food);

    draw_snake(game->snake);

    draw_hud(game);

    draw_end_screen(game);

    draw_pause_screen(game);

    draw_menu(game);
}

/*
 * How the food placement works (place_food, cell_on_snake)
 *
 * 1. Count the free cells: every cell of the board that the snake
 *    does not cover. cell_on_snake checks one cell against every
 *    segment of the snake.
 * 2. If there are no free cells, the snake fills the board, so the
 *    food is turned off and the function returns false.
 * 3. Otherwise pick a random number "target" between 0 and
 *    freeCount - 1 with raylib's GetRandomValue. raylib seeds its
 *    random generator with the current time in InitWindow, so every
 *    game gets different food positions.
 * 4. Walk the board again in the same order, counting only free
 *    cells, and put the food on the free cell number "target".
 *
 * This way the food can never appear on the snake, every free cell
 * has the same chance, and the function always finishes after two
 * passes over the board (no "try again" loop).
 *
 * How the speed-up works (game_step, constants in game.h)
 *
 * moveInterval is how many seconds pass between two steps of the
 * snake, so a smaller value means a faster snake. Every time the
 * snake eats, the interval is calculated again from the score:
 *
 *     moveInterval = START_MOVE_INTERVAL - score * SPEED_STEP
 *
 * and it is never allowed to go below MIN_MOVE_INTERVAL.
 * With 0.15, 0.005 and 0.06 the snake starts at about 6.7 steps per
 * second and reaches its top speed of about 16.7 steps per second
 * at 18 points. Because the speed comes from the score, setting the
 * score back to 0 also brings back the starting speed.
 *
 * How a new game starts (game_reset)
 *
 * game_reset puts the game back to its starting state without
 * closing the window: a new 3-segment snake in the middle of the
 * board, score 0, timer 0, starting speed, new random food and
 * status PLAYING. highScore is not touched, so the best score
 * survives a restart.
 *
 * The new snake is created before the old one is freed. If
 * snake_create fails (no memory), the old snake is still valid,
 * so drawing does not crash, and the status becomes GAME_ERROR,
 * which shows the "MEMORY ERROR" screen. If it works, the old
 * snake is freed with snake_destroy, so restarting many times
 * never leaks memory.
 *
 * How restarting works (game_input)
 *
 * When the status is GAME_OVER, WON or GAME_ERROR, game_input only
 * listens for the Enter key. IsKeyPressed is true only in the one
 * frame where the key goes down, so holding Enter restarts once,
 * not 60 times per second. Pressing it calls game_reset, which sets
 * the status back to PLAYING, so draw_end_screen stops drawing the
 * end screen and game_update starts moving the snake again.
 * ESC on an end screen goes back to the main menu instead.
 *
 * How the main menu works (game_input, draw_menu, main.c)
 *
 * The game opens with status MENU. menuChoice remembers which
 * option is highlighted: Up/W picks Start, Down/S picks Quit (with
 * only two options, no counting or wrapping is needed). Enter on
 * Start calls game_reset, so every game from the menu is fresh.
 * Enter on Quit sets game->quit, and the loop in main.c checks it:
 * the loop ends, game_destroy frees the memory and the window
 * closes normally.
 *
 * main.c calls SetExitKey(KEY_NULL) because raylib closes the
 * window on ESC by default. Now ESC is a normal key the game can
 * use, and the window's X button still closes the game at any time.
 * draw_menu is drawn last in game_draw, on a dark overlay above the
 * board, and only when the status is MENU.
 *
 * How pausing works (game_input, draw_pause_screen)
 *
 * While PLAYING, P or ESC changes the status to PAUSED and returns
 * at once, so no arrow key is read in that frame. game_update only
 * moves the snake while the status is PLAYING, so the snake freezes
 * by itself, and the leftover time in game->timer waits until the
 * game continues. While PAUSED, only two keys work: P sets the
 * status back to PLAYING, and ESC goes to the main menu. Arrow keys
 * are ignored, so a turn cannot be made during the pause.
 * draw_pause_screen draws a lighter overlay than the menu so the
 * frozen board can still be seen under the "PAUSED" text.
 *
 * How the high score is kept between runs (highscore_path,
 * game_create, game_step; file code in highscore.c)
 *
 * highscore_path joins the folder of Snake.exe (raylib's
 * GetApplicationDirectory, which ends with a slash) and the file
 * name "highscore.txt", so the file is found no matter which folder
 * the game is started from. TextFormat keeps the text in raylib's
 * own buffer, which is fine because the path is used right away.
 * game_create reads the file once at start. game_step saves the
 * file at the moment a new record is set, so the record is kept
 * even if the window is closed in the middle of a game.
 */
