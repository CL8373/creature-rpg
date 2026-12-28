#pragma once

#include "Battle.h"
#include "Person.h"
#include "SaveGame.h"

#include <QElapsedTimer>
#include <QGraphicsView>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>
#include <functional>
#include <random>

class BattleScene;
class MenuScene;
class QGraphicsScene;
class Npc;
class Pickup;
class TileMap;
class Player;
class SoundPlayer;
class TitleScene;
struct MapInfo;

// Owns the overworld scene, the party, the game loop and input. Switches to
// a BattleScene for battles, MenuScenes for the party, log, storage and
// ending, and a TitleScene at the start.
// Loads the save file on start; saves after battles, healing, changing maps,
// visiting the party screen, and on close.
class Game : public QGraphicsView {
    Q_OBJECT
public:
    explicit Game(const QString& savePath, QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private slots:
    void tick();

private:
    void handleInput();
    void onEnteredTile();
    void updateCamera();
    void clearInput();
    void showBanner(const QString& text);
    void toggleSound();
    void toggleMusic();
    void updateMusic(); // picks the tune for what is on screen
    void startWildBattle();
    void startTrainerBattle(Npc* npc);
    void showBattle(BattleScene* battle);
    void endBattle();
    void healParty();
    void enterMap(const Place& place, Direction facing);
    void stepAside(Npc* npc, QPoint playerTile); // if this one does that
    bool takePickup(QPoint tile);
    void openParty();
    void openMenu(MenuScene* menu);
    void closeMenu();
    void showEnding();
    void recordCreatures(); // updates the log, and storage after a catch
    void say(const QStringList& lines, std::function<void()> then = {});
    void advanceDialog();
    bool talkToFacing(); // false if nobody is there
    void talkTo(Npc* npc);
    Npc* trainerWatching(QPoint tile) const; // null if none
    void openTitle();
    void closeTitle();
    void startNewGame(const Species& starter);
    void loadGame();
    void saveGame();

    QGraphicsScene* m_scene;
    // The current map. Everything here is replaced by enterMap().
    const MapInfo* m_mapInfo = nullptr;
    TileMap* m_map = nullptr;
    Player* m_player = nullptr;
    QVector<Npc*> m_npcs;
    QVector<Pickup*> m_pickups; // still on the map
    double m_bannerTime = 0;    // seconds left to show m_banner

    BattleScene* m_battle = nullptr; // set only during a battle
    MenuScene* m_menu = nullptr; // set only while one is open
    TitleScene* m_title = nullptr; // set until a game is chosen; nothing is saved before that
    bool m_hasSave = false;

    Npc* m_opponent = nullptr; // set only during a trainer battle
    QStringList m_dialog;      // lines still to read; the first is showing
    std::function<void()> m_afterDialog;

    SoundPlayer* m_sounds;
    double m_bumpWait = 0; // seconds until the bump sound may play again
    QString m_banner;      // map name or a short notice

    std::mt19937 m_rng;
    Party m_party;
    Bag m_bag;
    Party m_storage;
    QStringList m_seen, m_caught; // species names, for the log
    QStringList m_beatenTrainers;
    QStringList m_collected; // pickups already taken
    Place m_respawn;         // where you wake up after losing
    QString m_savePath; // empty if saving is turned off

    QTimer m_timer;
    QElapsedTimer m_clock;
    QSet<int> m_heldKeys;
    QVector<int> m_keyOrder; // most recently pressed direction wins

    static constexpr int Scale = 3; // 16px tiles -> 48px on screen
    static constexpr int ViewTilesW = 15;
    static constexpr int ViewTilesH = 10;
};
