#pragma once

#include "Sound.h"

#include <QGraphicsScene>

// A full-screen page opened from the overworld, such as the party screen.
// Subclasses draw in drawForeground(), not drawBackground(): Qt skips that
// when the view has its own background brush.
class MenuScene : public QGraphicsScene {
    Q_OBJECT
public:
    static constexpr int Width = 240; // same view size as the overworld
    static constexpr int Height = 160;

    explicit MenuScene(QObject* parent = nullptr)
        : QGraphicsScene(0, 0, Width, Height, parent) {}

    virtual void handleKey(int key) = 0;
    virtual void tick(double) {}

signals:
    void playSound(Sound sound);
    void finished();
};
