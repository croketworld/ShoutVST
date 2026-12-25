#include "FakeServer.h"
#include "crkwshout/ShoutConnection.h"

#include <doctest/doctest.h>

#include <chrono>
#include <thread>

using namespace crkwshout;
using namespace crkwshout::test;

namespace {

Settings settingsFor(const FakeServer& server, Protocol protocol)
{
    Settings settings;
    settings.host = "127.0.0.1";
    settings.port = server.port();
    settings.password = "secreta";
    settings.protocol = protocol;
    settings.genre = "Jazz\r\nX-Injected: 1";
    return settings;
}

ConnectionState waitFor(IConnection& connection)
{
    const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    auto state = connection.poll();
    while (state == ConnectionState::Connecting && std::chrono::steady_clock::now() < limit) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        state = connection.poll();
    }
    return state;
}

// One silent MP3 frame of 32 kbit/s and 44100 Hz.
std::vector<std::uint8_t> mp3Frame()
{
    std::vector<std::uint8_t> frame(104, 0);
    frame[0] = 0xFF;
    frame[1] = 0xFB;
    frame[2] = 0x10;
    return frame;
}

void checkBroadcast(ServerKind kind, Protocol protocol)
{
    FakeServer server(kind);
    ShoutConnection connection;
    connection.open(settingsFor(server, protocol));
    REQUIRE(waitFor(connection) == ConnectionState::Connected);

    const auto frame = mp3Frame();
    for (int i = 0; i < 20; ++i) REQUIRE(connection.send(frame));
    for (int i = 0; i < 200 && connection.flush() > 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
    connection.close();
    for (int i = 0; i < 400 && !server.ended(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));

    CHECK(server.audio().size() == frame.size() * 20);
    CHECK(server.login().find("\nX-Injected") == std::string::npos);
}

} // namespace

TEST_CASE("It broadcasts to Icecast") { checkBroadcast(ServerKind::Icecast, Protocol::Icecast); }
TEST_CASE("It broadcasts to Icecast 1.x") { checkBroadcast(ServerKind::Icecast1, Protocol::Icecast1); }
TEST_CASE("It broadcasts to SHOUTcast") { checkBroadcast(ServerKind::Shoutcast, Protocol::Shoutcast); }

TEST_CASE("Icecast receives the details of the broadcast")
{
    FakeServer server(ServerKind::Icecast);
    ShoutConnection connection;
    auto settings = settingsFor(server, Protocol::Icecast);
    settings.name = "Radio Peña";
    connection.open(settings);
    REQUIRE(waitFor(connection) == ConnectionState::Connected);
    const auto login = server.login();
    CHECK(login.find("/live HTTP/1.") != std::string::npos);
    CHECK(login.find("ice-name: Radio Peña\r\n") != std::string::npos);
    CHECK(login.find("ice-public: 1\r\n") != std::string::npos);
    CHECK(login.find("Content-Type: audio/mpeg\r\n") != std::string::npos);
    CHECK(login.find("bitrate=96") != std::string::npos);
}

TEST_CASE("The name of this computer works although the server only listens on IPv4")
{
    FakeServer server(ServerKind::Icecast);
    ShoutConnection connection;
    auto settings = settingsFor(server, Protocol::Icecast);
    settings.host = "localhost";
    connection.open(settings);
    CHECK(waitFor(connection) == ConnectionState::Connected);
}

TEST_CASE("A wrong password is told as such")
{
    const std::pair<ServerKind, Protocol> cases[] = {
        {ServerKind::Icecast, Protocol::Icecast}, {ServerKind::Icecast1, Protocol::Icecast1}, {ServerKind::Shoutcast, Protocol::Shoutcast}};
    for (const auto& [kind, protocol] : cases) {
        CAPTURE(static_cast<int>(protocol));
        FakeServer server(kind);
        ShoutConnection connection;
        auto settings = settingsFor(server, protocol);
        settings.password = "otra";
        connection.open(settings);
        CHECK(waitFor(connection) == ConnectionState::Failed);
        CHECK(connection.error() == StreamError::LoginRejected);
    }
}

TEST_CASE("A server that is not there is told as such")
{
    int port = 0;
    {
        const FakeServer server(ServerKind::Icecast);
        port = server.port();
    }
    Settings settings;
    settings.host = "127.0.0.1";
    settings.port = port;
    settings.password = "secreta";
    ShoutConnection connection;
    connection.open(settings);
    CHECK(waitFor(connection) == ConnectionState::Failed);
    CHECK(connection.error() == StreamError::CannotConnect);
}

TEST_CASE("The title reaches the server with its accents")
{
    FakeServer server(ServerKind::Icecast);
    ShoutConnection connection;
    connection.open(settingsFor(server, Protocol::Icecast));
    REQUIRE(waitFor(connection) == ConnectionState::Connected);
    CHECK(connection.updateTitle("Peña & Cía"));
    const auto titles = server.titles();
    REQUIRE(titles.size() == 1);
    CHECK(titles[0].find("song=Pe%c3%b1a") != std::string::npos);
    CHECK(titles[0].find("%26") != std::string::npos);
}

TEST_CASE("A server that does not answer to the title does not hold the broadcast for ever")
{
    FakeServer server(ServerKind::SilentAboutTitles);
    ShoutConnection connection;
    connection.open(settingsFor(server, Protocol::Icecast));
    REQUIRE(waitFor(connection) == ConnectionState::Connected);
    const auto start = std::chrono::steady_clock::now();
    CHECK_FALSE(connection.updateTitle("Verbena"));
    CHECK(std::chrono::steady_clock::now() - start < std::chrono::seconds(8));
    CHECK(connection.send(mp3Frame()));
}

TEST_CASE("An answer cut by the server does not hold the title for ever")
{
    FakeServer server(ServerKind::CutsItsAnswers);
    ShoutConnection connection;
    connection.open(settingsFor(server, Protocol::Icecast));
    REQUIRE(waitFor(connection) == ConnectionState::Connected);
    const auto start = std::chrono::steady_clock::now();
    CHECK(connection.updateTitle("Verbena"));
    CHECK(std::chrono::steady_clock::now() - start < std::chrono::seconds(4));
    CHECK(server.titles().size() == 1);
}

TEST_CASE("Without a connection nothing is sent and nothing fails")
{
    ShoutConnection connection;
    CHECK(connection.poll() == ConnectionState::Failed);
    CHECK_FALSE(connection.send(mp3Frame()));
    CHECK(connection.flush() == 0);
    CHECK_FALSE(connection.updateTitle("x"));
    connection.close();
}
