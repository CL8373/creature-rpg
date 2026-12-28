#pragma once

#include "Battle.h"
#include "Person.h"

#include <QGraphicsItem>
#include <QString>
#include <QStringList>
#include <vector>

// Who a character is and what they say. Add new ones in Npc.cpp.
struct NpcInfo {
    struct Member {
        const char* species;
        int level;
    };

    QString id; // stored in save files, so don't change it once released
    QString name;
    QString map; // MapInfo id
    QPoint tile;
    Direction facing;
    QColor shirt, cap;
    QStringList greeting;        // for trainers: said before the battle
    std::vector<Member> party;   // empty: just talks
    QStringList defeated;        // said right after losing
    QStringList afterwards;      // said when talked to after losing
    Bag reward = {0, 0};         // given once, for winning
    std::vector<QPoint> stepAside = {}; // if set, moves to one of these once beaten
    bool champion = false;       // beating this one shows the ending
    int sight = 3;               // how many tiles ahead a trainer notices you

    bool isTrainer() const { return !party.empty(); }
    Party makeParty() const;
};

const std::vector<NpcInfo>& allNpcs();

// A character standing on the map.
class Npc : public QGraphicsItem {
public:
    explicit Npc(const NpcInfo& info);

    const NpcInfo& info() const { return m_info; }
    QPoint tile() const { return m_tile; }
    void moveTo(QPoint tile);
    void face(Direction dir);
    void setAlert(bool alert); // show a "!" bubble

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

private:
    const NpcInfo& m_info; // lives in allNpcs()
    QPoint m_tile;
    Direction m_facing;
    bool m_alert = false;
};
