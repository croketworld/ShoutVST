#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace crkwshout::test {

/// Makes an interleaved stereo tone: the same on both sides.
std::vector<float> tone(double frequency, int sampleRate, std::size_t frames, float amplitude = 0.5F);

/// Measures how strong a frequency is on one side of interleaved audio.
double strength(std::span<const float> interleaved, std::size_t channel, double frequency, int sampleRate);

} // namespace crkwshout::test
