// Tests for saving and loading. Uses a temporary folder, never the real save.
#include "SaveGame.h"

#include <QFile>
#include <QTemporaryDir>
#include <iostream>

static int failures = 0;
#define CHECK(cond) \
    do { if (!(cond)) { ++failures; std::cerr << "FAILED line " << __LINE__ << ": " #cond "\n"; } } while (0)

int main() {
    QTemporaryDir dir;
    const QString path = dir.filePath("new folder/save.json");
    CHECK(!readSave(path));

    { // Everything survives a round trip.
        Creature a(allSpecies()[0], 7), b(allSpecies()[3], 3);
        a.gainXp(20);
        a.takeDamage(4);
        b.takeDamage(999);
        CHECK(writeSave(path, {{a, b}, {"woods", QPoint(3, 4)}, {"mika"}, {7, 0}, {"northeast"},
                               {"meadow", QPoint(10, 5)}, true, true, {b, a, b}, {"Puddlet"}, {"Fluffowl"}}));
        const auto s = readSave(path);
        CHECK(s && s->party.size() == 2 && s->place.tile == QPoint(3, 4));
        CHECK(s && s->place.map == "woods" && s->muted && s->musicMuted);
        CHECK(s && s->storage.size() == 3 && s->storage[1].name() == a.name());
        CHECK(s && s->seen == QStringList{"Puddlet"} && s->caught == QStringList{"Fluffowl"});
        CHECK(s && s->respawn.map == "meadow" && s->respawn.tile == QPoint(10, 5));
        CHECK(s && s->bag.orbs == 7 && s->bag.potions == 0);
        CHECK(s && s->collected == QStringList{"northeast"});
        CHECK(s && s->beatenTrainers == QStringList{"mika"});
        if (s && s->party.size() == 2) {
            const Creature& c = s->party[0];
            CHECK(c.name() == a.name() && c.level() == 7 && c.xp() == a.xp() && c.hp() == a.hp());
            CHECK(s->party[1].fainted());
        }
    }
    { // Bad files are rejected; out-of-range numbers are clamped.
        auto load = [&](const QByteArray& text) {
            QFile f(path);
            CHECK(f.open(QIODevice::WriteOnly));
            f.write(text);
            f.close();
            return readSave(path);
        };
        const QByteArray one = R"({"species":"Puddlet","xp":125,"hp":9999})";
        auto wrap = [](const QByteArray& party) {
            return R"({"version":1,"x":1,"y":1,"party":[)" + party + "]}";
        };
        CHECK(!load(""));
        CHECK(!load("{ not json"));
        CHECK(!load(wrap("")));
        CHECK(!load(wrap(R"({"species":"Nobody","xp":1,"hp":1})")));
        CHECK(!load(wrap(R"({"species":"Puddlet"})")));
        CHECK(!load(wrap(one + "," + one + "," + one + "," + one + "," + one + "," + one + "," + one)));
        CHECK(!load(wrap(one).replace("\"version\":1", "\"version\":99")));
        const auto s = load(wrap(one)); // has no trainers or items, like older saves
        CHECK(s && s->beatenTrainers.isEmpty() && s->collected.isEmpty());
        CHECK(s && s->place.map == "meadow" && s->respawn.map.isEmpty() && !s->muted && !s->musicMuted);
        CHECK(s && s->storage.empty() && s->seen.isEmpty() && s->caught.isEmpty());
        CHECK(s && s->bag.orbs == Bag{}.orbs && s->bag.potions == Bag{}.potions);
        CHECK(s && s->party[0].level() == 5 && s->party[0].hp() == s->party[0].maxHp());
        const auto low = load(wrap(R"({"species":"Puddlet","xp":-5,"hp":-5})"));
        CHECK(low && low->party[0].level() == 1 && low->party[0].hp() == 0);
    }

    std::cout << (failures ? "Some tests failed\n" : "All tests passed\n");
    return failures ? 1 : 0;
}
