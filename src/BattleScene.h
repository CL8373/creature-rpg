#pragma once

#include "Battle.h"

#include <QGraphicsScene>
#include <deque>

// Draws a Battle and turns key presses into battle actions.
class BattleScene : public QGraphicsScene {
    Q_OBJECT
public:
    static constexpr int Width = 240; // same view size as the overworld
    static constexpr int Height = 160;

    BattleScene(Party& party, Bag& bag, const Creature& wild, std::mt19937& rng,
                QObject* parent = nullptr);
    BattleScene(Party& party, Bag& bag, const Party& foes, const QString& trainer,
                std::mt19937& rng, QObject* parent = nullptr);

    void setMountain(bool mountain) { m_mountain = mountain; } // background
    void handleKey(int key);
    void tick(double dt);
    Battle& battle() { return m_battle; }
    Battle::Outcome outcome() const { return m_battle.outcome(); }

signals:
    void playSound(Sound sound);
    void finished(); // the battle is over and all text has been read

protected:
    // Not drawBackground: Qt skips that when the view has its own background brush.
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    enum class Mode { Message, Menu, Moves, Items };

    void play(std::vector<BattleEvent> events);
    void advance();
    void confirm();
    int optionCount() const;
    void drawStatus(QPainter* p, const QRectF& box, const Creature& c,
                    double shownHp, bool isPlayer) const;
    void drawTextBox(QPainter* p) const;

    Battle m_battle;
    std::deque<BattleEvent> m_queue;
    BattleEvent m_current;
    Mode m_mode = Mode::Message;
    int m_cursor = 0;
    double m_shownPlayerHp; // slides towards the real value
    double m_shownFoeHp;
    bool m_mountain = false;
    double m_fade = 1.0;  // black overlay when the battle opens
    double m_flash = 0.0; // white overlay when a creature evolves
};
