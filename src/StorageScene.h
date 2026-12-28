#pragma once

#include "Battle.h"
#include "MenuScene.h"

// Moves creatures between the party and storage. Opened at heal pads.
class StorageScene : public MenuScene {
public:
    StorageScene(Party& party, Party& storage, QObject* parent = nullptr);

    void handleKey(int key) override;

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    struct Slot {
        int column; // 0: party, 1: storage
        int row;
    };

    Party& list(int column) const { return column == 0 ? m_party : m_storage; }
    int slotCount(int column) const; // including one empty slot, if there is room
    bool filled(Slot slot) const { return slot.row < int(list(slot.column).size()); }
    void confirm();

    Party& m_party;
    Party& m_storage;
    Slot m_cursor{0, 0};
    Slot m_picked{-1, 0}; // column -1: nothing picked
};
