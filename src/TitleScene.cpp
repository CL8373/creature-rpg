#include "TitleScene.h"
#include "BattleScene.h"
#include "CreatureArt.h"

#include <QPainter>
#include <cmath>

namespace {
constexpr int W = BattleScene::Width;
constexpr int H = BattleScene::Height;

struct Starter {
    const char* species;
    const char* blurb;
};
constexpr Starter kStarters[] = {
    {"Cinderpup", "Quick and fierce. Strong against grass."},
    {"Puddlet", "Calm and sturdy. Strong against fire."},
    {"Thornling", "Steady all-rounder. Strong against water."},
};
constexpr int kStarterCount = int(std::size(kStarters));

const Species& starterSpecies(int index) {
    return *findSpecies(kStarters[index].species);
}

void drawOption(QPainter* p, const QRectF& r, const QString& text, bool selected) {
    p->setPen(selected ? QPen(QColor(248, 208, 88), 2) : QPen(QColor(64, 72, 80), 1));
    p->setBrush(QColor(250, 248, 232));
    p->drawRoundedRect(r, 3, 3);
    p->setPen(QColor(56, 64, 72));
    p->setFont(pixelFont(11));
    p->drawText(r, Qt::AlignCenter, text);
}
} // namespace

TitleScene::TitleScene(const QString& savedGame, QObject* parent)
    : QGraphicsScene(0, 0, W, H, parent), m_savedGame(savedGame) {}

int TitleScene::optionCount() const {
    switch (m_mode) {
    case Mode::Menu:       return m_savedGame.isEmpty() ? 1 : 2;
    case Mode::ConfirmNew: return 2;
    case Mode::Starter:    return kStarterCount;
    }
    return 1;
}

void TitleScene::setMode(Mode mode) {
    m_mode = mode;
    m_cursor = 0;
}

void TitleScene::confirm() {
    emit playSound(Sound::Confirm);
    switch (m_mode) {
    case Mode::Menu:
        if (m_savedGame.isEmpty())
            setMode(Mode::Starter);
        else if (m_cursor == 0)
            emit continueChosen();
        else
            setMode(Mode::ConfirmNew);
        break;
    case Mode::ConfirmNew: // "No" comes first, so it is the default
        setMode(m_cursor == 0 ? Mode::Menu : Mode::Starter);
        break;
    case Mode::Starter:
        emit newGameChosen(starterSpecies(m_cursor));
        break;
    }
}

void TitleScene::handleKey(int key) {
    int target = m_cursor;
    switch (key) {
    case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Space: case Qt::Key_Z:
        confirm();
        return;
    case Qt::Key_Escape: case Qt::Key_Backspace: case Qt::Key_X:
        if (m_mode != Mode::Menu) {
            setMode(Mode::Menu);
            emit playSound(Sound::Back);
        }
        return;
    case Qt::Key_Up: case Qt::Key_W: case Qt::Key_Left: case Qt::Key_A:
        --target;
        break;
    case Qt::Key_Down: case Qt::Key_S: case Qt::Key_Right: case Qt::Key_D:
        ++target;
        break;
    default:
        return;
    }
    if (target >= 0 && target < optionCount()) {
        m_cursor = target;
        emit playSound(Sound::Cursor);
    }
}

void TitleScene::tick(double dt) {
    m_time += dt;
    update();
}

void TitleScene::drawForeground(QPainter* p, const QRectF&) {
    p->setRenderHint(QPainter::Antialiasing);
    p->fillRect(QRectF(0, 0, W, H), QColor(176, 224, 240));
    p->fillRect(QRectF(0, 92, W, H - 92), QColor(136, 208, 112));

    if (m_mode == Mode::Starter) {
        drawStarterChoice(p);
        return;
    }

    p->setFont(pixelFont(28));
    p->setPen(QColor(40, 56, 80));
    p->drawText(QRectF(1.5, 9.5, W, 34), Qt::AlignCenter, "Creature RPG");
    p->setPen(QColor(248, 208, 88));
    p->drawText(QRectF(0, 8, W, 34), Qt::AlignCenter, "Creature RPG");

    for (int i = 0; i < kStarterCount; ++i) {
        const double hop = std::abs(std::sin(m_time * 3 + i * 0.9)) * 4;
        drawCreature(p, starterSpecies(i), QPointF(36 + i * 60, 50 - hop), false);
    }

    if (m_mode == Mode::ConfirmNew) {
        drawMessageBox(p, QString());
        p->setPen(Qt::white);
        p->setFont(pixelFont(10));
        p->drawText(QRectF(10, 119, W - 20, 14), Qt::AlignCenter, "Replace your saved game?");
        drawOption(p, QRectF(50, 137, 60, 16), "No", m_cursor == 0);
        drawOption(p, QRectF(130, 137, 60, 16), "Yes", m_cursor == 1);
        return;
    }

    double y = 104;
    int index = 0;
    if (!m_savedGame.isEmpty()) {
        drawOption(p, QRectF(20, y, W - 40, 17), "Continue: " + m_savedGame, m_cursor == index++);
        y += 20;
    }
    drawOption(p, QRectF(20, y, W - 40, 17), "New Game", m_cursor == index);
    p->setPen(QColor(40, 72, 48));
    p->setFont(pixelFont(8));
    p->drawText(QRectF(0, 146, W, 12), Qt::AlignCenter, "Enter: OK   M: sound on/off   N: music on/off");
}

void TitleScene::drawStarterChoice(QPainter* p) const {
    p->setFont(pixelFont(13));
    p->setPen(QColor(40, 56, 80));
    p->drawText(QRectF(0, 5, W, 18), Qt::AlignCenter, "Choose your partner!");

    for (int i = 0; i < kStarterCount; ++i) {
        const bool selected = i == m_cursor;
        const QRectF card(6 + i * 78, 26, 72, 84);
        p->setPen(selected ? QPen(QColor(248, 208, 88), 2) : QPen(QColor(64, 72, 80), 1));
        p->setBrush(QColor(250, 248, 232));
        p->drawRoundedRect(card, 4, 4);

        const Species& species = starterSpecies(i);
        const double hop = selected ? std::abs(std::sin(m_time * 5)) * 3 : 0;
        drawCreature(p, species, QPointF(card.x() + 12, card.y() + 7 - hop), false);
        p->setPen(QColor(56, 64, 72));
        p->setFont(pixelFont(10));
        p->drawText(QRectF(card.x(), card.y() + 58, card.width(), 12), Qt::AlignCenter,
                    QString::fromStdString(species.name));
        p->setPen(typeColor(species.type).darker(125));
        p->setFont(pixelFont(8));
        p->drawText(QRectF(card.x(), card.y() + 70, card.width(), 11), Qt::AlignCenter,
                    typeName(species.type));
    }
    drawMessageBox(p, kStarters[m_cursor].blurb);
}
