#include "SoundPlayer.h"

#include <QDataStream>
#include <QFile>
#include <QSoundEffect>
#include <QUrl>

namespace {
constexpr float kVolume = 0.35f;
constexpr float kMusicVolume = 0.22f;

bool writeWav(const QString& path, const std::vector<std::int16_t>& samples, int rate) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    const quint32 bytes = quint32(samples.size() * 2);
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    out.writeRawData("RIFF", 4);
    out << quint32(36 + bytes);
    out.writeRawData("WAVEfmt ", 8);
    out << quint32(16) << quint16(1) << quint16(1) // PCM, mono
        << quint32(rate) << quint32(rate * 2) << quint16(2) << quint16(16);
    out.writeRawData("data", 4);
    out << bytes;
    for (std::int16_t s : samples)
        out << qint16(s);
    return out.status() == QDataStream::Ok;
}
} // namespace

SoundPlayer::SoundPlayer(QObject* parent) : QObject(parent), m_effects(std::size_t(Sound::Count)),
      m_tunes(std::size_t(Track::Count)) {
    for (std::size_t i = 0; i < m_effects.size(); ++i) {
        const auto samples = synthesize(Sound(i));
        const QString path = m_dir.filePath(QString("%1.wav").arg(i));
        if (samples.empty() || !writeWav(path, samples, SampleRate))
            continue;
        m_effects[i] = new QSoundEffect(this);
        m_effects[i]->setSource(QUrl::fromLocalFile(path));
        m_effects[i]->setVolume(kVolume);
    }
}

void SoundPlayer::play(Sound sound) {
    QSoundEffect* effect = m_effects.at(std::size_t(sound));
    if (effect && !m_muted)
        effect->play();
}

void SoundPlayer::setMuted(bool muted) {
    m_muted = muted;
    for (QSoundEffect* effect : m_effects) {
        if (effect && muted)
            effect->stop();
    }
    updateMusic();
}

void SoundPlayer::setMusicMuted(bool muted) {
    m_musicMuted = muted;
    updateMusic();
}

void SoundPlayer::playMusic(Track track) {
    m_track = track;
    updateMusic();
}

void SoundPlayer::updateMusic() {
    QSoundEffect* wanted = nullptr;
    if (m_track != Track::None && !m_muted && !m_musicMuted) {
        QSoundEffect*& tune = m_tunes.at(std::size_t(m_track));
        if (!tune) {
            const QString path = m_dir.filePath(QString("music%1.wav").arg(int(m_track)));
            if (writeWav(path, synthesizeMusic(m_track), MusicRate)) {
                tune = new QSoundEffect(this);
                tune->setSource(QUrl::fromLocalFile(path));
                tune->setVolume(kMusicVolume);
                tune->setLoopCount(QSoundEffect::Infinite);
            }
        }
        wanted = tune;
    }
    if (wanted == m_playing)
        return;
    if (m_playing)
        m_playing->stop();
    m_playing = wanted;
    if (m_playing)
        m_playing->play();
}
