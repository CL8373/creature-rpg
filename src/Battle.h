#pragma once

#include "Bag.h"
#include "Creature.h"
#include "Sound.h"

#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

using Party = std::vector<Creature>;

// One line of battle text, plus how both sides looked at that moment, so the
// UI can play a whole turn back step by step.
struct BattleEvent {
    std::string text;
    int playerIndex;
    Creature player;
    int foeIndex;
    Creature foe;
    bool foeCaught;
    Sound sound; // played when the text appears
};

// The rules of a battle, against a wild creature or a trainer. Plain C++ (no
// Qt): choose an action, then show the events it returns. The party must have a healthy creature, and the
// party and bag must outlive the battle.
class Battle {
public:
    enum class Outcome { Ongoing, Won, Lost, Ran, Caught };
    static constexpr std::size_t MaxPartySize = 6;

    // A battle against one wild creature.
    Battle(Party& party, Bag& bag, Creature wild, std::mt19937& rng);
    // A trainer battle: no catching or running. foes must not be empty.
    Battle(Party& party, Bag& bag, Party foes, std::string trainer, std::mt19937& rng);

    std::vector<BattleEvent> start();
    std::vector<BattleEvent> fight(std::size_t moveIndex);
    std::vector<BattleEvent> tryCatch(); // uses a capture orb
    std::vector<BattleEvent> usePotion(); // on the active creature
    std::vector<BattleEvent> swap(); // to the next healthy party member
    std::vector<BattleEvent> run();

    Outcome outcome() const { return m_outcome; }
    // A creature caught while the party was full. Returned once, then cleared.
    std::optional<Creature> takeForStorage() { return std::exchange(m_forStorage, std::nullopt); }
    std::vector<std::string> foesSeen() const; // species names
    const Creature& player() const { return m_party[m_active]; }
    const Bag& bag() const { return m_bag; }
    const Creature& foe() const { return m_foes[m_foe]; }

private:
    bool isTrainer() const { return !m_trainer.empty(); }
    std::string foeName() const;
    BattleEvent event(const std::string& text, Sound sound) const;
    bool chance(int percent);
    int nextHealthy() const; // -1 if there is no other healthy creature
    void say(const std::string& text, Sound sound = Sound::None);
    void attack(const Creature& attacker, Creature& defender, const Move& move,
                const std::string& attackerName);
    void foeTurn();
    void onFoeFainted();
    void onLevelUp(const std::vector<Move>& oldMoves);
    void onPlayerFainted();
    std::vector<BattleEvent> takeEvents();

    Party& m_party;
    Bag& m_bag;
    Party m_foes;
    std::string m_trainer; // empty in wild battles
    std::mt19937& m_rng;
    int m_active = 0;
    int m_foe = 0;
    bool m_caught = false;
    std::optional<Creature> m_forStorage;
    Outcome m_outcome = Outcome::Ongoing;
    std::vector<BattleEvent> m_events;
};
