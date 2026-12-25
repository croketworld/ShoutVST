#include "FakeServer.h"
#include "Signals.h"
#include "crkwshout/ShoutConnection.h"
#include "crkwshout/Streamer.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <limits>
#include <string>
#include <thread>

using namespace crkwshout;
using namespace crkwshout::test;
using namespace std::chrono_literals;

namespace {

Settings settingsFor(const FakeServer& server)
{
    Settings settings;
    settings.host = "127.0.0.1";
    settings.port = server.port();
    settings.password = "secreta";
    return settings;
}

template <typename Condition>
bool waitUntil(Condition condition, std::chrono::milliseconds limit = 10s)
{
    const auto end = std::chrono::steady_clock::now() + limit;
    while (!condition()) {
        if (std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(5ms);
    }
    return true;
}

bool reaches(const Streamer& streamer, StreamState state)
{
    return waitUntil([&] { return streamer.status().state == state; });
}

void pushTone(Streamer& streamer, int sampleRate, std::size_t frames)
{
    const auto audio = tone(440, sampleRate, frames);
    std::vector<float> side(frames);
    for (std::size_t i = 0; i < frames; ++i) side[i] = audio[i * 2];
    for (std::size_t i = 0; i < frames; i += 512) streamer.push(side.data() + i, side.data() + i, std::min<std::size_t>(512, frames - i));
}

std::size_t count(const std::vector<std::uint8_t>& bytes, const std::string& piece)
{
    const std::string text(bytes.begin(), bytes.end());
    std::size_t times = 0;
    for (auto place = text.find(piece); place != std::string::npos; place = text.find(piece, place + 1)) ++times;
    return times;
}

/// Connection whose network never sends anything.
class StuckConnection final : public IConnection {
public:
    void open(const Settings&) override {}
    ConnectionState poll() override { return ConnectionState::Connected; }
    bool send(std::span<const std::uint8_t> data) override { waiting_ += data.size(); return true; }
    std::size_t flush() override { return waiting_; }
    bool updateTitle(const std::string&) override { return false; }
    [[nodiscard]] StreamError error() const override { return StreamError::None; }
    void close() override {}

private:
    std::size_t waiting_ = 0;
};

} // namespace

TEST_CASE("A whole MP3 broadcast arrives complete, also its end")
{
    FakeServer server(ServerKind::Icecast);
    Streamer streamer;
    streamer.setInputRate(48000);
    REQUIRE(streamer.connect(settingsFor(server)) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Live));
    std::this_thread::sleep_for(50ms);
    pushTone(streamer, 48000, 96000);
    streamer.disconnect();
    REQUIRE(reaches(streamer, StreamState::Stopped));
    REQUIRE(waitUntil([&] { return server.ended(); }));

    CHECK(streamer.status().error == StreamError::None);
    CHECK(streamer.status().lostFrames == 0);
    // Two seconds at 96 kbit/s are 24000 bytes, and MP3 adds up to four frames.
    CHECK(server.audio().size() >= 24000);
    CHECK(server.audio().size() <= 24000 + 5 * 314);
}

TEST_CASE("In Ogg the new title goes inside the audio")
{
    FakeServer server(ServerKind::Icecast);
    Streamer streamer;
    auto settings = settingsFor(server);
    settings.format = AudioFormat::OggVorbis;
    settings.title = "Primera";
    REQUIRE(streamer.connect(settings) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Live));
    std::this_thread::sleep_for(50ms);
    pushTone(streamer, 44100, 44100);
    streamer.updateTitle("Segunda");
    REQUIRE(waitUntil([&] { return count(server.audio(), "TITLE=Segunda") == 1; }));
    pushTone(streamer, 44100, 44100);
    streamer.disconnect();
    REQUIRE(reaches(streamer, StreamState::Stopped));
    REQUIRE(waitUntil([&] { return server.ended(); }));

    const auto audio = server.audio();
    CHECK(count(audio, "TITLE=Primera") == 1);
    CHECK(count(audio, "TITLE=Segunda") == 1);
    CHECK(server.titles().empty());
    CHECK_FALSE(streamer.status().titleRejected);
}

TEST_CASE("In MP3 the server is asked to change the title")
{
    FakeServer server(ServerKind::Icecast);
    Streamer streamer;
    REQUIRE(streamer.connect(settingsFor(server)) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Live));
    streamer.updateTitle("Verbena");
    CHECK(waitUntil([&] { return server.titles().size() == 1; }));
    CHECK_FALSE(streamer.status().titleRejected);
}

TEST_CASE("The project can change its sample rate during the broadcast")
{
    FakeServer server(ServerKind::Icecast);
    Streamer streamer;
    REQUIRE(streamer.connect(settingsFor(server)) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Live));
    std::this_thread::sleep_for(50ms);
    pushTone(streamer, 44100, 22050);
    std::this_thread::sleep_for(100ms);
    streamer.setInputRate(96000);
    std::this_thread::sleep_for(100ms);
    pushTone(streamer, 96000, 48000);
    streamer.disconnect();
    REQUIRE(reaches(streamer, StreamState::Stopped));
    CHECK(streamer.status().error == StreamError::None);
    REQUIRE(waitUntil([&] { return server.ended(); }));
    CHECK(server.audio().size() >= 12000);
}

TEST_CASE("Wrong settings are told without trying to connect")
{
    Streamer streamer;
    CHECK(streamer.connect(Settings{}) == StreamError::PasswordMissing);
    CHECK(streamer.status() == StreamStatus{StreamState::Stopped, StreamError::PasswordMissing, 0, false});
}

TEST_CASE("Failures say why, and it is possible to try again")
{
    FakeServer server(ServerKind::Icecast);
    Streamer streamer;
    auto settings = settingsFor(server);
    settings.password = "otra";
    REQUIRE(streamer.connect(settings) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Stopped));
    CHECK(streamer.status().error == StreamError::LoginRejected);

    REQUIRE(streamer.connect(settingsFor(server)) == StreamError::None);
    CHECK(reaches(streamer, StreamState::Live));
    CHECK(streamer.status().error == StreamError::None);
}

TEST_CASE("A server that hangs up ends the broadcast")
{
    FakeServer server(ServerKind::DropsAfterLogin);
    Streamer streamer;
    REQUIRE(streamer.connect(settingsFor(server)) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Live));
    CHECK(waitUntil([&] {
        pushTone(streamer, 44100, 4410);
        return streamer.status().state == StreamState::Stopped;
    }));
    CHECK(streamer.status().error == StreamError::ConnectionLost);
}

TEST_CASE("A server that does not answer is left alone after a while")
{
    FakeServer server(ServerKind::Silent);
    StreamerTimes times;
    times.connect = 300ms;
    Streamer streamer([] { return std::make_unique<ShoutConnection>(); }, times);
    REQUIRE(streamer.connect(settingsFor(server)) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Stopped));
    CHECK(streamer.status().error == StreamError::ConnectionTimeout);
}

TEST_CASE("Closing while it connects does not wait for the server")
{
    FakeServer server(ServerKind::Silent);
    const auto start = std::chrono::steady_clock::now();
    {
        Streamer streamer;
        REQUIRE(streamer.connect(settingsFor(server)) == StreamError::None);
        CHECK(streamer.status().state == StreamState::Connecting);
        std::this_thread::sleep_for(50ms);
    }
    CHECK(std::chrono::steady_clock::now() - start < 2s);
}

TEST_CASE("A network that is too slow ends the broadcast instead of filling the memory")
{
    StreamerTimes times;
    times.backlog = 500ms;
    Streamer streamer([] { return std::make_unique<StuckConnection>(); }, times);
    Settings settings;
    settings.password = "x";
    REQUIRE(streamer.connect(settings) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Live));
    std::this_thread::sleep_for(50ms);
    pushTone(streamer, 44100, 88200);
    REQUIRE(reaches(streamer, StreamState::Stopped));
    CHECK(streamer.status().error == StreamError::NetworkTooSlow);
}

TEST_CASE("Audio that arrives without a broadcast is ignored, and what does not fit is counted")
{
    Streamer stopped;
    const std::vector<float> block(1 << 20);
    stopped.push(block.data(), block.data(), block.size());
    CHECK(stopped.status().lostFrames == 0);

    FakeServer server(ServerKind::Icecast);
    Streamer live;
    REQUIRE(live.connect(settingsFor(server)) == StreamError::None);
    REQUIRE(reaches(live, StreamState::Live));
    std::this_thread::sleep_for(50ms);
    live.push(block.data(), block.data(), block.size());
    CHECK(live.status().lostFrames == block.size());
}

TEST_CASE("A value that is not a number does not spoil the broadcast")
{
    FakeServer server(ServerKind::Icecast);
    Streamer streamer;
    REQUIRE(streamer.connect(settingsFor(server)) == StreamError::None);
    REQUIRE(reaches(streamer, StreamState::Live));
    std::this_thread::sleep_for(50ms);
    std::vector<float> wrong(512, std::numeric_limits<float>::quiet_NaN());
    wrong[7] = std::numeric_limits<float>::infinity();
    streamer.push(wrong.data(), wrong.data(), wrong.size());
    pushTone(streamer, 44100, 44100);
    streamer.disconnect();
    REQUIRE(reaches(streamer, StreamState::Stopped));
    CHECK(streamer.status().error == StreamError::None);
    REQUIRE(waitUntil([&] { return server.ended(); }));
    CHECK(server.audio().size() >= 12000);
}

TEST_CASE("Two broadcasts live together, and ending one does not cut the other")
{
    FakeServer first(ServerKind::Icecast);
    FakeServer second(ServerKind::Icecast);
    Streamer survivor;
    REQUIRE(survivor.connect(settingsFor(first)) == StreamError::None);
    {
        Streamer other;
        REQUIRE(other.connect(settingsFor(second)) == StreamError::None);
        REQUIRE(reaches(other, StreamState::Live));
        REQUIRE(reaches(survivor, StreamState::Live));
    }
    std::this_thread::sleep_for(50ms);
    pushTone(survivor, 44100, 44100);
    CHECK(waitUntil([&] { return first.audio().size() > 8000; }));
    CHECK(survivor.status().state == StreamState::Live);
}
