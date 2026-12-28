#pragma once

#include "Creature.h"
#include "Sound.h"

#include <QGraphicsScene>
#include <QString>

// The opening screen: continue, or start a new game by choosing a starter.
class TitleScene : public QGraphicsScene {
    Q_OBJECT
public:
    // savedGame describes the save to continue; empty if there is none.
    explicit TitleScene(const QString& savedGame, QObject* parent = nullptr);

    void handleKey(int key);
    void tick(double dt);

signals:
    void playSound(Sound sound);
    void continueChosen();
    void newGameChosen(const Species& starter);

protected:
    // Not drawBackground: Qt skips that when the view has its own background brush.
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    enum class Mode { Menu, ConfirmNew, Starter };

    void setMode(Mode mode);
    void confirm();
    int optionCount() const;
    void drawStarterChoice(QPainter* p) const;

    QString m_savedGame;
    Mode m_mode = Mode::Menu;
    int m_cursor = 0;
    double m_time = 0;
};
