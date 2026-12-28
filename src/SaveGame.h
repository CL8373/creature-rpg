#pragma once

#include "Battle.h"

#include <QPoint>
#include <QString>
#include <QStringList>
#include <optional>

struct Place {
    QString map; // MapInfo id; empty or unknown means the start of the game
    QPoint tile;
};

// What gets written to disk, as JSON.
struct SaveData {
    Party party;
    Place place;
    QStringList beatenTrainers = {}; // NpcInfo ids
    Bag bag = {};
    QStringList collected = {};      // PickupInfo ids
    Place respawn = {};              // the last heal pad used
    bool muted = false;
    bool musicMuted = false;
    Party storage = {};
    QStringList seen = {};           // species names, for the log
    QStringList caught = {};
};

bool writeSave(const QString& path, const SaveData& data);

// Returns nothing if the file is missing, damaged or from an unknown version.
std::optional<SaveData> readSave(const QString& path);
