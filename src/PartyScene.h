#pragma once

#include "Battle.h"

#include <QGraphicsScene>

// Shows the party and lets the player reorder it. The first healthy creature
// is the one sent into battle.
class PartyScene : public QGraphicsScene {
    Q_OBJECT
public:
    explicit PartyScene(Party& party, QObject* parent = nullptr);

    void handleKey(int key);

signals:
    void finished();

protected:
    // Not drawBackground: Qt skips that when the view has its own background brush.
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    void confirm();

    Party& m_party;
    int m_cursor = 0;
    int m_picked = -1; // creature being moved, or -1
};
