#pragma once

#include <QGraphicsItem>
#include <QPoint>

class TileMap;

enum class Direction { Down, Up, Left, Right };

// The player moves one tile at a time. Logical position is in tile
// coordinates; the drawn position slides smoothly between tiles.
class Player : public QGraphicsItem {
public:
    explicit Player(const TileMap* map, QPoint startTile);

    QPoint tile() const { return m_tile; }
    Direction facing() const { return m_facing; }
    bool isMoving() const { return m_moving; }

    // Try to start a step. Returns false if blocked or already moving.
    bool tryMove(Direction dir);

    // Jump straight to a tile, cancelling any step in progress.
    void placeAt(QPoint tile);

    // Advance the walking animation. dt is in seconds.
    // Returns true on the frame the player arrives on a new tile.
    bool step(double dt);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

private:
    void syncPixelPos();

    const TileMap* m_map;
    QPoint m_tile;        // where the player is (or is heading to)
    QPoint m_fromTile;    // where the current step started
    Direction m_facing = Direction::Down;
    bool m_moving = false;
    double m_progress = 0.0; // 0..1 through the current step

    static constexpr double StepsPerSecond = 4.0;
};
