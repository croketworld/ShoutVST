#pragma once

#include <pluginterfaces/base/ibstream.h>

#include <optional>
#include <string>

namespace crkwshout::plugin {

/// Reads what the audio program kept in the project. Returns nothing if it cannot be read or is too big to be ours.
std::optional<std::string> readAll(Steinberg::IBStream& stream);

/// Writes the whole text. Returns whether it could.
bool writeAll(Steinberg::IBStream& stream, const std::string& text);

} // namespace crkwshout::plugin