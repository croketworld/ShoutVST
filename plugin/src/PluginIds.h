#pragma once

#include <pluginterfaces/base/funknown.h>

namespace crkwshout::plugin {

/// Identifiers that audio projects keep. They must never change.
inline const Steinberg::FUID processorId(0x3D633BDB, 0x1DE04AAE, 0x8E04CAB5, 0x17595431);
inline const Steinberg::FUID controllerId(0xB301EE87, 0x872D4245, 0x9D08C2BF, 0x6A64E90E);

inline constexpr const char* sourceCodeUrl = "https://github.com/croketworld/CrkwShout";
inline constexpr const char* reportProblemUrl = "https://github.com/croketworld/CrkwShout/issues/new";

} // namespace crkwshout::plugin