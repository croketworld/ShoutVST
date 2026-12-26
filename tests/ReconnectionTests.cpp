#include "crkwshout/Streamer.h"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace crkwshout;
using namespace std::chrono_literals;

namespace {

/// What happens on a network that does not exist, and what it receives.
struct Network {
    std::vector<StreamError> answers; ///< One for each connection. The rest are accepted.
    std::atomic<std::size_t> connections{0};
    std::atomic<bool> isCut{false};
    std::atomic<std::size_t> bytes{0};
    std::mutex mutex;
    std::vector<std::string> openings; ///< Title in the settings of each connection.
    std::vector<std::string> titles;   ///< Titles sent during the broadcasts.

    std::vector<std::string> sentTitles()
    {
        const std::scoped_lock lock(mutex);
        return titles;
    }
};

class FakeConnection final : public IConnection {
public:
    explicit FakeConnection(Network& network)
        : network_(network)
    {
    }

    void open(const Settings& settings) override
    {
        {
            const std::scoped_lock lock(network_.mutex);
            network_.openings.push_back(settings.title);
        }
        network_.isCut = false;
        network_.bytes = 0;
        const auto number = network_.connections++;
        answer_ = number < network_.answers.size() ? network_.answers[number] : StreamError::None;
    }

    ConnectionState poll() override { return answer_ == StreamError::None ? ConnectionState::Connected : ConnectionState::Failed; }

    bool send(std::span<const std::uint8_t> data) override
    {
        network_.bytes += data.size();
        return !network_.isCut;
    }

    std::size_t flush() override { return 0; }

    bool updateTitle(const std::string& title) override
    {
        const std::scoped_lock lock(network_.mutex);
        network_.titles.push_back(title);
        return true;
    }

    [[nodiscard]] StreamError error() const override { return answer_; }
    void close() override {}

private:
    Network& network_;
    StreamError answer_ = StreamError::None;
};

template <typename Condition>
bool waitUntil(Condition condition)
{
    const auto end = std::chrono::steady_clock::now() + 10s;
    while (!condition()) {
        if (std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(2ms);
    }
    return true;
}

/// A broadcast on that network, with short waits.
struct Broadcast {
    Network network;
    Streamer streamer;

    explicit Broadcast(std::vector<StreamError> answers = {}, std::chrono::milliseconds wait = 5ms)
        : streamer([this] { return std::make_unique<FakeConnection>(network); }, timesWith(wait))
    {
        network.answers = std::move(answers);
    }

    static StreamerTimes timesWith(std::chrono::milliseconds wait)
    {
        StreamerTimes times;
        times.pause = 1ms;
        times.retry.fill(wait);
        return times;
    }

    static Settings settings()
    {
        Settings settings;
        settings.password = "secreta";
        settings.reconnect = true;
        return settings;
    }

    [[nodiscard]] bool reaches(StreamState state) const
    {
        return waitUntil([&] { return streamer.status().state == state; });
    }

    [[nodiscard]] bool isLiveAgain(std::size_t connections) const
    {
        return waitUntil([&] { return network.connections == connections && streamer.status().state == StreamState::Live; });
    }
};

} // namespace

TEST_CASE("Unless the user asks for it, a cut ends the broadcast")
{
    Broadcast broadcast;
    auto settings = Broadcast::settings();
    settings.reconnect = Settings{}.reconnect;
    REQUIRE(broadcast.streamer.connect(settings) == StreamError::None);
    REQUIRE(broadcast.reaches(StreamState::Live));
    broadcast.network.isCut = true;
    REQUIRE(broadcast.reaches(StreamState::Stopped));
    CHECK(broadcast.streamer.status().error == StreamError::ConnectionLost);
    CHECK(broadcast.network.connections == 1);
}

TEST_CASE("After a cut it connects again and the audio goes on")
{
    Broadcast broadcast({StreamError::None, StreamError::CannotConnect, StreamError::LoginRejected});
    REQUIRE(broadcast.streamer.connect(Broadcast::settings()) == StreamError::None);
    REQUIRE(broadcast.reaches(StreamState::Live));
    broadcast.network.isCut = true;
    REQUIRE(broadcast.isLiveAgain(4));
    CHECK(broadcast.streamer.status().error == StreamError::None);

    const std::vector<float> audio(4096, 0.25F);
    CHECK(waitUntil([&] {
        broadcast.streamer.push(audio.data(), audio.data(), audio.size());
        return broadcast.network.bytes > 4000;
    }));
    broadcast.streamer.disconnect();
    REQUIRE(broadcast.reaches(StreamState::Stopped));
    CHECK(broadcast.streamer.status().error == StreamError::None);
}

TEST_CASE("The title sent before the cut is sent again")
{
    Broadcast broadcast;
    auto settings = Broadcast::settings();
    settings.title = "Primera";
    REQUIRE(broadcast.streamer.connect(settings) == StreamError::None);
    REQUIRE(broadcast.reaches(StreamState::Live));
    broadcast.streamer.updateTitle("Segunda");
    REQUIRE(waitUntil([&] { return broadcast.network.sentTitles().size() == 1; }));
    broadcast.network.isCut = true;
    REQUIRE(waitUntil([&] { return broadcast.network.sentTitles().size() == 2; }));
    CHECK(broadcast.network.sentTitles() == std::vector<std::string>{"Segunda", "Segunda"});

    const std::scoped_lock lock(broadcast.network.mutex);
    CHECK(broadcast.network.openings == std::vector<std::string>{"Primera", "Segunda"});
}

TEST_CASE("A broadcast that never started is not tried again")
{
    for (const auto error : {StreamError::CannotConnect, StreamError::LoginRejected}) {
        Broadcast broadcast({error});
        REQUIRE(broadcast.streamer.connect(Broadcast::settings()) == StreamError::None);
        REQUIRE(broadcast.reaches(StreamState::Stopped));
        CHECK(broadcast.streamer.status().error == error);
        CHECK(broadcast.network.connections == 1);
    }
}

TEST_CASE("If the server goes on refusing after a cut, it stops and says why")
{
    std::vector<StreamError> answers(20, StreamError::LoginRejected);
    answers.front() = StreamError::None;
    Broadcast broadcast(answers);
    REQUIRE(broadcast.streamer.connect(Broadcast::settings()) == StreamError::None);
    REQUIRE(broadcast.reaches(StreamState::Live));
    broadcast.network.isCut = true;
    REQUIRE(broadcast.reaches(StreamState::Stopped));
    CHECK(broadcast.streamer.status().error == StreamError::LoginRejected);
    CHECK(broadcast.network.connections == 7);
}

TEST_CASE("The user can end the broadcast while it waits to connect again")
{
    Broadcast broadcast({}, 1h);
    REQUIRE(broadcast.streamer.connect(Broadcast::settings()) == StreamError::None);
    REQUIRE(broadcast.reaches(StreamState::Live));
    broadcast.network.isCut = true;
    REQUIRE(broadcast.reaches(StreamState::Reconnecting));
    broadcast.streamer.disconnect();
    REQUIRE(broadcast.reaches(StreamState::Stopped));
    CHECK(broadcast.streamer.status().error == StreamError::None);
    CHECK(broadcast.network.connections == 1);
}
