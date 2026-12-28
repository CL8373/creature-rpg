#pragma once

#include "Creature.h"

#include <QColor>
#include <QFont>
#include <QPointF>
#include <QRectF>
#include <QString>

class QPainter;

// Drawing helpers shared by the battle and party screens.
QColor typeColor(Type type);
QString typeName(Type type);
QFont pixelFont(int size);
void drawBar(QPainter* p, const QRectF& r, double fraction, const QColor& color);
void drawHpBar(QPainter* p, const QRectF& r, double fraction); // green, yellow, red

// Text box along the bottom of a 240x160 screen. Usually has an arrow, for "press Enter".
void drawMessageBox(QPainter* p, const QString& text, bool arrow = true);

// A name, level and HP bar in a rounded box; just the empty box if c is null.
void drawCreatureRow(QPainter* p, const QRectF& row, const Creature* c, bool selected, bool picked);

// Placeholder creature art in a 48x48 box: replace with sprites later.
void drawCreature(QPainter* p, const Species& species, QPointF topLeft, bool fromBehind);
