#include "game.h"
#include "raylib.h"
#include <stdlib.h>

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

    // Temporary initial food position
    game->food.position = (Position){20, 15};
    game->food.active = true;

    game->status = PLAYING;

    game->score = 0;
    game->highScore = 0;

    game->timer = 0.0f;
    game->moveInterval = 0.15f;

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

// Process keyboard input
void game_input(Game *game)
{
    if (game->status != PLAYING)
        return;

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

// Temporary food placement.
// Student 2 will implement random food generation.
static bool place_food_temporary(Game *game)
{
    for (int y = 0; y < ROWS; y++)
    {
        for (int x = 0; x < COLUMNS; x++)
        {
            bool occupied = false;

            for (size_t i = 0;
                 i < game->snake->length;
                 i++)
            {
                Position p =
                    game->snake->body[i].position;

                if (p.x == x && p.y == y)
                {
                    occupied = true;
                    break;
                }
            }

            if (!occupied)
            {
                game->food.position =
                    (Position){x, y};

                game->food.active = true;

                return true;
            }
        }
    }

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

        // Temporary session-only high score
        if (game->score > game->highScore)
        {
            game->highScore = game->score;
        }

        // The board is full
        if (snake->length == (size_t)COLUMNS * ROWS)
        {
            game->food.active = false;
            game->status = WON;
            return;
        }

        // Place the next food item
        if (!place_food_temporary(game))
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

    const char *exitText = "Press ESC to exit";

    DrawText(
        exitText,
        (SCREEN_WIDTH - MeasureText(exitText, 18)) / 2,
        SCREEN_HEIGHT / 2 + 50,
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
}
