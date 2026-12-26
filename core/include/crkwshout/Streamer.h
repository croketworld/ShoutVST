#pragma once

#include "crkwshout/AudioRing.h"
#include "crkwshout/IConnection.h"
#include "crkwshout/IEncoder.h"
#include "crkwshout/Settings.h"
#include "crkwshout/StreamStatus.h"
#include "crkwshout/StreamerTimes.h"

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace crkwshout {

/// Broadcasts the audio it receives. The audio thread only leaves its audio in
/// a queue; one thread of its own connects, encodes and sends.
class Streamer {
public:
    using ConnectionMaker = std::function<std::unique_ptr<IConnection>()>;

    /// Creates a stopped broadcast that uses libshout.
    Streamer();

    /// Creates a stopped broadcast with another kind of connection and other waiting times.
    Streamer(ConnectionMaker makeConnection, StreamerTimes times);

    /// Ends the broadcast and waits for its thread.
    ~Streamer();

    Streamer(const Streamer&) = delete;
    Streamer& operator=(const Streamer&) = delete;

    /// Begins to connect. Returns why it cannot, or None. Does nothing if it is already broadcasting.
    StreamError connect(const Settings& settings);

    /// Asks the broadcast to end. It does not wait for it.
    void disconnect() noexcept;

    /// Asks for another title during the broadcast.
    void updateTitle(const std::string& title);

    /// Says the sample rate of the audio, in hertz. It may change during the broadcast.
    void setInputRate(int hertz) noexcept { inputRate_.store(hertz); }

    /// Takes a block of audio. It never waits: the audio thread calls it.
    void push(const float* left, const float* right, std::size_t frames) noexcept;

    /// Says how the broadcast is going.
    [[nodiscard]] StreamStatus status() const;

private:
    void run(Settings settings);
    StreamError keepBroadcasting(Settings& settings);
    StreamError broadcastOnce(Settings& settings);
    StreamError broadcast(IConnection& connection, Settings& settings);
    void goLive();
    void repeatTitle(const Settings& settings);
    bool waitToRetry(std::chrono::milliseconds pause);
    StreamError waitForConnection(IConnection& connection);
    StreamError sendAudio(IConnection& connection, IEncoder& encoder, Settings& settings);
    bool encodeWaiting(IEncoder& encoder);
    bool restart(IEncoder& encoder, int inputRate);
    void applyTitle(IConnection& connection, std::unique_ptr<IEncoder>& encoder, Settings& settings);
    void sendTheEnd(IConnection& connection, IEncoder& encoder);
    std::optional<std::string> takeTitle();

    ConnectionMaker makeConnection_;
    StreamerTimes times_;
    AudioRing ring_;
    std::vector<float> audio_;
    std::vector<std::uint8_t> encoded_;
    std::optional<std::chrono::steady_clock::time_point> liveSince_;
    bool isTitleChanged_ = false;

    std::atomic<int> inputRate_{44100};
    std::atomic<bool> stopping_{false};
    std::atomic<bool> accepting_{false};
    std::atomic<StreamState> state_{StreamState::Stopped};
    std::atomic<StreamError> error_{StreamError::None};
    std::atomic<std::uint64_t> lostFrames_{0};
    std::atomic<bool> titleRejected_{false};

    std::mutex titleMutex_;
    std::optional<std::string> nextTitle_;
    std::thread thread_;
};

} // namespace crkwshout
