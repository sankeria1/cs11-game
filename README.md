# cs11-game

## Game description:

-Modified tetris

-still behaves the same way as normal Tetris(e.g. Has controllable falling blocks that can be manipulated using a arrow keys, left and right arrow keys for movements, up key for rotation, and down key for drop), when the blocks aligned in a way that fills a single row, that row of boxes breaks.

- the twist involves a character present inside the Tetris platform, it's goal is to survive the falling blocks, that is to avoid getting crushed by the falling blocks; it's movement mechanics are just the "ASWD" keys(The way it can move is every time a movement key is pressed it will move to exactly 1 cell).

Terms:
cell - a single box of the grid like platfrom from tetris
block - a group of boxes that forms T, L, a square 2 by 2 box, and etc.

Gameplay music is loaded from `music/Morunas - Autumn Days (Official Video).mp3`. It starts after leaving the home screen and stops when returning home.

## Instructions for Use:

### For Players

1. Go to https://github.com/sankeria1/cs11-game
2. Click Code then Download ZIP and extract it to any folder.
3. Double-click Tetwist.exe to play.

No installation is needed. Keep `Tetwist.exe` and the `assets` folder together.

*Windows may show a "Windows protected your PC" warning. Click More info then Run anyway.

If you're running it from a terminal, navigate to the game folder and enter:

```
./Tetwist.exe
```

### For Developers:

**Requirements:**
- A C compiler (GCC via MinGW-w64 or w64devkit)
- raylib installed
- Any text editor (Notepad++, Vim, Code::Blocks, etc.)

**For getting the source, enter this in the terminal:**


```
git clone https://github.com/sankeria1/cs11-game.git
cd cs11-game
```

After, run the application (no compiling needed):

The repo already includes a built executable, so no need to compile.
Run this in the terminal:

```
Tetwist.exe
```

**Build from source:**

Only needed if you change the code. Run in the project folder:
```
gcc main.c -o Tetwist.exe -O2 -Wall -lraylib -lopengl32 -lgdi32 -lwinmm
Tetwist.exe
```

If the compiler can't find `raylib.h`, add the raylib paths:
```
gcc main.c -o Tetwist.exe -O2 -Wall -I C:/raylib/raylib/src -L C:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
Tetwist.exe
```

Change the `-I` and `-L` paths to wherever raylib is installed on your machine, or run the command from the raylib/w64devkit terminal, which has the paths preconfigured.

**Notes**
- Run the game from the project folder so it can find the `assets` folder.
- The `.exe` only runs on Windows.
