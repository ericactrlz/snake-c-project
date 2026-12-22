# snake-c-project
Grid-based Snake game developed in C using raylib

## what is this

it's snake, but the snake is an angry purple monster and the food is a
little yellow guy who is (understandably) not happy about it :)

you play on a white 20 x 15 board. eat the yellow guys to grow and get
points. the walls don't kill you, you just come out on the other side.
the only way to lose is to bite yourself. fill the whole board and you win.

- you start in the middle, 3 segments long, going right
- every yellow guy = 1 point and 1 more segment
- the more you eat, the faster you go (full speed at 18 points)
- your best score gets saved, so it's still there next time you open the game

## controls

| where | key | what it does |
|---|---|---|
| main menu | Up / W, Down / S | pick Start or Quit |
| main menu | Enter | go |
| playing | arrow keys or W A S D | turn |
| playing | P or ESC | pause |
| paused | P | keep playing |
| paused | ESC | back to the main menu |
| game over / win | Enter | play again |
| game over / win | ESC | back to the main menu |

the X button on the window closes the game whenever you want.

## how to build and run it (Windows)

we use CMake. you don't have to install raylib, CMake downloads raylib 5.5
from GitHub by itself the first time (needs internet, takes a few minutes,
just let it finish).

### VS Code (what we used)

1. install [MSYS2](https://www.msys2.org/), open the "MSYS2 UCRT64"
   terminal and install the compiler, CMake and Ninja:
   ```
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
   ```
   then add `C:\msys64\ucrt64\bin` to the Windows PATH
2. in VS Code install the **C/C++** and **CMake Tools** extensions
   (both by Microsoft) and restart VS Code
3. File -> Open Folder -> `snake-c-project`, and pick the
   **GCC ... ucrt64** kit when it asks
4. **F7** builds it, **Shift+F5** runs it

tip: if the build fails at "Linking ... Snake.exe", the game is probably
still open somewhere. close it and build again.

### CLion

open the `snake-c-project` folder, pick the `Snake` configuration and
press Run. CLion has its own CMake and compiler, so nothing else to install.

### command line

```
cmake -S . -B build -G Ninja
cmake --build build
build\Snake.exe
```

the `build/` folder (and CLion's `cmake-build-*/`) is in the gitignore, so
it never ends up on GitHub (it's like 350 MB because of raylib).

## the files

| file | what's inside |
|---|---|
| `main.c` | opens the window and runs the main loop (input, update, draw), and frees everything at the end |
| `snake.h`, `snake.c` | the snake itself: a dynamic array of segments, turning (no 180-degree turns), where the head goes next, body collision, moving and growing with `realloc`. no raylib in here |
| `game.h`, `game.c` | everything else: board size, food, game states, score, speed, keyboard, menu, pause, restart and all the drawing |
| `highscore.h`, `highscore.c` | reads and saves the best score in `highscore.txt`, plain C only |
| `CMakeLists.txt` | the build script, downloads raylib and builds `Snake.exe` |

every `.c` file ends with a comment that explains how its parts work.

## how it works

### game states

the whole game depends on one value, `game->status`. it starts in `MENU`
and changes like this:

| from | what happens | to |
|---|---|---|
| `MENU` | Enter on Start | `PLAYING` (new game) |
| `MENU` | Enter on Quit | the game closes |
| `PLAYING` | P or ESC | `PAUSED` |
| `PLAYING` | the snake bites itself | `GAME_OVER` |
| `PLAYING` | the snake fills the board | `WON` |
| `PLAYING` | out of memory | `GAME_ERROR` |
| `PAUSED` | P | `PLAYING` |
| `PAUSED` | ESC | `MENU` |
| `GAME_OVER`, `WON`, `GAME_ERROR` | Enter | `PLAYING` (new game) |
| `GAME_OVER`, `WON`, `GAME_ERROR` | ESC | `MENU` |

`game_input` listens to different keys in each state, `game_update` only
moves the snake when it's `PLAYING`, and the menu, pause and end screens
are only drawn in their own state. that's also why pause was easy: in
`PAUSED` the snake just doesn't get updated.

### main loop and timer

`main.c` runs at 60 frames per second and every frame calls `game_input`,
`game_update` and `game_draw`. `game_update` adds up the time in
`game->timer`, and every time it passes `game->moveInterval` the snake
moves one cell (`game_step`). so the snake has the same speed on a fast
laptop and a slow one.

### one step of the snake (`game_step`)

1. find where the head goes next (`snake_next_head`). if that's outside
   the board, it wraps to the other side (column -1 becomes the last
   column, column 20 becomes 0, same for rows)
2. check if there's food there, so we know if the snake grows
3. if the head would hit the body: game over
4. move: every segment takes the place of the one in front of it and the
   head goes to the new cell. when growing, the array gets one more
   segment (made bigger with `realloc` if it's full)
5. after eating: score + 1, new speed, maybe a new high score, new food

the wrap happens before steps 2 and 3, so food on the far edge gets eaten
through the wall, and biting yourself on the other side still counts.

### food

`place_food` counts the free cells (the ones without the snake), picks a
random number `k` with raylib's `GetRandomValue` and puts the food on the
k-th free cell. so the food can never spawn on the snake, and every free
cell has the same chance. no free cells left = you won.

### speed

```
moveInterval = 0.15 - score * 0.005     (but never under 0.06)
```

`moveInterval` is how many seconds pass between two steps. the numbers
are `START_MOVE_INTERVAL`, `SPEED_STEP` and `MIN_MOVE_INTERVAL` in
`game.h` if you want to make it harder or easier.

### high score

the best score lives in `highscore.txt`, next to `Snake.exe`. it's read
once when the game starts and saved the moment you beat it, so even if
you close the window mid-game the record stays. if the file is missing
or broken it just counts as 0.

### the characters

everything is drawn with raylib shapes (rectangles, circles, lines,
triangles, rings), no image files. the board is just one big white
rectangle.

- **the snake**: purple rounded squares with small gaps between them. the
  head is a bigger purple square with wild dark hair, fur spikes on the
  sides, two uneven bulging eyes, thick crooked eyebrows, a wrinkle
  between them and a big dark mouth with sharp teeth
- **the food**: a yellow rounded square with three little hairs, one big
  goggle eye with a strap, blue overalls and a small worried mouth

all the sizes come from a sketch made for 40-pixel cells. they go through
`px()`, which scales them to `CELL_SIZE`, so if you change `CELL_SIZE` in
`game.h` the characters still fit their cells.

## memory

every bit of dynamic memory and every file, and where it's given back:

| what | taken in | given back in |
|---|---|---|
| `Game` struct | `calloc` in `game_create` | `free` in `game_destroy` |
| `Snake` struct and its segment array | `malloc` (x2) in `snake_create` | `free` (x2) in `snake_destroy` |
| bigger segment array when growing | `realloc` in `snake_reserve` | same array, freed in `snake_destroy` |
| new snake when restarting | `snake_create` in `game_reset` | the old snake is freed right there |
| `highscore.txt` | `fopen` in `highscore_load` / `highscore_save` | `fclose`, always |

and every allocation is checked for `NULL`:

- `game_create` and `snake_create` free what they already got and return
  `NULL`, then `main` closes the window and exits
- if memory runs out while the snake grows, you get `GAME_ERROR` and a
  "MEMORY ERROR" screen instead of a crash
- `game_reset` makes the new snake first and only then frees the old
  one, so if that fails the old snake is still there and nothing crashes

### what we tested

while working on it we compiled with all warnings on
(`-Wall -Wextra -pedantic`) and wrote small test programs (they're not in
the repo). one of them counts every `malloc`, `calloc`, `realloc` and
`free`:

- 1000 restarts in a row: no memory leaked
- an allocation forced to fail during restart: `GAME_ERROR`, no crash, no leak
- `game_destroy` frees everything `game_create` allocated
- food: for all 297 possible random values it landed on 297 different
  free cells and never on the snake; full board = win
- walls: going out on each of the 4 sides brings you back on the opposite
  side, food on the far edge gets eaten through the wall, and biting
  your own body on the other side is game over
- speed: 0.150 s at the start, 0.005 s faster per point, 0.060 s from
  18 points on
- menu, pause, restart and quit: every key in every state does what the
  controls table says, nothing else
- high score file: missing, empty, text, negative and huge numbers are
  all read safely; a new record is saved right away and loaded again
  next time

## known stuff

- only one turn counts per step: if you press two arrows super fast
  (inside one step), the second one is ignored
- if the window freezes for a moment (like when you drag it), the snake
  catches up by doing the missed steps all at once
- the top bar still has a debug line with the snake's length and array
  capacity

## team

| who | what | issues |
|---|---|---|
| ericactrlz | project setup, snake data and dynamic memory, movement and controls, growing with `realloc`, collisions, the first drawing | #1 - #5 |
| ianamldv | random food, speed-up, menu, pause and restart, high score file, the characters and white board, going through walls, memory checks and this README | #6 - #10 |
