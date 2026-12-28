#include "LogScene.h"
#include "CreatureArt.h"
#include "World.h"

#include <QImage>
#include <QPainter>

namespace {
constexpr int kColumns = 7;
constexpr int kCell = 32;

// Where to get a creature, for the log.
QString origin(const Species& species) {
    const QString name = QString::fromStdString(species.name);
    for (const Species& s : allSpecies()) {
        if (s.evolvesInto == species.name)
            return QString("Evolves from %1.").arg(QString::fromStdString(s.name));
    }
    for (const MapInfo& map : allMaps()) {
        for (const EncounterZone& zone : map.zones) {
            if (zone.species.contains(name))
                return QString("Lives in %1.").arg(map.name);
        }
    }
    return {};
}

void drawSilhouette(QPainter* p, const Species& species, QPointF topLeft) {
    constexpr int scale = 4, margin = 10;
    QImage image((48 + 2 * margin) * scale, (48 + 2 * margin) * scale,
                 QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter ip(&image);
    ip.setRenderHint(QPainter::Antialiasing);
    ip.scale(scale, scale);
    drawCreature(&ip, species, QPointF(margin, margin), false);
    ip.resetTransform();
    ip.setCompositionMode(QPainter::CompositionMode_SourceIn);
    ip.fillRect(image.rect(), QColor(70, 84, 108));
    ip.end();
    p->setRenderHint(QPainter::SmoothPixmapTransform);
    p->drawImage(QRectF(topLeft - QPointF(margin, margin), QSizeF(48 + 2 * margin, 48 + 2 * margin)),
                 image);
}
} // namespace

LogScene::LogScene(const QStringList& seen, const QStringList& caught, QObject* parent)
    : MenuScene(parent), m_seen(seen), m_caught(caught) {}

void LogScene::handleKey(int key) {
    int target = m_cursor;
    switch (key) {
    case Qt::Key_Left:  case Qt::Key_A: target -= 1; break;
    case Qt::Key_Right: case Qt::Key_D: target += 1; break;
    case Qt::Key_Up:    case Qt::Key_W: target -= kColumns; break;
    case Qt::Key_Down:  case Qt::Key_S: target += kColumns; break;
    case Qt::Key_Escape: case Qt::Key_Backspace: case Qt::Key_X: case Qt::Key_L:
        emit finished();
        return;
    default:
        return;
    }
    if (target >= 0 && target < int(allSpecies().size())) {
        m_cursor = target;
        emit playSound(Sound::Cursor);
        update();
    }
}

void LogScene::drawForeground(QPainter* p, const QRectF&) {
    const auto& all = allSpecies();
    p->setRenderHint(QPainter::Antialiasing);
    p->fillRect(QRectF(0, 0, Width, Height), QColor(40, 56, 80));

    p->setPen(Qt::white);
    p->setFont(pixelFont(10));
    const QRectF title(8, 2, Width - 16, 14);
    const bool complete = m_caught.size() >= int(all.size());
    p->drawText(title, Qt::AlignLeft | Qt::AlignVCenter, complete ? "Log complete!" : "Creature Log");
    p->drawText(title, Qt::AlignRight | Qt::AlignVCenter,
                QString("Seen %1  Caught %2/%3").arg(m_seen.size()).arg(m_caught.size()).arg(all.size()));

    for (int i = 0; i < int(all.size()); ++i) {
        const Species& species = all[std::size_t(i)];
        const QString name = QString::fromStdString(species.name);
        const bool caught = m_caught.contains(name);
        const QRectF cell(8 + (i % kColumns) * kCell, 17 + (i / kColumns) * kCell, kCell, kCell);
        p->setPen(i == m_cursor ? QPen(QColor(248, 208, 88), 2) : QPen(QColor(40, 56, 80), 1));
        p->setBrush(caught ? QColor(250, 248, 232) : QColor(150, 162, 180));
        p->drawRoundedRect(cell.adjusted(1, 1, -1, -1), 3, 3);

        if (!m_seen.contains(name) && !caught) {
            p->setPen(QColor(70, 84, 108));
            p->setFont(pixelFont(16));
            p->drawText(cell, Qt::AlignCenter, "?");
            continue;
        }
        p->save();
        p->translate(cell.x() + 5.2, cell.y() + 5.5);
        p->scale(0.45, 0.45);
        if (caught)
            drawCreature(p, species, QPointF(0, 0), false);
        else
            drawSilhouette(p, species, QPointF(0, 0));
        p->restore();
    }

    const Species& species = all[std::size_t(m_cursor)];
    const QString name = QString::fromStdString(species.name);
    QString text = "??? - Not seen yet.";
    if (m_caught.contains(name))
        text = QString("%1 (%2) - Caught!\n%3").arg(name, typeName(species.type), origin(species));
    else if (m_seen.contains(name))
        text = QString("%1 (%2) - Seen\n%3").arg(name, typeName(species.type), origin(species));
    drawMessageBox(p, text, false);
}
