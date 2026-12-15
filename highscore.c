#include "highscore.h"
#include <stdio.h>

// Read the best score from the file.
// Returns 0 when the file does not exist yet or holds no valid number.
int highscore_load(const char *path)
{
    FILE *file = fopen(path, "r");

    // No file yet, for example the very first time the game runs
    if (file == NULL)
        return 0;

    int score = 0;

    // Read at most 9 digits; fscanf returns how many values it read
    if (fscanf(file, "%9d", &score) != 1)
    {
        score = 0;
    }

    fclose(file);

    // A negative score cannot be real, so ignore it
    if (score < 0)
    {
        score = 0;
    }

    return score;
}

// Write the best score to the file, replacing what was there.
// Returns false when the file could not be written.
bool highscore_save(const char *path, int score)
{
    FILE *file = fopen(path, "w");

    if (file == NULL)
        return false;

    int written = fprintf(file, "%d\n", score);

    // fclose also writes the data to the disk, so check it too
    int closed = fclose(file);

    if (written < 0 || closed != 0)
        return false;

    return true;
}

/*
 * How the high score file works
 *
 * highscore_load
 *   fopen with "r" opens the file for reading. It returns NULL when
 *   the file does not exist, which is normal the first time the game
 *   runs, so the best score starts at 0. fscanf with "%9d" reads one
 *   whole number of at most 9 digits; the limit means a damaged file
 *   with a huge number cannot overflow an int. fscanf returns how
 *   many values it managed to read, so anything other than 1 means
 *   the file did not start with a number, and 0 is used instead.
 *   Negative numbers are also replaced by 0. The file is always
 *   closed with fclose before returning.
 *
 * highscore_save
 *   fopen with "w" creates the file, or empties it if it exists, and
 *   fprintf writes the number followed by a new line. fprintf returns
 *   a negative number on error, and fclose returns non-zero if the
 *   data could not be written to the disk, so both are checked. The
 *   function returns false in those cases instead of crashing.
 */
