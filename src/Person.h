#pragma once

#include <QColor>
#include <QPoint>

class QPainter;

enum class Direction { Down, Up, Left, Right };

QPoint directionOffset(Direction dir);
Direction opposite(Direction dir);

// Placeholder art for the player and other characters, drawn in one tile:
// replace with a sprite sheet (4 directions x 3 frames).
void drawPerson(QPainter* painter, Direction facing, qreal bob, const QColor& shirt,
                const QColor& cap);
