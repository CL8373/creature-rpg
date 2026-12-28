#include "StorageScene.h"
#include "CreatureArt.h"

#include <QPainter>
#include <algorithm>
#include <utility>

namespace {
constexpr int kVisibleRows = 6;
}

StorageScene::StorageScene(Party& party, Party& storage, QObject* parent)
    : MenuScene(parent), m_party(party), m_storage(storage) {}

int StorageScene::slotCount(int column) const {
    const int size = int(list(column).size());
    return column == 0 ? std::min(size + 1, int(Battle::MaxPartySize)) : size + 1;
}

void StorageScene::confirm() {
    if (m_picked.column < 0) {
        if (filled(m_cursor))
            m_picked = m_cursor;
        emit playSound(filled(m_cursor) ? Sound::Confirm : Sound::Refuse);
        return;
    }

    // Try it on copies first: the party must keep someone who can battle.
    Party lists[2] = {m_party, m_storage};
    Party& from = lists[m_picked.column];
    Party& to = lists[m_cursor.column];
    const auto source = from.begin() + m_picked.row;
    if (filled(m_cursor)) {
        std::swap(*source, to[std::size_t(m_cursor.row)]);
    } else {
        const Creature moving = *source;
        from.erase(source);
        to.push_back(moving);
    }
    const bool ok = std::any_of(lists[0].begin(), lists[0].end(),
                                [](const Creature& c) { return !c.fainted(); });
    if (ok) {
        m_party = lists[0];
        m_storage = lists[1];
        m_picked.column = -1;
        m_cursor.row = std::min(m_cursor.row, slotCount(m_cursor.column) - 1);
    }
    emit playSound(ok ? Sound::Confirm : Sound::Refuse);
}

void StorageScene::handleKey(int key) {
    const Slot old = m_cursor;
    switch (key) {
    case Qt::Key_Up:    case Qt::Key_W: --m_cursor.row; break;
    case Qt::Key_Down:  case Qt::Key_S: ++m_cursor.row; break;
    case Qt::Key_Left:  case Qt::Key_A: m_cursor.column = 0; break;
    case Qt::Key_Right: case Qt::Key_D: m_cursor.column = 1; break;
    case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Space: case Qt::Key_Z:
        confirm();
        update();
        return;
    case Qt::Key_Escape: case Qt::Key_Backspace: case Qt::Key_X: case Qt::Key_B:
        if (m_picked.column < 0) {
            emit finished();
            return;
        }
        m_picked.column = -1;
        emit playSound(Sound::Back);
        update();
        return;
    default:
        return;
    }
    m_cursor.row = std::clamp(m_cursor.row, 0, slotCount(m_cursor.column) - 1);
    if (m_cursor.row != old.row || m_cursor.column != old.column)
        emit playSound(Sound::Cursor);
    update();
}

void StorageScene::drawForeground(QPainter* p, const QRectF&) {
    p->setRenderHint(QPainter::Antialiasing);
    p->fillRect(QRectF(0, 0, Width, Height), QColor(40, 56, 80));

    for (int column = 0; column < 2; ++column) {
        const Party& creatures = list(column);
        const double x = column == 0 ? 6 : 122;
        p->setPen(Qt::white);
        p->setFont(pixelFont(10));
        p->drawText(QRectF(x, 1, 112, 13), Qt::AlignLeft | Qt::AlignVCenter,
                    column == 0 ? QString("Party %1/%2").arg(creatures.size()).arg(Battle::MaxPartySize)
                                : QString("Storage %1").arg(creatures.size()));

        const int count = slotCount(column);
        const int cursorRow = m_cursor.column == column ? m_cursor.row : 0;
        const int first = std::max(0, cursorRow - kVisibleRows + 1);
        for (int i = first; i < std::min(count, first + kVisibleRows); ++i) {
            const Creature* c = i < int(creatures.size()) ? &creatures[std::size_t(i)] : nullptr;
            drawCreatureRow(p, QRectF(x, 15 + (i - first) * 21, 112, 19), c,
                            m_cursor.column == column && m_cursor.row == i,
                            m_picked.column == column && m_picked.row == i);
        }
        if (first + kVisibleRows < count) {
            p->setPen(Qt::white);
            p->setFont(pixelFont(9));
            p->drawText(QRectF(x, 1, 112, 13), Qt::AlignRight | Qt::AlignVCenter, "more below");
        }
    }
    p->setPen(Qt::white);
    p->setFont(pixelFont(9));
    p->drawText(QRectF(6, 143, Width - 12, 14), Qt::AlignLeft | Qt::AlignVCenter,
                m_picked.column < 0 ? "Enter: pick up   Esc: back" : "Enter: put here   Esc: cancel");
}
