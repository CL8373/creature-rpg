# Creature RPG (starter)

A Pokémon-style overworld starter in C++17 and Qt 6: a 60 FPS game loop, a tile map, a player who walks tile by tile with collisions and a following camera, and turn-based battles with wild creatures.

## Build and run

Requires Qt 6 (Widgets) and CMake 3.16+.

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

In the overworld: P or Enter opens the party screen. There, Enter picks a creature and Enter again swaps it with another; Esc goes back.

## Playing

- Each step in tall grass has a 10% chance of a wild battle. The grass in the east has tougher creatures.
- **Fight** to earn XP, **Catch** to add the creature to your party (up to 6; easier at low HP), **Swap** to send out the next healthy creature, or **Run**.
- Fire beats grass, grass beats water, water beats fire.
- Step on the pad with the red cross to heal. If your whole party faints, you return to the start, healed.
- The first healthy creature in your party is sent into battle first.
- The game saves by itself after battles, after healing, when you leave the party screen and when you close the window. The save is `%APPDATA%\CreatureRPG\save.json` on Windows; delete it to start over.

## Layout

| File | Role |
|---|---|
| `src/main.cpp` | Creates the app and the window |
| `src/Game.*` | Scene, game loop (`tick`), input, camera, tile-entered events |
| `src/TileMap.*` | Map data, walkability, drawing tiles |
| `src/Player.*` | Grid position, smooth step animation, drawing the player |
| `src/Creature.*` | Species list, moves, stats, XP (plain C++) |
| `src/Battle.*` | Battle rules (plain C++) |
| `src/BattleScene.*` | Battle screen and menus |
| `src/PartyScene.*` | Party screen: details and reordering |
| `src/CreatureArt.*` | Drawing helpers shared by the battle and party screens |
| `src/SaveGame.*` | Reading and writing the save file (JSON) |
| `tests/` | Tests for the battle rules and save files |

## Next steps

1. Replace the placeholder drawing with sprite sheets (`QPixmap` and source rects).
2. Load maps exported from the Tiled editor as JSON instead of the hardcoded `kStarterMap`.
3. Add trainers and other characters to talk to.
4. Add items, such as potions and a limited supply of capture orbs.
