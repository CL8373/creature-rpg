#include "Creature.h"

#include <algorithm>

double typeMultiplier(Type attack, Type defender) {
    constexpr double strong = 2.0, weak = 0.5, neutral = 1.0;
    switch (attack) {
    case Type::Normal:
        return defender == Type::Rock ? weak : neutral;
    case Type::Fire:
        return defender == Type::Grass ? strong : defender == Type::Normal ? neutral : weak;
    case Type::Water:
        return defender == Type::Fire || defender == Type::Rock ? strong
             : defender == Type::Normal ? neutral : weak;
    case Type::Grass:
        return defender == Type::Water || defender == Type::Rock ? strong
             : defender == Type::Normal ? neutral : weak;
    case Type::Rock:
        return defender == Type::Fire ? strong : defender == Type::Rock ? weak : neutral;
    }
    return neutral;
}

const std::vector<Species>& allSpecies() {
    using LearnSet = std::vector<LearnedMove>;
    static const LearnedMove tackle{1, {"Tackle", Type::Normal, 40, 100}};

    // An evolved creature knows everything its earlier form did, and more.
    auto plus = [](LearnSet moves, const LearnSet& more) {
        moves.insert(moves.end(), more.begin(), more.end());
        return moves;
    };
    static const LearnSet cinderpup = {tackle,
        {1, {"Ember", Type::Fire, 45, 95}}, {7, {"Flare Rush", Type::Fire, 70, 70}},
        {11, {"Quick Bite", Type::Normal, 55, 100}}};
    static const LearnSet puddlet = {tackle,
        {1, {"Splash Jet", Type::Water, 45, 95}}, {7, {"Tidal Slam", Type::Water, 70, 70}},
        {11, {"Belly Flop", Type::Normal, 60, 90}}};
    static const LearnSet thornling = {tackle,
        {1, {"Leaf Dart", Type::Grass, 45, 95}}, {7, {"Bramble", Type::Grass, 70, 70}},
        {11, {"Headbutt", Type::Normal, 60, 90}}};
    static const LearnSet fluffowl = {tackle,
        {1, {"Peck", Type::Normal, 45, 95}}, {8, {"Wing Slap", Type::Normal, 60, 90}}};

    static const LearnSet magmole = {tackle,
        {1, {"Ember", Type::Fire, 45, 95}}, {10, {"Lava Claw", Type::Fire, 60, 90}},
        {13, {"Body Slam", Type::Normal, 65, 85}}, {18, {"Rock Toss", Type::Rock, 60, 90}}};
    static const LearnSet ripplefin = {tackle,
        {1, {"Splash Jet", Type::Water, 45, 95}}, {10, {"Riptide", Type::Water, 60, 90}},
        {13, {"Fin Slash", Type::Normal, 60, 95}}};
    static const LearnSet mossback = {tackle,
        {1, {"Leaf Dart", Type::Grass, 45, 95}}, {10, {"Vine Crush", Type::Grass, 60, 90}},
        {13, {"Shell Bash", Type::Normal, 65, 85}}};
    static const LearnSet glimmoth = {tackle,
        {1, {"Gust", Type::Normal, 50, 95}}, {10, {"Dazzle", Type::Normal, 75, 70}}};
    static const LearnSet pebblit = {tackle,
        {1, {"Rock Toss", Type::Rock, 60, 90}}, {16, {"Body Slam", Type::Normal, 65, 85}},
        {20, {"Rockslide", Type::Rock, 75, 85}}};

    static const std::vector<Species> species = {
        // name, type, hp, attack, defense, speed, xp yield, moves, look, evolution
        {"Cinderpup", Type::Fire, 45, 55, 42, 60, 62, cinderpup, 0, "Pyrehound", 14},
        {"Puddlet", Type::Water, 52, 46, 55, 42, 62, puddlet, 0, "Torrentoad", 14},
        {"Thornling", Type::Grass, 48, 50, 50, 48, 62, thornling, 0, "Bramblehorn", 14},
        {"Fluffowl", Type::Normal, 42, 45, 40, 58, 55, fluffowl, 0, "Stormowl", 12},
        // Found in the Whispering Woods
        {"Magmole", Type::Fire, 58, 66, 58, 38, 90, magmole, 1, "Volcanox", 22},
        {"Ripplefin", Type::Water, 54, 60, 48, 68, 90, ripplefin, 1, "Tidalisk", 22},
        {"Mossback", Type::Grass, 70, 52, 70, 28, 90, mossback, 1, "Elderback", 22},
        {"Glimmoth", Type::Normal, 50, 58, 46, 72, 85, glimmoth, 1, "Lunamoth", 20},
        // Evolved forms
        {"Pyrehound", Type::Fire, 62, 76, 58, 80, 120,
         plus(cinderpup, {{16, {"Inferno Fang", Type::Fire, 80, 90}}}), 2},
        {"Torrentoad", Type::Water, 74, 64, 74, 58, 120,
         plus(puddlet, {{16, {"Deluge", Type::Water, 80, 90}}}), 2},
        {"Bramblehorn", Type::Grass, 68, 70, 68, 64, 120,
         plus(thornling, {{16, {"Thorn Charge", Type::Grass, 80, 90}}}), 2},
        {"Stormowl", Type::Normal, 60, 66, 56, 80, 110,
         plus(fluffowl, {{14, {"Gale Dive", Type::Normal, 80, 90}}}), 2},
        {"Volcanox", Type::Fire, 80, 88, 78, 50, 160,
         plus(magmole, {{22, {"Eruption", Type::Fire, 90, 85}}}), 4},
        {"Tidalisk", Type::Water, 74, 80, 66, 90, 160,
         plus(ripplefin, {{22, {"Whirlpool", Type::Water, 85, 90}}}), 4},
        {"Elderback", Type::Grass, 96, 72, 94, 36, 160,
         plus(mossback, {{22, {"Ancient Root", Type::Grass, 85, 90}}}), 4},
        {"Lunamoth", Type::Normal, 68, 78, 62, 94, 150,
         plus(glimmoth, {{20, {"Moonbeam", Type::Normal, 85, 90}}}), 4},
        // Found on Cragtop Mountain
        {"Pebblit", Type::Rock, 56, 60, 80, 30, 105, pebblit, 3, "Bouldergon", 24},
        {"Skyrill", Type::Normal, 58, 68, 52, 90, 110,
         {tackle, {1, {"Gust", Type::Normal, 50, 95}}, {15, {"Wing Slap", Type::Normal, 60, 90}},
          {20, {"Gale Dive", Type::Normal, 80, 90}}}, 3},
        {"Icicub", Type::Water, 70, 68, 62, 58, 110,
         {tackle, {1, {"Splash Jet", Type::Water, 45, 95}}, {15, {"Icicle Jab", Type::Water, 65, 95}},
          {20, {"Body Slam", Type::Normal, 65, 85}}}, 3},
        {"Emberwing", Type::Fire, 62, 80, 54, 82, 120,
         {tackle, {1, {"Ember", Type::Fire, 45, 95}}, {15, {"Wing Slap", Type::Normal, 60, 90}},
          {19, {"Fire Dive", Type::Fire, 80, 85}}}, 3},
        {"Bouldergon", Type::Rock, 80, 86, 106, 42, 165,
         plus(pebblit, {{24, {"Mountain Crash", Type::Rock, 95, 80}}}), 5},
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

std::vector<Move> Creature::moves() const {
    std::vector<Move> known;
    for (const LearnedMove& learned : m_species->learnset) {
        if (learned.level <= m_level)
            known.push_back(learned.move);
    }
    if (known.size() > MaxMoves)
        known.erase(known.begin(), known.end() - MaxMoves);
    return known;
}

bool Creature::tryEvolve() {
    const Species* next = findSpecies(m_species->evolvesInto);
    if (!next || m_level < m_species->evolveLevel)
        return false;
    const int oldMax = maxHp();
    m_species = next;
    m_hp = std::clamp(m_hp + maxHp() - oldMax, 0, maxHp());
    return true;
}

double Creature::xpProgress() const {
    if (m_level >= MaxLevel)
        return 1.0;
    const int from = xpForLevel(m_level);
    return double(m_xp - from) / (xpForLevel(m_level + 1) - from);
}
