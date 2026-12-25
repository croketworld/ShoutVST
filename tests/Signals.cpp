#include "Signals.h"

#include <cmath>
#include <numbers>

namespace crkwshout::test {

std::vector<float> tone(double frequency, int sampleRate, std::size_t frames, float amplitude)
{
    std::vector<float> audio(frames * 2);
    for (std::size_t i = 0; i < frames; ++i) {
        const double angle = 2 * std::numbers::pi * frequency * static_cast<double>(i) / sampleRate;
        audio[i * 2] = audio[i * 2 + 1] = amplitude * static_cast<float>(std::sin(angle));
    }
    return audio;
}

double strength(std::span<const float> interleaved, std::size_t channel, double frequency, int sampleRate)
{
    double sine = 0;
    double cosine = 0;
    const auto frames = interleaved.size() / 2;
    for (std::size_t i = 0; i < frames; ++i) {
        const double angle = 2 * std::numbers::pi * frequency * static_cast<double>(i) / sampleRate;
        sine += interleaved[i * 2 + channel] * std::sin(angle);
        cosine += interleaved[i * 2 + channel] * std::cos(angle);
    }
    return 2 * std::hypot(sine, cosine) / static_cast<double>(frames);
}

} // namespace crkwshout::test
