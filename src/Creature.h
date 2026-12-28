#pragma once

#include <string>
#include <vector>

// Creature data and stats. Plain C++ (no Qt) so it can be unit tested.

enum class Type { Normal, Fire, Water, Grass };

// Damage multiplier: 2.0 strong, 0.5 weak, 1.0 neutral.
double typeMultiplier(Type attack, Type defender);

struct Move {
    std::string name;
    Type type;
    int power;
    int accuracy; // percent
};

struct Species {
    std::string name;
    Type type;
    int baseHp, baseAttack, baseDefense, baseSpeed;
    int xpYield;
    std::vector<Move> moves; // at most 4, to fit the battle menu
    int look = 0;            // which drawing to use; see drawCreature
};

// Every species in the game. Add new creatures in Creature.cpp.
const std::vector<Species>& allSpecies();
const Species* findSpecies(const std::string& name); // null if unknown

class Creature {
public:
    static constexpr int MaxLevel = 100;

    Creature(const Species& species, int level);

    // Rebuild a saved creature. Out-of-range values are clamped.
    static Creature restore(const Species& species, int xp, int hp);

    const Species& species() const { return *m_species; }
    const std::string& name() const { return m_species->name; }
    int level() const { return m_level; }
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
    double xpProgress() const; // 0..1 towards the next level

private:
    static int xpForLevel(int level) { return level * level * level; }

    const Species* m_species; // points into allSpecies(), never null
    int m_level;
    int m_xp;
    int m_hp;
};
