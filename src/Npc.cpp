#include "Npc.h"
#include "CreatureArt.h"
#include "TileMap.h"

#include <QPainter>

const std::vector<NpcInfo>& allNpcs() {
    static const std::vector<NpcInfo> npcs = {
        {"wren", "Wren", "meadow", QPoint(10, 7), Direction::Up,
         QColor(150, 110, 170), QColor(210, 210, 215),
         {"Wren: Trainers down the path will challenge you if they spot you.",
          "Wren: Catch a friend in the west grass first, and heal on the pad!"},
         {}, {}, {}},
        {"mika", "Mika", "meadow", QPoint(16, 9), Direction::Right,
         QColor(230, 150, 50), QColor(60, 130, 90),
         {"Mika: Hey, you! Our eyes met, so let's battle!"},
         {{"Fluffowl", 3}, {"Thornling", 4}},
         {"Mika: Aww, you're good!"},
         {"Mika: I'm going to train in the grass until I can beat you."},
         {2, 1}},
        {"bram", "Bram", "meadow", QPoint(19, 11), Direction::Up,
         QColor(70, 150, 150), QColor(90, 60, 40),
         {"Bram: The creatures in this grass are tough. So are mine!"},
         {{"Puddlet", 6}, {"Cinderpup", 6}},
         {"Bram: Washed out and burned up..."},
         {"Bram: Have you met Sol, at the end of the path?"},
         {3, 2}},
        {"sol", "Captain Sol", "meadow", QPoint(17, 13), Direction::Up,
         QColor(60, 60, 70), QColor(240, 200, 70),
         {"Captain Sol: Few make it to the end of this path.",
          "Captain Sol: Show me what you've learned!"},
         {{"Fluffowl", 8}, {"Puddlet", 8}, {"Cinderpup", 9}},
         {"Captain Sol: Magnificent! You're ready for the woods. Go on through!"},
         {"Captain Sol: Look for Fern in the woods. There is a heal pad nearby."},
         {5, 3},
         {QPoint(16, 13), QPoint(18, 13)}},

        {"fern", "Fern", "woods", QPoint(13, 3), Direction::Right,
         QColor(90, 110, 190), QColor(200, 120, 60),
         {"Fern: Welcome to the Whispering Woods! There's a heal pad nearby.",
          "Fern: If your team faints, you'll wake up at the last pad you used."},
         {}, {}, {}},
        {"tess", "Ranger Tess", "woods", QPoint(7, 9), Direction::Left,
         QColor(120, 90, 60), QColor(70, 110, 60),
         {"Ranger Tess: Halt! Only strong trainers walk these woods."},
         {{"Mossback", 9}, {"Glimmoth", 10}},
         {"Ranger Tess: All right, you may pass."},
         {"Ranger Tess: Mossbacks are slow but sturdy. Bring fire!"},
         {3, 3}},
        {"odo", "Odo", "woods", QPoint(15, 11), Direction::Down,
         QColor(200, 90, 90), QColor(50, 60, 110),
         {"Odo: I've been fishing all day. Look what I caught!"},
         {{"Ripplefin", 11}, {"Ripplefin", 11}, {"Magmole", 12}},
         {"Odo: The Magmole was a surprise to me too."},
         {"Odo: The lake is calm today."},
         {3, 3}},
        {"vesna", "Elder Vesna", "woods", QPoint(22, 18), Direction::Up,
         QColor(230, 230, 235), QColor(120, 60, 140),
         {"Elder Vesna: The woods whispered that you were coming.",
          "Elder Vesna: Let us see if they were right about you."},
         {{"Glimmoth", 16}, {"Ripplefin", 17}, {"Magmole", 17}, {"Mossback", 18}},
         {"Elder Vesna: They were right. The mountain is ready for you."},
         {"Elder Vesna: Water and grass will serve you well against rock."},
         {10, 5},
         {QPoint(21, 18), QPoint(23, 18)}},

        {"bo", "Bo", "mountain", QPoint(13, 2), Direction::Right,
         QColor(210, 180, 70), QColor(80, 100, 160),
         {"Bo: Welcome to Cragtop Mountain! The heal pad is right behind you.",
          "Bo: Champion Aurel waits at the far end. Nobody has beaten Aurel yet!"},
         {}, {}, {}},
        {"dunn", "Hiker Dunn", "mountain", QPoint(6, 7), Direction::Left,
         QColor(150, 70, 60), QColor(70, 80, 60),
         {"Hiker Dunn: Watch your step! My team is solid as rock."},
         {{"Pebblit", 19}, {"Magmole", 20}, {"Pebblit", 21}},
         {"Hiker Dunn: Crumbled to gravel..."},
         {"Hiker Dunn: Normal moves barely scratch rock types."},
         {4, 3}},
        {"skye", "Skye", "mountain", QPoint(16, 8), Direction::Down,
         QColor(110, 160, 220), QColor(240, 240, 245),
         {"Skye: The wind told me you'd pass by. Let's fly!"},
         {{"Stormowl", 20}, {"Skyrill", 20}, {"Emberwing", 21}},
         {"Skye: Grounded! Nicely done."},
         {"Skye: There's another heal pad past the next ridge."},
         {4, 4}},
        {"ines", "Ranger Ines", "mountain", QPoint(24, 13), Direction::Left,
         QColor(70, 120, 90), QColor(230, 130, 60),
         {"Ranger Ines: Only the best go further. Prove you're one of them."},
         {{"Bramblehorn", 22}, {"Icicub", 22}, {"Pyrehound", 23}},
         {"Ranger Ines: No doubt about it. You belong up here."},
         {"Ranger Ines: Rest at the heal pad before you face Aurel."},
         {5, 5}},
        {"aurel", "Champion Aurel", "mountain", QPoint(14, 20), Direction::Left,
         QColor(245, 240, 220), QColor(220, 60, 70),
         {"Champion Aurel: So you made it. I've waited a long time for this.",
          "Champion Aurel: Give me everything you've got!"},
         {{"Lunamoth", 22}, {"Tidalisk", 23}, {"Volcanox", 23}, {"Elderback", 23}, {"Bouldergon", 24}},
         {"Champion Aurel: Incredible... The title is yours, Champion!"},
         {"Champion Aurel: Look at that view, Champion. You earned it."},
         {15, 10},
         {},
         true},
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
    moveTo(info.tile);
}

void Npc::moveTo(QPoint tile) {
    m_tile = tile;
    setZValue(10 + tile.y()); // same rule as Player
    setPos(tile * TileMap::TileSize);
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
