#include "Battle.h"

#include <algorithm>
#include <utility>

Battle::Battle(Party& party, Bag& bag, Creature wild, std::mt19937& rng)
    : Battle(party, bag, Party{std::move(wild)}, "", rng) {}

Battle::Battle(Party& party, Bag& bag, Party foes, std::string trainer, std::mt19937& rng)
    : m_party(party), m_bag(bag), m_foes(std::move(foes)), m_trainer(std::move(trainer)), m_rng(rng) {
    while (m_active + 1 < int(m_party.size()) && m_party[m_active].fainted())
        ++m_active;
}

std::vector<BattleEvent> Battle::start() {
    if (isTrainer()) {
        say(m_trainer + " wants to battle!");
        say(m_trainer + " sent out " + foe().name() + "!", Sound::SendOut);
    } else {
        say("A wild " + foe().name() + " appeared!");
    }
    say("Go, " + player().name() + "!", Sound::SendOut);
    return takeEvents();
}

std::vector<BattleEvent> Battle::fight(std::size_t moveIndex) {
    if (m_outcome != Outcome::Ongoing || moveIndex >= player().moves().size())
        return {};

    const Move move = player().moves()[moveIndex];
    const int mine = player().speed(), theirs = foe().speed();
    const bool playerFirst = mine > theirs || (mine == theirs && chance(50));

    if (!playerFirst) {
        const int before = m_active;
        foeTurn();
        // If our creature fainted, its replacement doesn't get to act this turn.
        if (m_outcome != Outcome::Ongoing || m_active != before)
            return takeEvents();
    }

    attack(player(), m_foes[m_foe], move, player().name());
    if (foe().fainted())
        onFoeFainted();
    else if (playerFirst)
        foeTurn();
    return takeEvents();
}

std::vector<BattleEvent> Battle::tryCatch() {
    if (m_outcome != Outcome::Ongoing)
        return {};
    if (isTrainer()) {
        say("You can't catch a trainer's creature!", Sound::Refuse);
        return takeEvents();
    }
    if (m_bag.orbs <= 0) {
        say("You're out of capture orbs!", Sound::Refuse);
        return takeEvents();
    }

    --m_bag.orbs;
    say("You threw a capture orb...", Sound::Throw);
    // 30% at full health, rising to almost 90% when nearly fainted.
    const int percent = 30 + 60 * (foe().maxHp() - foe().hp()) / foe().maxHp();
    if (chance(percent)) {
        m_caught = true;
        m_outcome = Outcome::Caught;
        if (m_party.size() < MaxPartySize) {
            say("Gotcha! " + foe().name() + " joined your party!", Sound::Caught);
            m_party.push_back(m_foes[m_foe]);
        } else {
            say("Gotcha! You caught " + foe().name() + "!", Sound::Caught);
            say("Your party is full. To visit it in storage, press B on a heal pad.");
            m_forStorage = foe();
        }
    } else {
        say(foe().name() + " broke free!", Sound::BreakFree);
        foeTurn();
    }
    return takeEvents();
}

std::vector<BattleEvent> Battle::usePotion() {
    if (m_outcome != Outcome::Ongoing)
        return {};
    if (m_bag.potions <= 0) {
        say("You're out of potions!", Sound::Refuse);
        return takeEvents();
    }
    if (player().hp() == player().maxHp()) {
        say(player().name() + " is already at full health!", Sound::Refuse);
        return takeEvents();
    }
    --m_bag.potions;
    m_party[m_active].heal(Bag::PotionHeal);
    say("You used a potion on " + player().name() + ".", Sound::Heal);
    foeTurn();
    return takeEvents();
}

std::vector<BattleEvent> Battle::swap() {
    if (m_outcome != Outcome::Ongoing)
        return {};
    const int next = nextHealthy();
    if (next < 0) {
        say("No one else can battle!", Sound::Refuse);
        return takeEvents();
    }
    say("Come back, " + player().name() + "!");
    m_active = next;
    say("Go, " + player().name() + "!", Sound::SendOut);
    foeTurn();
    return takeEvents();
}

std::vector<BattleEvent> Battle::run() {
    if (m_outcome != Outcome::Ongoing)
        return {};
    if (isTrainer()) {
        say("You can't run from a trainer battle!", Sound::Refuse);
        return takeEvents();
    }
    if (player().speed() >= foe().speed() || chance(60)) {
        m_outcome = Outcome::Ran;
        say("Got away safely!", Sound::Run);
    } else {
        say("Couldn't escape!", Sound::Refuse);
        foeTurn();
    }
    return takeEvents();
}

std::vector<std::string> Battle::foesSeen() const {
    std::vector<std::string> names;
    for (int i = 0; i <= m_foe; ++i)
        names.push_back(m_foes[i].name());
    return names;
}

std::string Battle::foeName() const {
    return (isTrainer() ? "Foe " : "Wild ") + foe().name();
}

BattleEvent Battle::event(const std::string& text, Sound sound) const {
    return {text, m_active, player(), m_foe, foe(), m_caught, sound};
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

void Battle::say(const std::string& text, Sound sound) {
    m_events.push_back(event(text, sound));
}

void Battle::attack(const Creature& attacker, Creature& defender, const Move& move,
                    const std::string& attackerName) {
    say(attackerName + " used " + move.name + "!");
    if (!chance(move.accuracy)) {
        say("It missed!", Sound::Miss);
        return;
    }

    const double base = (2.0 * attacker.level() / 5 + 2) * move.power
                        * attacker.attack() / defender.defense() / 50 + 2;
    const double sameType = move.type == attacker.species().type ? 1.5 : 1.0;
    const double effect = typeMultiplier(move.type, defender.species().type);
    const double roll = std::uniform_int_distribution<int>(85, 100)(m_rng) / 100.0;
    defender.takeDamage(std::max(1, int(base * sameType * effect * roll)));

    if (effect > 1.0)
        say("It's super effective!", Sound::StrongHit);
    else if (effect < 1.0)
        say("It's not very effective...", Sound::WeakHit);
    else
        m_events.back() = event(m_events.back().text, Sound::Hit); // show the damage right away
}

void Battle::foeTurn() {
    const std::vector<Move> moves = foe().moves();
    const auto pick = std::uniform_int_distribution<std::size_t>(0, moves.size() - 1)(m_rng);
    attack(m_foes[m_foe], m_party[m_active], moves[pick], foeName());
    if (player().fainted())
        onPlayerFainted();
}

void Battle::onFoeFainted() {
    say(foeName() + " fainted!", Sound::Faint);

    int xp = std::max(1, foe().species().xpYield * foe().level() / 7);
    if (isTrainer())
        xp += xp / 2;
    const std::vector<Move> oldMoves = player().moves();
    const int levels = m_party[m_active].gainXp(xp);
    say(player().name() + " gained " + std::to_string(xp) + " XP!");
    if (levels > 0)
        onLevelUp(oldMoves);

    if (m_foe + 1 < int(m_foes.size())) {
        ++m_foe;
        say(m_trainer + " sent out " + foe().name() + "!", Sound::SendOut);
        return;
    }
    m_outcome = Outcome::Won;
    if (isTrainer()) {
        say("You defeated " + m_trainer + "!", Sound::Victory);
        return;
    }
    // Wild creatures sometimes drop items, so you can never run out for good.
    if (chance(30)) {
        ++m_bag.orbs;
        say("You found a capture orb!", Sound::Pickup);
    } else if (chance(20)) {
        ++m_bag.potions;
        say("You found a potion!", Sound::Pickup);
    }
}

void Battle::onLevelUp(const std::vector<Move>& oldMoves) {
    say(player().name() + " grew to level " + std::to_string(player().level()) + "!", Sound::LevelUp);

    const std::string oldName = player().name();
    if (!player().species().evolvesInto.empty()
        && player().level() >= player().species().evolveLevel) {
        say("What? " + oldName + " is evolving!");
        m_party[m_active].tryEvolve();
        say(oldName + " evolved into " + player().name() + "!", Sound::Evolve);
    }

    auto has = [](const std::vector<Move>& moves, const std::string& name) {
        return std::any_of(moves.begin(), moves.end(),
                           [&](const Move& m) { return m.name == name; });
    };
    const std::vector<Move> newMoves = player().moves();
    for (const Move& m : oldMoves) {
        if (!has(newMoves, m.name))
            say(player().name() + " forgot " + m.name + "...");
    }
    for (const Move& m : newMoves) {
        if (!has(oldMoves, m.name))
            say(player().name() + " learned " + m.name + "!", Sound::Learn);
    }
}

void Battle::onPlayerFainted() {
    say(player().name() + " fainted!", Sound::Faint);
    const int next = nextHealthy();
    if (next < 0) {
        m_outcome = Outcome::Lost;
        say("You have no creatures left... You hurry back to heal.", Sound::Defeat);
        return;
    }
    m_active = next;
    say("Go, " + player().name() + "!", Sound::SendOut);
}

std::vector<BattleEvent> Battle::takeEvents() {
    return std::exchange(m_events, {});
}
