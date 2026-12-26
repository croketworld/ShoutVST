#include "Messages.h"

#include "crkwshout/SettingsCodec.h"

#include <cstring>

namespace crkwshout::plugin {
namespace {

using Steinberg::Vst::IMessage;

constexpr const char* settingsKey = "settings";
constexpr const char* passwordKey = "password";
constexpr const char* titleKey = "title";
constexpr const char* stateKey = "state";
constexpr const char* errorKey = "error";
constexpr const char* lostKey = "lost";
constexpr const char* rejectedKey = "rejected";

void writeText(IMessage& message, const char* key, const std::string& text)
{
    if (auto* attributes = message.getAttributes()) attributes->setBinary(key, text.data(), static_cast<Steinberg::uint32>(text.size()));
}

std::string readText(IMessage& message, const char* key)
{
    const void* data = nullptr;
    Steinberg::uint32 size = 0;
    auto* attributes = message.getAttributes();
    if (!attributes || attributes->getBinary(key, data, size) != Steinberg::kResultOk || !data) return {};
    return {static_cast<const char*>(data), size};
}

void writeNumber(IMessage& message, const char* key, Steinberg::int64 value)
{
    if (auto* attributes = message.getAttributes()) attributes->setInt(key, value);
}

std::optional<Steinberg::int64> readNumber(IMessage& message, const char* key, Steinberg::int64 maximum)
{
    Steinberg::int64 value = 0;
    auto* attributes = message.getAttributes();
    if (!attributes || attributes->getInt(key, value) != Steinberg::kResultOk) return std::nullopt;
    if (value < 0 || value > maximum) return std::nullopt;
    return value;
}

} // namespace

bool is(IMessage& message, const char* kind)
{
    const auto* id = message.getMessageID();
    return id && std::strcmp(id, kind) == 0;
}

void writeSettings(IMessage& message, const Settings& settings, bool withPassword)
{
    writeText(message, settingsKey, encodeSettings(settings));
    if (withPassword) writeText(message, passwordKey, settings.password);
}

std::optional<Settings> readSettings(IMessage& message)
{
    auto settings = decodeSettings(readText(message, settingsKey));
    if (settings) settings->password = readText(message, passwordKey);
    return settings;
}

void writeTitle(IMessage& message, const std::string& title)
{
    writeText(message, titleKey, title);
}

std::string readTitle(IMessage& message)
{
    return readText(message, titleKey);
}

void writeStatus(IMessage& message, const StreamStatus& status)
{
    writeNumber(message, stateKey, static_cast<Steinberg::int64>(status.state));
    writeNumber(message, errorKey, static_cast<Steinberg::int64>(status.error));
    writeNumber(message, lostKey, static_cast<Steinberg::int64>(status.lostFrames));
    writeNumber(message, rejectedKey, status.titleRejected ? 1 : 0);
}

std::optional<StreamStatus> readStatus(IMessage& message)
{
    const auto state = readNumber(message, stateKey, static_cast<Steinberg::int64>(StreamState::Reconnecting));
    const auto error = readNumber(message, errorKey, static_cast<Steinberg::int64>(StreamError::NetworkTooSlow));
    const auto lost = readNumber(message, lostKey, Steinberg::kMaxInt64);
    const auto rejected = readNumber(message, rejectedKey, 1);
    if (!state || !error || !lost || !rejected) return std::nullopt;
    return StreamStatus{static_cast<StreamState>(*state), static_cast<StreamError>(*error), static_cast<std::uint64_t>(*lost), *rejected == 1};
}

} // namespace crkwshout::plugin