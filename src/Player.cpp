#include "Player.h"
#include "TileMap.h"

#include <QPainter>

Player::Player(const TileMap* map, QPoint startTile)
    : m_map(map), m_tile(startTile), m_fromTile(startTile) {
    syncPixelPos();
}

bool Player::tryMove(Direction dir) {
    if (m_moving)
        return false;

    m_facing = dir; // always turn, even if the step is blocked
    update(); // schedule a repaint

    const QPoint target = m_tile + directionOffset(dir);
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
    setZValue(10 + y); // above the map; people lower down are in front
}

QRectF Player::boundingRect() const {
    return QRectF(0, -4, TileMap::TileSize, TileMap::TileSize + 4);
}

void Player::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    // Small bob while walking.
    const qreal bob = (m_moving && m_progress > 0.25 && m_progress < 0.75) ? -1.0 : 0.0;
    drawPerson(painter, m_facing, bob, QColor(40, 80, 200), QColor(210, 40, 40));
}
