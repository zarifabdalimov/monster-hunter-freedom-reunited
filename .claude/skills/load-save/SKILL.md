---
name: load-save
description: Open the emulator with a ready save for a weapon, in our modded Freedom Unite or in Portable 3rd. Usage - /load-save [unite|3rd] [weapon]
argument-hint: "[unite|3rd] [weapon]"
---

# Load a save

Arguments: `$ARGUMENTS`, the game and the weapon. No game means `unite`. No weapon: ask which one.

1. Turn the weapon into a name of the script. People write it in many ways ("switch axe", "DB", "SnS", "greatsword"):

   | Name | Weapon | | Name | Weapon |
   |---|---|---|---|---|
   | `sword` | sword and shield | | `lance` | lance |
   | `dual` | dual blades | | `gunlance` | gunlance |
   | `great` | great sword | | `lightbow` | light bowgun |
   | `long` | long sword | | `heavybow` | heavy bowgun |
   | `hammer` | hammer | | `bow` | bow |
   | `horn` | hunting horn | | `axe` | Switch Axe |

2. Run `mod/play.sh <unite|3rd> <name>`. It opens the emulator in front. When the build is newer than the save it makes the save first,
   about 25 seconds.
3. Answer in a line or two: what is open, and the buttons for what the user wants to try, if that is known.

- "this game is open already": ask the user to close that window. Never end their process.
- One window of each game may be open at once, to compare them.
- More about the saves: the skill `try-weapon`.
