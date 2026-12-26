#pragma once

#include "crkwshout/StreamError.h"

#include <cstdint>

namespace crkwshout {

/// What the broadcast is doing.
enum class StreamState { Stopped, Connecting, Live, Stopping, Reconnecting };

/// What the window needs to know about the broadcast.
struct StreamStatus {
    StreamState state = StreamState::Stopped;
    StreamError error = StreamError::None; ///< Why the last broadcast stopped.
    std::uint64_t lostFrames = 0;          ///< Audio that could not be broadcast in time.
    bool titleRejected = false;            ///< The server did not accept the last title.

    bool operator==(const StreamStatus&) const = default;
};

} // namespace crkwshout
