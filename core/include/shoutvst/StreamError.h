#pragma once

namespace shoutvst {

/// Why a broadcast could not start, or why it stopped.
enum class StreamError {
    None,
    HostMissing,
    PortInvalid,
    MountMissing,
    PasswordMissing,
    BitrateInvalid,
    SampleRateInvalid,
    FormatNotAccepted,
    EncoderFailed,
    CannotConnect,
    LoginRejected,
    ConnectionTimeout,
    ConnectionLost,
    NetworkTooSlow
};

} // namespace shoutvst
