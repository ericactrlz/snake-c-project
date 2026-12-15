#ifndef SNAKE_H
#define SNAKE_H

#include <stdbool.h>
#include <stddef.h>

// Position on the grid
typedef struct
{
    int x;
    int y;
} Position;

// One snake body segment
typedef struct
{
    Position position;
} Segment;

// Possible movement directions
typedef enum
{
    UP,
    DOWN,
    LEFT,
    RIGHT
} Direction;

// Snake entity
typedef struct
{
    Segment *body;

    size_t length;
    size_t capacity;

    Direction direction;
    Direction nextDirection;

    bool turnLocked;

} Snake;

// Memory management
Snake *snake_create(int startX, int startY);

void snake_destroy(Snake *snake);

// Direction control
void snake_set_direction(
    Snake *snake,
    Direction direction
);

// Calculate the next head position
Position snake_next_head(const Snake *snake);

// Collision detection
bool snake_hits_wall(
    Position position,
    int columns,
    int rows
);

bool snake_hits_body(
    const Snake *snake,
    Position position,
    bool growing
);

// Movement and growth
bool snake_move(
    Snake *snake,
    Position nextHead,
    bool growing
);

#endif
