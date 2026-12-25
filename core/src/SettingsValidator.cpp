#include "crkwshout/SettingsValidator.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>

namespace crkwshout {
namespace {

constexpr std::array sampleRates{8000, 11025, 12000, 16000, 22050, 24000, 32000, 44100, 48000};

constexpr std::array mpeg1Bitrates{32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320};
constexpr std::array mpeg2Bitrates{8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};
constexpr std::array mpeg25Bitrates{8, 16, 24, 32, 40, 48, 56, 64};

// What Vorbis accepts in stereo with a fixed bitrate changes with the sample rate.
constexpr std::array ogg8kBitrates{16, 24, 32, 40, 48, 56, 64, 80};
constexpr std::array ogg11kBitrates{16, 24, 32, 40, 48, 56, 64, 80, 96};
constexpr std::array ogg16kBitrates{24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 192};
constexpr std::array ogg22kBitrates{32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};
constexpr std::array ogg32kBitrates{40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 192, 224, 256, 320};
constexpr std::array ogg44kBitrates{48, 56, 64, 80, 96, 112, 128, 144, 160, 192, 224, 256, 320, 400, 500};
template <std::size_t N>
bool contains(const std::array<int, N>& values, int value)
{
    return std::ranges::find(values, value) != values.end();
}

std::span<const int> mp3Bitrates(int sampleRate)
{
    if (sampleRate >= 32000) return mpeg1Bitrates;
    if (sampleRate >= 16000) return mpeg2Bitrates;
    return mpeg25Bitrates;
}

std::span<const int> oggBitrates(int sampleRate)
{
    if (sampleRate >= 44100) return ogg44kBitrates;
    if (sampleRate >= 32000) return ogg32kBitrates;
    if (sampleRate >= 22050) return ogg22kBitrates;
    if (sampleRate >= 16000) return ogg16kBitrates;
    if (sampleRate >= 11025) return ogg11kBitrates;
    return ogg8kBitrates;
}

bool acceptsOgg(Protocol protocol)
{
    return protocol == Protocol::Icecast || protocol == Protocol::RoarAudio;
}

StreamError validateAudio(const Settings& settings)
{
    if (settings.format == AudioFormat::OggVorbis && !acceptsOgg(settings.protocol)) return StreamError::FormatNotAccepted;
    const auto bitrates = bitratesFor(settings.format, settings.sampleRate);
    if (bitrates.empty()) return StreamError::SampleRateInvalid;
    if (std::ranges::find(bitrates, settings.bitrate) == bitrates.end()) return StreamError::BitrateInvalid;
    return StreamError::None;
}

} // namespace

int closestBitrate(AudioFormat format, int sampleRate, int wanted)
{
    const auto accepted = bitratesFor(format, sampleRate);
    const auto closest = std::ranges::min_element(accepted, {}, [wanted](int bitrate) { return std::abs(bitrate - wanted); });
    return closest == accepted.end() ? 0 : *closest;
}

std::span<const int> acceptedSampleRates()
{
    return sampleRates;
}

std::span<const int> bitratesFor(AudioFormat format, int sampleRate)
{
    if (!contains(sampleRates, sampleRate)) return {};
    return format == AudioFormat::Mp3 ? mp3Bitrates(sampleRate) : oggBitrates(sampleRate);
}
StreamError validate(const Settings& settings)
{
    if (singleLine(settings.host).empty()) return StreamError::HostMissing;
    // SHOUTcast listens for broadcasts on the next port, which must exist too.
    const int lastPort = settings.protocol == Protocol::Shoutcast ? 65534 : 65535;
    if (settings.port < 1 || settings.port > lastPort) return StreamError::PortInvalid;
    if (settings.password.empty()) return StreamError::PasswordMissing;
    if (singleLine(settings.mount).empty() && settings.protocol != Protocol::Shoutcast) return StreamError::MountMissing;
    return validateAudio(settings);
}

int parseNumber(std::string_view text)
{
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string_view::npos) return -1;
    text = text.substr(first, text.find_last_not_of(" \t") - first + 1);

    int value = -1;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || value < 0) return -1;
    return value;
}

std::string singleLine(std::string_view text)
{
    std::string line;
    line.reserve(text.size());
    for (const char c : text) {
        const auto code = static_cast<unsigned char>(c);
        const bool control = code < 0x20 || code == 0x7F;
        if (!control) {
            line.push_back(c);
        } else if (!line.empty() && line.back() != ' ') {
            line.push_back(' ');
        }
    }
    const auto first = line.find_first_not_of(' ');
    if (first == std::string::npos) return {};
    return line.substr(first, line.find_last_not_of(' ') - first + 1);
}

} // namespace crkwshout
