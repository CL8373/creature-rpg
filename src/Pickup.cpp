#include "Pickup.h"
#include "TileMap.h"

#include <QPainter>
#include <QStringList>

const std::vector<PickupInfo>& allPickups() {
    // Keep these out of trainers' sight: being spotted comes first.
    static const std::vector<PickupInfo> pickups = {
        {"northeast", "meadow", QPoint(23, 1), {0, 2}},
        {"southwest", "meadow", QPoint(1, 11), {3, 0}},
        {"southeast", "meadow", QPoint(23, 13), {4, 2}},
        {"woods-northeast", "woods", QPoint(28, 1), {0, 3}},
        {"woods-lakeside", "woods", QPoint(27, 8), {2, 2}},
        {"woods-southwest", "woods", QPoint(1, 18), {4, 0}},
        {"woods-southeast", "woods", QPoint(28, 18), {5, 3}},
        {"mountain-northeast", "mountain", QPoint(26, 1), {0, 4}},
        {"mountain-west", "mountain", QPoint(1, 10), {4, 1}},
        {"mountain-east", "mountain", QPoint(26, 16), {0, 5}},
        {"mountain-southwest", "mountain", QPoint(1, 18), {5, 2}},
        {"mountain-southeast", "mountain", QPoint(26, 22), {6, 5}},
    };
    return pickups;
}

QString describeItems(const Bag& items) {
    QStringList parts;
    if (items.potions > 0)
        parts << QString("%1 potion%2").arg(items.potions).arg(items.potions == 1 ? "" : "s");
    if (items.orbs > 0)
        parts << QString("%1 capture orb%2").arg(items.orbs).arg(items.orbs == 1 ? "" : "s");
    return parts.join(" and ");
}

Pickup::Pickup(const PickupInfo& info) : m_info(info) {
    setZValue(5); // above the map, below people
    setPos(info.tile * TileMap::TileSize);
}

QRectF Pickup::boundingRect() const {
    return QRectF(0, 0, TileMap::TileSize, TileMap::TileSize);
}

void Pickup::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    // Placeholder art: a small tied pouch.
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 60));
    painter->drawEllipse(QRectF(3, 11, 10, 4));
    painter->setBrush(QColor(170, 110, 60));
    painter->drawEllipse(QRectF(3, 5, 10, 9));
    painter->drawPolygon(QPolygonF({{5, 2}, {11, 2}, {8, 7}}));
    painter->setBrush(QColor(248, 208, 88));
    painter->drawRect(QRectF(5.5, 4.5, 5, 1.5));
}
