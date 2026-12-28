#pragma once

#include "Bag.h"

#include <QGraphicsItem>
#include <QPoint>
#include <QString>
#include <vector>

// Items lying on the map, each collected once by walking onto it.
struct PickupInfo {
    QString id; // stored in save files, so don't change it once released
    QString map; // MapInfo id
    QPoint tile;
    Bag items;
};

const std::vector<PickupInfo>& allPickups();

QString describeItems(const Bag& items); // e.g. "2 potions and 1 capture orb"

class Pickup : public QGraphicsItem {
public:
    explicit Pickup(const PickupInfo& info);

    const PickupInfo& info() const { return m_info; }

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

private:
    const PickupInfo& m_info; // lives in allPickups()
};
