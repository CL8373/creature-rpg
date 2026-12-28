#pragma once

#include <cstdint>
#include <vector>

// Every sound effect. Plain C++ (no Qt); see SoundPlayer for playing them.
enum class Sound {
    None,
    // Menus and overworld
    Cursor, Confirm, Back, Bump, Alert, Pickup, HealPad, Travel,
    // Battles
    Encounter, Hit, StrongHit, WeakHit, Miss, Faint, SendOut, Throw, BreakFree, Caught,
    Heal, LevelUp, Evolve, Learn, Run, Refuse, Victory, Defeat,
    Count // not a sound: how many there are
};

constexpr int SampleRate = 44100;

// Generates a retro-style effect as 16-bit mono samples. Empty for None.
std::vector<std::int16_t> synthesize(Sound sound);
