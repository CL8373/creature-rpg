#include "Npc.h"
#include "CreatureArt.h"
#include "TileMap.h"

#include <QPainter>

const std::vector<NpcInfo>& allNpcs() {
    static const std::vector<NpcInfo> npcs = {
        {"wren", "Wren", QPoint(10, 7), Direction::Up,
         QColor(150, 110, 170), QColor(210, 210, 215),
         {"Wren: Trainers down the path will challenge you if they spot you.",
          "Wren: Catch a friend or two in the west grass first, and heal on the pad!"},
         {}, {}, {}},
        {"mika", "Mika", QPoint(16, 9), Direction::Right,
         QColor(230, 150, 50), QColor(60, 130, 90),
         {"Mika: Hey, you! Our eyes met, so let's battle!"},
         {{"Fluffowl", 3}, {"Thornling", 4}},
         {"Mika: Aww, you're good!"},
         {"Mika: I'm going to train in the grass until I can beat you."},
         {2, 1}},
        {"bram", "Bram", QPoint(19, 11), Direction::Up,
         QColor(70, 150, 150), QColor(90, 60, 40),
         {"Bram: The creatures in this grass are tough. So are mine!"},
         {{"Puddlet", 6}, {"Cinderpup", 6}},
         {"Bram: Washed out and burned up..."},
         {"Bram: Have you met Sol, at the end of the path?"},
         {3, 2}},
        {"sol", "Captain Sol", QPoint(17, 13), Direction::Up,
         QColor(60, 60, 70), QColor(240, 200, 70),
         {"Captain Sol: Few make it to the end of this path.",
          "Captain Sol: Show me what you've learned!"},
         {{"Fluffowl", 8}, {"Puddlet", 8}, {"Cinderpup", 9}},
         {"Captain Sol: Magnificent! You're the best trainer around here."},
         {"Captain Sol: One day this path will lead further. Be ready."},
         {5, 3}},
    };
    return npcs;
}

Party NpcInfo::makeParty() const {
    Party result;
    for (const Member& m : party) {
        if (const Species* species = findSpecies(m.species))
            result.emplace_back(*species, m.level);
    }
    return result;
}

Npc::Npc(const NpcInfo& info) : m_info(info), m_facing(info.facing) {
    setZValue(10 + info.tile.y()); // same rule as Player
    setPos(info.tile * TileMap::TileSize);
}

void Npc::face(Direction dir) {
    m_facing = dir;
    update();
}

void Npc::setAlert(bool alert) {
    m_alert = alert;
    update();
}

QRectF Npc::boundingRect() const {
    return QRectF(0, -18, TileMap::TileSize, TileMap::TileSize + 18);
}

void Npc::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    drawPerson(painter, m_facing, 0, m_info.shirt, m_info.cap);
    if (m_alert) {
        painter->setBrush(Qt::white);
        painter->drawRoundedRect(QRectF(3, -17, 10, 11), 3, 3);
        painter->setPen(QColor(210, 40, 40));
        painter->setFont(pixelFont(10));
        painter->drawText(QRectF(3, -17, 10, 11), Qt::AlignCenter, "!");
    }
}
