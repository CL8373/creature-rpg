#pragma once

#include "Battle.h"
#include "MenuScene.h"

// Shows the party and lets the player reorder it and use potions. The first
// healthy creature is the one sent into battle.
class PartyScene : public MenuScene {
public:
    PartyScene(Party& party, Bag& bag, QObject* parent = nullptr);

    void handleKey(int key) override;

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    void confirm();
    void usePotion();

    Party& m_party;
    Bag& m_bag;
    int m_cursor = 0;
    int m_picked = -1; // creature being moved, or -1
};
