#include "PartyScene.h"
#include "BattleScene.h"
#include "CreatureArt.h"

#include <QPainter>
#include <utility>

namespace {
constexpr int W = BattleScene::Width;
constexpr int H = BattleScene::Height;
} // namespace

PartyScene::PartyScene(Party& party, Bag& bag, QObject* parent)
    : QGraphicsScene(0, 0, W, H, parent), m_party(party), m_bag(bag) {}

void PartyScene::confirm() {
    emit playSound(Sound::Confirm);
    if (m_picked < 0) {
        m_picked = m_cursor;
        return;
    }
    std::swap(m_party[std::size_t(m_picked)], m_party[std::size_t(m_cursor)]);
    m_picked = -1;
}

void PartyScene::usePotion() {
    Creature& c = m_party[std::size_t(m_cursor)];
    // Potions don't revive: fainted creatures need the heal pad.
    if (m_picked >= 0 || m_bag.potions <= 0 || c.fainted() || c.hp() == c.maxHp()) {
        emit playSound(Sound::Refuse);
        return;
    }
    --m_bag.potions;
    c.heal(Bag::PotionHeal);
    emit playSound(Sound::Heal);
}

void PartyScene::handleKey(int key) {
    const int oldCursor = m_cursor;
    switch (key) {
    case Qt::Key_Up: case Qt::Key_W:
        m_cursor = qMax(0, m_cursor - 1);
        break;
    case Qt::Key_Down: case Qt::Key_S:
        m_cursor = qMin(int(m_party.size()) - 1, m_cursor + 1);
        break;
    case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Space: case Qt::Key_Z:
        confirm();
        break;
    case Qt::Key_Escape: case Qt::Key_Backspace: case Qt::Key_X:
        if (m_picked < 0) {
            emit finished();
            return;
        }
        m_picked = -1;
        emit playSound(Sound::Back);
        break;
    case Qt::Key_H:
        usePotion();
        break;
    case Qt::Key_P:
        emit finished();
        return;
    default:
        return;
    }
    if (m_cursor != oldCursor)
        emit playSound(Sound::Cursor);
    update();
}

void PartyScene::drawForeground(QPainter* p, const QRectF&) {
    const QColor ink(56, 64, 72);
    p->setRenderHint(QPainter::Antialiasing);
    p->fillRect(QRectF(0, 0, W, H), QColor(40, 56, 80));

    // Party list
    for (int i = 0; i < int(Battle::MaxPartySize); ++i) {
        const QRectF row(6, 6 + i * 22, 122, 20);
        const bool filled = i < int(m_party.size());
        p->setPen(i == m_cursor ? QPen(QColor(248, 208, 88), 2) : QPen(Qt::NoPen));
        p->setBrush(!filled          ? QColor(56, 74, 102)
                    : i == m_picked ? QColor(168, 208, 248)
                                    : QColor(250, 248, 232));
        p->drawRoundedRect(row, 3, 3);
        if (!filled)
            continue;

        const Creature& c = m_party[std::size_t(i)];
        p->setPen(c.fainted() ? QColor(200, 56, 48) : ink);
        p->setFont(pixelFont(9));
        const QRectF text = row.adjusted(6, 2, -6, 0);
        p->drawText(text, Qt::AlignLeft | Qt::AlignTop, QString::fromStdString(c.name()));
        p->drawText(text, Qt::AlignRight | Qt::AlignTop, QString("Lv%1").arg(c.level()));
        drawHpBar(p, QRectF(text.x(), row.y() + 14, text.width(), 3), double(c.hp()) / c.maxHp());
    }

    // Details of the selected creature
    const Creature& c = m_party[std::size_t(m_cursor)];
    p->setPen(Qt::NoPen);
    p->setBrush(QColor(250, 248, 232));
    p->drawRoundedRect(QRectF(134, 6, 100, 130), 3, 3);
    drawCreature(p, c.species(), QPointF(160, 12), false);

    const QRectF info(142, 64, 84, 12);
    p->setFont(pixelFont(9));
    p->setPen(typeColor(c.species().type).darker(125));
    p->drawText(info, Qt::AlignHCenter | Qt::AlignTop, typeName(c.species().type));
    p->setPen(ink);
    const std::pair<QString, QString> rows[] = {
        {"HP", QString("%1/%2").arg(c.hp()).arg(c.maxHp())},
        {"Attack", QString::number(c.attack())},
        {"Defense", QString::number(c.defense())},
        {"Speed", QString::number(c.speed())},
        {"XP", QString("%1%").arg(int(c.xpProgress() * 100))},
    };
    QRectF line = info.translated(0, 12);
    for (const auto& [label, value] : rows) {
        p->drawText(line, Qt::AlignLeft | Qt::AlignTop, label);
        p->drawText(line, Qt::AlignRight | Qt::AlignTop, value);
        line.translate(0, 11);
    }

    p->setPen(Qt::white);
    p->setFont(pixelFont(9));
    p->drawText(QRectF(6, 142, W - 12, 14), Qt::AlignLeft | Qt::AlignVCenter,
                m_picked < 0 ? QString("Enter: move  H: potion (%1)  Esc: back").arg(m_bag.potions)
                             : "Swap with who?   Esc: cancel");
}
