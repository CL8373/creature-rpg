#include "SaveGame.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace {
constexpr int kSaveVersion = 1;
}

static QJsonArray toJson(const Party& creatures) {
    QJsonArray array;
    for (const Creature& c : creatures) {
        array.append(QJsonObject{{"species", QString::fromStdString(c.name())},
                                 {"xp", c.xp()},
                                 {"hp", c.hp()}});
    }
    return array;
}

// Returns false if any creature is invalid.
static bool fromJson(const QJsonArray& array, Party& creatures) {
    for (const QJsonValue& value : array) {
        const QJsonObject c = value.toObject();
        const Species* species = findSpecies(c["species"].toString().toStdString());
        if (!species || !c["xp"].isDouble() || !c["hp"].isDouble())
            return false;
        creatures.push_back(Creature::restore(*species, c["xp"].toInt(), c["hp"].toInt()));
    }
    return true;
}

static QStringList toStrings(const QJsonArray& array) {
    QStringList strings;
    for (const QJsonValue& value : array)
        strings.append(value.toString());
    return strings;
}

bool writeSave(const QString& path, const SaveData& data) {
    const QJsonObject root{{"version", kSaveVersion},
                           {"map", data.place.map},
                           {"x", data.place.tile.x()},
                           {"y", data.place.tile.y()},
                           {"respawnMap", data.respawn.map},
                           {"respawnX", data.respawn.tile.x()},
                           {"respawnY", data.respawn.tile.y()},
                           {"party", toJson(data.party)},
                           {"storage", toJson(data.storage)},
                           {"seen", QJsonArray::fromStringList(data.seen)},
                           {"caught", QJsonArray::fromStringList(data.caught)},
                           {"muted", data.muted},
                           {"musicMuted", data.musicMuted},
                           {"beatenTrainers", QJsonArray::fromStringList(data.beatenTrainers)},
                           {"orbs", data.bag.orbs},
                           {"potions", data.bag.potions},
                           {"collected", QJsonArray::fromStringList(data.collected)}};

    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return false;
    // QSaveFile only replaces the old save once the new one is fully written.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson());
    return file.commit();
}

std::optional<SaveData> readSave(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return std::nullopt;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    if (root["version"].toInt() != kSaveVersion)
        return std::nullopt;

    SaveData data;
    // Saves from before there were several maps are all from the meadow.
    data.place = {root["map"].toString("meadow"), QPoint(root["x"].toInt(-1), root["y"].toInt(-1))};
    data.respawn = {root["respawnMap"].toString(),
                    QPoint(root["respawnX"].toInt(-1), root["respawnY"].toInt(-1))};
    // Older saves have no items: they get what a new game starts with.
    data.bag.orbs = qBound(0, root["orbs"].toInt(data.bag.orbs), 999);
    data.bag.potions = qBound(0, root["potions"].toInt(data.bag.potions), 999);
    data.muted = root["muted"].toBool();
    data.musicMuted = root["musicMuted"].toBool();
    // Lists that are missing in older saves come out empty.
    data.collected = toStrings(root["collected"].toArray());
    data.beatenTrainers = toStrings(root["beatenTrainers"].toArray());
    data.seen = toStrings(root["seen"].toArray());
    data.caught = toStrings(root["caught"].toArray());
    if (!fromJson(root["party"].toArray(), data.party)
        || !fromJson(root["storage"].toArray(), data.storage))
        return std::nullopt;
    if (data.party.empty() || data.party.size() > Battle::MaxPartySize)
        return std::nullopt;
    return data;
}
