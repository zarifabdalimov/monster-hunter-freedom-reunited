# Our own pictures

`mod/build.sh iso` makes a texture pack for PPSSPP of them, `build/textures/ULES01213`, and puts it into the profiles of `mod/play.sh` and of the tests.
A texture without a picture stays as it is in the game. The ISO does not change.

| Folder | In git | What belongs there |
|---|---|---|
| `mod/assets/textures` | yes | pictures that we drew from nothing, or whose license allows it |
| `mod/assets/local/textures` | no (`.gitignore`) | all others: pictures of the game, also when enlarged, redrawn or changed by an AI |

The local folder is a repository of its own, private: `git clone https://github.com/zarifabdalimov/mhfu-mod-assets.git mod/assets/local`. It holds only what no command can make again;
what our tools take out of the ISOs belongs in neither. Commit new pictures there, not here. Without it the build works, with the pictures of the game.

Both hold `<name>.png`, with the names of `textures/list.txt`. If both have one, the local one is taken.

- A picture has the shape of the part in the list, larger by any factor: 480x272 may be 1920x1088. The build stops at another shape.
- For a texture that is not in the list, set `SaveNewTextures = True` in a profile, go to its screen, and take the name of the file in `PSP/TEXTURES/ULES01213/new` for a new line.
- To use the pack in another PPSSPP: copy `build/textures/ULES01213` to its `PSP/TEXTURES`, switch on "Replace textures", start the game again.
- `mod/tools/textures.py` makes the local ones from the game's own pictures.
