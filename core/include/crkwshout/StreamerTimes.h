#pragma once

#include <array>
#include <chrono>

namespace crkwshout {

/// Waiting times of the broadcasting thread. The tests use shorter ones.
struct StreamerTimes {
    std::chrono::milliseconds connect{15000}; ///< To get connected.
    std::chrono::milliseconds finish{2000};   ///< To send the last bytes.
    std::chrono::milliseconds backlog{10000}; ///< Audio that may wait for a slow network.
    std::chrono::milliseconds pause{10};      ///< Between two looks at the audio queue.
    std::chrono::milliseconds steady{60000};  ///< A broadcast that lasts this long makes the next waits short again.

    /// Before each new attempt to connect after a cut. The last one is repeated.
    std::array<std::chrono::milliseconds, 4> retry{std::chrono::milliseconds{2000}, std::chrono::milliseconds{5000},
        std::chrono::milliseconds{10000}, std::chrono::milliseconds{30000}};
};

} // namespace crkwshout
