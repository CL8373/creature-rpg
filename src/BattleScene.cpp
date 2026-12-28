#include "BattleScene.h"
#include "CreatureArt.h"

#include <QPainter>
#include <algorithm>

BattleScene::BattleScene(Party& party, Bag& bag, const Creature& wild, std::mt19937& rng,
                         QObject* parent)
    : BattleScene(party, bag, Party{wild}, QString(), rng, parent) {}

BattleScene::BattleScene(Party& party, Bag& bag, const Party& foes, const QString& trainer,
                         std::mt19937& rng, QObject* parent)
    : QGraphicsScene(0, 0, Width, Height, parent),
      m_battle(party, bag, foes, trainer.toStdString(), rng),
      m_current{"", 0, m_battle.player(), 0, m_battle.foe(), false, Sound::None},
      m_shownPlayerHp(m_battle.player().hp()),
      m_shownFoeHp(m_battle.foe().hp()) {
    play(m_battle.start());
}

void BattleScene::play(std::vector<BattleEvent> events) {
    m_queue.insert(m_queue.end(), events.begin(), events.end());
    advance();
}

void BattleScene::advance() {
    m_cursor = 0;
    if (!m_queue.empty()) {
        const int previous = m_current.playerIndex;
        const int previousFoe = m_current.foeIndex;
        const std::string previousName = m_current.player.name();
        m_current = m_queue.front();
        m_queue.pop_front();
        if (m_current.playerIndex != previous)
            m_shownPlayerHp = m_current.player.hp(); // new creature: don't slide
        else if (m_current.player.name() != previousName)
            m_flash = 1.0; // same creature, new form: it evolved
        if (m_current.foeIndex != previousFoe)
            m_shownFoeHp = m_current.foe.hp();
        m_mode = Mode::Message;
        emit playSound(m_current.sound == Sound::None ? Sound::Confirm : m_current.sound);
    } else if (m_battle.outcome() == Battle::Outcome::Ongoing) {
        m_mode = Mode::Menu;
        emit playSound(Sound::Confirm);
    } else {
        emit finished();
    }
}

int BattleScene::optionCount() const {
    switch (m_mode) {
    case Mode::Moves: return int(m_battle.player().moves().size());
    case Mode::Items: return 2;
    default:          return 4;
    }
}

void BattleScene::confirm() {
    if (m_mode == Mode::Message) {
        advance();
    } else if (m_mode == Mode::Moves) {
        play(m_battle.fight(std::size_t(m_cursor)));
    } else if (m_mode == Mode::Items) {
        play(m_cursor == 0 ? m_battle.tryCatch() : m_battle.usePotion());
    } else {
        switch (m_cursor) {
        case 0: m_mode = Mode::Moves; emit playSound(Sound::Confirm); break;
        case 1: m_mode = Mode::Items; m_cursor = 0; emit playSound(Sound::Confirm); break;
        case 2: play(m_battle.swap()); break;
        case 3: play(m_battle.run()); break;
        }
    }
}

void BattleScene::handleKey(int key) {
    int target = m_cursor;
    switch (key) {
    case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Space: case Qt::Key_Z:
        confirm();
        return;
    case Qt::Key_Escape: case Qt::Key_Backspace: case Qt::Key_X:
        if (m_mode == Mode::Moves || m_mode == Mode::Items) {
            m_mode = Mode::Menu;
            m_cursor = 0;
            emit playSound(Sound::Back);
        }
        return;
    // Options are laid out in a 2x2 grid.
    case Qt::Key_Left:  case Qt::Key_A: target = m_cursor & ~1; break;
    case Qt::Key_Right: case Qt::Key_D: target = m_cursor | 1; break;
    case Qt::Key_Up:    case Qt::Key_W: target = m_cursor & ~2; break;
    case Qt::Key_Down:  case Qt::Key_S: target = m_cursor | 2; break;
    default: return;
    }
    if (m_mode != Mode::Message && target != m_cursor && target < optionCount()) {
        m_cursor = target;
        emit playSound(Sound::Cursor);
    }
}

void BattleScene::tick(double dt) {
    auto slide = [dt](double& shown, const Creature& c) {
        const double step = c.maxHp() * 1.5 * dt;
        shown += std::clamp(c.hp() - shown, -step, step);
    };
    slide(m_shownPlayerHp, m_current.player);
    slide(m_shownFoeHp, m_current.foe);
    m_fade = std::max(0.0, m_fade - dt * 2.5);
    m_flash = std::max(0.0, m_flash - dt * 1.2);
    update();
}

void BattleScene::drawForeground(QPainter* p, const QRectF&) {
    p->setRenderHint(QPainter::Antialiasing);
    p->fillRect(QRectF(0, 0, Width, Height), QColor(176, 224, 240));
    if (m_mountain) { // distant peaks
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(152, 168, 192));
        p->drawPolygon(QPolygonF({{-10, 52}, {40, 14}, {90, 52}}));
        p->drawPolygon(QPolygonF({{70, 52}, {130, 4}, {190, 52}}));
        p->drawPolygon(QPolygonF({{170, 52}, {215, 20}, {260, 52}}));
    }
    p->fillRect(QRectF(0, 52, Width, 62), m_mountain ? QColor(196, 172, 140) : QColor(136, 208, 112));
    p->setPen(Qt::NoPen);
    p->setBrush(m_mountain ? QColor(164, 138, 108) : QColor(104, 176, 88));
    p->drawEllipse(QRectF(142, 50, 84, 22));
    p->drawEllipse(QRectF(6, 96, 94, 26));

    if (m_current.foeCaught) {
        p->setBrush(QColor(250, 250, 250));
        p->drawEllipse(QRectF(177, 47, 14, 14));
        p->setBrush(QColor(120, 80, 200));
        p->drawChord(QRectF(177, 47, 14, 14), 0, 180 * 16);
    } else if (!m_current.foe.fainted() || m_shownFoeHp > 0) {
        drawCreature(p, m_current.foe.species(), QPointF(160, 14), false);
    }
    if (!m_current.player.fainted() || m_shownPlayerHp > 0)
        drawCreature(p, m_current.player.species(), QPointF(29, 64), true);

    drawStatus(p, QRectF(8, 8, 108, 27), m_current.foe, m_shownFoeHp, false);
    drawStatus(p, QRectF(124, 72, 108, 37), m_current.player, m_shownPlayerHp, true);
    drawTextBox(p);

    if (m_flash > 0)
        p->fillRect(QRectF(0, 0, Width, 114), QColor(255, 255, 255, int(255 * m_flash)));
    if (m_fade > 0)
        p->fillRect(QRectF(0, 0, Width, Height), QColor(0, 0, 0, int(255 * m_fade)));
}

void BattleScene::drawStatus(QPainter* p, const QRectF& box, const Creature& c,
                             double shownHp, bool isPlayer) const {
    p->setPen(QPen(QColor(64, 72, 80), 1));
    p->setBrush(QColor(250, 248, 232));
    p->drawRoundedRect(box, 3, 3);

    const QRectF inner = box.adjusted(6, 3, -6, -3);
    p->setFont(pixelFont(10));
    p->drawText(inner, Qt::AlignLeft | Qt::AlignTop, QString::fromStdString(c.name()));
    p->drawText(inner, Qt::AlignRight | Qt::AlignTop, QString("Lv%1").arg(c.level()));

    drawHpBar(p, QRectF(inner.x(), box.y() + 17, inner.width(), 4), shownHp / c.maxHp());

    if (isPlayer) {
        p->setFont(pixelFont(8));
        p->drawText(QRectF(inner.x(), box.y() + 22, inner.width(), 10), Qt::AlignRight,
                    QString("%1/%2").arg(qRound(shownHp)).arg(c.maxHp()));
        drawBar(p, QRectF(inner.x(), box.y() + 33, inner.width(), 2), c.xpProgress(),
                QColor(72, 136, 232));
    }
}

void BattleScene::drawTextBox(QPainter* p) const {
    if (m_mode == Mode::Message) {
        drawMessageBox(p, QString::fromStdString(m_current.text));
        return;
    }
    drawMessageBox(p, QString());
    p->setPen(Qt::white);

    const bool moves = m_mode == Mode::Moves;
    const std::vector<Move> moveList = m_battle.player().moves();
    QStringList options;
    if (moves) {
        for (const Move& move : moveList)
            options << QString::fromStdString(move.name);
    } else if (m_mode == Mode::Items) {
        options << QString("Orb x%1").arg(m_battle.bag().orbs)
                << QString("Potion x%1").arg(m_battle.bag().potions);
    } else {
        options << "FIGHT" << "BAG" << "SWAP" << "RUN";
    }

    const bool menu = m_mode == Mode::Menu;
    const double left = menu ? 128 : 18;
    const double column = menu ? 54 : 78;
    if (menu)
        p->drawText(QRectF(10, 121, 104, 32), Qt::TextWordWrap, "What will you do?");

    for (int i = 0; i < optionCount(); ++i) {
        const double x = left + (i % 2) * column;
        const double y = 121 + (i / 2) * 17;
        p->setPen(Qt::white);
        p->drawText(QPointF(x, y + 10), options[i]);
        if (i == m_cursor) {
            p->setPen(Qt::NoPen);
            p->setBrush(QColor(248, 208, 88));
            p->drawPolygon(QPolygonF({{x - 8, y + 2}, {x - 3, y + 6}, {x - 8, y + 10}}));
        }
    }
    if (moves) {
        const Move& move = moveList[std::size_t(m_cursor)];
        p->setFont(pixelFont(8));
        p->setPen(typeColor(move.type).lighter(130));
        p->drawText(QPointF(182, 130), typeName(move.type));
        p->setPen(Qt::white);
        p->drawText(QPointF(182, 140), QString("Power %1").arg(move.power));
        p->drawText(QPointF(182, 150), QString("Hit %1%").arg(move.accuracy));
    }
}
