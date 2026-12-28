#include "Game.h"

#include <QApplication>
#include <QStandardPaths>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    app.setApplicationName("CreatureRPG");

    Game game(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/save.json");
    game.show();

    return app.exec();
}
