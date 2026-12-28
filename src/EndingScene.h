#pragma once

#include "Battle.h"
#include "MenuScene.h"

// Celebrates becoming the champion: first the team, then how you did.
class EndingScene : public MenuScene {
public:
    EndingScene(const Party& team, int caught, int trainersBeaten, QObject* parent = nullptr);

    void handleKey(int key) override;
    void tick(double dt) override;

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    Party m_team;
    int m_caught;
    int m_trainersBeaten;
    int m_page = 0;
    double m_time = 0;
};
