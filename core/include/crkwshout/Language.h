#pragma once

#include <string_view>

namespace crkwshout {

/// Languages of the window.
enum class Language { Spanish, English };

/// Chooses the language for a name such as "es-ES" or "en_GB.UTF-8".
/// Spanish for Spanish, English for any other.
Language languageFor(std::string_view name);

/// Returns the language of the system.
Language systemLanguage();

} // namespace crkwshout
