#include "CreatureArt.h"

#include <QPainter>
#include <algorithm>

QColor typeColor(Type type) {
    switch (type) {
    case Type::Fire:   return QColor(232, 112, 56);
    case Type::Water:  return QColor(80, 144, 224);
    case Type::Grass:  return QColor(88, 176, 80);
    case Type::Rock:   return QColor(124, 128, 148);
    case Type::Normal: break;
    }
    return QColor(176, 152, 128);
}

QString typeName(Type type) {
    switch (type) {
    case Type::Fire:   return "FIRE";
    case Type::Water:  return "WATER";
    case Type::Grass:  return "GRASS";
    case Type::Rock:   return "ROCK";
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
    case Type::Rock:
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
    case Type::Rock: // none in the woods
        break;
    }
}

// The third look, used by creatures from the mountain.
static QColor mountainColor(Type type) {
    switch (type) {
    case Type::Fire:   return QColor(240, 160, 56);
    case Type::Water:  return QColor(144, 200, 228);
    case Type::Normal: return QColor(136, 152, 208);
    case Type::Grass:
    case Type::Rock:   break;
    }
    return typeColor(type);
}

static void drawMountainFeatures(QPainter* p, Type type) {
    switch (type) {
    case Type::Fire: // pointed wings and a flame
        p->drawPolygon(QPolygonF({{9, 24}, {-8, 4}, {-4, 34}, {9, 34}}));
        p->drawPolygon(QPolygonF({{39, 24}, {56, 4}, {52, 34}, {39, 34}}));
        p->drawPolygon(QPolygonF({{16, 12}, {20, 0}, {24, 6}, {29, -3}, {32, 12}}));
        break;
    case Type::Water: // round ears and an ice shard
        p->drawEllipse(QRectF(5, 2, 13, 13));
        p->drawEllipse(QRectF(30, 2, 13, 13));
        p->drawPolygon(QPolygonF({{20, 10}, {24, -4}, {28, 10}}));
        break;
    case Type::Normal: // swept-back feathers
        p->drawPolygon(QPolygonF({{10, 18}, {-7, 10}, {-2, 20}, {-7, 24}, {0, 30}, {10, 32}}));
        p->drawPolygon(QPolygonF({{38, 18}, {55, 10}, {50, 20}, {55, 24}, {48, 30}, {38, 32}}));
        p->drawPolygon(QPolygonF({{19, 11}, {14, -2}, {25, 5}, {34, -3}, {30, 12}}));
        break;
    case Type::Rock: // jagged boulders
        p->drawPolygon(QPolygonF({{1, 40}, {-2, 24}, {6, 10}, {16, 4}, {20, 40}}));
        p->drawPolygon(QPolygonF({{47, 40}, {50, 24}, {42, 10}, {32, 4}, {28, 40}}));
        p->drawPolygon(QPolygonF({{14, 12}, {19, 1}, {29, 1}, {34, 12}}));
        break;
    case Type::Grass: // none on the mountain
        break;
    }
}

void drawCreature(QPainter* p, const Species& species, QPointF topLeft, bool fromBehind) {
    // Looks: 0 meadow, 1 woods, 3 mountain; and evolved: 2 meadow, 4 woods, 5 mountain.
    const int look = species.look;
    const bool evolved = look == 2 || look == 4 || look == 5;
    const bool mountain = look == 3 || look == 5;
    QColor body = mountain                 ? mountainColor(species.type)
                : look == 1 || look == 4 ? woodsColor(species.type)
                                           : typeColor(species.type);
    if (evolved)
        body = body.darker(118);
    p->save();
    p->translate(topLeft);
    p->setPen(Qt::NoPen);
    p->setBrush(QColor(0, 0, 0, 50));
    p->drawEllipse(QRectF(2, 40, 44, 9));

    p->setBrush(body.darker(125));
    if (mountain)
        drawMountainFeatures(p, species.type);
    else if (look != 0)
        drawWoodsFeatures(p, species.type);
    if (look == 0 || (evolved && !mountain)) switch (species.type) {
    case Type::Rock: // only on the mountain
        break;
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

void drawMessageBox(QPainter* p, const QString& text, bool arrow) {
    p->setPen(QPen(QColor(200, 168, 88), 2));
    p->setBrush(QColor(40, 56, 80));
    p->drawRoundedRect(QRectF(2, 115, 236, 43), 3, 3);
    p->setFont(pixelFont(11));
    if (text.isEmpty())
        return;
    p->setPen(Qt::white);
    p->drawText(QRectF(10, 119, 212, 38), Qt::TextWordWrap, text);
    if (!arrow)
        return;
    p->setPen(Qt::NoPen);
    p->setBrush(Qt::white);
    p->drawPolygon(QPolygonF({{224, 147}, {231, 147}, {227.5, 152}}));
}

void drawCreatureRow(QPainter* p, const QRectF& row, const Creature* c, bool selected, bool picked) {
    p->setPen(selected ? QPen(QColor(248, 208, 88), 2) : QPen(Qt::NoPen));
    p->setBrush(!c ? QColor(56, 74, 102) : picked ? QColor(168, 208, 248) : QColor(250, 248, 232));
    p->drawRoundedRect(row, 3, 3);
    if (!c)
        return;
    p->setPen(c->fainted() ? QColor(200, 56, 48) : QColor(56, 64, 72));
    p->setFont(pixelFont(9));
    const QRectF text = row.adjusted(6, 2, -6, 0);
    p->drawText(text, Qt::AlignLeft | Qt::AlignTop, QString::fromStdString(c->name()));
    p->drawText(text, Qt::AlignRight | Qt::AlignTop, QString("Lv%1").arg(c->level()));
    drawHpBar(p, QRectF(text.x(), row.y() + 14, text.width(), 3), double(c->hp()) / c->maxHp());
}
