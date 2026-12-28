#pragma once

#include "Music.h"
#include "Sound.h"

#include <QObject>
#include <QTemporaryDir>
#include <vector>

class QSoundEffect;

// Plays sound effects and background music. Stays silent if there is no audio device.
class SoundPlayer : public QObject {
public:
    explicit SoundPlayer(QObject* parent = nullptr);

    void play(Sound sound);
    void playMusic(Track track); // loops until changed; None for silence

    // Muting everything also silences the music.
    bool muted() const { return m_muted; }
    void setMuted(bool muted);
    bool musicMuted() const { return m_musicMuted; }
    void setMusicMuted(bool muted);

private:
    void updateMusic();

    QTemporaryDir m_dir; // QSoundEffect can only load from files
    std::vector<QSoundEffect*> m_effects; // by Sound; null for None
    std::vector<QSoundEffect*> m_tunes;   // by Track; made when first needed
    Track m_track = Track::None;
    QSoundEffect* m_playing = nullptr;    // the tune playing now, if any
    bool m_muted = false;
    bool m_musicMuted = false;
};
