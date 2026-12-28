#include "Game.h"
#include "BattleScene.h"
#include "CreatureArt.h"
#include "Npc.h"
#include "PartyScene.h"
#include "Pickup.h"
#include "Player.h"
#include "SaveGame.h"
#include "TileMap.h"

#include <QCloseEvent>
#include <QDateTime>
#include <QFile>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QRandomGenerator>
#include <algorithm>
#include <utility>

namespace {
// A hand-written test map. Replace with a Tiled JSON loader in milestone 2.
const QStringList kStarterMap = {
    "TTTTTTTTTTTTTTTTTTTTTTTTT",
    "T.......=...............T",
    "T.\"\"\"\"..=......~~~~.....T",
    "T.\"\"\"\"..=......~~~~.....T",
    "T.\"\"\"\"..=......~~~~.....T",
    "T.......=.+.............T",
    "T..T....==========......T",
    "T..T.............=......T",
    "T................=..\"\"\"\"T",
    "T....TTT.........=..\"\"\"\"T",
    "T....TTT.........=..\"\"\"\"T",
    "T................=......T",
    "T~~~~............=......T",
    "T~~~~............=......T",
    "TTTTTTTTTTTTTTTTTTTTTTTTT",
};

const QPoint kStartTile(8, 5);
constexpr int kEncounterPercent = 10; // per step in tall grass
constexpr int kEastSideX = 16;        // grass from here on has tougher creatures
} // namespace

Game::Game(const QString& savePath, QWidget* parent)
    : QGraphicsView(parent), m_rng(QRandomGenerator::global()->generate()), m_savePath(savePath) {
    setWindowTitle("Creature RPG");
    m_party.emplace_back(allSpecies().front(), 5); // starter

    m_scene = new QGraphicsScene(this);
    setScene(m_scene);

    m_map = new TileMap(kStarterMap);
    m_scene->addItem(m_map);
    m_scene->setSceneRect(m_map->boundingRect());

    for (const NpcInfo& info : allNpcs()) {
        m_npcs.append(new Npc(info));
        m_scene->addItem(m_npcs.last());
        m_map->addObstacle(info.tile);
    }

    m_player = new Player(m_map, kStartTile);
    m_scene->addItem(m_player);
    loadGame();
    addPickups();

    // Pixel-art view setup: integer scale, no scrollbars, no smoothing.
    scale(Scale, Scale);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setRenderHint(QPainter::SmoothPixmapTransform, false);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setBackgroundBrush(Qt::black);
    setFrameStyle(QFrame::NoFrame);
    setFixedSize(ViewTilesW * TileMap::TileSize * Scale,
                 ViewTilesH * TileMap::TileSize * Scale);

    // ~60 FPS game loop.
    connect(&m_timer, &QTimer::timeout, this, &Game::tick);
    m_timer.start(16);
    m_clock.start();

    updateCamera();
}

void Game::keyPressEvent(QKeyEvent* event) {
    if (event->isAutoRepeat())
        return;
    const int key = event->key();
    if (m_battle) {
        m_battle->handleKey(key);
        return;
    }
    if (m_partyScene) {
        m_partyScene->handleKey(key);
        return;
    }
    const bool enter = key == Qt::Key_Return || key == Qt::Key_Enter;
    if (enter || key == Qt::Key_Space || key == Qt::Key_Z) {
        if (!m_dialog.isEmpty())
            advanceDialog();
        else if (!talkToFacing() && enter)
            openParty();
        return;
    }
    if (!m_dialog.isEmpty())
        return;
    if (key == Qt::Key_P) {
        openParty();
        return;
    }
    m_heldKeys.insert(key);
    m_keyOrder.removeAll(key);
    m_keyOrder.append(key);
}

void Game::keyReleaseEvent(QKeyEvent* event) {
    if (event->isAutoRepeat())
        return;
    m_heldKeys.remove(event->key());
    m_keyOrder.removeAll(event->key());
}

void Game::closeEvent(QCloseEvent* event) {
    saveGame();
    QGraphicsView::closeEvent(event);
}

void Game::focusOutEvent(QFocusEvent* event) {
    // We won't see key releases while unfocused, so don't keep walking.
    clearInput();
    QGraphicsView::focusOutEvent(event);
}

void Game::clearInput() {
    m_heldKeys.clear();
    m_keyOrder.clear();
}

void Game::tick() {
    const double dt = m_clock.restart() / 1000.0;

    if (m_battle) {
        m_battle->tick(dt);
        return;
    }
    if (m_partyScene || !m_dialog.isEmpty())
        return;

    handleInput();
    if (m_player->step(dt))
        onEnteredTile();

    if (!m_battle)
        updateCamera();
}

void Game::handleInput() {
    if (m_player->isMoving())
        return;

    // Use the most recently pressed movement key that is still held.
    for (int i = m_keyOrder.size() - 1; i >= 0; --i) {
        switch (m_keyOrder[i]) {
        case Qt::Key_Up:    case Qt::Key_W: m_player->tryMove(Direction::Up);    return;
        case Qt::Key_Down:  case Qt::Key_S: m_player->tryMove(Direction::Down);  return;
        case Qt::Key_Left:  case Qt::Key_A: m_player->tryMove(Direction::Left);  return;
        case Qt::Key_Right: case Qt::Key_D: m_player->tryMove(Direction::Right); return;
        default: break;
        }
    }
}

void Game::onEnteredTile() {
    const QPoint t = m_player->tile();

    if (Npc* trainer = trainerWatching(t)) {
        trainer->setAlert(true);
        talkTo(trainer);
        return;
    }

    if (takePickup(t))
        return;

    switch (m_map->tileAt(t.x(), t.y())) {
    case Tile::TallGrass:
        if (std::uniform_int_distribution<int>(1, 100)(m_rng) <= kEncounterPercent)
            startWildBattle();
        break;
    case Tile::HealPad:
        healParty();
        saveGame();
        break;
    default:
        break;
    }
}

void Game::startWildBattle() {
    const bool east = m_player->tile().x() >= kEastSideX;
    const auto& species = allSpecies();
    const auto pick = std::uniform_int_distribution<std::size_t>(0, species.size() - 1)(m_rng);
    const int level = std::uniform_int_distribution<int>(east ? 5 : 2, east ? 7 : 4)(m_rng);

    showBattle(new BattleScene(m_party, m_bag, Creature(species[pick], level), m_rng, this));
}

void Game::startTrainerBattle(Npc* npc) {
    m_opponent = npc;
    showBattle(new BattleScene(m_party, m_bag, npc->info().makeParty(), npc->info().name,
                               m_rng, this));
}

void Game::showBattle(BattleScene* battle) {
    clearInput();
    m_battle = battle;
    connect(m_battle, &BattleScene::finished, this, &Game::endBattle);
    setScene(m_battle);
}

void Game::endBattle() {
    const Battle::Outcome outcome = m_battle->outcome();
    if (outcome == Battle::Outcome::Lost) {
        healParty();
        m_player->placeAt(kStartTile);
    }
    clearInput();
    setScene(m_scene);
    m_battle->deleteLater(); // it is still emitting finished()
    m_battle = nullptr;
    updateCamera();

    if (Npc* trainer = m_opponent) {
        m_opponent = nullptr;
        if (outcome == Battle::Outcome::Won) {
            m_beatenTrainers.append(trainer->info().id);
            QStringList lines = trainer->info().defeated;
            const Bag& reward = trainer->info().reward;
            if (!reward.empty()) {
                m_bag.add(reward);
                lines << QString("%1 gave you %2!").arg(trainer->info().name, describeItems(reward));
            }
            say(lines, [trainer] { trainer->face(trainer->info().facing); });
        } else {
            trainer->face(trainer->info().facing);
        }
    }
    saveGame();
}

void Game::say(const QStringList& lines, std::function<void()> then) {
    clearInput();
    m_dialog = lines;
    m_afterDialog = std::move(then);
    viewport()->update();
}

void Game::advanceDialog() {
    m_dialog.removeFirst();
    viewport()->update();
    if (m_dialog.isEmpty() && m_afterDialog)
        std::exchange(m_afterDialog, {})(); // may start a new dialog or battle
}

bool Game::talkToFacing() {
    if (m_player->isMoving())
        return false;
    const QPoint target = m_player->tile() + directionOffset(m_player->facing());
    for (Npc* npc : m_npcs) {
        if (npc->info().tile == target) {
            npc->face(opposite(m_player->facing()));
            talkTo(npc);
            return true;
        }
    }
    return false;
}

void Game::talkTo(Npc* npc) {
    const NpcInfo& info = npc->info();
    if (info.isTrainer() && !m_beatenTrainers.contains(info.id)) {
        say(info.greeting, [this, npc] {
            npc->setAlert(false);
            startTrainerBattle(npc);
        });
    } else {
        say(info.isTrainer() ? info.afterwards : info.greeting,
            [npc] { npc->face(npc->info().facing); });
    }
}

Npc* Game::trainerWatching(QPoint tile) const {
    for (Npc* npc : m_npcs) {
        const NpcInfo& info = npc->info();
        if (!info.isTrainer() || m_beatenTrainers.contains(info.id))
            continue;
        QPoint seen = info.tile;
        for (int i = 0; i < info.sight; ++i) {
            seen += directionOffset(info.facing);
            if (!m_map->isWalkable(seen.x(), seen.y()))
                break;
            if (seen == tile)
                return npc;
        }
    }
    return nullptr;
}

void Game::drawForeground(QPainter* painter, const QRectF& rect) {
    QGraphicsView::drawForeground(painter, rect); // battle and party screens
    if (m_dialog.isEmpty() || scene() != m_scene)
        return;
    painter->save();
    painter->translate(mapToScene(QPoint(0, 0)));
    painter->setRenderHint(QPainter::Antialiasing);
    drawMessageBox(painter, m_dialog.first());
    painter->restore();
}

void Game::addPickups() {
    for (const PickupInfo& info : allPickups()) {
        if (m_collected.contains(info.id))
            continue;
        m_pickups.append(new Pickup(info));
        m_scene->addItem(m_pickups.last());
    }
}

bool Game::takePickup(QPoint tile) {
    for (int i = 0; i < m_pickups.size(); ++i) {
        const PickupInfo& info = m_pickups[i]->info();
        if (info.tile != tile)
            continue;
        m_bag.add(info.items);
        m_collected.append(info.id);
        delete m_pickups.takeAt(i); // also removes it from the scene
        say({QString("You found %1!").arg(describeItems(info.items))});
        saveGame();
        return true;
    }
    return false;
}

void Game::openParty() {
    clearInput();
    m_partyScene = new PartyScene(m_party, m_bag, this);
    connect(m_partyScene, &PartyScene::finished, this, &Game::closeParty);
    setScene(m_partyScene);
}

void Game::closeParty() {
    clearInput();
    setScene(m_scene);
    m_partyScene->deleteLater(); // it is still emitting finished()
    m_partyScene = nullptr;
    updateCamera();
    saveGame();
}

void Game::loadGame() {
    if (!QFile::exists(m_savePath))
        return; // new game

    const auto save = readSave(m_savePath);
    if (!save) {
        // Keep the unreadable save so the new game doesn't overwrite it.
        const QString backup = m_savePath + ".unreadable-"
                               + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz");
        if (QFile::rename(m_savePath, backup)) {
            setWindowTitle("Creature RPG - save could not be read, started a new game");
        } else {
            m_savePath.clear();
            setWindowTitle("Creature RPG - save could not be read, saving is off");
        }
        return;
    }

    m_party = save->party;
    m_beatenTrainers = save->beatenTrainers;
    m_bag = save->bag;
    m_collected = save->collected;
    if (m_map->isWalkable(save->tile.x(), save->tile.y()))
        m_player->placeAt(save->tile);

    // The game was closed as the last creature fainted: finish that loss.
    const bool anyHealthy = std::any_of(m_party.begin(), m_party.end(),
                                        [](const Creature& c) { return !c.fainted(); });
    if (!anyHealthy) {
        healParty();
        m_player->placeAt(kStartTile);
    }
}

void Game::saveGame() {
    if (m_savePath.isEmpty())
        return;
    if (!writeSave(m_savePath, {m_party, m_player->tile(), m_beatenTrainers, m_bag, m_collected}))
        setWindowTitle("Creature RPG - could not save!");
}

void Game::healParty() {
    for (Creature& c : m_party)
        c.heal();
}

void Game::updateCamera() {
    centerOn(m_player->pos() + QPointF(TileMap::TileSize / 2.0, TileMap::TileSize / 2.0));
}
