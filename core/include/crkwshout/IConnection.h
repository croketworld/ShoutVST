#pragma once

#include "crkwshout/ConnectionState.h"
#include "crkwshout/Settings.h"
#include "crkwshout/StreamError.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace crkwshout {

/// A connection with a streaming server. It is used from one thread only.
class IConnection {
public:
    virtual ~IConnection() = default;

    /// Begins to connect. The result comes from poll().
    virtual void open(const Settings& settings) = 0;

    /// Goes on connecting, without waiting, and says how it is going.
    virtual ConnectionState poll() = 0;

    /// Leaves encoded audio on its way. Returns false if the connection was lost.
    virtual bool send(std::span<const std::uint8_t> data) = 0;

    /// Sends what is waiting, without blocking, and returns the bytes left.
    virtual std::size_t flush() = 0;

    /// Asks the server to show another title. Returns false if it does not accept it.
    virtual bool updateTitle(const std::string& title) = 0;

    /// Says why poll() returned Failed.
    [[nodiscard]] virtual StreamError error() const = 0;

    /// Ends the connection.
    virtual void close() = 0;
};

} // namespace crkwshout
