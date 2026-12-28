#include "CreatureArt.h"

#include <QPainter>
#include <algorithm>

QColor typeColor(Type type) {
    switch (type) {
    case Type::Fire:   return QColor(232, 112, 56);
    case Type::Water:  return QColor(80, 144, 224);
    case Type::Grass:  return QColor(88, 176, 80);
    case Type::Normal: break;
    }
    return QColor(176, 152, 128);
}

QString typeName(Type type) {
    switch (type) {
    case Type::Fire:   return "FIRE";
    case Type::Water:  return "WATER";
    case Type::Grass:  return "GRASS";
    case Type::Normal: break;
    }
    return "NORMAL";
}

QFont pixelFont(int size) {
    QFont font("Consolas");
    font.setPixelSize(size);
    font.setBold(true);
    return font;
}

// The second look for each type, used by creatures from the woods.
static QColor woodsColor(Type type) {
    switch (type) {
    case Type::Fire:   return QColor(176, 68, 64);
    case Type::Water:  return QColor(56, 168, 168);
    case Type::Grass:  return QColor(124, 140, 68);
    case Type::Normal: break;
    }
    return QColor(160, 132, 196);
}

static void drawWoodsFeatures(QPainter* p, Type type) {
    switch (type) {
    case Type::Fire: // row of spikes
        p->drawPolygon(QPolygonF({{8, 18}, {9, 5}, {18, 11}}));
        p->drawPolygon(QPolygonF({{17, 12}, {24, -2}, {31, 12}}));
        p->drawPolygon(QPolygonF({{40, 18}, {39, 5}, {30, 11}}));
        break;
    case Type::Water: // side fins and crest
        p->drawPolygon(QPolygonF({{9, 20}, {-3, 14}, {0, 34}, {9, 32}}));
        p->drawPolygon(QPolygonF({{39, 20}, {51, 14}, {48, 34}, {39, 32}}));
        p->drawPolygon(QPolygonF({{18, 11}, {30, -1}, {31, 12}}));
        break;
    case Type::Grass: // wide shell
        p->drawEllipse(QRectF(-1, 4, 50, 36));
        break;
    case Type::Normal: // big wings and antennae
        p->drawEllipse(QRectF(-5, 8, 20, 17));
        p->drawEllipse(QRectF(33, 8, 20, 17));
        p->drawEllipse(QRectF(-1, 24, 14, 12));
        p->drawEllipse(QRectF(35, 24, 14, 12));
        p->drawPolygon(QPolygonF({{17, 11}, {13, -2}, {20, 10}}));
        p->drawPolygon(QPolygonF({{31, 11}, {35, -2}, {28, 10}}));
        break;
    }
}

void drawCreature(QPainter* p, const Species& species, QPointF topLeft, bool fromBehind) {
    const bool woods = species.look == 1;
    const bool evolved = species.look == 2; // the features of both other looks
    const QColor body = woods   ? woodsColor(species.type)
                      : evolved ? typeColor(species.type).darker(118)
                                : typeColor(species.type);
    p->save();
    p->translate(topLeft);
    p->setPen(Qt::NoPen);
    p->setBrush(QColor(0, 0, 0, 50));
    p->drawEllipse(QRectF(2, 40, 44, 9));

    p->setBrush(body.darker(125));
    if (woods || evolved)
        drawWoodsFeatures(p, species.type);
    if (!woods) switch (species.type) {
    case Type::Fire: // pointed ears
        p->drawPolygon(QPolygonF({{9, 20}, {11, 1}, {23, 12}}));
        p->drawPolygon(QPolygonF({{39, 20}, {37, 1}, {25, 12}}));
        break;
    case Type::Water: // droplet tip
        p->drawPolygon(QPolygonF({{14, 15}, {24, -2}, {34, 15}}));
        break;
    case Type::Grass: // leaves
        p->drawEllipse(QRectF(8, 1, 16, 9));
        p->drawEllipse(QRectF(24, 1, 16, 9));
        break;
    case Type::Normal: // wings
        p->drawEllipse(QRectF(-1, 20, 13, 18));
        p->drawEllipse(QRectF(36, 20, 13, 18));
        break;
    }

    p->drawEllipse(QRectF(10, 38, 12, 7));
    p->drawEllipse(QRectF(26, 38, 12, 7));
    p->setBrush(body);
    p->drawEllipse(QRectF(6, 8, 36, 35));

    if (evolved) { // golden crest
        p->setBrush(QColor(248, 208, 88));
        p->drawPolygon(QPolygonF({{24, 4}, {28, 9}, {24, 14}, {20, 9}}));
    }

    if (fromBehind) {
        p->setBrush(body.lighter(120));
        p->drawEllipse(QRectF(15, 14, 18, 8));
    } else {
        p->setBrush(body.lighter(145));
        p->drawEllipse(QRectF(14, 26, 20, 15));
        p->setBrush(Qt::white);
        p->drawEllipse(QRectF(13, 15, 9, 10));
        p->drawEllipse(QRectF(26, 15, 9, 10));
        p->setBrush(Qt::black);
        p->drawEllipse(QRectF(15, 18, 5, 6));
        p->drawEllipse(QRectF(28, 18, 5, 6));
    }
    p->restore();
}

void drawBar(QPainter* p, const QRectF& r, double fraction, const QColor& color) {
    p->fillRect(r, QColor(72, 72, 72));
    p->fillRect(QRectF(r.x(), r.y(), r.width() * std::clamp(fraction, 0.0, 1.0), r.height()), color);
}

void drawHpBar(QPainter* p, const QRectF& r, double fraction) {
    const QColor color = fraction > 0.5 ? QColor(72, 192, 80)
                       : fraction > 0.2 ? QColor(232, 184, 48) : QColor(224, 64, 56);
    drawBar(p, r, fraction, color);
}

void drawMessageBox(QPainter* p, const QString& text) {
    p->setPen(QPen(QColor(200, 168, 88), 2));
    p->setBrush(QColor(40, 56, 80));
    p->drawRoundedRect(QRectF(2, 115, 236, 43), 3, 3);
    p->setFont(pixelFont(11));
    if (text.isEmpty())
        return;
    p->setPen(Qt::white);
    p->drawText(QRectF(10, 119, 212, 38), Qt::TextWordWrap, text);
    p->setPen(Qt::NoPen);
    p->setBrush(Qt::white);
    p->drawPolygon(QPolygonF({{224, 147}, {231, 147}, {227.5, 152}}));
}
