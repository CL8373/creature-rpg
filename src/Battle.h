#pragma once

#include "Creature.h"

#include <random>
#include <string>
#include <vector>

using Party = std::vector<Creature>;

// One line of battle text, plus how both sides looked at that moment, so the
// UI can play a whole turn back step by step.
struct BattleEvent {
    std::string text;
    int playerIndex;
    Creature player;
    Creature wild;
    bool wildCaught;
};

// The rules of a wild battle. Plain C++ (no Qt): choose an action, then show
// the events it returns. The party must have a healthy creature and must
// outlive the battle.
class Battle {
public:
    enum class Outcome { Ongoing, Won, Lost, Ran, Caught };
    static constexpr std::size_t MaxPartySize = 6;

    Battle(Party& party, Creature wild, std::mt19937& rng);

    std::vector<BattleEvent> start();
    std::vector<BattleEvent> fight(std::size_t moveIndex);
    std::vector<BattleEvent> tryCatch();
    std::vector<BattleEvent> swap(); // to the next healthy party member
    std::vector<BattleEvent> run();

    Outcome outcome() const { return m_outcome; }
    const Creature& player() const { return m_party[m_active]; }
    const Creature& wild() const { return m_wild; }

private:
    bool chance(int percent);
    int nextHealthy() const; // -1 if there is no other healthy creature
    void say(const std::string& text);
    void attack(const Creature& attacker, Creature& defender, const Move& move,
                const std::string& attackerName);
    void wildTurn();
    void onWildFainted();
    void onPlayerFainted();
    std::vector<BattleEvent> takeEvents();

    Party& m_party;
    Creature m_wild;
    std::mt19937& m_rng;
    int m_active = 0;
    bool m_caught = false;
    Outcome m_outcome = Outcome::Ongoing;
    std::vector<BattleEvent> m_events;
};
