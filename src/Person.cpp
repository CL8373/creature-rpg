#include "Person.h"
#include "TileMap.h"

#include <QPainter>

QPoint directionOffset(Direction dir) {
    switch (dir) {
    case Direction::Up:    return {0, -1};
    case Direction::Down:  return {0, 1};
    case Direction::Left:  return {-1, 0};
    case Direction::Right: return {1, 0};
    }
    return {};
}

Direction opposite(Direction dir) {
    switch (dir) {
    case Direction::Up:    return Direction::Down;
    case Direction::Down:  return Direction::Up;
    case Direction::Left:  return Direction::Right;
    case Direction::Right: return Direction::Left;
    }
    return dir;
}

void drawPerson(QPainter* painter, Direction facing, qreal bob, const QColor& shirt,
                const QColor& cap) {
    const int s = TileMap::TileSize;
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);

    // Shadow
    painter->setBrush(QColor(0, 0, 0, 60));
    painter->drawEllipse(QRectF(3, s - 4, s - 6, 4));

    // Body
    painter->setBrush(shirt);
    painter->drawRoundedRect(QRectF(4, 6 + bob, s - 8, s - 8), 2, 2);

    // Head
    painter->setBrush(QColor(250, 215, 180));
    painter->drawEllipse(QRectF(4, -3 + bob, s - 8, 10));

    // Cap
    painter->setBrush(cap);
    painter->drawChord(QRectF(4, -4 + bob, s - 8, 8), 0, 180 * 16);

    // Eyes show which way we're facing.
    painter->setBrush(Qt::black);
    const qreal ey = 2 + bob;
    switch (facing) {
    case Direction::Down:
        painter->drawRect(QRectF(6, ey, 1.5, 2));
        painter->drawRect(QRectF(s - 7.5, ey, 1.5, 2));
        break;
    case Direction::Left:
        painter->drawRect(QRectF(5, ey, 1.5, 2));
        break;
    case Direction::Right:
        painter->drawRect(QRectF(s - 6.5, ey, 1.5, 2));
        break;
    case Direction::Up:
        break; // back of head
    }
}
