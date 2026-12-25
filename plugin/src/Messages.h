#pragma once

#include "crkwshout/Settings.h"
#include "crkwshout/StreamStatus.h"

#include <pluginterfaces/vst/ivstmessage.h>

#include <optional>
#include <string>

namespace crkwshout::plugin {

/// What the window and the audio side of the plug-in say to each other.
namespace message {
inline constexpr const char* change = "change";         ///< The user changed a setting.
inline constexpr const char* connect = "connect";       ///< Go live with these settings and this password.
inline constexpr const char* disconnect = "disconnect"; ///< Stop the broadcast.
inline constexpr const char* title = "title";           ///< Send another title.
inline constexpr const char* ask = "ask";               ///< How is the broadcast going?
inline constexpr const char* status = "status";         ///< The answer.
} // namespace message

/// Says whether a message is of one kind.
bool is(Steinberg::Vst::IMessage& message, const char* kind);

/// Puts the settings in a message, with the password only if asked for.
void writeSettings(Steinberg::Vst::IMessage& message, const Settings& settings, bool withPassword);

/// Takes the settings from a message.
std::optional<Settings> readSettings(Steinberg::Vst::IMessage& message);

/// Puts a title in a message.
void writeTitle(Steinberg::Vst::IMessage& message, const std::string& title);

/// Takes the title from a message.
std::string readTitle(Steinberg::Vst::IMessage& message);

/// Puts the state of the broadcast in a message.
void writeStatus(Steinberg::Vst::IMessage& message, const StreamStatus& status);

/// Takes the state of the broadcast from a message. Returns nothing if it is not valid.
std::optional<StreamStatus> readStatus(Steinberg::Vst::IMessage& message);

} // namespace crkwshout::plugin