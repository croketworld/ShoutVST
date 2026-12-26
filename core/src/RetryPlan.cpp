#include "crkwshout/RetryPlan.h"

#include <algorithm>

namespace crkwshout {
namespace {

// After a cut, a server can go on refusing the mount point until it notices
// that the old broadcast has gone. If it goes on for longer, the data is wrong.
constexpr int acceptedRejections = 5;

bool isAboutTheNetwork(StreamError error)
{
    switch (error) {
    case StreamError::CannotConnect:
    case StreamError::ConnectionTimeout:
    case StreamError::ConnectionLost:
    case StreamError::NetworkTooSlow: return true;
    default: return false;
    }
}

} // namespace

RetryPlan::RetryPlan(const StreamerTimes& times)
    : times_(times)
{
}

void RetryPlan::wasLive(std::chrono::milliseconds duration) noexcept
{
    hasBeenLive_ = true;
    rejections_ = 0;
    if (duration >= times_.steady) attempt_ = 0;
}

std::optional<std::chrono::milliseconds> RetryPlan::next(StreamError error) noexcept
{
    // What never worked needs the user, not another attempt.
    if (!hasBeenLive_) return std::nullopt;
    if (error == StreamError::LoginRejected) {
        if (++rejections_ > acceptedRejections) return std::nullopt;
    } else if (!isAboutTheNetwork(error)) {
        return std::nullopt;
    }
    return times_.retry[std::min(attempt_++, times_.retry.size() - 1)];
}

} // namespace crkwshout
