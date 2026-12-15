# snake-c-project
Grid-based Snake game developed in C using raylib

## The game

The snake moves on a 30 x 30 grid. Eat the red apples to grow and score
points. The snake can go through the walls: it comes back in on the
opposite side. The game ends when the snake hits its own body, and it
is won when the snake fills the whole board.

- The snake starts in the middle of the board, 3 segments long, moving right.
- Every apple gives 1 point and makes the snake one segment longer.
- The snake gets faster with every apple, up to a top speed at 18 points.
- The best score is saved in a file and kept after the game is closed.

## Controls

| Where | Key | Action |
|---|---|---|
| Main menu | Up / W, Down / S | Choose Start or Quit |
| Main menu | Enter | Confirm |
| Playing | Arrow keys or W A S D | Turn the snake |
| Playing | P or ESC | Pause |
| Paused | P | Resume |
| Paused | ESC | Back to the main menu |
| Game over / win | Enter | Play again |
| Game over / win | ESC | Back to the main menu |

The window's X button closes the game at any time.

## Building and running (Windows)

The project is built with CMake. raylib does not need to be installed:
CMake downloads raylib 5.5 from GitHub the first time the project is
configured (this needs internet and takes a few minutes).

### VS Code

1. Install [MSYS2](https://www.msys2.org/), then in the "MSYS2 UCRT64"
   terminal install the compiler, CMake and Ninja:
   ```
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
   ```
   and add `C:\msys64\ucrt64\bin` to the Windows PATH.
2. In VS Code install the **C/C++** and **CMake Tools** extensions
   (both by Microsoft) and restart VS Code.
3. File -> Open Folder -> `snake-c-project`, then choose the
   **GCC ... ucrt64** kit when asked.
4. Press **F7** to build and **Shift+F5** to run.

### CLion

Open the `snake-c-project` folder, choose the `Snake` configuration and
press Run. CLion comes with its own CMake and compiler.

### Command line

```
cmake -S . -B build -G Ninja
cmake --build build
build\Snake.exe
```

The `build/` folder (and CLion's `cmake-build-*/`) is ignored by git.

## Files

| File | What it contains |
|---|---|
| `main.c` | Opens the window and runs the main loop: input, update, draw. Frees everything at the end. |
| `snake.h`, `snake.c` | The snake: a dynamic array of segments, turning (no 180-degree turns), next head position, wall and body collision, moving and growing (with `realloc`). Does not use raylib. |
| `game.h`, `game.c` | Everything else: board size, food, game states, score, speed, keyboard input, menus, pause, restart and all drawing. |
| `highscore.h`, `highscore.c` | Reading and writing the best score in `highscore.txt`. Standard C only. |
| `CMakeLists.txt` | Build script; downloads raylib and builds `Snake.exe`. |

Each `.c` file ends with a comment block that explains how its parts work.

## How it works

### Game states

The whole game is controlled by one value, `game->status`. The game
opens in `MENU`, and the status changes like this:

| From | Event | To |
|---|---|---|
| `MENU` | Enter on Start | `PLAYING` (new game) |
| `MENU` | Enter on Quit | the game closes |
| `PLAYING` | P or ESC | `PAUSED` |
| `PLAYING` | the snake hits itself | `GAME_OVER` |
| `PLAYING` | the snake fills the board | `WON` |
| `PLAYING` | out of memory | `GAME_ERROR` |
| `PAUSED` | P | `PLAYING` |
| `PAUSED` | ESC | `MENU` |
| `GAME_OVER`, `WON`, `GAME_ERROR` | Enter | `PLAYING` (new game) |
| `GAME_OVER`, `WON`, `GAME_ERROR` | ESC | `MENU` |

`game_input` reads different keys in each state, `game_update` moves the
snake only while the status is `PLAYING`, and the menu, pause and end
screens are each drawn only in their own state.

### Main loop and timer

`main.c` runs at 60 frames per second. Every frame it calls
`game_input`, `game_update` and `game_draw`. `game_update` adds the time
of the frame to `game->timer`, and every time the timer passes
`game->moveInterval` the snake moves one cell (`game_step`). This keeps
the speed the same on fast and slow computers.

### One step of the snake (`game_step`)

1. Work out where the head will be next (`snake_next_head`). If that
   cell is outside the board, it wraps around to the opposite side.
2. Check if that cell has the apple, so the snake will grow.
3. If the head would hit the body: game over.
4. Move the snake: every segment takes the place of the one in front of
   it, the head goes to the new cell. When growing, the array gets one
   more segment (made bigger with `realloc` when needed).
5. After eating: score + 1, new speed, maybe a new high score, new apple.

### Food

`place_food` counts the free cells (not covered by the snake), picks a
random number `k` with raylib's `GetRandomValue`, and puts the apple on
the k-th free cell. The apple can never appear on the snake and every
free cell has the same chance. When there is no free cell, the game is won.

### Speed

```
moveInterval = 0.15 - score * 0.005     (never less than 0.06)
```

`moveInterval` is the time in seconds between two steps. The values are
the constants `START_MOVE_INTERVAL`, `SPEED_STEP` and `MIN_MOVE_INTERVAL`
in `game.h`.

### High score

The best score is kept in `highscore.txt`, in the same folder as
`Snake.exe`. It is read once when the game starts and written at the
moment a new record is set, so it is kept even if the window is closed
in the middle of a game. A missing or damaged file simply counts as 0.

## Memory

All dynamic memory and files, and where they are released:

| Resource | Taken in | Released in |
|---|---|---|
| `Game` struct | `calloc` in `game_create` | `free` in `game_destroy` |
| `Snake` struct and its segment array | `malloc` (x2) in `snake_create` | `free` (x2) in `snake_destroy` |
| Bigger segment array when growing | `realloc` in `snake_reserve` | the same array, freed in `snake_destroy` |
| New snake on restart | `snake_create` in `game_reset` | the old snake is freed right there |
| `highscore.txt` | `fopen` in `highscore_load` / `highscore_save` | `fclose`, on every path |

Every allocation is checked for `NULL`:

- `game_create` and `snake_create` free what they already allocated
  and return `NULL`; `main` then closes the window and exits.
- If memory runs out while the snake grows, the status becomes
  `GAME_ERROR` and a "MEMORY ERROR" screen is shown.
- `game_reset` creates the new snake before freeing the old one, so if
  that fails the old snake is still valid and the game does not crash.

### What was tested

During development the code was checked by the compiler with all
warnings on (`-Wall -Wextra -pedantic`), with no warnings, and tested
with small test programs (not part of the repository). One of them
counts every `malloc`, `calloc`, `realloc` and `free`:

- 1000 restarts in a row: no memory leaked.
- An allocation forced to fail during restart: `GAME_ERROR` shown, no
  crash, no leak.
- `game_destroy` frees every block that `game_create` allocated.
- Food: over all 897 possible random values the apple landed on 897
  different free cells and never on the snake; a full board means a win.
- Speed: 0.150 s at the start, 0.005 s faster per apple, 0.060 s from
  18 points on.
- Menu, pause, restart and quit: every key in every state does what the
  controls table says, and nothing else.
- High score file: missing, empty, text, negative and huge values are
  read safely as 0 (or a valid number); a new record is saved at once
  and loaded again after the game is started again.

## Known limitations

- Only one turn is accepted per step: if two arrow keys are pressed
  very quickly (within one step), the second one is ignored.
- If the window freezes for a moment (for example while it is dragged),
  the snake catches up by doing the missed steps at once.
- The second row of the top bar shows a debug line with the length and
  the array capacity of the snake.

## Team

| Member | Work | Issues |
|---|---|---|
| ericactrlz | Project setup, snake data and dynamic memory, movement and controls, growth with `realloc`, collisions, drawing | #1 - #5 |
| ianamldv | Random food, speed progression, menu, pause and restart, high score file, integration, memory checks and documentation | #6 - #10 |
