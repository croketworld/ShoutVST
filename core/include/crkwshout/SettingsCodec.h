#pragma once

#include "crkwshout/Settings.h"

#include <optional>
#include <string>
#include <string_view>

namespace crkwshout {

/// Turns the settings into the text kept inside the audio project.
/// The password is never written.
std::string encodeSettings(const Settings& settings);

/// Reads the text written by encodeSettings. Unknown lines are skipped, so a
/// newer version can add more. Returns nothing if the text is not ours.
std::optional<Settings> decodeSettings(std::string_view text);

} // namespace crkwshout
