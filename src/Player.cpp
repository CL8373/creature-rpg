#include "Player.h"
#include "TileMap.h"

#include <QPainter>

Player::Player(const TileMap* map, QPoint startTile)
    : m_map(map), m_tile(startTile), m_fromTile(startTile) {
    setZValue(10); // draw above the map
    syncPixelPos();
}

bool Player::tryMove(Direction dir) {
    if (m_moving)
        return false;

    m_facing = dir; // always turn, even if the step is blocked
    update(); // schedule a repaint

    QPoint target = m_tile;
    switch (dir) {
    case Direction::Up:    target.ry() -= 1; break;
    case Direction::Down:  target.ry() += 1; break;
    case Direction::Left:  target.rx() -= 1; break;
    case Direction::Right: target.rx() += 1; break;
    }

    if (!m_map->isWalkable(target.x(), target.y()))
        return false;

    m_fromTile = m_tile;
    m_tile = target;
    m_progress = 0.0;
    m_moving = true;
    return true;
}

void Player::placeAt(QPoint tile) {
    m_tile = m_fromTile = tile;
    m_moving = false;
    m_facing = Direction::Down;
    syncPixelPos();
    update();
}

bool Player::step(double dt) {
    if (!m_moving)
        return false;

    m_progress += dt * StepsPerSecond;
    if (m_progress >= 1.0) {
        m_progress = 1.0;
        m_moving = false;
    }
    syncPixelPos();
    return !m_moving; // just arrived
}

void Player::syncPixelPos() {
    const double t = m_moving ? m_progress : 1.0;
    const double x = m_fromTile.x() + (m_tile.x() - m_fromTile.x()) * t;
    const double y = m_fromTile.y() + (m_tile.y() - m_fromTile.y()) * t;
    setPos(x * TileMap::TileSize, y * TileMap::TileSize);
}

QRectF Player::boundingRect() const {
    return QRectF(0, -4, TileMap::TileSize, TileMap::TileSize + 4);
}

void Player::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    // Placeholder character: replace with a sprite sheet (4 directions x 3 frames).
    const int s = TileMap::TileSize;
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);

    // Small bob while walking.
    const qreal bob = (m_moving && m_progress > 0.25 && m_progress < 0.75) ? -1.0 : 0.0;

    // Shadow
    painter->setBrush(QColor(0, 0, 0, 60));
    painter->drawEllipse(QRectF(3, s - 4, s - 6, 4));

    // Body
    painter->setBrush(QColor(40, 80, 200));
    painter->drawRoundedRect(QRectF(4, 6 + bob, s - 8, s - 8), 2, 2);

    // Head
    painter->setBrush(QColor(250, 215, 180));
    painter->drawEllipse(QRectF(4, -3 + bob, s - 8, 10));

    // Cap
    painter->setBrush(QColor(210, 40, 40));
    painter->drawChord(QRectF(4, -4 + bob, s - 8, 8), 0, 180 * 16);

    // Eyes show which way we're facing.
    painter->setBrush(Qt::black);
    const qreal ey = 2 + bob;
    switch (m_facing) {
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
