#include "FakeServer.h"

#include <chrono>
#include <stdexcept>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace crkwshout::test {
namespace {

#ifdef _WIN32
using Native = SOCKET;
void closeSocket(std::uintptr_t socket) { closesocket(socket); }

// Windows asks each program to start its sockets.
struct Sockets {
    Sockets() { WSADATA data; if (WSAStartup(MAKEWORD(2, 2), &data) != 0) throw std::runtime_error("no sockets"); }
    ~Sockets() { WSACleanup(); }
};
const Sockets sockets;
#else
using Native = int;
void closeSocket(std::uintptr_t socket) { ::close(static_cast<int>(socket)); }
#endif

Native native(std::uintptr_t socket) { return static_cast<Native>(socket); }

bool readable(std::uintptr_t socket)
{
    fd_set set;
    FD_ZERO(&set);
    FD_SET(native(socket), &set);
    timeval wait{0, 20000};
    return select(static_cast<int>(socket) + 1, &set, nullptr, nullptr, &wait) > 0;
}

void reply(std::uintptr_t socket, const std::string& text)
{
    send(native(socket), text.data(), static_cast<int>(text.size()), 0);
}

bool contains(const std::string& text, const char* piece) { return text.find(piece) != std::string::npos; }

} // namespace

FakeServer::FakeServer(ServerKind kind)
    : kind_(kind)
    , listener_(static_cast<Socket>(socket(AF_INET, SOCK_STREAM, 0)))
{
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t length = sizeof address;
    auto* generic = reinterpret_cast<sockaddr*>(&address);
    if (bind(native(listener_), generic, length) != 0 || listen(native(listener_), 8) != 0) throw std::runtime_error("cannot listen");
    getsockname(native(listener_), generic, &length);
    listeningPort_ = ntohs(address.sin_port);
    thread_ = std::thread(&FakeServer::serve, this);
}

FakeServer::~FakeServer()
{
    closing_.store(true);
    thread_.join();
    for (auto& client : clients_) client.join();
    closeSocket(listener_);
}

int FakeServer::port() const
{
    // SHOUTcast receives broadcasts on the port that follows the public one.
    return kind_ == ServerKind::Shoutcast ? listeningPort_ - 1 : listeningPort_;
}

std::vector<std::uint8_t> FakeServer::audio() const
{
    const std::scoped_lock lock(mutex_);
    return audio_;
}

std::string FakeServer::login() const
{
    const std::scoped_lock lock(mutex_);
    return login_;
}

std::vector<std::string> FakeServer::titles() const
{
    const std::scoped_lock lock(mutex_);
    return titles_;
}

void FakeServer::serve()
{
    while (!closing_.load()) {
        if (!readable(listener_)) continue;
        const auto client = static_cast<Socket>(accept(native(listener_), nullptr, nullptr));
        clients_.emplace_back(&FakeServer::attend, this, client);
    }
}

std::string FakeServer::readRequest(Socket client, std::string& rest)
{
    std::string received;
    const std::string end = kind_ == ServerKind::Icecast1 || kind_ == ServerKind::Shoutcast ? "\n\n" : "\r\n\r\n";
    while (!closing_.load()) {
        const auto place = received.find(end);
        if (place != std::string::npos) {
            rest = received.substr(place + end.size());
            return received.substr(0, place + end.size());
        }
        // The first SHOUTcast contact is a single line with a wrong password.
        if (kind_ == ServerKind::Shoutcast && contains(received, "\n") && received.rfind("secreta", 0) != 0) return received;
        if (!readable(client)) continue;
        char data[4096];
        const auto size = recv(native(client), data, sizeof data, 0);
        if (size <= 0) return received;
        received.append(data, static_cast<std::size_t>(size));
    }
    return {};
}

bool FakeServer::accepts(const std::string& request) const
{
    if (kind_ == ServerKind::Icecast1) return request.rfind("SOURCE secreta ", 0) == 0;
    if (kind_ == ServerKind::Shoutcast) return request.rfind("secreta\n", 0) == 0;
    // "source:secreta" in Base64.
    return contains(request, "Authorization: Basic c291cmNlOnNlY3JldGE=");
}

std::string FakeServer::welcome() const
{
    if (kind_ == ServerKind::Icecast1) return "OK\n";
    if (kind_ == ServerKind::Shoutcast) return "OK2\nicy-caps:11\n\n";
    return "HTTP/1.0 200 OK\r\n\r\n";
}

void FakeServer::attend(Socket client)
{
    std::string rest;
    const auto request = readRequest(client, rest);
    // Like Icecast, it first asks who is changing the title.
    const bool title = accepts(request) && (contains(request, "mode=updinfo") || contains(rest, "mode=updinfo"));
    if (title) {
        const std::scoped_lock lock(mutex_);
        titles_.push_back(request + rest);
    }

    if (kind_ == ServerKind::Silent || (title && kind_ == ServerKind::SilentAboutTitles)) {
        while (!closing_.load() && !readable(client)) {}
    } else if (title) {
        reply(client, "HTTP/1.0 200 OK\r\nContent-Length: 0\r\n\r\n");
    } else if (accepts(request)) {
        receiveAudio(client, request, welcome(), rest);
    } else if (kind_ == ServerKind::Icecast1 || kind_ == ServerKind::Shoutcast) {
        reply(client, "invalid password\n");
    } else if (kind_ == ServerKind::CutsItsAnswers) {
        reply(client, "HTTP/1.0 401 Authentication Required\r\nWWW-Authenticate: Basic realm=\"Icecast2\"\r\nContent-Length: 500\r\n\r\nYou need");
    } else {
        reply(client, "HTTP/1.0 401 Authentication Required\r\nWWW-Authenticate: Basic realm=\"Icecast2\"\r\nContent-Length: 0\r\n\r\n");
    }
    closeSocket(client);
}

void FakeServer::receiveAudio(Socket client, const std::string& request, const std::string& answer, std::string rest)
{
    {
        const std::scoped_lock lock(mutex_);
        login_ = request;
        audio_.assign(rest.begin(), rest.end());
    }
    ended_.store(false);
    reply(client, answer);
    if (kind_ == ServerKind::DropsAfterLogin) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        return;
    }
    while (!closing_.load()) {
        if (!readable(client)) continue;
        char data[8192];
        const auto size = recv(native(client), data, sizeof data, 0);
        if (size <= 0) break;
        const std::scoped_lock lock(mutex_);
        audio_.insert(audio_.end(), data, data + size);
    }
    ended_.store(true);
}

} // namespace crkwshout::test
