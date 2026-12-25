#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace crkwshout {

/// Turns interleaved stereo audio into the bytes sent to the server.
class IEncoder {
public:
    virtual ~IEncoder() = default;

    /// Prepares the encoder for audio with this sample rate, in hertz, and
    /// appends the first bytes, if there are any. Returns false if it cannot.
    virtual bool start(int inputRate, std::vector<std::uint8_t>& output) = 0;

    /// Encodes one piece of audio and appends the result. Returns false if it fails.
    virtual bool encode(std::span<const float> interleaved, std::vector<std::uint8_t>& output) = 0;

    /// Appends the last bytes and closes the encoder. start() can be called again.
    virtual void finish(std::vector<std::uint8_t>& output) = 0;
};

} // namespace crkwshout
