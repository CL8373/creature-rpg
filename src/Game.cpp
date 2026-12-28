#include "Game.h"
#include "BattleScene.h"
#include "CreatureArt.h"
#include "EndingScene.h"
#include "LogScene.h"
#include "Npc.h"
#include "PartyScene.h"
#include "Pickup.h"
#include "Player.h"
#include "SaveGame.h"
#include "SoundPlayer.h"
#include "StorageScene.h"
#include "TileMap.h"
#include "TitleScene.h"
#include "World.h"

#include <QCloseEvent>
#include <QDateTime>
#include <QFile>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QRandomGenerator>
#include <algorithm>
#include <utility>

namespace {
constexpr int kEncounterPercent = 10; // per step in tall grass
constexpr int kStarterLevel = 5;
constexpr double kBannerSeconds = 2.5;
} // namespace

Game::Game(const QString& savePath, QWidget* parent)
    : QGraphicsView(parent), m_sounds(new SoundPlayer(this)),
      m_rng(QRandomGenerator::global()->generate()), m_savePath(savePath) {
    setWindowTitle("Creature RPG");

    m_scene = new QGraphicsScene(this);
    setScene(m_scene);

    loadGame();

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

    openTitle();
}

void Game::keyPressEvent(QKeyEvent* event) {
    if (event->isAutoRepeat())
        return;
    const int key = event->key();
    if (key == Qt::Key_M) {
        toggleSound();
        return;
    }
    if (key == Qt::Key_N) {
        toggleMusic();
        return;
    }
    if (m_title) {
        m_title->handleKey(key);
        return;
    }
    if (m_battle) {
        m_battle->handleKey(key);
        return;
    }
    if (m_menu) {
        m_menu->handleKey(key);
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
    switch (key) {
    case Qt::Key_P:
        openParty();
        return;
    case Qt::Key_L:
        recordCreatures();
        openMenu(new LogScene(m_seen, m_caught, this));
        return;
    case Qt::Key_B: {
        const QPoint t = m_player->tile();
        if (!m_player->isMoving() && m_map->tileAt(t.x(), t.y()) == Tile::HealPad)
            openMenu(new StorageScene(m_party, m_storage, this));
        else
            showBanner("Find a heal pad");
        return;
    }
    default:
        break;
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

void Game::showBanner(const QString& text) {
    m_banner = text;
    m_bannerTime = kBannerSeconds;
    viewport()->update();
}

void Game::toggleSound() {
    m_sounds->setMuted(!m_sounds->muted());
    showBanner(m_sounds->muted() ? "Sound off" : "Sound on");
    m_sounds->play(Sound::Confirm);
    saveGame();
}

void Game::toggleMusic() {
    m_sounds->setMusicMuted(!m_sounds->musicMuted());
    showBanner(m_sounds->musicMuted() ? "Music off" : "Music on");
    m_sounds->play(Sound::Confirm);
    saveGame();
}

void Game::updateMusic() {
    Track track = m_mapInfo->music;
    if (m_title)
        track = Track::Title;
    else if (m_battle && m_opponent)
        track = m_opponent->info().champion ? Track::ChampionBattle : Track::TrainerBattle;
    else if (m_battle)
        track = Track::WildBattle;
    else if (dynamic_cast<EndingScene*>(m_menu))
        track = Track::Ending;
    m_sounds->playMusic(track);
}

void Game::tick() {
    const double dt = m_clock.restart() / 1000.0;

    if (m_title) {
        m_title->tick(dt);
        return;
    }
    if (m_battle) {
        m_battle->tick(dt);
        return;
    }
    if (m_menu) {
        m_menu->tick(dt);
        return;
    }
    if (!m_dialog.isEmpty())
        return;

    if (m_bannerTime > 0) {
        m_bannerTime -= dt;
        viewport()->update();
    }

    m_bumpWait -= dt;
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
        Direction dir;
        switch (m_keyOrder[i]) {
        case Qt::Key_Up:    case Qt::Key_W: dir = Direction::Up;    break;
        case Qt::Key_Down:  case Qt::Key_S: dir = Direction::Down;  break;
        case Qt::Key_Left:  case Qt::Key_A: dir = Direction::Left;  break;
        case Qt::Key_Right: case Qt::Key_D: dir = Direction::Right; break;
        default: continue;
        }
        if (!m_player->tryMove(dir) && m_bumpWait <= 0) {
            m_sounds->play(Sound::Bump);
            m_bumpWait = 0.4;
        }
        return;
    }
}

void Game::onEnteredTile() {
    const QPoint t = m_player->tile();

    for (const Exit& exit : m_mapInfo->exits) {
        if (exit.tile == t) {
            m_sounds->play(Sound::Travel);
            enterMap({exit.toMap, exit.toTile}, m_player->facing());
            updateMusic();
            saveGame();
            return;
        }
    }

    if (Npc* trainer = trainerWatching(t)) {
        trainer->setAlert(true);
        m_sounds->play(Sound::Alert);
        talkTo(trainer);
        return;
    }

    if (takePickup(t))
        return;

    if (m_map->hasWildCreatures(t.x(), t.y())) {
        if (std::uniform_int_distribution<int>(1, 100)(m_rng) <= kEncounterPercent)
            startWildBattle();
    } else if (m_map->tileAt(t.x(), t.y()) == Tile::HealPad) {
        m_sounds->play(Sound::HealPad);
        healParty();
        m_respawn = {m_mapInfo->id, t};
        saveGame();
    }
}

void Game::startWildBattle() {
    for (const EncounterZone& zone : m_mapInfo->zones) {
        if (!zone.area.contains(m_player->tile()))
            continue;
        const auto pick = std::uniform_int_distribution<int>(0, int(zone.species.size()) - 1)(m_rng);
        const int level = std::uniform_int_distribution<int>(zone.minLevel, zone.maxLevel)(m_rng);
        if (const Species* species = findSpecies(zone.species[pick].toStdString()))
            showBattle(new BattleScene(m_party, m_bag, Creature(*species, level), m_rng, this));
        return;
    }
}

void Game::startTrainerBattle(Npc* npc) {
    m_opponent = npc;
    showBattle(new BattleScene(m_party, m_bag, npc->info().makeParty(), npc->info().name,
                               m_rng, this));
}

void Game::showBattle(BattleScene* battle) {
    clearInput();
    m_battle = battle;
    m_battle->setMountain(m_mapInfo->mountain);
    m_sounds->play(Sound::Encounter);
    connect(m_battle, &BattleScene::playSound, this, [this](Sound sound) {
        if (sound == Sound::Victory || sound == Sound::Defeat)
            m_sounds->playMusic(Track::None); // let the closing tune be heard
        m_sounds->play(sound);
    });
    connect(m_battle, &BattleScene::finished, this, &Game::endBattle);
    setScene(m_battle);
    updateMusic();
}

void Game::endBattle() {
    const Battle::Outcome outcome = m_battle->outcome();
    recordCreatures();
    clearInput();
    setScene(m_scene);
    m_battle->deleteLater(); // it is still emitting finished()
    m_battle = nullptr;
    updateCamera();

    Npc* trainer = std::exchange(m_opponent, nullptr);
    if (outcome == Battle::Outcome::Lost) {
        healParty();
        enterMap(m_respawn, Direction::Down); // rebuilds the map, trainer included
    } else if (trainer) {
        m_beatenTrainers.append(trainer->info().id);
        QStringList lines = trainer->info().defeated;
        const Bag& reward = trainer->info().reward;
        if (!reward.empty()) {
            m_bag.add(reward);
            m_sounds->play(Sound::Pickup);
            lines << QString("%1 gave you %2!").arg(trainer->info().name, describeItems(reward));
        }
        say(lines, [this, trainer] {
            trainer->face(trainer->info().facing);
            stepAside(trainer, m_player->tile());
            if (trainer->info().champion)
                showEnding();
        });
    }
    updateMusic();
    saveGame();
}

void Game::say(const QStringList& lines, std::function<void()> then) {
    clearInput();
    m_dialog = lines;
    m_afterDialog = std::move(then);
    viewport()->update();
}

void Game::advanceDialog() {
    m_sounds->play(Sound::Confirm);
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
        if (npc->tile() == target) {
            npc->face(opposite(m_player->facing()));
            m_sounds->play(Sound::Confirm);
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
            [this, npc] {
                npc->face(npc->info().facing);
                if (npc->info().champion)
                    showEnding();
            });
    }
}

Npc* Game::trainerWatching(QPoint tile) const {
    for (Npc* npc : m_npcs) {
        const NpcInfo& info = npc->info();
        if (!info.isTrainer() || m_beatenTrainers.contains(info.id))
            continue;
        QPoint seen = npc->tile();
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
    if (scene() != m_scene)
        return;
    painter->save();
    painter->translate(mapToScene(QPoint(0, 0)));
    painter->setRenderHint(QPainter::Antialiasing);
    if (m_bannerTime > 0) {
        painter->setPen(QPen(QColor(64, 72, 80), 1));
        painter->setBrush(QColor(250, 248, 232));
        painter->drawRoundedRect(QRectF(3, 4, 106, 18), 3, 3);
        painter->setFont(pixelFont(11));
        painter->drawText(QRectF(3, 4, 106, 18), Qt::AlignCenter, m_banner);
    }
    if (!m_dialog.isEmpty())
        drawMessageBox(painter, m_dialog.first());
    painter->restore();
}

void Game::enterMap(const Place& place, Direction facing) {
    const MapInfo* info = findMap(place.map);
    const QPoint wanted = info ? place.tile : QPoint(-1, -1);
    m_mapInfo = info ? info : &allMaps().front();

    // Rebuild the overworld from scratch: this deletes the old map and people.
    m_npcs.clear();
    m_pickups.clear();
    m_scene->clear();

    m_map = new TileMap(m_mapInfo->rows);
    m_scene->addItem(m_map);
    m_scene->setSceneRect(m_map->boundingRect());

    for (const NpcInfo& npcInfo : allNpcs()) {
        if (npcInfo.map != m_mapInfo->id)
            continue;
        Npc* npc = new Npc(npcInfo);
        m_npcs.append(npc);
        m_scene->addItem(npc);
        m_map->addObstacle(npcInfo.tile);
        if (m_beatenTrainers.contains(npcInfo.id))
            stepAside(npc, wanted);
    }
    for (const PickupInfo& pickup : allPickups()) {
        if (pickup.map != m_mapInfo->id || m_collected.contains(pickup.id))
            continue;
        m_pickups.append(new Pickup(pickup));
        m_scene->addItem(m_pickups.last());
    }

    m_player = new Player(m_map, m_map->isWalkable(wanted.x(), wanted.y()) ? wanted
                                                                          : m_mapInfo->entry);
    m_player->face(facing);
    m_scene->addItem(m_player);
    showBanner(m_mapInfo->name);
    updateCamera();
}

void Game::stepAside(Npc* npc, QPoint playerTile) {
    for (const QPoint& tile : npc->info().stepAside) {
        if (tile == playerTile)
            continue;
        m_map->removeObstacle(npc->tile());
        npc->moveTo(tile);
        m_map->addObstacle(tile);
        return;
    }
}

bool Game::takePickup(QPoint tile) {
    for (int i = 0; i < m_pickups.size(); ++i) {
        const PickupInfo& info = m_pickups[i]->info();
        if (info.tile != tile)
            continue;
        m_bag.add(info.items);
        m_sounds->play(Sound::Pickup);
        m_collected.append(info.id);
        delete m_pickups.takeAt(i); // also removes it from the scene
        say({QString("You found %1!").arg(describeItems(info.items))});
        saveGame();
        return true;
    }
    return false;
}

void Game::openParty() {
    openMenu(new PartyScene(m_party, m_bag, this));
}

void Game::openMenu(MenuScene* menu) {
    clearInput();
    m_menu = menu;
    m_sounds->play(Sound::Confirm);
    connect(m_menu, &MenuScene::playSound, m_sounds, &SoundPlayer::play);
    connect(m_menu, &MenuScene::finished, this, &Game::closeMenu);
    setScene(m_menu);
    updateMusic();
}

void Game::closeMenu() {
    m_sounds->play(Sound::Back);
    clearInput();
    setScene(m_scene);
    m_menu->deleteLater(); // it is still emitting finished()
    m_menu = nullptr;
    updateMusic();
    updateCamera();
    saveGame();
}

void Game::showEnding() {
    recordCreatures();
    openMenu(new EndingScene(m_party, int(m_caught.size()), int(m_beatenTrainers.size()), this));
}

void Game::recordCreatures() {
    auto add = [](QStringList& names, const std::string& name) {
        const QString n = QString::fromStdString(name);
        if (!names.contains(n))
            names.append(n);
    };
    if (m_battle) {
        for (const std::string& name : m_battle->battle().foesSeen())
            add(m_seen, name);
        if (const auto creature = m_battle->battle().takeForStorage())
            m_storage.push_back(*creature);
    }
    for (const Party* creatures : {&m_party, &m_storage}) {
        for (const Creature& c : *creatures) {
            add(m_seen, c.name());
            add(m_caught, c.name());
        }
    }
}

void Game::openTitle() {
    QString saved;
    if (m_hasSave) {
        const Creature& lead = m_party.front();
        saved = QString("%1 Lv%2").arg(QString::fromStdString(lead.name())).arg(lead.level());
    }
    m_title = new TitleScene(saved, this);
    connect(m_title, &TitleScene::playSound, m_sounds, &SoundPlayer::play);
    connect(m_title, &TitleScene::continueChosen, this, &Game::closeTitle);
    connect(m_title, &TitleScene::newGameChosen, this, &Game::startNewGame);
    setScene(m_title);
    updateMusic();
}

void Game::closeTitle() {
    clearInput();
    setScene(m_scene);
    m_title->deleteLater(); // it is still emitting a signal
    m_title = nullptr;
    updateMusic();
    showBanner(m_mapInfo->name);
    updateCamera();
}

void Game::startNewGame(const Species& starter) {
    if (m_hasSave) {
        // Keep one copy of the replaced game, in case this was a mistake.
        const QString previous = m_savePath + ".previous";
        QFile::remove(previous);
        QFile::copy(m_savePath, previous);
    }
    m_party = {Creature(starter, kStarterLevel)};
    m_bag = Bag{};
    m_beatenTrainers.clear();
    m_collected.clear();
    m_storage.clear();
    m_seen.clear();
    m_caught.clear();
    m_respawn = {};

    enterMap({}, Direction::Down);
    closeTitle();
    const QString name = QString::fromStdString(starter.name);
    say({QString("%1 is excited to travel with you!").arg(name),
         "Look for wild creatures in tall grass, and ask people for tips.",
         "Press P to see your party, and L for your creature log."});
    saveGame();
}

void Game::loadGame() {
    enterMap({}, Direction::Down); // a new game, unless there is a save
    if (!QFile::exists(m_savePath))
        return;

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

    m_hasSave = true;
    m_party = save->party;
    m_beatenTrainers = save->beatenTrainers;
    m_bag = save->bag;
    m_collected = save->collected;
    m_respawn = save->respawn;
    m_sounds->setMuted(save->muted);
    m_sounds->setMusicMuted(save->musicMuted);
    m_storage = save->storage;
    m_seen = save->seen;
    m_caught = save->caught;
    // Saves from before the log: count what beaten trainers used as seen.
    for (const NpcInfo& npc : allNpcs()) {
        for (const NpcInfo::Member& m : npc.party) {
            if (m_beatenTrainers.contains(npc.id) && !m_seen.contains(m.species))
                m_seen.append(m.species);
        }
    }

    // The game was closed as the last creature fainted: finish that loss.
    const bool anyHealthy = std::any_of(m_party.begin(), m_party.end(),
                                        [](const Creature& c) { return !c.fainted(); });
    if (!anyHealthy)
        healParty();
    enterMap(anyHealthy ? save->place : m_respawn, Direction::Down);
}

void Game::saveGame() {
    if (m_title || m_savePath.isEmpty())
        return;
    recordCreatures();
    if (!writeSave(m_savePath, {m_party, {m_mapInfo->id, m_player->tile()}, m_beatenTrainers,
                                m_bag, m_collected, m_respawn, m_sounds->muted(),
                                m_sounds->musicMuted(), m_storage, m_seen, m_caught}))
        setWindowTitle("Creature RPG - could not save!");
}

void Game::healParty() {
    for (Party* creatures : {&m_party, &m_storage}) {
        for (Creature& c : *creatures)
            c.heal();
    }
}

void Game::updateCamera() {
    centerOn(m_player->pos() + QPointF(TileMap::TileSize / 2.0, TileMap::TileSize / 2.0));
}
