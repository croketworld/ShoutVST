#include "StateStream.h"

#include <array>

namespace crkwshout::plugin {
namespace {

constexpr std::size_t biggestState = 1 << 20;

} // namespace

std::optional<std::string> readAll(Steinberg::IBStream& stream)
{
    std::string text;
    std::array<char, 4096> part{};
    while (text.size() <= biggestState) {
        Steinberg::int32 count = 0;
        // Some programs answer with an error at the end, others with zero bytes.
        const auto result = stream.read(part.data(), static_cast<Steinberg::int32>(part.size()), &count);
        if (count <= 0) return text;
        text.append(part.data(), static_cast<std::size_t>(count));
        if (result != Steinberg::kResultOk) return text;
    }
    return std::nullopt;
}

bool writeAll(Steinberg::IBStream& stream, const std::string& text)
{
    auto rest = static_cast<Steinberg::int32>(text.size());
    auto* data = const_cast<char*>(text.data());
    while (rest > 0) {
        Steinberg::int32 count = 0;
        if (stream.write(data, rest, &count) != Steinberg::kResultOk || count <= 0) return false;
        data += count;
        rest -= count;
    }
    return true;
}

} // namespace crkwshout::plugin