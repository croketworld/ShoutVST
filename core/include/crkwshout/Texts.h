#pragma once

#include "crkwshout/Language.h"
#include "crkwshout/StreamStatus.h"

#include <string>

namespace crkwshout {

/// Texts of the window.
enum class TextId {
    Connection, Host, Port, User, Password, Mount, Protocol,
    Encoding, Format, Bitrate, SampleRate,
    StreamInfo, Name, Url, Genre, Artist, Title, Description,
    Connect, Disconnect, CurrentTitle, SendTitle,
    About, SourceCode, ReportProblem, Close, Version, Credits,
    PasswordNotSaved,
    Stopped, Connecting, Live, Stopping, LostAudio, TitleRejected,
    Reconnect, Reconnecting,
    Count
};

/// Returns a text of the window in UTF-8.
const char* text(TextId id, Language language);

/// Explains what stopped a broadcast and what to do. Empty for None.
const char* text(StreamError error, Language language);

/// Returns the line that tells how the broadcast is going.
std::string describe(const StreamStatus& status, Language language);

} // namespace crkwshout
