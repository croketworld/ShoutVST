#pragma once

#include "shoutvst/IEncoder.h"
#include "shoutvst/Settings.h"

#include <memory>

namespace shoutvst {

/// Creates the encoder for the format, bitrate and sample rate of the settings.
std::unique_ptr<IEncoder> createEncoder(const Settings& settings);

} // namespace shoutvst
