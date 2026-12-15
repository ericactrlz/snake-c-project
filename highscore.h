#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <stdbool.h>

// Name of the file that keeps the best score
#define HIGHSCORE_FILE "highscore.txt"

// Read the best score from the file (0 if there is none yet)
int highscore_load(const char *path);

// Write the best score to the file (false if it could not be written)
bool highscore_save(const char *path, int score);

#endif

/*
 * How this module works
 *
 * The high score is kept in a small text file that holds a single
 * number, for example "27". This header only says which functions
 * exist; highscore.c contains the code. The module uses only the
 * standard C library (stdio.h), not raylib, so it does not know
 * where the file is: the caller passes the full path. game.c builds
 * that path from the folder of Snake.exe and HIGHSCORE_FILE.
 */
