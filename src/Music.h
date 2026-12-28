#pragma once

#include <cstdint>
#include <vector>

// Every background tune. Plain C++ (no Qt); see SoundPlayer for playing them.
enum class Track {
    None, Title, Meadow, Woods, Mountain, WildBattle, TrainerBattle, ChampionBattle, Ending,
    Count // not a tune: how many there are
};

constexpr int MusicRate = 22050; // samples per second

// Whether the written tune is correct: known notes and chords, full bars.
bool isValid(Track track);

// Generates a tune that loops seamlessly, as 16-bit mono samples. Empty for None.
std::vector<std::int16_t> synthesizeMusic(Track track);
