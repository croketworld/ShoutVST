#include "crkwshout/Language.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdlib>
#endif

namespace crkwshout {

Language languageFor(std::string_view name)
{
    const bool spanish = name.size() >= 2 && (name[0] == 'e' || name[0] == 'E') && (name[1] == 's' || name[1] == 'S');
    const bool wholeCode = name.size() == 2 || (name.size() > 2 && (name[2] == '-' || name[2] == '_' || name[2] == '.'));
    return spanish && wholeCode ? Language::Spanish : Language::English;
}

Language systemLanguage()
{
#ifdef _WIN32
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_SPANISH ? Language::Spanish : Language::English;
#else
    for (const char* variable : {"LC_ALL", "LC_MESSAGES", "LANG"}) {
        const char* value = std::getenv(variable);
        if (value && *value) return languageFor(value);
    }
    return Language::English;
#endif
}

} // namespace crkwshout
