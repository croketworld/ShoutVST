#pragma once

#include <atomic>
#include <cstddef>
#include <span>
#include <vector>

namespace crkwshout {

/// Stereo queue between the audio thread and the broadcasting thread.
/// One thread writes and another reads. Neither waits, locks nor asks for memory.
class AudioRing {
public:
    /// Creates a queue with room for at least this number of frames.
    explicit AudioRing(std::size_t frames);

    /// Adds a block of audio. If it does not fit, nothing is added and it returns false.
    bool write(const float* left, const float* right, std::size_t frames) noexcept;

    /// Takes interleaved stereo audio out. Returns the number of frames taken.
    std::size_t read(std::span<float> interleaved) noexcept;

    /// Throws away what is waiting. Only the reading thread may call it.
    void clear() noexcept;

    /// Returns the number of frames that fit.
    [[nodiscard]] std::size_t capacity() const noexcept { return mask_ + 1; }

private:
    std::vector<float> samples_;
    std::size_t mask_;
    std::atomic<std::size_t> written_{0};
    std::atomic<std::size_t> read_{0};
};

} // namespace crkwshout
