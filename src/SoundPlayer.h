#pragma once

#include "Sound.h"

#include <QObject>
#include <QTemporaryDir>
#include <vector>

class QSoundEffect;

// Plays sound effects. Stays silent if there is no audio device.
class SoundPlayer : public QObject {
public:
    explicit SoundPlayer(QObject* parent = nullptr);

    void play(Sound sound);
    bool muted() const { return m_muted; }
    void setMuted(bool muted);

private:
    QTemporaryDir m_dir; // QSoundEffect can only load from files
    std::vector<QSoundEffect*> m_effects; // by Sound; null for None
    bool m_muted = false;
};
