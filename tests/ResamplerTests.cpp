#include "Signals.h"
#include "crkwshout/Resampler.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

using crkwshout::Resampler;
using namespace crkwshout::test;

namespace {

std::vector<float> convert(const std::vector<float>& audio, int from, int to, std::size_t framesPerPiece)
{
    Resampler resampler(from, to);
    std::vector<float> output;
    for (std::size_t i = 0; i < audio.size(); i += framesPerPiece * 2) {
        const auto size = std::min(framesPerPiece * 2, audio.size() - i);
        resampler.process({audio.data() + i, size}, output);
    }
    resampler.finish(output);
    return output;
}

} // namespace

TEST_CASE("Changing the sample rate keeps the length, the pitch and the level")
{
    const std::pair<int, int> rates[] = {{48000, 44100}, {44100, 48000}, {96000, 44100}, {192000, 8000}, {8000, 96000}};
    for (const auto& [from, to] : rates) {
        CAPTURE(from);
        CAPTURE(to);
        const auto output = convert(tone(1000, from, static_cast<std::size_t>(from)), from, to, 512);
        CHECK(std::abs(static_cast<int>(output.size() / 2) - to) <= 1);
        CHECK(strength(output, 0, 1000, to) == doctest::Approx(0.5).epsilon(0.01));
        CHECK(strength(output, 1, 1000, to) == doctest::Approx(0.5).epsilon(0.01));
    }
}

TEST_CASE("What does not fit in the new sample rate disappears instead of sounding as something else")
{
    const auto output = convert(tone(15000, 48000, 48000), 48000, 16000, 512);
    CHECK(strength(output, 0, 1000, 16000) < 0.0005);
}

TEST_CASE("The size of the pieces does not change the result")
{
    const auto audio = tone(440, 48000, 10000);
    CHECK(convert(audio, 48000, 44100, 1) == convert(audio, 48000, 44100, 4096));
}
