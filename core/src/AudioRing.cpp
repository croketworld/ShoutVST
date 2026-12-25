#include "crkwshout/AudioRing.h"

#include <algorithm>
#include <bit>

namespace crkwshout {

AudioRing::AudioRing(std::size_t frames)
    : samples_(std::bit_ceil(std::max<std::size_t>(frames, 1)) * 2)
    , mask_(samples_.size() / 2 - 1)
{
}

bool AudioRing::write(const float* left, const float* right, std::size_t frames) noexcept
{
    const auto written = written_.load(std::memory_order_relaxed);
    const auto waiting = written - read_.load(std::memory_order_acquire);
    if (frames > capacity() - waiting) return false;

    for (std::size_t i = 0; i < frames; ++i) {
        const auto place = ((written + i) & mask_) * 2;
        samples_[place] = left[i];
        samples_[place + 1] = right[i];
    }
    written_.store(written + frames, std::memory_order_release);
    return true;
}

std::size_t AudioRing::read(std::span<float> interleaved) noexcept
{
    const auto start = read_.load(std::memory_order_relaxed);
    const auto waiting = written_.load(std::memory_order_acquire) - start;
    const auto frames = std::min(waiting, interleaved.size() / 2);

    for (std::size_t i = 0; i < frames; ++i) {
        const auto place = ((start + i) & mask_) * 2;
        interleaved[i * 2] = samples_[place];
        interleaved[i * 2 + 1] = samples_[place + 1];
    }
    read_.store(start + frames, std::memory_order_release);
    return frames;
}

void AudioRing::clear() noexcept
{
    read_.store(written_.load(std::memory_order_acquire), std::memory_order_release);
}

} // namespace crkwshout
