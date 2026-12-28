#include "Battle.h"

#include <algorithm>
#include <utility>

Battle::Battle(Party& party, Creature wild, std::mt19937& rng)
    : m_party(party), m_wild(std::move(wild)), m_rng(rng) {
    while (m_active + 1 < int(m_party.size()) && m_party[m_active].fainted())
        ++m_active;
}

std::vector<BattleEvent> Battle::start() {
    say("A wild " + m_wild.name() + " appeared!");
    say("Go, " + player().name() + "!");
    return takeEvents();
}

std::vector<BattleEvent> Battle::fight(std::size_t moveIndex) {
    if (m_outcome != Outcome::Ongoing || moveIndex >= player().species().moves.size())
        return {};

    const Move& move = player().species().moves[moveIndex];
    const int mine = player().speed(), theirs = m_wild.speed();
    const bool playerFirst = mine > theirs || (mine == theirs && chance(50));

    if (!playerFirst) {
        const int before = m_active;
        wildTurn();
        // If our creature fainted, its replacement doesn't get to act this turn.
        if (m_outcome != Outcome::Ongoing || m_active != before)
            return takeEvents();
    }

    attack(player(), m_wild, move, player().name());
    if (m_wild.fainted())
        onWildFainted();
    else if (playerFirst)
        wildTurn();
    return takeEvents();
}

std::vector<BattleEvent> Battle::tryCatch() {
    if (m_outcome != Outcome::Ongoing)
        return {};
    if (m_party.size() >= MaxPartySize) {
        say("Your party is full!");
        return takeEvents();
    }

    say("You threw a capture orb...");
    // 30% at full health, rising to almost 90% when nearly fainted.
    const int percent = 30 + 60 * (m_wild.maxHp() - m_wild.hp()) / m_wild.maxHp();
    if (chance(percent)) {
        m_caught = true;
        m_outcome = Outcome::Caught;
        say("Gotcha! " + m_wild.name() + " joined your party!");
        m_party.push_back(m_wild);
    } else {
        say(m_wild.name() + " broke free!");
        wildTurn();
    }
    return takeEvents();
}

std::vector<BattleEvent> Battle::swap() {
    if (m_outcome != Outcome::Ongoing)
        return {};
    const int next = nextHealthy();
    if (next < 0) {
        say("No one else can battle!");
        return takeEvents();
    }
    say("Come back, " + player().name() + "!");
    m_active = next;
    say("Go, " + player().name() + "!");
    wildTurn();
    return takeEvents();
}

std::vector<BattleEvent> Battle::run() {
    if (m_outcome != Outcome::Ongoing)
        return {};
    if (player().speed() >= m_wild.speed() || chance(60)) {
        m_outcome = Outcome::Ran;
        say("Got away safely!");
    } else {
        say("Couldn't escape!");
        wildTurn();
    }
    return takeEvents();
}

bool Battle::chance(int percent) {
    return std::uniform_int_distribution<int>(1, 100)(m_rng) <= percent;
}

int Battle::nextHealthy() const {
    const int n = int(m_party.size());
    for (int i = 1; i < n; ++i) {
        const int index = (m_active + i) % n;
        if (!m_party[index].fainted())
            return index;
    }
    return -1;
}

void Battle::say(const std::string& text) {
    m_events.push_back({text, m_active, player(), m_wild, m_caught});
}

void Battle::attack(const Creature& attacker, Creature& defender, const Move& move,
                    const std::string& attackerName) {
    say(attackerName + " used " + move.name + "!");
    if (!chance(move.accuracy)) {
        say("It missed!");
        return;
    }

    const double base = (2.0 * attacker.level() / 5 + 2) * move.power
                        * attacker.attack() / defender.defense() / 50 + 2;
    const double sameType = move.type == attacker.species().type ? 1.5 : 1.0;
    const double effect = typeMultiplier(move.type, defender.species().type);
    const double roll = std::uniform_int_distribution<int>(85, 100)(m_rng) / 100.0;
    defender.takeDamage(std::max(1, int(base * sameType * effect * roll)));

    if (effect > 1.0)
        say("It's super effective!");
    else if (effect < 1.0)
        say("It's not very effective...");
    else
        m_events.back() = {m_events.back().text, m_active, player(), m_wild, m_caught};
}

void Battle::wildTurn() {
    const auto& moves = m_wild.species().moves;
    const auto pick = std::uniform_int_distribution<std::size_t>(0, moves.size() - 1)(m_rng);
    attack(m_wild, m_party[m_active], moves[pick], "Wild " + m_wild.name());
    if (player().fainted())
        onPlayerFainted();
}

void Battle::onWildFainted() {
    m_outcome = Outcome::Won;
    say("Wild " + m_wild.name() + " fainted!");

    const int xp = std::max(1, m_wild.species().xpYield * m_wild.level() / 7);
    const int levels = m_party[m_active].gainXp(xp);
    say(player().name() + " gained " + std::to_string(xp) + " XP!");
    if (levels > 0)
        say(player().name() + " grew to level " + std::to_string(player().level()) + "!");
}

void Battle::onPlayerFainted() {
    say(player().name() + " fainted!");
    const int next = nextHealthy();
    if (next < 0) {
        m_outcome = Outcome::Lost;
        say("You have no creatures left... You hurry back to heal.");
        return;
    }
    m_active = next;
    say("Go, " + player().name() + "!");
}

std::vector<BattleEvent> Battle::takeEvents() {
    return std::exchange(m_events, {});
}
