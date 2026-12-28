#pragma once

#include "Music.h"

#include <QPoint>
#include <QRect>
#include <QString>
#include <QStringList>
#include <vector>

// Wild creatures in the tall grass inside an area of the map.
struct EncounterZone {
    QRect area;
    int minLevel, maxLevel;
    QStringList species;
};

// Stepping on the tile takes the player to another map.
struct Exit {
    QPoint tile;
    QString toMap;
    QPoint toTile;
};

struct MapInfo {
    QString id; // stored in save files, so don't change it once released
    QString name;
    QPoint entry; // a safe tile, used if a saved position is no longer valid
    QStringList rows; // see TileMap for the legend
    std::vector<EncounterZone> zones; // the first one containing the player is used
    std::vector<Exit> exits;
    Track music = Track::None;
    bool mountain = false; // rocky battle background
};

// The first map is where a new game starts.
const std::vector<MapInfo>& allMaps();
const MapInfo* findMap(const QString& id); // null if unknown
