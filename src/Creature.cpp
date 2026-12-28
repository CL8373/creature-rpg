#include "Creature.h"

#include <algorithm>

double typeMultiplier(Type attack, Type defender) {
    if (attack == Type::Normal || defender == Type::Normal)
        return 1.0;
    const bool strong = (attack == Type::Fire && defender == Type::Grass)
                     || (attack == Type::Grass && defender == Type::Water)
                     || (attack == Type::Water && defender == Type::Fire);
    return strong ? 2.0 : 0.5;
}

const std::vector<Species>& allSpecies() {
    static const Move tackle{"Tackle", Type::Normal, 40, 100};
    static const std::vector<Species> species = {
        // name, type, hp, attack, defense, speed, xp yield, moves
        {"Cinderpup", Type::Fire, 45, 55, 42, 60, 62,
         {tackle, {"Ember", Type::Fire, 45, 95}, {"Flare Rush", Type::Fire, 70, 70}}},
        {"Puddlet", Type::Water, 52, 46, 55, 42, 62,
         {tackle, {"Splash Jet", Type::Water, 45, 95}, {"Tidal Slam", Type::Water, 70, 70}}},
        {"Thornling", Type::Grass, 48, 50, 50, 48, 62,
         {tackle, {"Leaf Dart", Type::Grass, 45, 95}, {"Bramble", Type::Grass, 70, 70}}},
        {"Fluffowl", Type::Normal, 42, 45, 40, 58, 55,
         {tackle, {"Peck", Type::Normal, 45, 95}}},
        // Found in the Whispering Woods
        {"Magmole", Type::Fire, 58, 66, 58, 38, 90,
         {tackle, {"Ember", Type::Fire, 45, 95}, {"Lava Claw", Type::Fire, 60, 90},
          {"Body Slam", Type::Normal, 65, 85}}, 1},
        {"Ripplefin", Type::Water, 54, 60, 48, 68, 90,
         {tackle, {"Splash Jet", Type::Water, 45, 95}, {"Riptide", Type::Water, 60, 90},
          {"Fin Slash", Type::Normal, 55, 95}}, 1},
        {"Mossback", Type::Grass, 70, 52, 70, 28, 90,
         {tackle, {"Leaf Dart", Type::Grass, 45, 95}, {"Vine Crush", Type::Grass, 60, 90},
          {"Shell Bash", Type::Normal, 60, 90}}, 1},
        {"Glimmoth", Type::Normal, 50, 58, 46, 72, 85,
         {tackle, {"Gust", Type::Normal, 50, 95}, {"Dazzle", Type::Normal, 75, 70}}, 1},
    };
    return species;
}

const Species* findSpecies(const std::string& name) {
    for (const Species& s : allSpecies()) {
        if (s.name == name)
            return &s;
    }
    return nullptr;
}

Creature::Creature(const Species& species, int level)
    : m_species(&species),
      m_level(std::clamp(level, 1, MaxLevel)),
      m_xp(xpForLevel(m_level)),
      m_hp(maxHp()) {}

Creature Creature::restore(const Species& species, int xp, int hp) {
    Creature c(species, 1);
    if (xp > c.m_xp)
        c.gainXp(xp - c.m_xp);
    c.m_hp = std::clamp(hp, 0, c.maxHp());
    return c;
}

int Creature::maxHp() const { return m_species->baseHp * 2 * m_level / 100 + m_level + 10; }
int Creature::attack() const { return m_species->baseAttack * 2 * m_level / 100 + 5; }
int Creature::defense() const { return m_species->baseDefense * 2 * m_level / 100 + 5; }
int Creature::speed() const { return m_species->baseSpeed * 2 * m_level / 100 + 5; }

void Creature::takeDamage(int amount) { m_hp = std::max(0, m_hp - amount); }

void Creature::heal(int amount) { m_hp = std::min(maxHp(), m_hp + amount); }

int Creature::gainXp(int amount) {
    if (m_level >= MaxLevel)
        return 0;
    m_xp += amount;
    int gained = 0;
    while (m_level < MaxLevel && m_xp >= xpForLevel(m_level + 1)) {
        const int oldMax = maxHp();
        ++m_level;
        m_hp += maxHp() - oldMax;
        ++gained;
    }
    return gained;
}

double Creature::xpProgress() const {
    if (m_level >= MaxLevel)
        return 1.0;
    const int from = xpForLevel(m_level);
    return double(m_xp - from) / (xpForLevel(m_level + 1) - from);
}
