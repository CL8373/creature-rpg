// Checks the hand-written maps, exits, characters and items for mistakes.
#include "Npc.h"
#include "Pickup.h"
#include "TileMap.h"
#include "World.h"

#include <QSet>
#include <iostream>
#include <memory>

static int failures = 0;
static void check(bool ok, const QString& what) {
    if (!ok) {
        ++failures;
        std::cerr << "FAILED: " << what.toStdString() << "\n";
    }
}

using Spot = std::pair<QString, QPoint>;

static QSet<Spot> peopleTiles(const QSet<QString>& beaten) {
    QSet<Spot> tiles;
    for (const NpcInfo& n : allNpcs()) {
        const bool moved = beaten.contains(n.id) && !n.stepAside.empty();
        tiles.insert({n.map, moved ? n.stepAside.front() : n.tile});
    }
    return tiles;
}

// Everywhere the player can walk from the start of the game.
static QSet<Spot> reachable(const QSet<QString>& beaten) {
    const QSet<Spot> people = peopleTiles(beaten);
    QSet<Spot> seen;
    QVector<Spot> todo{{allMaps().front().id, allMaps().front().entry}};
    while (!todo.isEmpty()) {
        const Spot spot = todo.takeLast();
        const MapInfo* info = findMap(spot.first);
        if (!info || seen.contains(spot) || people.contains(spot)
            || !TileMap(info->rows).isWalkable(spot.second.x(), spot.second.y()))
            continue;
        seen.insert(spot);
        bool left = false;
        for (const Exit& e : info->exits) {
            if (e.tile == spot.second) {
                todo.append({e.toMap, e.toTile});
                left = true;
            }
        }
        for (Direction d : {Direction::Up, Direction::Down, Direction::Left, Direction::Right}) {
            if (!left)
                todo.append({spot.first, spot.second + directionOffset(d)});
        }
    }
    return seen;
}

int main() {
    QSet<QString> everyone;
    for (const NpcInfo& n : allNpcs())
        everyone.insert(n.id);
    const QSet<Spot> reach = reachable(everyone);
    QSet<QString> ids;
    auto unique = [&](const QString& id) {
        check(!ids.contains(id), "duplicate id " + id);
        ids.insert(id);
    };

    for (const MapInfo& map : allMaps()) {
        unique(map.id);
        check(map.name.size() <= 16, map.id + ": name too long for the banner");
        const TileMap tiles(map.rows);
        for (const QString& row : map.rows)
            check(row.size() == tiles.width(), map.id + ": uneven row " + row);
        check(tiles.isWalkable(map.entry.x(), map.entry.y()), map.id + ": blocked entry");
        check(reach.contains({map.id, map.entry}), map.id + ": can't be reached");

        QSet<QPoint> exits;
        for (const Exit& e : map.exits) {
            exits.insert(e.tile);
            check(tiles.isWalkable(e.tile.x(), e.tile.y()), map.id + ": blocked exit");
            check(reach.contains({e.toMap, e.toTile}), map.id + ": exit leads nowhere");
        }
        for (const EncounterZone& zone : map.zones) {
            check(zone.minLevel >= 1 && zone.minLevel <= zone.maxLevel, map.id + ": bad levels");
            check(!zone.species.isEmpty(), map.id + ": empty zone");
            for (const QString& s : zone.species)
                check(findSpecies(s.toStdString()), map.id + ": unknown creature " + s);
        }
        for (int y = 0; y < tiles.height(); ++y) {
            for (int x = 0; x < tiles.width(); ++x) {
                const QPoint p(x, y);
                const bool edge = x == 0 || y == 0 || x == tiles.width() - 1 || y == tiles.height() - 1;
                const QString at = QString("%1 at %2,%3").arg(map.id).arg(x).arg(y);
                if (edge)
                    check(!tiles.isWalkable(x, y) || exits.contains(p), "open edge in " + at);
                if (tiles.hasWildCreatures(x, y)) {
                    bool covered = false;
                    for (const EncounterZone& zone : map.zones)
                        covered = covered || zone.area.contains(p);
                    check(covered, "grass without creatures in " + at);
                }
            }
        }
    }

    QSet<Spot> people;
    for (const NpcInfo& n : allNpcs()) {
        unique(n.id);
        const MapInfo* map = findMap(n.map);
        check(map, n.id + ": unknown map");
        if (!map)
            continue;
        const TileMap tiles(map->rows);
        check(tiles.isWalkable(n.tile.x(), n.tile.y()), n.id + ": standing in something");
        check(!people.contains({n.map, n.tile}), n.id + ": shares a tile");
        people.insert({n.map, n.tile});
        check(n.stepAside.empty() || n.stepAside.size() >= 2,
              n.id + ": needs two tiles to step to, in case the player is on one");
        for (const QPoint& p : n.stepAside)
            check(reach.contains({n.map, p}) || p == n.stepAside.front(), n.id + ": bad step");
        check(n.makeParty().size() == n.party.size(), n.id + ": unknown creature");
        for (const QStringList& lines : {n.greeting, n.defeated, n.afterwards}) {
            for (const QString& line : lines)
                check(line.size() <= 69, n.id + ": line too long for the box: " + line);
        }
    }

    for (const PickupInfo& item : allPickups()) {
        unique(item.id);
        check(reach.contains({item.map, item.tile}), item.id + ": can't be reached");
        for (const NpcInfo& n : allNpcs()) {
            for (int i = 1; n.isTrainer() && n.map == item.map && i <= n.sight; ++i)
                check(n.tile + directionOffset(n.facing) * i != item.tile,
                      item.id + ": watched by " + n.id);
        }
    }

    // Every creature can be found in the wild, or evolves from one that can.
    QSet<QString> obtainable;
    for (const MapInfo& map : allMaps()) {
        for (const EncounterZone& zone : map.zones)
            obtainable.unite(QSet<QString>(zone.species.begin(), zone.species.end()));
    }
    for (std::size_t pass = 0; pass < allSpecies().size(); ++pass) {
        for (const Species& s : allSpecies()) {
            if (!s.evolvesInto.empty() && obtainable.contains(QString::fromStdString(s.name)))
                obtainable.insert(QString::fromStdString(s.evolvesInto));
        }
    }
    for (const Species& s : allSpecies()) {
        const QString name = QString::fromStdString(s.name);
        check(obtainable.contains(name), name + ": can't be obtained");
    }

    // Captain Sol guards the way to the woods, and Elder Vesna the mountain.
    check(!reachable({}).contains({"woods", findMap("woods")->entry}), "woods aren't guarded");
    check(!reachable({"sol"}).contains({"mountain", findMap("mountain")->entry}),
          "mountain isn't guarded");

    std::cout << (failures ? "Some tests failed\n" : "All tests passed\n");
    return failures ? 1 : 0;
}
