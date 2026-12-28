#pragma once

#include "Battle.h"

#include <QPoint>
#include <QString>
#include <QStringList>
#include <optional>

// What gets written to disk, as JSON.
struct SaveData {
    Party party;
    QPoint tile;
    QStringList beatenTrainers = {}; // NpcInfo ids
    Bag bag = {};
    QStringList collected = {};      // PickupInfo ids
};

bool writeSave(const QString& path, const SaveData& data);

// Returns nothing if the file is missing, damaged or from an unknown version.
std::optional<SaveData> readSave(const QString& path);
