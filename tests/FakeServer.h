#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace crkwshout::test {

/// How the simulated server behaves.
enum class ServerKind { Icecast, Icecast1, Shoutcast, Silent, DropsAfterLogin, SilentAboutTitles, CutsItsAnswers };

/// Streaming server on this computer that keeps what it receives.
/// Its password is always "secreta".
class FakeServer {
public:
    explicit FakeServer(ServerKind kind);
    ~FakeServer();
    FakeServer(const FakeServer&) = delete;
    FakeServer& operator=(const FakeServer&) = delete;

    /// Port to write in the settings.
    [[nodiscard]] int port() const;

    /// Audio received so far.
    [[nodiscard]] std::vector<std::uint8_t> audio() const;

    /// Request that opened the accepted broadcast.
    [[nodiscard]] std::string login() const;

    /// Requests to change the title.
    [[nodiscard]] std::vector<std::string> titles() const;

    /// Says whether the last broadcast has ended.
    [[nodiscard]] bool ended() const { return ended_.load(); }

private:
    using Socket = std::uintptr_t;

    void serve();
    void attend(Socket client);
    void receiveAudio(Socket client, const std::string& request, const std::string& answer, std::string rest);
    std::string readRequest(Socket client, std::string& rest);
    [[nodiscard]] bool accepts(const std::string& request) const;
    [[nodiscard]] std::string welcome() const;

    ServerKind kind_;
    Socket listener_;
    int listeningPort_ = 0;
    std::atomic<bool> closing_{false};
    std::atomic<bool> ended_{false};
    mutable std::mutex mutex_;
    std::vector<std::uint8_t> audio_;
    std::string login_;
    std::vector<std::string> titles_;
    std::vector<std::thread> clients_;
    std::thread thread_;
};

} // namespace crkwshout::test
