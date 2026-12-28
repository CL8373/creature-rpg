#pragma once

#include <string>
#include <vector>

// Creature data and stats. Plain C++ (no Qt) so it can be unit tested.

enum class Type { Normal, Fire, Water, Grass, Rock };

// Damage multiplier: 2.0 strong, 0.5 weak, 1.0 neutral.
double typeMultiplier(Type attack, Type defender);

struct Move {
    std::string name;
    Type type;
    int power;
    int accuracy; // percent
};

struct LearnedMove {
    int level; // known from this level on
    Move move;
};

struct Species {
    std::string name;
    Type type;
    int baseHp, baseAttack, baseDefense, baseSpeed;
    int xpYield;
    std::vector<LearnedMove> learnset; // in level order; needs a level 1 move
    int look = 0;                      // which drawing to use; see drawCreature
    std::string evolvesInto = {};      // empty if it doesn't evolve
    int evolveLevel = 0;
};

// Every species in the game. Add new creatures in Creature.cpp.
const std::vector<Species>& allSpecies();
const Species* findSpecies(const std::string& name); // null if unknown

class Creature {
public:
    static constexpr int MaxLevel = 100;
    static constexpr std::size_t MaxMoves = 4; // what fits in the battle menu

    Creature(const Species& species, int level);

    // Rebuild a saved creature. Out-of-range values are clamped.
    static Creature restore(const Species& species, int xp, int hp);

    const Species& species() const { return *m_species; }
    const std::string& name() const { return m_species->name; }
    int level() const { return m_level; }
    std::vector<Move> moves() const; // the newest MaxMoves learned so far
    int xp() const { return m_xp; } // total; decides the level
    int hp() const { return m_hp; }
    int maxHp() const;
    int attack() const;
    int defense() const;
    int speed() const;
    bool fainted() const { return m_hp <= 0; }

    void takeDamage(int amount);
    void heal() { m_hp = maxHp(); }
    void heal(int amount);

    // Returns the number of levels gained.
    int gainXp(int amount);
    // Evolves if the level is high enough. Returns whether it did.
    bool tryEvolve();
    double xpProgress() const; // 0..1 towards the next level

private:
    static int xpForLevel(int level) { return level * level * level; }

    const Species* m_species; // points into allSpecies(), never null
    int m_level;
    int m_xp;
    int m_hp;
};
