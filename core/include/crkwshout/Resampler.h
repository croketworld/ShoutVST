#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace crkwshout {

/// Changes the sample rate of interleaved stereo audio that arrives in pieces.
class Resampler {
public:
    /// Prepares the change from one sample rate to another, in hertz.
    Resampler(int inputRate, int outputRate);

    /// Adds audio and appends to the output what can already be calculated.
    void process(std::span<const float> interleaved, std::vector<float>& output);

    /// Appends the end of the audio, which was waiting for what came next.
    void finish(std::vector<float>& output);

private:
    void prepareFilter(double cutoff);
    void produce(std::vector<float>& output);

    std::int64_t step_;       // Input frames per group of phases.
    std::int64_t phases_;     // Output frames per group of phases.
    std::int64_t phase_ = 0;  // Position of the next output frame, in phases.
    std::size_t half_;        // Input frames needed on each side.
    std::vector<float> filter_;
    std::vector<float> waiting_;
};

} // namespace crkwshout
