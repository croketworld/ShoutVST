#pragma once

#include "crkwshout/StreamError.h"
#include "crkwshout/StreamerTimes.h"

#include <chrono>
#include <cstddef>
#include <optional>

namespace crkwshout {

/// Decides whether to connect again after a cut, and when.
class RetryPlan {
public:
    explicit RetryPlan(const StreamerTimes& times);

    /// Says that a broadcast was live, and for how long.
    void wasLive(std::chrono::milliseconds duration) noexcept;

    /// Returns how long to wait before connecting again, or nothing if it is not worth it.
    [[nodiscard]] std::optional<std::chrono::milliseconds> next(StreamError error) noexcept;

private:
    StreamerTimes times_;
    std::size_t attempt_ = 0;
    int rejections_ = 0;
    bool hasBeenLive_ = false;
};

} // namespace crkwshout
