# Sakura Tree (2D L-System)

- Course: Computer Animation (2110512), Chulalongkorn University
- Author: Kantinun Sucharitkul

A fullscreen C++ and OpenGL program that grows a cherry blossom (sakura) tree on screen. The tree starts as one trunk and keeps splitting into branches over time, using an L-system. Pink blossoms appear on the newer branches.

## Screenshot

To show a screenshot here, run the program, wait for the tree to finish growing, press Win+Shift+S to capture the screen, save the image as `screenshot.png` in this folder, and add this line under this heading:

```
![Sakura tree](screenshot.png)
```

## Controls

| Input | Action |
|-------|--------|
| Esc | Quit |

The random seed is fixed (`srand(7)`), so the same tree grows every time.

## How It Works

### L-system

An L-system is a set of rewrite rules that turns simple symbols into a branching shape. This program uses two symbols:

- `A` is a bud. It waits until its age passes 10, then becomes an `F`.
- `F` is a branch segment. When a bud becomes `F`, it spawns two new `A` buds at its tip, one turned left and one turned right by about 30 degrees (plus a small random amount, so the tree looks natural).

So the rule is: `A -> F [left A] [right A]`.

Growth stops when the tree has 300 branches, or when a branch reaches depth 7.

### Smooth growth

Branches do not appear at full size. Each `F` segment grows a little every step. The growth speed follows a sigmoid (an S-shaped curve), so a branch grows slowly at first, then fast, then slows down:

```
growth speed = 3 / (1 + e^(-0.6 x (age - 10)))
```

Each branch has a maximum length, which shrinks by 10% per level of depth, so outer branches are shorter. The base length is set from the screen height, so the tree fills about 80% of the screen on any monitor.

### Drawing

- Branches are drawn as thick lines. The trunk (depth 0 to 2) is dark brown, and the outer branches are lighter brown.
- Branches at depth 4 and deeper get blossoms along their length. Each blossom is 5 pink petals around a darker center.
- Branch tips get a bigger cluster of blossoms once they are old enough.
- All shapes are built into one list of triangles each frame and drawn with a simple OpenGL 3.3 shader.

## Files

```
tree/
├── tree.cpp            # Whole program: L-system, growth, drawing, shaders
├── include/            # GLFW, GLAD, and KHR headers
├── src/glad.c          # GLAD OpenGL loader
└── lib-mingw-w64/      # GLFW library for MinGW-w64
```

GLFW opens the window and reads the keyboard. GLAD loads the OpenGL functions.

## Build and Run

Needs Windows and the MinGW-w64 `g++` compiler (for example from MSYS2 UCRT64 or WinLibs).

From the `tree` folder:

```
g++ tree.cpp src/glad.c -Iinclude -Llib-mingw-w64 -lglfw3 -lopengl32 -lgdi32 -o tree.exe
.\tree.exe
```

GLFW is linked statically with this command, so `glfw3.dll` is not needed next to `tree.exe`.
