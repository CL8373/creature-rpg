#include "SoundPlayer.h"

#include <QDataStream>
#include <QFile>
#include <QSoundEffect>
#include <QUrl>

namespace {
constexpr float kVolume = 0.35f;

bool writeWav(const QString& path, const std::vector<std::int16_t>& samples) {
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
        << quint32(SampleRate) << quint32(SampleRate * 2) << quint16(2) << quint16(16);
    out.writeRawData("data", 4);
    out << bytes;
    for (std::int16_t s : samples)
        out << qint16(s);
    return out.status() == QDataStream::Ok;
}
} // namespace

SoundPlayer::SoundPlayer(QObject* parent) : QObject(parent), m_effects(std::size_t(Sound::Count)) {
    for (std::size_t i = 0; i < m_effects.size(); ++i) {
        const auto samples = synthesize(Sound(i));
        const QString path = m_dir.filePath(QString("%1.wav").arg(i));
        if (samples.empty() || !writeWav(path, samples))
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
}
