# raw minesweeper

Minesweeper written in C, playable in the terminal or in an SDL2 window. The arena allocator, hashmap, vector and string libraries were written from scratch.

![Minesweeper in C with SDL2](assets/demo.gif)

## Inspiration

The classic Windows XP Minesweeper.

## Goal

Understand how each piece works internally, from the headers to the game logic, reusing my own code at every layer.

## Built from scratch

| Header | What it does | Used in the game for |
|---|---|---|
| `utils/arena.h` | arena allocator | board and cell memory |
| `utils/hashmap.h` | hash map with chaining | finding a cell by `(x, y)` |
| `utils/string.h` | dynamic string | building the terminal output |
| `utils/vec.h` | dynamic array of `int` | not used yet |

## Built with

- C11
- C standard library
- SDL2 (graphical version only)

## Build and run

```sh
cd game

# terminal
gcc -Wall -Wextra -std=c11 main.c board.c -o rawmine
./rawmine

# graphical
gcc -Wall -Wextra -std=c11 main_gui.c board.c $(sdl2-config --cflags --libs) -o rawmine_gui
./rawmine_gui
```

## Controls

**Terminal**

- `r x y`: reveal a cell
- `f x y`: place or remove a flag

**Window**

- Left click: reveal
- Right click: flag
- `1`, `2`, `3`: beginner, intermediate, expert
- `F2`, `N` or the face button: new game
