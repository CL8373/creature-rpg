#include "Music.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <string>

namespace {
constexpr int kEighthsPerBar = 8;

// A tune is a melody over one chord per bar. The bass, the background
// pattern and the drums are worked out from the chords.
struct Tune {
    int bpm = 0;
    double pulse = 0.5;  // melody tone: 0.5 is hollow, 0.25 is bright, 0 is soft (triangle)
    double drums = 0.0;  // 0..1
    std::string chords;  // like "C Am F G"
    std::string melody;  // note:length in eighths, like "C5:2 F#5:4 R:2" (R is a rest)
};

Tune tuneFor(Track track) {
    switch (track) {
    case Track::Title:
        return {100, 0.25, 0.4, "C Am F G C Am F G",
                "E5:3 G5:1 C6:4  B5:2 A5:2 E5:4  A5:3 G5:1 F5:2 A5:2  G5:6 R:2 "
                "E5:3 G5:1 C6:2 D6:2  E6:4 C6:4  D6:2 C6:2 A5:2 F5:2  G5:4 B5:2 D6:2"};
    case Track::Meadow:
        return {112, 0.5, 0.35, "G D Em C G D C D Em C G D Em C D D",
                "B4:2 D5:2 G5:3 A5:1  F#5:3 E5:1 D5:4  E5:2 G5:2 B5:3 A5:1  G5:3 F#5:1 E5:4 "
                "D5:2 G5:2 B5:2 D6:2  A5:4 F#5:2 A5:2  G5:2 E5:2 C5:2 E5:2  D5:6 R:2 "
                "G5:3 F#5:1 E5:2 B4:2  E5:4 G5:4  B5:3 A5:1 G5:2 D5:2  A5:6 R:2 "
                "B5:2 G5:2 E5:2 G5:2  C6:3 B5:1 A5:2 G5:2  F#5:2 A5:2 D6:4  C6:2 A5:2 F#5:2 R:2"};
    case Track::Woods:
        return {84, 0.0, 0.0, "Am F C G Am F E E",
                "A4:4 C5:2 E5:2  F5:6 E5:2  G5:4 E5:4  D5:6 R:2 "
                "C5:4 E5:2 A5:2  G5:2 F5:2 C5:4  G#4:4 B4:2 E5:2  B4:6 R:2"};
    case Track::Mountain:
        return {120, 0.25, 0.5, "Dm C Bb C Dm F C Dm Gm Dm Bb C Gm Dm A A",
                "D5:3 F5:1 A5:4  G5:3 E5:1 C5:4  D5:2 F5:2 Bb5:3 A5:1  G5:6 R:2 "
                "A5:3 D6:1 D6:4  C6:2 A5:2 F5:4  E5:2 G5:2 C6:2 G5:2  D5:6 R:2 "
                "Bb5:3 A5:1 G5:4  A5:3 G5:1 F5:4  F5:2 D5:2 F5:2 Bb5:2  C6:4 G5:4 "
                "D6:3 C6:1 Bb5:4  A5:4 D5:4  E5:2 A5:2 C#6:4  E6:4 C#6:2 A5:2"};
    case Track::WildBattle:
        return {150, 0.5, 0.8, "Am Am F G Am Am F E F G C E F G E E",
                "A5:1 A5:1 C6:2 B5:1 A5:1 G5:2  E5:2 A5:2 E5:4  F5:1 F5:1 A5:2 C6:2 A5:2  B5:3 A5:1 G5:4 "
                "A5:1 A5:1 C6:2 E6:2 C6:2  A5:2 E5:2 A5:4  A5:2 G5:2 F5:2 C5:2  E5:2 G#5:2 B5:4 "
                "C6:3 A5:1 F5:4  D6:3 B5:1 G5:4  E6:2 C6:2 G5:4  B5:2 G#5:2 E5:4 "
                "A5:2 C6:2 F6:4  D6:2 B5:2 G5:4  E5:1 G#5:1 B5:1 D6:1 E6:4  D6:2 B5:2 G#5:2 R:2"};
    case Track::TrainerBattle:
        return {160, 0.25, 0.9, "Em Em C D Em G A B C D Em Em C D B B",
                "E5:2 G5:1 A5:1 B5:4  B5:1 A5:1 G5:1 A5:1 E5:4  C5:2 E5:2 G5:4  F#5:2 A5:2 D6:4 "
                "E6:3 D6:1 B5:4  D6:2 B5:2 G5:4  A5:2 C#6:2 E6:4  D#6:4 B5:2 F#5:2 "
                "G5:3 E5:1 C6:4  A5:3 F#5:1 D6:4  B5:2 E6:2 G6:4  F#6:2 E6:2 B5:4 "
                "E6:2 C6:2 G5:4  F#6:2 D6:2 A5:4  D#6:2 F#6:2 B5:4  A5:2 F#5:2 D#5:2 R:2"};
    case Track::ChampionBattle:
        return {168, 0.25, 1.0, "Cm Ab Bb Cm Cm Ab G G Fm Cm Ab Bb Fm Cm G G",
                "C5:1 Eb5:1 G5:2 C6:4  Eb6:3 D6:1 C6:4  D6:2 Bb5:2 F5:4  G5:6 R:2 "
                "C6:1 D6:1 Eb6:2 G6:4  Ab6:2 G6:2 Eb6:4  D6:2 B5:2 G5:4  B5:2 D6:2 G6:4 "
                "F6:3 Eb6:1 C6:4  Eb6:3 D6:1 C6:4  C6:2 Eb6:2 Ab6:4  F6:2 D6:2 Bb5:4 "
                "Ab5:2 C6:2 F6:4  G6:2 Eb6:2 C6:4  B5:1 C6:1 D6:1 F6:1 G6:4  F6:2 D6:2 B5:2 R:2"};
    case Track::Ending:
        return {108, 0.25, 0.5, "F C Dm Bb F C Bb C",
                "A5:3 C6:1 F6:4  E6:2 D6:2 C6:4  D6:3 C6:1 A5:4  Bb5:2 D6:2 F6:4 "
                "C6:2 A5:2 F5:2 A5:2  G5:4 C6:4  D6:2 C6:2 Bb5:2 G5:2  C6:6 R:2"};
    case Track::None:
    case Track::Count:
        break;
    }
    return {};
}

struct Note {
    int pitch; // MIDI number (60 is middle C), or -1 for a rest
    int eighths;
};

struct Chord {
    int root; // 0..11, C is 0
    bool minor;
};

// Reads a note letter with an optional # or b. Returns -1 if it isn't one.
int readPitchClass(const std::string& text, std::size_t& pos) {
    static const std::string letters = "C D EF G A B"; // position = semitones above C
    if (pos >= text.size() || text[pos] == ' ')
        return -1;
    const auto semitone = letters.find(text[pos]);
    if (semitone == std::string::npos)
        return -1;
    ++pos;
    int pitch = int(semitone);
    if (pos < text.size() && text[pos] == '#') {
        ++pitch;
        ++pos;
    } else if (pos < text.size() && text[pos] == 'b') {
        --pitch;
        ++pos;
    }
    return (pitch + 12) % 12;
}

bool parseMelody(const std::string& text, std::vector<Note>& notes) {
    std::istringstream in(text);
    for (std::string token; in >> token;) {
        const auto colon = token.find(':');
        if (colon == std::string::npos || colon + 2 != token.size())
            return false;
        const int length = token[colon + 1] - '0';
        if (length < 1 || length > kEighthsPerBar)
            return false;
        if (token.substr(0, colon) == "R") {
            notes.push_back({-1, length});
            continue;
        }
        std::size_t pos = 0;
        const int pitch = readPitchClass(token, pos);
        if (pitch < 0 || pos + 1 != colon || token[pos] < '2' || token[pos] > '7')
            return false;
        notes.push_back({12 * (token[pos] - '0' + 1) + pitch, length});
    }
    return true;
}

bool parseChords(const std::string& text, std::vector<Chord>& chords) {
    std::istringstream in(text);
    for (std::string token; in >> token;) {
        std::size_t pos = 0;
        const int root = readPitchClass(token, pos);
        const std::string rest = root < 0 ? "?" : token.substr(pos);
        if (!rest.empty() && rest != "m")
            return false;
        chords.push_back({root, rest == "m"});
    }
    return true;
}

bool parse(const Tune& tune, std::vector<Note>& notes, std::vector<Chord>& chords) {
    if (!parseMelody(tune.melody, notes) || !parseChords(tune.chords, chords) || chords.empty())
        return false;
    // Every bar line must fall between two notes.
    int position = 0;
    for (const Note& note : notes) {
        if (position % kEighthsPerBar + note.eighths > kEighthsPerBar)
            return false;
        position += note.eighths;
    }
    return position == int(chords.size()) * kEighthsPerBar;
}

// Adds one note to the mix. It fades to silence by its end, so loops are clean.
void addTone(std::vector<float>& mix, int start, int length, int pitch, double pulse, double volume) {
    const double step = 440.0 * std::pow(2.0, (pitch - 69) / 12.0) / MusicRate;
    const int attack = MusicRate / 200;
    const int release = MusicRate / 40;
    double phase = 0.0;
    for (int i = 0; i < length; ++i) {
        const double wave = pulse > 0 ? (phase < pulse ? 1.0 : -1.0) : 4.0 * std::abs(phase - 0.5) - 1.0;
        const double envelope = std::min({1.0, double(i) / attack, double(length - i) / release})
                                * (1.0 - 0.5 * i / length);
        mix[std::size_t(start + i)] += float(wave * envelope * volume);
        phase += step;
        if (phase >= 1.0)
            phase -= 1.0;
    }
}

void addNoise(std::vector<float>& mix, int start, double seconds, double volume, std::minstd_rand& random) {
    std::uniform_real_distribution<float> noise(-1.f, 1.f);
    const int length = std::min(int(seconds * MusicRate), int(mix.size()) - start);
    for (int i = 0; i < length; ++i) {
        const float fade = 1.f - float(i) / float(length);
        mix[std::size_t(start + i)] += noise(random) * fade * fade * float(volume);
    }
}
} // namespace

bool isValid(Track track) {
    std::vector<Note> notes;
    std::vector<Chord> chords;
    return parse(tuneFor(track), notes, chords);
}

std::vector<std::int16_t> synthesizeMusic(Track track) {
    const Tune tune = tuneFor(track);
    std::vector<Note> notes;
    std::vector<Chord> chords;
    if (!parse(tune, notes, chords))
        return {};

    const int eighth = MusicRate * 30 / tune.bpm;
    const int bar = eighth * kEighthsPerBar;
    std::vector<float> mix(chords.size() * std::size_t(bar));

    int position = 0;
    for (const Note& note : notes) {
        const int length = note.eighths * eighth;
        if (note.pitch >= 0) // the triangle is quieter, so give it more volume
            addTone(mix, position, length, note.pitch, tune.pulse, tune.pulse > 0 ? 0.20 : 0.42);
        position += length;
    }

    std::minstd_rand random(1); // same drums every time
    for (std::size_t b = 0; b < chords.size(); ++b) {
        const int start = int(b) * bar;
        const Chord& chord = chords[b];
        const int bass = 36 + chord.root;
        for (int half = 0; half < 4; ++half) // root and fifth, one per beat
            addTone(mix, start + half * 2 * eighth, 2 * eighth, bass + (half % 2 ? 7 : 0), 0.0, 0.34);

        const int third = chord.minor ? 3 : 4;
        const int pattern[kEighthsPerBar] = {0, third, 7, 12, 7, third, 7, third};
        for (int i = 0; i < kEighthsPerBar; ++i)
            addTone(mix, start + i * eighth, eighth, 60 + chord.root % 12 + pattern[i] - 12, 0.25, 0.06);

        if (tune.drums > 0) {
            for (int i = 0; i < kEighthsPerBar; ++i) {
                const bool snare = i % 4 == 2;
                addNoise(mix, start + i * eighth, snare ? 0.09 : 0.025,
                         tune.drums * (snare ? 0.16 : 0.07), random);
            }
        }
    }

    std::vector<std::int16_t> samples(mix.size());
    std::transform(mix.begin(), mix.end(), samples.begin(), [](float s) {
        return std::int16_t(std::clamp(s, -1.f, 1.f) * 32000.f);
    });
    return samples;
}
