#pragma once

#include <QGraphicsItem>
#include <QStringList>
#include <QVector>

// Tile types. Later this will come from Tiled JSON exports instead of strings.
enum class Tile { Grass, TallGrass, Path, Tree, Water, HealPad, Rock, Dirt, Scrub };

class TileMap : public QGraphicsItem {
public:
    static constexpr int TileSize = 16; // pixels per tile (GBA-style)

    // Legend:  '.' grass   '"' tall grass   '=' path   'T' tree   '~' water   '+' heal pad
    //          'R' rock   ',' dirt   ';' scrub (tall grass on the mountain)
    explicit TileMap(const QStringList& rows);

    int width() const { return m_width; }
    int height() const { return m_height; }

    Tile tileAt(int x, int y) const;
    bool isWalkable(int x, int y) const;
    bool hasWildCreatures(int x, int y) const; // tall grass or scrub
    // Tiles blocked by people.
    void addObstacle(QPoint tile) { m_obstacles.append(tile); }
    void removeObstacle(QPoint tile) { m_obstacles.removeOne(tile); }

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

private:
    int m_width = 0;
    int m_height = 0;
    QVector<Tile> m_tiles;
    QVector<QPoint> m_obstacles;
};
