#include "crkwshout/SettingsCodec.h"

#include "crkwshout/SettingsValidator.h"

#include <array>
#include <utility>

namespace crkwshout {
namespace {

constexpr std::string_view header = "CrkwShout settings 1";

using TextField = std::pair<std::string_view, std::string Settings::*>;
using NumberField = std::pair<std::string_view, int Settings::*>;

constexpr std::array textFields{
    TextField{"host", &Settings::host},     TextField{"user", &Settings::user},
    TextField{"mount", &Settings::mount},   TextField{"name", &Settings::name},
    TextField{"url", &Settings::url},       TextField{"genre", &Settings::genre},
    TextField{"artist", &Settings::artist}, TextField{"title", &Settings::title},
    TextField{"description", &Settings::description}};

constexpr std::array numberFields{
    NumberField{"port", &Settings::port},
    NumberField{"bitrate", &Settings::bitrate},
    NumberField{"sampleRate", &Settings::sampleRate}};

constexpr std::array protocols{
    std::pair{std::string_view{"icecast"}, Protocol::Icecast},
    std::pair{std::string_view{"icecast1"}, Protocol::Icecast1},
    std::pair{std::string_view{"shoutcast"}, Protocol::Shoutcast},
    std::pair{std::string_view{"roaraudio"}, Protocol::RoarAudio}};

constexpr std::array formats{
    std::pair{std::string_view{"mp3"}, AudioFormat::Mp3},
    std::pair{std::string_view{"ogg"}, AudioFormat::OggVorbis}};

std::string escape(std::string_view text)
{
    std::string result;
    result.reserve(text.size());
    for (const char c : text) {
        switch (c) {
        case '\\': result += "\\\\"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        default: result.push_back(c);
        }
    }
    return result;
}

char unescaped(char c)
{
    if (c == 'n') return '\n';
    if (c == 'r') return '\r';
    return c;
}

std::string unescape(std::string_view text)
{
    std::string result;
    result.reserve(text.size());
    bool escaping = false;
    for (const char c : text) {
        if (escaping) {
            result.push_back(unescaped(c));
            escaping = false;
        } else if (c == '\\') {
            escaping = true;
        } else {
            result.push_back(c);
        }
    }
    return result;
}

void writeLine(std::string& text, std::string_view key, std::string_view value)
{
    text.append(key).append("=").append(value).append("\n");
}

template <typename Names, typename Value>
std::string_view nameOf(const Names& names, Value value)
{
    for (const auto& [name, candidate] : names) {
        if (candidate == value) return name;
    }
    return names.front().first;
}

template <typename Names, typename Value>
void readNamed(const Names& names, std::string_view name, Value& value)
{
    for (const auto& [candidate, meaning] : names) {
        if (candidate == name) value = meaning;
    }
}

void readLine(Settings& settings, std::string_view key, std::string_view value)
{
    if (key == "protocol") readNamed(protocols, value, settings.protocol);
    if (key == "format") readNamed(formats, value, settings.format);
    if (key == "reconnect") settings.reconnect = value == "1";
    for (const auto& [name, member] : textFields) {
        if (name == key) settings.*member = unescape(value);
    }
    for (const auto& [name, member] : numberFields) {
        if (name == key) settings.*member = parseNumber(value);
    }
}

std::string_view takeLine(std::string_view& text)
{
    const auto end = text.find('\n');
    const auto line = text.substr(0, end);
    text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
    return line;
}

} // namespace

std::string encodeSettings(const Settings& settings)
{
    std::string text{header};
    text.push_back('\n');
    writeLine(text, "protocol", nameOf(protocols, settings.protocol));
    writeLine(text, "format", nameOf(formats, settings.format));
    writeLine(text, "reconnect", settings.reconnect ? "1" : "0");
    for (const auto& [name, member] : textFields) writeLine(text, name, escape(settings.*member));
    for (const auto& [name, member] : numberFields) writeLine(text, name, std::to_string(settings.*member));
    return text;
}

std::optional<Settings> decodeSettings(std::string_view text)
{
    if (takeLine(text) != header) return std::nullopt;

    Settings settings;
    while (!text.empty()) {
        const auto line = takeLine(text);
        const auto separator = line.find('=');
        if (separator != std::string_view::npos) readLine(settings, line.substr(0, separator), line.substr(separator + 1));
    }
    return settings;
}

} // namespace crkwshout
