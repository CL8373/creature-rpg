#include "EndingScene.h"
#include "CreatureArt.h"
#include "Npc.h"

#include <QPainter>
#include <algorithm>
#include <cmath>

EndingScene::EndingScene(const Party& team, int caught, int trainersBeaten, QObject* parent)
    : MenuScene(parent), m_team(team), m_caught(caught), m_trainersBeaten(trainersBeaten) {}

void EndingScene::handleKey(int key) {
    // A short pause, so that hurrying through the text doesn't skip the ending.
    const bool confirm = key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space
                         || key == Qt::Key_Z;
    if (!confirm || m_time < 1.0)
        return;
    if (m_page == 0) {
        m_page = 1;
        m_time = 0;
        emit playSound(Sound::Confirm);
    } else {
        emit finished();
    }
}

void EndingScene::tick(double dt) {
    m_time += dt;
    update();
}

void EndingScene::drawForeground(QPainter* p, const QRectF&) {
    p->setRenderHint(QPainter::Antialiasing);
    p->fillRect(QRectF(0, 0, Width, Height), QColor(48, 40, 88));
    p->fillRect(QRectF(0, 104, Width, 56), QColor(72, 60, 120));

    // Falling confetti
    const QColor colors[] = {QColor(248, 208, 88), QColor(232, 112, 56), QColor(80, 144, 224),
                             QColor(88, 176, 80), QColor(240, 240, 245)};
    for (int i = 0; i < 50; ++i) {
        const double x = std::fmod(i * 61.7, Width) + std::sin(m_time * 2 + i) * 4;
        const double y = std::fmod(i * 37.3 + m_time * (18 + i % 5 * 5), Height + 8) - 4;
        p->fillRect(QRectF(x, y, 2.5, 2.5), colors[i % 5]);
    }

    p->setPen(QColor(248, 208, 88));
    p->setFont(pixelFont(18));
    if (m_page == 0) {
        p->drawText(QRectF(0, 8, Width, 24), Qt::AlignCenter, "Congratulations!");
        p->setPen(Qt::white);
        p->setFont(pixelFont(11));
        p->drawText(QRectF(0, 32, Width, 14), Qt::AlignCenter, "You are the new Champion!");

        const int n = int(m_team.size());
        const double spacing = std::min(56.0, (Width - 12.0) / n);
        const double scale = std::min(0.95, spacing / 58.0);
        for (int i = 0; i < n; ++i) {
            const Creature& c = m_team[std::size_t(i)];
            const double center = Width / 2.0 + (i - (n - 1) / 2.0) * spacing;
            const double hop = std::abs(std::sin(m_time * 4 + i * 0.8)) * 5;
            p->save();
            p->translate(center - 24 * scale, 112 - 48 * scale - hop);
            p->scale(scale, scale);
            drawCreature(p, c.species(), QPointF(0, 0), false);
            p->restore();
            p->setPen(Qt::white);
            p->setFont(pixelFont(8));
            p->drawText(QRectF(center - 20, 116, 40, 11), Qt::AlignCenter,
                        QString("Lv%1").arg(c.level()));
        }
    } else {
        const int species = int(allSpecies().size());
        const auto& npcs = allNpcs();
        const auto trainers = std::count_if(npcs.begin(), npcs.end(),
                                            [](const NpcInfo& n) { return n.isTrainer(); });
        p->drawText(QRectF(0, 14, Width, 24), Qt::AlignCenter, "Your journey");
        p->setPen(Qt::white);
        p->setFont(pixelFont(11));
        p->drawText(QRectF(0, 48, Width, 14), Qt::AlignCenter,
                    QString("Trainers beaten: %1 of %2").arg(m_trainersBeaten).arg(trainers));
        p->drawText(QRectF(0, 66, Width, 14), Qt::AlignCenter,
                    QString("Creatures caught: %1 of %2").arg(m_caught).arg(species));
        p->drawText(QRectF(0, 90, Width, 14), Qt::AlignCenter,
                    m_caught < species ? "Can you complete the log?" : "And your log is complete!");
        p->setPen(QColor(248, 208, 88));
        p->drawText(QRectF(0, 116, Width, 14), Qt::AlignCenter, "Thank you for playing!");
    }
    if (m_time >= 1.0) {
        p->setPen(Qt::white);
        p->setFont(pixelFont(8));
        p->drawText(QRectF(0, 144, Width, 12), Qt::AlignCenter, "Press Enter");
    }
}
