#pragma once

#include "crkwshout/IEncoder.h"
#include "crkwshout/Settings.h"

#include <memory>

namespace crkwshout {

/// Creates the encoder for the format, bitrate and sample rate of the settings.
std::unique_ptr<IEncoder> createEncoder(const Settings& settings);

} // namespace crkwshout
