#include "raylib.h"
#include "game.h"
#include <stdio.h>

int main(void)
{
    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "Snake Game"
    );

    SetTargetFPS(60);

    // ESC should not close the window; the game uses it as "back"
    SetExitKey(KEY_NULL);

    Game *game = game_create();

    if (game == NULL)
    {
        fprintf(
            stderr,
            "Failed to allocate game memory.\n"
        );

        CloseWindow();

        return 1;
    }

    // Main game loop
    while (!WindowShouldClose() && !game->quit)
    {
        // 1. Process keyboard input
        game_input(game);

        // 2. Update the game state
        game_update(game, GetFrameTime());

        // 3. Draw the game
        BeginDrawing();

        game_draw(game);

        EndDrawing();
    }

    // Release dynamically allocated memory
    game_destroy(game);

    CloseWindow();

    return 0;
}
