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
    Bag bag{1000, 1000};

    CHECK(typeMultiplier(Type::Water, Type::Fire) == 2.0);
    CHECK(typeMultiplier(Type::Fire, Type::Water) == 0.5);
    CHECK(typeMultiplier(Type::Normal, Type::Grass) == 1.0);
    CHECK(typeMultiplier(Type::Grass, Type::Fire) == 0.5);
    CHECK(typeMultiplier(Type::Grass, Type::Rock) == 2.0);
    CHECK(typeMultiplier(Type::Rock, Type::Fire) == 2.0);
    CHECK(typeMultiplier(Type::Normal, Type::Rock) == 0.5);
    for (const Species& s : allSpecies())
    {
        CHECK(!Creature(s, 1).moves().empty());
        CHECK(Creature(s, 100).moves().size() <= Creature::MaxMoves);
        for (std::size_t i = 1; i < s.learnset.size(); ++i)
            CHECK(s.learnset[i - 1].level <= s.learnset[i].level);
        CHECK(s.evolvesInto.empty() || (findSpecies(s.evolvesInto) && s.evolveLevel > 1));
    }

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
    { // Moves are learned by level; the oldest are dropped past four.
        CHECK(Creature(cinderpup(), 6).moves().size() == 2);
        CHECK(Creature(cinderpup(), 7).moves().back().name == "Flare Rush");
        const auto late = Creature(*findSpecies("Pyrehound"), 16).moves();
        CHECK(late.size() == 4 && late.front().name == "Ember" && late.back().name == "Inferno Fang");
    }
    { // Evolving keeps the level, XP and damage taken.
        Creature c(cinderpup(), 13);
        CHECK(!c.tryEvolve());
        c.gainXp(14 * 14 * 14 - c.xp());
        c.takeDamage(5);
        CHECK(c.tryEvolve() && c.name() == "Pyrehound" && c.level() == 14);
        CHECK(c.hp() == c.maxHp() - 5 && !c.tryEvolve());
    }
    { // Winning a battle can level up, evolve and teach moves, with text for each.
        Party party{Creature::restore(cinderpup(), 14 * 14 * 14 - 1, 999)};
        Battle b(party, bag, Creature(fluffowl(), 2), rng);
        std::string text;
        while (b.outcome() == Outcome::Ongoing)
            for (const BattleEvent& e : b.fight(0)) text += e.text + "\n";
        CHECK(party[0].name() == "Pyrehound");
        CHECK(text.find("Cinderpup evolved into Pyrehound!") != std::string::npos);

        Party young{Creature::restore(cinderpup(), 7 * 7 * 7 - 1, 999)};
        Battle b2(young, bag, Creature(fluffowl(), 1), rng);
        text.clear();
        while (b2.outcome() == Outcome::Ongoing)
            for (const BattleEvent& e : b2.fight(0)) text += e.text + "\n";
        CHECK(text.find("Cinderpup learned Flare Rush!") != std::string::npos);
    }
    { // A strong creature wins and gains XP; actions after the end do nothing.
        Party party{Creature(cinderpup(), 30)};
        Battle b(party, bag, Creature(fluffowl(), 2), rng);
        while (b.outcome() == Outcome::Ongoing) b.fight(0);
        CHECK(b.outcome() == Outcome::Won);
        CHECK(party[0].xpProgress() > 0);
        CHECK(b.fight(0).empty() && b.run().empty() && b.tryCatch().empty());
    }
    { // Fainting sends out the next creature, then loses.
        Party party{Creature(fluffowl(), 1), Creature(cinderpup(), 1)};
        Battle b(party, bag, Creature(cinderpup(), 60), rng);
        while (&b.player() == &party[0]) b.fight(0);
        CHECK(party[0].fainted() && !party[1].fainted() && b.outcome() == Outcome::Ongoing);
        while (b.outcome() == Outcome::Ongoing) b.fight(0);
        CHECK(b.outcome() == Outcome::Lost);
    }
    { // Fainted creatures are skipped at the start, and can't be swapped in.
        Party party{Creature(fluffowl(), 5), Creature(cinderpup(), 5)};
        party[0].takeDamage(999);
        Battle b(party, bag, Creature(fluffowl(), 2), rng);
        CHECK(&b.player() == &party[1]);
        CHECK(b.swap().size() == 1 && &b.player() == &party[1]);
    }
    { // Catching adds to the party, up to the limit.
        Party party{Creature(cinderpup(), 50)};
        Battle b(party, bag, Creature(fluffowl(), 2), rng);
        while (b.outcome() == Outcome::Ongoing) b.tryCatch();
        CHECK(b.outcome() == Outcome::Caught && party.size() == 2);

        Party full(Battle::MaxPartySize, Creature(cinderpup(), 50));
        Battle b2(full, bag, Creature(fluffowl(), 2), rng);
        while (b2.outcome() == Outcome::Ongoing) b2.tryCatch();
        CHECK(b2.outcome() == Outcome::Caught && full.size() == Battle::MaxPartySize);
        const auto stored = b2.takeForStorage();
        CHECK(stored && stored->name() == "Fluffowl" && !b2.takeForStorage());
        CHECK(!b.takeForStorage());
    }
    { // A faster creature always escapes.
        Party party{Creature(cinderpup(), 50)};
        Battle b(party, bag, Creature(fluffowl(), 2), rng);
        b.run();
        CHECK(b.outcome() == Outcome::Ran);
    }
    { // Trainer battles: no catching or running, every foe must be beaten.
        Party party{Creature(cinderpup(), 30)};
        Battle b(party, bag, Party{Creature(fluffowl(), 2), Creature(cinderpup(), 3)}, "Mika", rng);
        CHECK(b.tryCatch().size() == 1 && b.run().size() == 1);
        CHECK(b.outcome() == Outcome::Ongoing && party.size() == 1);
        CHECK(party[0].hp() == party[0].maxHp()); // refusing doesn't cost a turn
        CHECK(b.foesSeen() == std::vector<std::string>{"Fluffowl"});
        while (b.foe().name() == "Fluffowl") b.fight(0);
        CHECK(b.foesSeen().size() == 2);
        CHECK(b.outcome() == Outcome::Ongoing && !b.foe().fainted());
        while (b.outcome() == Outcome::Ongoing) b.fight(0);
        CHECK(b.outcome() == Outcome::Won && b.foe().name() == "Cinderpup");
    }
    { // Orbs are used up, and refused actions cost nothing.
        Bag small{1, 0};
        Party party(Battle::MaxPartySize, Creature(cinderpup(), 50));
        Battle trainer(party, small, Party{Creature(fluffowl(), 2)}, "Mika", rng);
        trainer.tryCatch();
        CHECK(small.orbs == 1);
        party.resize(1, party[0]);
        Battle b(party, small, Creature(fluffowl(), 2), rng);
        b.tryCatch();
        CHECK(small.orbs == 0);
        if (b.outcome() == Outcome::Ongoing) {
            CHECK(b.tryCatch().size() == 1);
            CHECK(small.orbs == 0 && b.outcome() == Outcome::Ongoing);
        }
    }
    { // Potions heal, up to the maximum, and only when needed.
        Bag small{0, 2};
        Party party{Creature(cinderpup(), 50)};
        Battle b(party, small, Creature(fluffowl(), 1), rng);
        CHECK(b.usePotion().size() == 1 && small.potions == 2);
        party[0].takeDamage(50);
        const int before = party[0].hp();
        b.usePotion(); // the level 1 foe then hits back for a few HP at most
        CHECK(small.potions == 1 && party[0].hp() > before + 10 && party[0].hp() <= before + 20);
        Creature c(cinderpup(), 5);
        c.takeDamage(1);
        c.heal(Bag::PotionHeal);
        CHECK(c.hp() == c.maxHp());
    }
    { // Beating wild creatures sometimes gives items; beating trainers doesn't.
        Bag wildBag{0, 0}, trainerBag{0, 0};
        for (int i = 0; i < 200; ++i) {
            Party party{Creature(cinderpup(), 50)};
            Battle w(party, wildBag, Creature(fluffowl(), 1), rng);
            while (w.outcome() == Outcome::Ongoing) w.fight(0);
            Battle t(party, trainerBag, Party{Creature(fluffowl(), 1)}, "Mika", rng);
            while (t.outcome() == Outcome::Ongoing) t.fight(0);
        }
        CHECK(wildBag.orbs > 30 && wildBag.orbs < 90);
        CHECK(wildBag.potions > 10 && wildBag.potions < 60);
        CHECK(trainerBag.empty());
    }
    { // Balance: the starter should usually, but not always, beat early wild creatures.
        int wins = 0;
        const int n = 4000;
        for (int i = 0; i < n; ++i) {
            Party party{Creature(cinderpup(), 5)};
            Battle b(party, bag, Creature(allSpecies()[i % 4], 2 + i % 3), rng);
            while (b.outcome() == Outcome::Ongoing) b.fight(1);
            wins += b.outcome() == Outcome::Won;
        }
        std::cout << "Starter win rate: " << 100.0 * wins / n << "%\n";
        CHECK(wins > n * 7 / 10);
    }

    std::cout << (failures ? "Some tests failed\n" : "All tests passed\n");
    return failures ? 1 : 0;
}
