#pragma once

// The player's items. The defaults are what a new game starts with.
struct Bag {
    static constexpr int PotionHeal = 20; // HP restored per potion

    int orbs = 5;
    int potions = 3;

    void add(const Bag& other) {
        orbs += other.orbs;
        potions += other.potions;
    }
    bool empty() const { return orbs == 0 && potions == 0; }
};
