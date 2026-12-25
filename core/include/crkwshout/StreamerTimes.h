#pragma once

#include <chrono>

namespace crkwshout {

/// Waiting times of the broadcasting thread. The tests use shorter ones.
struct StreamerTimes {
    std::chrono::milliseconds connect{15000}; ///< To get connected.
    std::chrono::milliseconds finish{2000};   ///< To send the last bytes.
    std::chrono::milliseconds backlog{10000}; ///< Audio that may wait for a slow network.
    std::chrono::milliseconds pause{10};      ///< Between two looks at the audio queue.
};

} // namespace crkwshout
