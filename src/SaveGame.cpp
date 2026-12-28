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

bool writeSave(const QString& path, const SaveData& data) {
    QJsonArray party;
    for (const Creature& c : data.party) {
        party.append(QJsonObject{{"species", QString::fromStdString(c.name())},
                                 {"xp", c.xp()},
                                 {"hp", c.hp()}});
    }
    const QJsonObject root{{"version", kSaveVersion},
                           {"map", data.place.map},
                           {"x", data.place.tile.x()},
                           {"y", data.place.tile.y()},
                           {"respawnMap", data.respawn.map},
                           {"respawnX", data.respawn.tile.x()},
                           {"respawnY", data.respawn.tile.y()},
                           {"party", party},
                           {"muted", data.muted},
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
    for (const QJsonValue& id : root["collected"].toArray())
        data.collected.append(id.toString());
    for (const QJsonValue& id : root["beatenTrainers"].toArray()) // missing in older saves
        data.beatenTrainers.append(id.toString());
    for (const QJsonValue& value : root["party"].toArray()) {
        const QJsonObject c = value.toObject();
        const Species* species = findSpecies(c["species"].toString().toStdString());
        if (!species || !c["xp"].isDouble() || !c["hp"].isDouble())
            return std::nullopt;
        data.party.push_back(Creature::restore(*species, c["xp"].toInt(), c["hp"].toInt()));
    }
    if (data.party.empty() || data.party.size() > Battle::MaxPartySize)
        return std::nullopt;
    return data;
}
