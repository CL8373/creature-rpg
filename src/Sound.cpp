#include "Sound.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {
enum class Wave { Square, Triangle, Noise };

// One note. The pitch slides from `from` to `to` (in Hz) while it fades out.
struct Note {
    Wave wave;
    double from, to;
    double seconds;
    double volume = 0.5; // 0..1
};

// Edit these to change how the game sounds.
std::vector<Note> notesFor(Sound sound) {
    constexpr Wave Sq = Wave::Square, Tri = Wave::Triangle, Noise = Wave::Noise;
    switch (sound) {
    case Sound::Cursor:    return {{Sq, 880, 880, 0.03, 0.25}};
    case Sound::Confirm:   return {{Sq, 660, 660, 0.03, 0.3}, {Sq, 990, 990, 0.05, 0.3}};
    case Sound::Back:      return {{Sq, 660, 660, 0.03, 0.3}, {Sq, 440, 440, 0.05, 0.3}};
    case Sound::Bump:      return {{Tri, 130, 80, 0.08, 0.6}};
    case Sound::Alert:     return {{Sq, 988, 988, 0.07}, {Sq, 1319, 1319, 0.22}};
    case Sound::Pickup:    return {{Sq, 784, 784, 0.07, 0.4}, {Sq, 988, 988, 0.07, 0.4}, {Sq, 1175, 1175, 0.18, 0.4}};
    case Sound::HealPad:   return {{Tri, 523, 523, 0.12, 0.8}, {Tri, 659, 659, 0.12, 0.8}, {Tri, 784, 784, 0.12, 0.8}, {Tri, 1047, 1047, 0.35, 0.8}};
    case Sound::Travel:    return {{Tri, 300, 700, 0.25, 0.7}};
    case Sound::Encounter: return {{Sq, 220, 880, 0.15}, {Sq, 220, 880, 0.15}, {Sq, 220, 1175, 0.25}};
    case Sound::Hit:       return {{Noise, 6000, 1500, 0.14, 0.6}};
    case Sound::StrongHit: return {{Noise, 9000, 3000, 0.08, 0.8}, {Noise, 5000, 600, 0.25, 0.8}};
    case Sound::WeakHit:   return {{Noise, 2000, 800, 0.09, 0.5}};
    case Sound::Miss:      return {{Tri, 900, 350, 0.15, 0.5}};
    case Sound::Faint:     return {{Sq, 520, 90, 0.5, 0.45}};
    case Sound::SendOut:   return {{Sq, 330, 990, 0.16, 0.4}};
    case Sound::Throw:     return {{Tri, 400, 1200, 0.18, 0.7}, {Tri, 1200, 500, 0.18, 0.7}};
    case Sound::BreakFree: return {{Noise, 3000, 8000, 0.08, 0.5}, {Sq, 500, 250, 0.15, 0.4}};
    case Sound::Caught:    return {{Sq, 659, 659, 0.1, 0.4}, {Sq, 784, 784, 0.1, 0.4}, {Sq, 1047, 1047, 0.1, 0.4}, {Sq, 1319, 1319, 0.3, 0.4}};
    case Sound::Heal:      return {{Tri, 600, 900, 0.12, 0.8}, {Tri, 900, 1350, 0.2, 0.8}};
    case Sound::LevelUp:   return {{Sq, 523, 523, 0.08, 0.4}, {Sq, 659, 659, 0.08, 0.4}, {Sq, 784, 784, 0.08, 0.4}, {Sq, 1047, 1047, 0.25, 0.4}};
    case Sound::Evolve:    return {{Tri, 262, 523, 0.25, 0.8}, {Tri, 330, 659, 0.25, 0.8}, {Tri, 392, 784, 0.25, 0.8}, {Sq, 1047, 1047, 0.12, 0.4}, {Sq, 1319, 1319, 0.12, 0.4}, {Sq, 1568, 1568, 0.4, 0.4}};
    case Sound::Learn:     return {{Sq, 784, 784, 0.08, 0.4}, {Sq, 1175, 1175, 0.2, 0.4}};
    case Sound::Run:       return {{Noise, 3000, 2000, 0.05, 0.4}, {Noise, 3500, 2500, 0.05, 0.35}, {Noise, 4000, 3000, 0.05, 0.3}};
    case Sound::Refuse:    return {{Sq, 180, 180, 0.08, 0.35}, {Sq, 140, 140, 0.14, 0.35}};
    case Sound::Victory:   return {{Sq, 784, 784, 0.1, 0.4}, {Sq, 784, 784, 0.1, 0.4}, {Sq, 784, 784, 0.1, 0.4}, {Sq, 1047, 1047, 0.25, 0.4}, {Sq, 988, 988, 0.12, 0.4}, {Sq, 1047, 1047, 0.45, 0.4}};
    case Sound::Defeat:    return {{Tri, 392, 392, 0.2, 0.8}, {Tri, 330, 330, 0.2, 0.8}, {Tri, 262, 196, 0.5, 0.8}};
    case Sound::None:
    case Sound::Count:     break;
    }
    return {};
}
} // namespace

std::vector<std::int16_t> synthesize(Sound sound) {
    std::vector<std::int16_t> samples;
    std::minstd_rand random(1); // same noise every time
    std::uniform_real_distribution<double> noise(-1.0, 1.0);

    for (const Note& note : notesFor(sound)) {
        const int count = int(note.seconds * SampleRate);
        double phase = 0.0; // position within the current wave, 0..1
        double held = noise(random);
        for (int i = 0; i < count; ++i) {
            const double t = double(i) / count;
            phase += (note.from + (note.to - note.from) * t) / SampleRate;
            if (phase >= 1.0) {
                phase -= std::floor(phase);
                held = noise(random);
            }
            double value = held;
            if (note.wave == Wave::Square)
                value = phase < 0.5 ? 1.0 : -1.0;
            else if (note.wave == Wave::Triangle)
                value = 4.0 * std::abs(phase - 0.5) - 1.0;

            // Start and end every note at silence, to avoid clicks.
            const double attack = std::min(1.0, i / (0.002 * SampleRate));
            const double decay = std::pow(1.0 - t, 1.2);
            samples.push_back(std::int16_t(value * attack * decay * note.volume * 32000));
        }
    }
    return samples;
}
