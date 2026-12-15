#include "snake.h"
#include <stdlib.h>
#include <stdint.h>

// Create a snake with three initial segments
Snake *snake_create(int startX, int startY)
{
    Snake *snake = malloc(sizeof(Snake));

    if (snake == NULL)
        return NULL;

    snake->length = 3;
    snake->capacity = 4;

    snake->body = malloc(
        snake->capacity * sizeof(Segment)
    );

    if (snake->body == NULL)
    {
        free(snake);
        return NULL;
    }

    for (size_t i = 0; i < snake->length; i++)
    {
        snake->body[i].position.x = startX - (int)i;
        snake->body[i].position.y = startY;
    }

    snake->direction = RIGHT;
    snake->nextDirection = RIGHT;
    snake->turnLocked = false;

    return snake;
}

// Release all snake memory
void snake_destroy(Snake *snake)
{
    if (snake == NULL)
        return;

    free(snake->body);
    free(snake);
}

// Increase the array capacity when necessary
static bool snake_reserve(Snake *snake)
{
    if (snake->length < snake->capacity)
        return true;

    if (snake->capacity > SIZE_MAX / 2)
        return false;

    size_t newCapacity = snake->capacity * 2;

    if (newCapacity > SIZE_MAX / sizeof(Segment))
        return false;

    Segment *temp = realloc(
        snake->body,
        newCapacity * sizeof(Segment)
    );

    if (temp == NULL)
        return false;

    snake->body = temp;
    snake->capacity = newCapacity;

    return true;
}

// Change the movement direction safely
void snake_set_direction(
    Snake *snake,
    Direction direction
)
{
    if (snake->turnLocked)
        return;

    if (direction == snake->direction)
        return;

    if (snake->direction == UP &&
        direction == DOWN)
        return;

    if (snake->direction == DOWN &&
        direction == UP)
        return;

    if (snake->direction == LEFT &&
        direction == RIGHT)
        return;

    if (snake->direction == RIGHT &&
        direction == LEFT)
        return;

    snake->nextDirection = direction;
    snake->turnLocked = true;
}

// Calculate the next head position
Position snake_next_head(const Snake *snake)
{
    Position next = snake->body[0].position;

    switch (snake->nextDirection)
    {
        case UP:
            next.y--;
            break;

        case DOWN:
            next.y++;
            break;

        case LEFT:
            next.x--;
            break;

        case RIGHT:
            next.x++;
            break;
    }

    return next;
}

// Check collision with the board boundaries
bool snake_hits_wall(
    Position position,
    int columns,
    int rows
)
{
    return position.x < 0 ||
           position.x >= columns ||
           position.y < 0 ||
           position.y >= rows;
}

// Check collision with the snake body
bool snake_hits_body(
    const Snake *snake,
    Position position,
    bool growing
)
{
    size_t limit = snake->length;

    // The tail moves away when the snake is not growing
    if (!growing && limit > 0)
        limit--;

    for (size_t i = 0; i < limit; i++)
    {
        Position bodyPosition =
            snake->body[i].position;

        if (position.x == bodyPosition.x &&
            position.y == bodyPosition.y)
        {
            return true;
        }
    }

    return false;
}

// Move the snake and optionally grow
bool snake_move(
    Snake *snake,
    Position nextHead,
    bool growing
)
{
    if (snake->length == 0)
        return false;

    if (growing)
    {
        if (!snake_reserve(snake))
            return false;

        snake->length++;
    }

    // Move each segment to the previous segment's position
    for (size_t i = snake->length - 1; i > 0; i--)
    {
        snake->body[i] = snake->body[i - 1];
    }

    // Update the head
    snake->body[0].position = nextHead;

    // Confirm the movement direction
    snake->direction = snake->nextDirection;

    // Allow another turn during the next movement interval
    snake->turnLocked = false;

    return true;
}
