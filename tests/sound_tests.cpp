// Checks the generated sound effects. Doesn't play anything.
#include "Sound.h"

#include <cstdlib>
#include <iostream>

int main() {
    int failures = 0;
    auto check = [&](bool ok, int sound, const char* what) {
        if (!ok) {
            ++failures;
            std::cerr << "FAILED: sound " << sound << " " << what << "\n";
        }
    };

    check(synthesize(Sound::None).empty(), 0, "should be empty");
    for (int i = 1; i < int(Sound::Count); ++i) {
        const auto samples = synthesize(Sound(i));
        check(!samples.empty(), i, "is missing");
        if (samples.empty())
            continue;
        int peak = 0;
        for (int s : samples)
            peak = std::max(peak, std::abs(s));
        check(peak > 4000, i, "is too quiet");
        check(samples.size() < SampleRate * 3 / 2, i, "is too long");
        check(std::abs(samples.front()) < 500 && std::abs(samples.back()) < 500, i, "clicks");
        check(samples == synthesize(Sound(i)), i, "changes between runs");
    }

    std::cout << (failures ? "Some tests failed\n" : "All tests passed\n");
    return failures ? 1 : 0;
}
