#pragma once

#include "MenuScene.h"

#include <QStringList>

// The creature log: every species, and whether you have seen or caught it.
class LogScene : public MenuScene {
public:
    LogScene(const QStringList& seen, const QStringList& caught, QObject* parent = nullptr);

    void handleKey(int key) override;

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    QStringList m_seen, m_caught; // species names
    int m_cursor = 0;
};
