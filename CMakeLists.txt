cmake_minimum_required(VERSION 3.16)
project(CreatureRPG VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)

add_executable(CreatureRPG
    src/main.cpp
    src/Game.h
    src/Game.cpp
    src/TileMap.h
    src/TileMap.cpp
    src/Player.h
    src/Player.cpp
    src/Person.h
    src/Person.cpp
    src/Npc.h
    src/Npc.cpp
    src/World.h
    src/World.cpp
    src/Sound.h
    src/Sound.cpp
    src/Music.h
    src/Music.cpp
    src/SoundPlayer.h
    src/SoundPlayer.cpp
    src/Bag.h
    src/Pickup.h
    src/Pickup.cpp
    src/Creature.h
    src/Creature.cpp
    src/Battle.h
    src/Battle.cpp
    src/BattleScene.h
    src/BattleScene.cpp
    src/CreatureArt.h
    src/CreatureArt.cpp
    src/MenuScene.h
    src/LogScene.h
    src/LogScene.cpp
    src/StorageScene.h
    src/StorageScene.cpp
    src/EndingScene.h
    src/EndingScene.cpp
    src/PartyScene.h
    src/PartyScene.cpp
    src/TitleScene.h
    src/TitleScene.cpp
    src/SaveGame.h
    src/SaveGame.cpp
)

target_link_libraries(CreatureRPG PRIVATE Qt6::Widgets Qt6::Multimedia)

set_target_properties(CreatureRPG PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)

# Copy the Qt and compiler DLLs next to the exe so it runs from anywhere.
if(WIN32 AND TARGET Qt6::windeployqt)
    add_custom_command(TARGET CreatureRPG POST_BUILD
        COMMAND Qt6::windeployqt --compiler-runtime --no-translations "$<TARGET_FILE:CreatureRPG>"
        VERBATIM
    )
endif()

# Battle rule tests (plain C++, no Qt).
enable_testing()
add_executable(BattleTests tests/battle_tests.cpp src/Creature.cpp src/Battle.cpp)
target_include_directories(BattleTests PRIVATE src)
target_link_options(BattleTests PRIVATE $<$<BOOL:${MINGW}>:-static>)
add_test(NAME BattleTests COMMAND BattleTests)

# Save file tests (Qt Core only).
add_executable(SaveTests tests/save_tests.cpp src/Creature.cpp src/Battle.cpp src/SaveGame.cpp)
target_include_directories(SaveTests PRIVATE src)
target_link_libraries(SaveTests PRIVATE Qt6::Core)
add_test(NAME SaveTests COMMAND SaveTests)

# Checks that maps, exits, characters and items fit together.
add_executable(WorldTests tests/world_tests.cpp src/World.cpp src/TileMap.cpp src/Npc.cpp
    src/Person.cpp src/Pickup.cpp src/CreatureArt.cpp src/Creature.cpp)
target_include_directories(WorldTests PRIVATE src)
target_link_libraries(WorldTests PRIVATE Qt6::Widgets)
add_test(NAME WorldTests COMMAND WorldTests)

# Sound effect tests (plain C++, no Qt; plays nothing).
add_executable(SoundTests tests/sound_tests.cpp src/Sound.cpp)
target_include_directories(SoundTests PRIVATE src)
target_link_options(SoundTests PRIVATE $<$<BOOL:${MINGW}>:-static>)
add_test(NAME SoundTests COMMAND SoundTests)

# Music tests (plain C++, no Qt; plays nothing).
add_executable(MusicTests tests/music_tests.cpp src/Music.cpp)
target_include_directories(MusicTests PRIVATE src)
target_link_options(MusicTests PRIVATE $<$<BOOL:${MINGW}>:-static>)
add_test(NAME MusicTests COMMAND MusicTests)
