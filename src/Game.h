#pragma once

#include "Battle.h"

#include <QElapsedTimer>
#include <QGraphicsView>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QVector>
#include <random>

class BattleScene;
class PartyScene;
class QGraphicsScene;
class TileMap;
class Player;
enum class Direction;

// Owns the overworld scene, the party, the game loop and input. Switches to
// a BattleScene during wild encounters and a PartyScene for the party menu.
// Loads the save file on start; saves after battles, healing, visiting the
// party screen, and on close.
class Game : public QGraphicsView {
    Q_OBJECT
public:
    explicit Game(const QString& savePath, QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private slots:
    void tick();

private:
    void handleInput();
    void onEnteredTile();
    void updateCamera();
    void clearInput();
    void startBattle();
    void endBattle();
    void healParty();
    void openParty();
    void closeParty();
    void loadGame();
    void saveGame();

    QGraphicsScene* m_scene;
    TileMap* m_map;
    Player* m_player;
    BattleScene* m_battle = nullptr; // set only during a battle
    PartyScene* m_partyScene = nullptr; // set only while it is open

    std::mt19937 m_rng;
    Party m_party;
    QString m_savePath; // empty if saving is turned off

    QTimer m_timer;
    QElapsedTimer m_clock;
    QSet<int> m_heldKeys;
    QVector<int> m_keyOrder; // most recently pressed direction wins

    static constexpr int Scale = 3; // 16px tiles -> 48px on screen
    static constexpr int ViewTilesW = 15;
    static constexpr int ViewTilesH = 10;
};
