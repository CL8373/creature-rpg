#include "TileMap.h"

#include <QPainter>
#include <QStyleOptionGraphicsItem>

static const QColor kDirt(184, 158, 128);

TileMap::TileMap(const QStringList& rows) {
    m_height = rows.size();
    m_width = m_height > 0 ? rows.first().size() : 0;
    m_tiles.reserve(m_width * m_height);

    for (const QString& row : rows) {
        for (int x = 0; x < m_width; ++x) {
            const QChar c = x < row.size() ? row.at(x) : QChar('.');
            switch (c.toLatin1()) {
            case '"': m_tiles.append(Tile::TallGrass); break;
            case '=': m_tiles.append(Tile::Path); break;
            case 'T': m_tiles.append(Tile::Tree); break;
            case '~': m_tiles.append(Tile::Water); break;
            case '+': m_tiles.append(Tile::HealPad); break;
            case 'R': m_tiles.append(Tile::Rock); break;
            case ',': m_tiles.append(Tile::Dirt); break;
            case ';': m_tiles.append(Tile::Scrub); break;
            default:  m_tiles.append(Tile::Grass); break;
            }
        }
    }
}

Tile TileMap::tileAt(int x, int y) const {
    if (x < 0 || y < 0 || x >= m_width || y >= m_height)
        return Tile::Tree; // treat out-of-bounds as solid
    return m_tiles.at(y * m_width + x);
}

bool TileMap::isWalkable(int x, int y) const {
    const Tile t = tileAt(x, y);
    return t != Tile::Tree && t != Tile::Water && t != Tile::Rock && !m_obstacles.contains(QPoint(x, y));
}

bool TileMap::hasWildCreatures(int x, int y) const {
    const Tile t = tileAt(x, y);
    return t == Tile::TallGrass || t == Tile::Scrub;
}

QRectF TileMap::boundingRect() const {
    return QRectF(0, 0, m_width * TileSize, m_height * TileSize);
}

void TileMap::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget*) {
    // Only draw tiles that are visible on screen.
    const QRectF visible = option->exposedRect;
    const int x0 = qMax(0, int(visible.left()) / TileSize);
    const int y0 = qMax(0, int(visible.top()) / TileSize);
    const int x1 = qMin(m_width - 1, int(visible.right()) / TileSize);
    const int y1 = qMin(m_height - 1, int(visible.bottom()) / TileSize);

    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            const QRectF r(x * TileSize, y * TileSize, TileSize, TileSize);

            // Placeholder art: swap these for sprite-sheet draws later.
            switch (tileAt(x, y)) {
            case Tile::Grass:
                painter->fillRect(r, QColor(120, 200, 100));
                break;
            case Tile::TallGrass:
                painter->fillRect(r, QColor(120, 200, 100));
                painter->setPen(QPen(QColor(40, 130, 50), 1.5));
                for (int i = 0; i < 3; ++i) {
                    const qreal bx = r.left() + 3 + i * 5;
                    painter->drawLine(QPointF(bx, r.bottom() - 2), QPointF(bx + 1, r.top() + 5));
                }
                break;
            case Tile::Path:
                painter->fillRect(r, QColor(222, 196, 140));
                break;
            case Tile::Dirt:
                painter->fillRect(r, kDirt);
                break;
            case Tile::Scrub:
                painter->fillRect(r, kDirt);
                painter->setPen(QPen(QColor(110, 104, 48), 1.5));
                for (int i = 0; i < 3; ++i) {
                    const qreal bx = r.left() + 3 + i * 5;
                    painter->drawLine(QPointF(bx, r.bottom() - 2), QPointF(bx - 1.5, r.top() + 6));
                    painter->drawLine(QPointF(bx, r.bottom() - 2), QPointF(bx + 1.5, r.top() + 6));
                }
                break;
            case Tile::Rock:
                painter->fillRect(r, kDirt);
                painter->setPen(Qt::NoPen);
                painter->setBrush(QColor(104, 100, 108));
                painter->drawPolygon(QPolygonF({r.topLeft() + QPointF(0, 15), r.topLeft() + QPointF(2, 5),
                                                r.topLeft() + QPointF(8, 0), r.topLeft() + QPointF(14, 4),
                                                r.topLeft() + QPointF(16, 15)}));
                painter->setBrush(QColor(144, 140, 148));
                painter->drawPolygon(QPolygonF({r.topLeft() + QPointF(3, 8), r.topLeft() + QPointF(4, 5),
                                                r.topLeft() + QPointF(8, 2), r.topLeft() + QPointF(9, 7)}));
                break;
            case Tile::HealPad:
                painter->fillRect(r, QColor(240, 240, 245));
                painter->fillRect(QRectF(r.left() + 6, r.top() + 3, 4, 10), QColor(230, 80, 100));
                painter->fillRect(QRectF(r.left() + 3, r.top() + 6, 10, 4), QColor(230, 80, 100));
                break;
            case Tile::Tree:
                painter->fillRect(r, QColor(120, 200, 100));
                painter->setPen(Qt::NoPen);
                painter->setBrush(QColor(110, 70, 40));
                painter->drawRect(QRectF(r.center().x() - 2, r.top() + 10, 4, 6));
                painter->setBrush(QColor(30, 110, 50));
                painter->drawEllipse(QRectF(r.left() + 1, r.top() + 1, 14, 11));
                break;
            case Tile::Water:
                painter->fillRect(r, QColor(70, 140, 220));
                painter->setPen(QPen(QColor(170, 210, 250), 1));
                painter->drawLine(QPointF(r.left() + 3, r.top() + 6), QPointF(r.left() + 8, r.top() + 6));
                painter->drawLine(QPointF(r.left() + 8, r.top() + 11), QPointF(r.left() + 13, r.top() + 11));
                break;
            }
        }
    }
}
