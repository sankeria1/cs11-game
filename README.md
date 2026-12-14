# cs11-game
Game files 

1. Include main code here, add a c-text file containing the skeleton of the Tetris game.
2. Will add animation sprites by friday.
3. As for the naming convention use variable names in a way where the first letter of the Variable is capital and if 2 words or more use "_" which is underscore for readability. (e.g. int Rotate, char Get_key)


Game description:

-Modified tetris

-still behaves the same way as normal Tetris(e.g. Has controllable falling blocks that can be manipulated using a mouse, the initial left-click selects the block(can only be done one block at a time), and if done again it will rotate the block; on the other hand, right-click quickly drops the block to the ground), when the blocks aligned in a way that fills a single row, that row of boxes breaks.

- the twist involves a character present inside the Tetris platform, it's goal is to survive the falling blocks, that is to avoid getting crushed by the falling blocks; it's movement mechanics are just the "ASWD" keys(The way it can move is every time a movement key is pressed it will move to exactly 1 cell).

Terms:
cell - a single box of the grid like platfrom from tetris
block - a group of boxes that forms T, L, a square 2 by 2 box, and etc.

Gameplay music is loaded from `music/Morunas - Autumn Days (Official Video).mp3`. It starts after leaving the home screen and stops when returning home.
