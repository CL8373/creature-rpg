# Creature RPG (starter)

A Pokémon-style overworld starter in C++17 and Qt 6: a 60 FPS game loop, a tile map, a player who walks tile by tile with collisions and a following camera, and turn-based battles with wild creatures.

## Build and run

Requires Qt 6 (Widgets and Multimedia) and CMake 3.16+.

```bash
cmake -S . -B build
cmake --build build
./build/CreatureRPG
```

On this PC, use the preset in `CMakePresets.json`, which already has the Qt paths:

```bash
cmake --preset qt-mingw-debug
cmake --build --preset qt-mingw-debug
ctest --preset qt-mingw-debug
./build/qt-mingw-debug/CreatureRPG.exe
```

On Windows or macOS with the Qt online installer, open `CMakeLists.txt` in Qt Creator and press Run.
Alternatively, pass `-DCMAKE_PREFIX_PATH=<path-to-Qt>/6.x.x/<compiler>` to the first `cmake` command.

## Controls

Arrow keys or WASD. You face the direction you press even when the way is blocked.

In battle: arrow keys or WASD to choose, Enter/Space/Z to confirm, Esc/Backspace/X to go back.

In the overworld: Enter, Space or Z talks to the person you are facing. P (or Enter, when nobody is there) opens the party screen. There, Enter picks a creature and Enter again swaps it with another; H uses a potion on the selected creature; Esc goes back.

L opens the creature log, which tracks what you have seen and caught. B on a heal pad opens storage, to move creatures in and out of your party.

M turns all sound on or off anywhere, and N just the music.

## Playing

- Choose Cinderpup, Puddlet or Thornling as your partner when you start a new game.
- Each step in tall grass has a 10% chance of a wild battle. Grass further from the start has tougher creatures.
- **Fight** to earn XP, open your **Bag** to throw a capture orb (easier at low HP; extra catches go to storage once your party has 6) or use a potion (heals 20 HP), **Swap** to send out the next healthy creature, or **Run**.
- Creatures learn new moves as they level up, keeping the newest four. Many evolve: meadow creatures at level 12 or 14, woods creatures at 20 or 22, and Pebblit at 24.
- Fire beats grass, grass beats water, water beats fire. Rock beats fire, but loses to water and grass, and shrugs off normal moves.
- You start with 5 capture orbs and 3 potions. Find more in pouches on the map, by beating trainers, and sometimes from wild creatures you defeat.
- Trainers challenge you when you walk into their line of sight. You can't catch their creatures or run away, but they give 50% more XP. Each one can be beaten once.
- Beat Captain Sol at the end of the meadow path to reach the Whispering Woods, and Elder Vesna at the end of the woods to reach Cragtop Mountain. Beat Champion Aurel there to finish the game; talk to Aurel to see the ending again.
- Step on the pad with the red cross to heal. If your whole party faints, you return to the last pad you used, healed.
- The first healthy creature in your party is sent into battle first.
- The game saves by itself after battles, after healing, when you leave the party screen and when you close the window. The save is `%APPDATA%\CreatureRPG\save.json` on Windows; choose New Game on the title screen to start over. The replaced game is kept next to it as `save.json.previous`.

## Layout

| File | Role |
|---|---|
| `src/main.cpp` | Creates the app and the window |
| `src/Game.*` | Scene, game loop (`tick`), input, camera, tile-entered events |
| `src/TileMap.*` | Map data, walkability, drawing tiles |
| `src/Player.*` | Grid position, smooth step animation, drawing the player |
| `src/World.*` | The maps, their wild creatures, and the exits between them |
| `src/Npc.*` | Characters and trainers: where they stand, what they say, their creatures |
| `src/Sound.*` | Sound effects, generated in code (plain C++) |
| `src/Music.*` | Background music, written as notes and chords (plain C++) |
| `src/SoundPlayer.*` | Plays the sound effects and music |
| `src/Bag.h` | Items the player carries |
| `src/Pickup.*` | Items lying on the map |
| `src/Person.*` | Directions and drawing people |
| `src/Creature.*` | Species list, moves, stats, XP (plain C++) |
| `src/Battle.*` | Battle rules (plain C++) |
| `src/BattleScene.*` | Battle screen and menus |
| `src/TitleScene.*` | Title screen and starter choice |
| `src/MenuScene.h` | Shared base of the screens below |
| `src/LogScene.*` | Creature log |
| `src/StorageScene.*` | Moving creatures between party and storage |
| `src/EndingScene.*` | The ending |
| `src/PartyScene.*` | Party screen: details and reordering |
| `src/CreatureArt.*` | Drawing helpers shared by the battle and party screens |
| `src/SaveGame.*` | Reading and writing the save file (JSON) |
| `tests/` | Tests for the battle rules, save files, maps, sounds, and music |

## Next steps

1. Replace the placeholder drawing with sprite sheets (`QPixmap` and source rects).
2. Load maps exported from the Tiled editor as JSON instead of the hand-written ones in `World.cpp`.
3. Package a version that runs on Windows without installing Qt.
