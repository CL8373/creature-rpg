// Checks the written tunes and the generated music. Doesn't play anything.
#include "Music.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

int main() {
    int failures = 0;
    auto check = [&](bool ok, int track, const char* what) {
        if (!ok) {
            ++failures;
            std::cerr << "FAILED: track " << track << " " << what << "\n";
        }
    };

    check(synthesizeMusic(Track::None).empty(), 0, "should be empty");
    for (int i = 1; i < int(Track::Count); ++i) {
        check(isValid(Track(i)), i, "has a wrong note, chord or bar length");
        const auto samples = synthesizeMusic(Track(i));
        if (samples.empty())
            continue;
        const double seconds = double(samples.size()) / MusicRate;
        check(seconds > 10 && seconds < 60, i, "has an odd length");
        int peak = 0;
        double sum = 0;
        for (int s : samples) {
            peak = std::max(peak, std::abs(s));
            sum += double(s) * s;
        }
        const double loudness = std::sqrt(sum / double(samples.size()));
        check(peak < 32000, i, "is distorted");
        check(loudness > 3000 && loudness < 9000, i, "is much louder or quieter than the others");
        check(std::abs(samples.front() - samples.back()) < 2500, i, "clicks when it loops");
    }

    std::cout << (failures ? "Some tests failed\n" : "All tests passed\n");
    return failures ? 1 : 0;
}
