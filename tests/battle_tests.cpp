// Rule tests for creatures and battles. Run with: ctest --preset qt-mingw-debug
#include "Battle.h"

#include <iostream>

static int failures = 0;
#define CHECK(cond) \
    do { if (!(cond)) { ++failures; std::cerr << "FAILED line " << __LINE__ << ": " #cond "\n"; } } while (0)

static const Species& cinderpup() { return allSpecies()[0]; }
static const Species& fluffowl() { return allSpecies()[3]; }

int main() {
    using Outcome = Battle::Outcome;
    std::mt19937 rng(1234);

    CHECK(typeMultiplier(Type::Water, Type::Fire) == 2.0);
    CHECK(typeMultiplier(Type::Fire, Type::Water) == 0.5);
    CHECK(typeMultiplier(Type::Normal, Type::Grass) == 1.0);
    for (const Species& s : allSpecies())
        CHECK(!s.moves.empty() && s.moves.size() <= 4);

    { // Levelling raises stats and carries damage over.
        Creature c(cinderpup(), 5);
        c.takeDamage(3);
        const int oldMax = c.maxHp();
        CHECK(c.gainXp(90) == 0);
        CHECK(c.gainXp(1) == 1);
        CHECK(c.level() == 6 && c.maxHp() > oldMax && c.hp() == c.maxHp() - 3);
        c.gainXp(100000000);
        CHECK(c.level() == Creature::MaxLevel && c.xpProgress() == 1.0);
    }
    { // A strong creature wins and gains XP; actions after the end do nothing.
        Party party{Creature(cinderpup(), 30)};
        Battle b(party, Creature(fluffowl(), 2), rng);
        while (b.outcome() == Outcome::Ongoing) b.fight(0);
        CHECK(b.outcome() == Outcome::Won);
        CHECK(party[0].xpProgress() > 0);
        CHECK(b.fight(0).empty() && b.run().empty() && b.tryCatch().empty());
    }
    { // Fainting sends out the next creature, then loses.
        Party party{Creature(fluffowl(), 1), Creature(cinderpup(), 1)};
        Battle b(party, Creature(cinderpup(), 60), rng);
        while (&b.player() == &party[0]) b.fight(0);
        CHECK(party[0].fainted() && !party[1].fainted() && b.outcome() == Outcome::Ongoing);
        while (b.outcome() == Outcome::Ongoing) b.fight(0);
        CHECK(b.outcome() == Outcome::Lost);
    }
    { // Fainted creatures are skipped at the start, and can't be swapped in.
        Party party{Creature(fluffowl(), 5), Creature(cinderpup(), 5)};
        party[0].takeDamage(999);
        Battle b(party, Creature(fluffowl(), 2), rng);
        CHECK(&b.player() == &party[1]);
        CHECK(b.swap().size() == 1 && &b.player() == &party[1]);
    }
    { // Catching adds to the party, up to the limit.
        Party party{Creature(cinderpup(), 50)};
        Battle b(party, Creature(fluffowl(), 2), rng);
        while (b.outcome() == Outcome::Ongoing) b.tryCatch();
        CHECK(b.outcome() == Outcome::Caught && party.size() == 2);

        Party full(Battle::MaxPartySize, Creature(cinderpup(), 50));
        Battle b2(full, Creature(fluffowl(), 2), rng);
        b2.tryCatch();
        CHECK(b2.outcome() == Outcome::Ongoing && full.size() == Battle::MaxPartySize);
    }
    { // A faster creature always escapes.
        Party party{Creature(cinderpup(), 50)};
        Battle b(party, Creature(fluffowl(), 2), rng);
        b.run();
        CHECK(b.outcome() == Outcome::Ran);
    }
    { // Balance: the starter should usually, but not always, beat early wild creatures.
        int wins = 0;
        const int n = 4000;
        for (int i = 0; i < n; ++i) {
            Party party{Creature(cinderpup(), 5)};
            Battle b(party, Creature(allSpecies()[i % 4], 2 + i % 3), rng);
            while (b.outcome() == Outcome::Ongoing) b.fight(1);
            wins += b.outcome() == Outcome::Won;
        }
        std::cout << "Starter win rate: " << 100.0 * wins / n << "%\n";
        CHECK(wins > n * 7 / 10);
    }

    std::cout << (failures ? "Some tests failed\n" : "All tests passed\n");
    return failures ? 1 : 0;
}
