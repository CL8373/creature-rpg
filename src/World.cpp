#include "World.h"

const std::vector<MapInfo>& allMaps() {
    static const QStringList common = {"Cinderpup", "Puddlet", "Thornling", "Fluffowl"};
    static const std::vector<MapInfo> maps = {
        {"meadow", "Sunny Meadow", QPoint(8, 5),
         {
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
             "TTTTTTTTTTTTTTTTT=TTTTTTT",
         },
         {
             {QRect(0, 0, 16, 15), 2, 4, common},
             {QRect(16, 0, 9, 15), 5, 7, common},
         },
         {{QPoint(17, 14), "woods", QPoint(14, 1)}},
         Track::Meadow},

        {"woods", "Whispering Woods", QPoint(14, 1),
         {
             "TTTTTTTTTTTTTT=TTTTTTTTTTTTTTT",
             "T.............=..............T",
             "T.......TTTTT.=......TTT.....T",
             "T.......TTTTT.=.+....TTT.....T",
             "T.\"\"\".........=..............T",
             "T.\"\"\".=========..............T",
             "T.\"\"\".=...........~~~~~~~~...T",
             "T.\"\"\".=..TTTT....~~~~~~~~~...T",
             "T.\"\"\".=..TTTT....~~~~~~~~~...T",
             "T.\"\"\".=..TTTT....~~~~~~~~~...T",
             "T.\"\"\".=..TTTT....~~~~~~~~....T",
             "T.....=......................T",
             "T.....=================......T",
             "T.....................=.\"\"\"\".T",
             "T.TTT....\"\"\"\"\"\"..TTT..=.\"\"\"\".T",
             "T.TTT....\"\"\"\"\"\"..TTT..=.\"\"\"\".T",
             "T........\"\"\"\"\"\"..TTT..=.\"\"\"\".T",
             "T........\"\"\"\"\"\"..TTT..=.\"\"\"\".T",
             "T............................T",
             "TTTTTTTTTTTTTTTTTTTTTT=TTTTTTT",
         },
         {
             {QRect(0, 0, 8, 12), 8, 10, {"Glimmoth", "Mossback", "Thornling", "Fluffowl"}},
             {QRect(8, 13, 9, 6), 10, 12, {"Glimmoth", "Mossback", "Magmole", "Ripplefin"}},
             {QRect(22, 12, 8, 7), 12, 14, {"Magmole", "Ripplefin", "Mossback", "Glimmoth"}},
         },
         {{QPoint(14, 0), "meadow", QPoint(17, 13)}, {QPoint(22, 19), "mountain", QPoint(14, 1)}},
         Track::Woods},

        {"mountain", "Cragtop Mountain", QPoint(14, 1),
         {
             "RRRRRRRRRRRRRR=RRRRRRRRRRRRR",
             "R,,,,,,,,RR,,,=,,,,,,,,,,,,R",
             "R,,,,,,,,,,,,,=,,+;;;;;;;,,R",
             "R,,,===========,,,;;;;;;;,,R",
             "R,,,=,,RR,,,,,,,,,;;;;;;;,,R",
             "R,,,=,,,,,,,,,,,,,,,,,,,,,,R",
             "RRRR=,RRRRRRRRRRRRRRRRRRRRRR",
             "R,,,=,,,,,,,,,;;;;;;,,,,~~~R",
             "R,R,=,,,,,,,,,,,,,,,R,,,~~~R",
             "R,,,===================,,,,R",
             "R,,,,,,,;;;;;;,,,,,,,,=,,,,R",
             "R,,,,,,,;;;;;;,,,,,,,,=,,,,R",
             "RRRRRRRRRRRRRRRRRRRRRR=,RRRR",
             "R,,,,,,,,,+,;;;;;;;,,,=,,,,R",
             "R,,,,,,,,,,,;;;;;;;,,,=,,,RR",
             "R,,,,,=================,,,,R",
             "R,,,,,=,,,,,,,,,,,,,,,,,,,,R",
             "RRRRRR=,RRRRRRRRRRRRRRRRRRRR",
             "R,,,,,=,,,,,,,,,,,,,,,,,,,,R",
             "R,,,,,=,,,,,,,,,R,;;;;;;;,,R",
             "R,,,,,========,,,,;;;;;;;,,R",
             "R,RR,,,,,,,,,,,,,,;;;;;;;,,R",
             "R,,,,,,,,,,R,,,,,,,,,,,,,,,R",
             "RRRRRRRRRRRRRRRRRRRRRRRRRRRR",
         },
         {
             {QRect(0, 0, 28, 6), 15, 17, {"Pebblit", "Skyrill", "Magmole", "Glimmoth"}},
             {QRect(0, 6, 28, 6), 17, 19, {"Pebblit", "Skyrill", "Icicub", "Ripplefin"}},
             {QRect(0, 12, 28, 5), 19, 21, {"Emberwing", "Icicub", "Pebblit", "Mossback"}},
             {QRect(0, 17, 28, 7), 21, 23, {"Emberwing", "Icicub", "Skyrill", "Bouldergon"}},
         },
         {{QPoint(14, 0), "woods", QPoint(22, 18)}},
         Track::Mountain,
         true},
    };
    return maps;
}

const MapInfo* findMap(const QString& id) {
    for (const MapInfo& map : allMaps()) {
        if (map.id == id)
            return &map;
    }
    return nullptr;
}
