#pragma once

#include "shoutvst/IConnection.h"

#include <memory>

namespace shoutvst {

/// Connection made with libshout: Icecast, Icecast 1.x, SHOUTcast and RoarAudio.
class ShoutConnection final : public IConnection {
public:
    ShoutConnection();
    ~ShoutConnection() override;

    void open(const Settings& settings) override;
    ConnectionState poll() override;
    bool send(std::span<const std::uint8_t> data) override;
    std::size_t flush() override;
    bool updateTitle(const std::string& title) override;
    [[nodiscard]] StreamError error() const override { return error_; }
    void close() override;

private:
    struct Handle;

    ConnectionState fail(int code);

    std::unique_ptr<Handle> handle_;
    StreamError error_ = StreamError::None;
};

} // namespace shoutvst
