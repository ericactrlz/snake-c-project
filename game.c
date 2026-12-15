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

    // Going through a wall: come back in on the opposite side
    if (nextHead.x < 0)
    {
        nextHead.x = COLUMNS - 1;
    }
    else if (nextHead.x >= COLUMNS)
    {
        nextHead.x = 0;
    }

    if (nextHead.y < 0)
    {
        nextHead.y = ROWS - 1;
    }
    else if (nextHead.y >= ROWS)
    {
        nextHead.y = 0;
    }

    // Check whether the snake will eat food
    bool growing =
        game->food.active &&
        nextHead.x == game->food.position.x &&
        nextHead.y == game->food.position.y;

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

// Draw the board: one solid white area under the top bar
static void draw_grid(void)
{
    DrawRectangle(
        0,
        HUD_HEIGHT,
        COLUMNS * CELL_SIZE,
        ROWS * CELL_SIZE,
        WHITE
    );
}

// The character drawings come from a sketch made for 40-pixel cells.
// px scales a size from that sketch to the real CELL_SIZE.
static float px(float size)
{
    return size * CELL_SIZE / 40.0f;
}

// Pixel position of the top-left corner of a cell on the screen
static Vector2 cell_corner(Position p)
{
    Vector2 corner;

    corner.x = (float)(p.x * CELL_SIZE);
    corner.y = (float)(p.y * CELL_SIZE + HUD_HEIGHT);

    return corner;
}

// Draw the head of the purple monster: messy hair, angry eyes,
// a tooth and a frown

static void draw_snake_head(const Snake *snake)
{
    Color purple = (Color){165, 55, 165, 255};
    Color darkPurple = (Color){65, 15, 75, 255};
    Color shadow = (Color){105, 30, 110, 255};
    Color grey = (Color){115, 115, 115, 255};

    Vector2 corner = cell_corner(snake->body[0].position);

    float x = corner.x;
    float y = corner.y;

    // Main purple body
    DrawRectangleRounded(
        (Rectangle){x, y, CELL_SIZE - px(2), CELL_SIZE - px(2)},
        0.3f, 8, purple
    );

    // Dark fur spikes on the sides
    DrawTriangle(
        (Vector2){x + px(3), y + px(12)},
        (Vector2){x - px(4), y + px(8)},
        (Vector2){x + px(3), y + px(19)},
        darkPurple
    );

    DrawTriangle(
        (Vector2){x + px(34), y + px(12)},
        (Vector2){x + px(41), y + px(7)},
        (Vector2){x + px(34), y + px(22)},
        darkPurple
    );

    // Wild, tangled and spiky hair
    float roots[] = {4, 9, 14, 20, 26, 32, 36};
    float tips[]  = {0, 13, 7, 24, 20, 39, 32};
    float heights[] = {13, 16, 19, 14, 20, 15, 12};

    for (int i = 0; i < 7; i++)
    {
        Vector2 root = {
            x + px(roots[i]),
            y + px(3)
        };

        Vector2 bend = {
            x + px(tips[i]),
            y - px(heights[i] / 2)
        };

        Vector2 tip = {
            x + px(tips[i] + (i % 2 == 0 ? -3 : 3)),
            y - px(heights[i])
        };

        DrawLineEx(root, bend, px(2.5f), darkPurple);
        DrawLineEx(bend, tip, px(2.5f), darkPurple);
    }

    // Extra messy hair sticking out
    DrawLineEx(
        (Vector2){x + px(9), y + px(2)},
        (Vector2){x + px(5), y - px(8)},
        px(2), darkPurple
    );

    DrawLineEx(
        (Vector2){x + px(29), y + px(2)},
        (Vector2){x + px(36), y - px(9)},
        px(2.5f), darkPurple
    );

    // Crazy, uneven eyes
    float leftX = x + px(12);
    float rightX = x + px(28);
    float leftY = y + px(16);
    float rightY = y + px(17);

    // Dark eye shadows
    DrawCircleV((Vector2){leftX, leftY}, px(9), darkPurple);
    DrawCircleV((Vector2){rightX, rightY}, px(8), darkPurple);

    // Grey eye outlines
    DrawCircleV((Vector2){leftX, leftY}, px(7.5f), grey);
    DrawCircleV((Vector2){rightX, rightY}, px(6.5f), grey);

    // Bulging white eyes
    DrawCircleV((Vector2){leftX, leftY}, px(6.5f), WHITE);
    DrawCircleV((Vector2){rightX, rightY}, px(5.5f), WHITE);

    // Pupils looking in different directions
    DrawCircleV(
        (Vector2){leftX - px(2), leftY - px(1)},
        px(3.5f), BLACK
    );

    DrawCircleV(
        (Vector2){rightX + px(2), rightY + px(2)},
        px(3), BLACK
    );

    // Thick, crooked and aggressive eyebrows
    DrawLineEx(
        (Vector2){x + px(4), y + px(6)},
        (Vector2){x + px(17), y + px(11)},
        px(4), darkPurple
    );

    DrawLineEx(
        (Vector2){x + px(21), y + px(10)},
        (Vector2){x + px(36), y + px(5)},
        px(4), darkPurple
    );

    // Wrinkles between the eyebrows
    DrawLineEx(
        (Vector2){x + px(18), y + px(9)},
        (Vector2){x + px(20), y + px(13)},
        px(1.5f), darkPurple
    );

    // Dark monstrous mouth
    DrawEllipse(
        (int)(x + px(20)),
        (int)(y + px(33)),
        px(11),
        px(6),
        darkPurple
    );

    // Jagged upper teeth
    DrawTriangle(
        (Vector2){x + px(10), y + px(29)},
        (Vector2){x + px(15), y + px(29)},
        (Vector2){x + px(13), y + px(35)},
        WHITE
    );

    DrawTriangle(
        (Vector2){x + px(17), y + px(28)},
        (Vector2){x + px(22), y + px(29)},
        (Vector2){x + px(19), y + px(35)},
        WHITE
    );

    DrawTriangle(
        (Vector2){x + px(25), y + px(29)},
        (Vector2){x + px(30), y + px(28)},
        (Vector2){x + px(28), y + px(35)},
        WHITE
    );

    // One crooked lower fang
    DrawTriangle(
        (Vector2){x + px(20), y + px(38)},
        (Vector2){x + px(25), y + px(37)},
        (Vector2){x + px(23), y + px(33)},
        WHITE
    );
}


// Draw the snake: rounded purple body parts and the monster head
static void draw_snake(const Snake *snake)
{
    Color purple = (Color){165, 65, 165, 255};

    // From the tail to the neck; the head is drawn last, on top
    for (size_t n = snake->length - 1; n > 0; n--)
    {
        Vector2 corner = cell_corner(snake->body[n].position);

        Rectangle part = {
            corner.x + px(2.0f),
            corner.y + px(2.0f),
            CELL_SIZE - px(6.0f),
            CELL_SIZE - px(6.0f)
        };

        DrawRectangleRounded(part, 0.3f, 8, purple);
    }

    draw_snake_head(snake);
}

// Draw the food as a worried yellow blob

// Draw the food as a one-eyed Minion-like character
static void draw_food(const Food *food)
{
    if (!food->active)
        return;

    Color yellow = (Color){255, 235, 10, 255};
    Color blue = (Color){35, 95, 190, 255};
    Color darkBlue = (Color){20, 55, 120, 255};
    Color grey = (Color){130, 130, 130, 255};
    Color lightGrey = (Color){205, 205, 205, 255};

    Vector2 corner = cell_corner(food->position);

    float x = corner.x;
    float y = corner.y;
    float size = CELL_SIZE - px(2.0f);

    // Yellow body
    DrawRectangleRounded(
        (Rectangle){x, y, size, size},
        0.3f, 8, yellow
    );

    // Three little hairs
    for (int i = 0; i < 3; i++)
    {
        float hairX = x + px(14.0f + i * 7.0f);

        DrawLineEx(
            (Vector2){hairX, y + px(2.0f)},
            (Vector2){hairX + px(2.0f), y - px(3.0f)},
            px(1.5f),
            BLACK
        );
    }

    // Blue overalls at the bottom
    DrawRectangle(
        (int)(x + px(4.0f)),
        (int)(y + px(32.0f)),
        (int)px(30.0f),
        (int)px(6.0f),
        blue
    );

    // Overall straps
    DrawLineEx(
        (Vector2){x + px(8.0f), y + px(27.0f)},
        (Vector2){x + px(11.0f), y + px(35.0f)},
        px(3.0f),
        blue
    );

    DrawLineEx(
        (Vector2){x + px(29.0f), y + px(27.0f)},
        (Vector2){x + px(26.0f), y + px(35.0f)},
        px(3.0f),
        blue
    );

    // Overall buttons
    DrawCircleV(
        (Vector2){x + px(11.0f), y + px(33.0f)},
        px(1.5f),
        YELLOW
    );

    DrawCircleV(
        (Vector2){x + px(27.0f), y + px(33.0f)},
        px(1.5f),
        YELLOW
    );

    // Goggle strap
    DrawRectangle(
        (int)x,
        (int)(y + px(16.0f)),
        (int)size,
        (int)px(3.0f),
        grey
    );

    // Large silver goggle
    DrawCircleV(
        (Vector2){x + px(20.0f), y + px(17.0f)},
        px(11.0f),
        darkBlue
    );

    DrawCircleV(
        (Vector2){x + px(20.0f), y + px(17.0f)},
        px(10.0f),
        grey
    );

    DrawCircleV(
        (Vector2){x + px(20.0f), y + px(17.0f)},
        px(8.0f),
        lightGrey
    );

    // White eye
    DrawCircleV(
        (Vector2){x + px(20.0f), y + px(17.0f)},
        px(6.5f),
        WHITE
    );

    // Black pupil
    DrawCircleV(
        (Vector2){x + px(20.0f), y + px(19.0f)},
        px(3.0f),
        BLACK
    );

    // Small worried mouth
    DrawRing(
        (Vector2){x + px(21.0f), y + px(35.0f)},
        px(3.0f),
        px(4.0f),
        200.0f,
        340.0f,
        8,
        BLACK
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

    // Right-aligned, so it stays at the right edge for any window width
    const char *bestText = TextFormat("Best: %d", game->highScore);

    DrawText(
        bestText,
        SCREEN_WIDTH - MeasureText(bestText, 22) - 10,
        8, 22, WHITE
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
 *
 * How the characters are drawn (draw_snake, draw_snake_head,
 * draw_food)
 *
 * The characters come from a sketch made for 40-pixel cells. Every
 * size in it goes through px, which multiplies it by
 * CELL_SIZE / 40, so the drawings always fit the cells: changing
 * CELL_SIZE in game.h makes the whole game bigger or smaller.
 * cell_corner turns a grid position into the pixel at the top-left
 * corner of that cell, and every part of a character is placed
 * from there ("x + px(...)", "y + px(...)").
 *
 * The snake's body parts are purple rounded squares
 * (DrawRectangleRounded), a little smaller than a cell so there is
 * a gap between them. They are drawn from the tail to the neck, and
 * the head last, so it is always on top. The head is a bigger
 * rounded square with messy hair (thick lines, DrawLineEx) sticking
 * up above it, two white eyes, angry eyebrows (high at the outside,
 * low in the middle), a white tooth and a frown. The characters
 * stay upright like in the sketch; only the pupils move a little
 * towards the snake's direction, so it looks where it is going.
 *
 * raylib fills a triangle only when its corners are given
 * counter-clockwise, so the tooth's corners are listed in that
 * order. The frown is part of a ring (DrawRing): angles are measured
 * clockwise from the right, so 210 to 330 degrees is the top part
 * of the ring, which looks like an upside-down smile.
 *
 * The food is a yellow rounded square with two eyes, worried
 * eyebrows (low at the outside, high in the middle, the opposite of
 * angry) and a small frown, because it is about to be eaten.
 *
 * The monster's hair is five strands. Each strand is two thick lines
 * that meet at a bend, which makes it look squiggly. The arrays
 * rootX, bendX, bendY, tipX and tipY hold the three points of each
 * strand (negative y means above the head), and one loop draws all
 * five. The yellow block's three hair strokes are small top parts
 * of rings, 7 sketch pixels apart.
 *
 * The board (draw_grid) is one white rectangle of COLUMNS x ROWS
 * cells under the top bar. With 20 x 15 cells of 40 pixels it is
 * 800 x 600, so the window is 800 x 660 with the 60-pixel top bar.
 *
 * How the snake goes through the walls (game_step)
 *
 * The columns are numbered 0 to COLUMNS - 1 and the rows 0 to
 * ROWS - 1. If the next head position is outside the board, it is
 * moved to the opposite edge: -1 becomes the last column or row,
 * and COLUMNS (or ROWS) becomes 0. This happens before the food
 * check, so food on the far edge is eaten when the snake comes
 * through the wall, and before the self-collision check, so running
 * into your own body on the other side still ends the game. The
 * snake_hits_wall function in snake.c is not used any more; it is
 * kept in case the walls should stop the snake again.
 */
