#include "crkwshout/SettingsValidator.h"

#include <doctest/doctest.h>

using namespace crkwshout;

namespace {

Settings valid()
{
    Settings settings;
    settings.password = "secreta";
    return settings;
}

} // namespace

TEST_CASE("The initial settings only lack the password")
{
    CHECK(validate(Settings{}) == StreamError::PasswordMissing);
    CHECK(validate(valid()) == StreamError::None);
}

TEST_CASE("Each wrong connection detail is told")
{
    auto settings = valid();
    settings.host = "  \t";
    CHECK(validate(settings) == StreamError::HostMissing);

    settings = valid();
    settings.mount.clear();
    CHECK(validate(settings) == StreamError::MountMissing);
    settings.protocol = Protocol::Shoutcast;
    CHECK(validate(settings) == StreamError::None);
}

TEST_CASE("The port has limits")
{
    auto settings = valid();
    for (const int port : {-1, 0, 65536}) {
        settings.port = port;
        CHECK(validate(settings) == StreamError::PortInvalid);
    }
    for (const int port : {1, 65535}) {
        settings.port = port;
        CHECK(validate(settings) == StreamError::None);
    }
    settings.protocol = Protocol::Shoutcast;
    CHECK(validate(settings) == StreamError::PortInvalid);
}

TEST_CASE("Bitrate and sample rate depend on each other")
{
    auto settings = valid();
    settings.bitrate = 100;
    CHECK(validate(settings) == StreamError::BitrateInvalid);
    settings.bitrate = 320;
    CHECK(validate(settings) == StreamError::None);
    settings.sampleRate = 22050;
    CHECK(validate(settings) == StreamError::BitrateInvalid);
    settings.sampleRate = 96000;
    CHECK(validate(settings) == StreamError::SampleRateInvalid);
}

TEST_CASE("Ogg only goes with the protocols that carry it")
{
    auto settings = valid();
    settings.format = AudioFormat::OggVorbis;
    CHECK(validate(settings) == StreamError::None);
    settings.protocol = Protocol::RoarAudio;
    CHECK(validate(settings) == StreamError::None);
    for (const auto protocol : {Protocol::Icecast1, Protocol::Shoutcast}) {
        settings.protocol = protocol;
        CHECK(validate(settings) == StreamError::FormatNotAccepted);
    }
}

TEST_CASE("Only whole numbers are numbers")
{
    CHECK(parseNumber("8000") == 8000);
    CHECK(parseNumber(" 96 ") == 96);
    for (const char* text : {"", " ", "abc", "80a", "-5", "1.5", "99999999999999", "8 0"}) {
        CAPTURE(text);
        CHECK(parseNumber(text) == -1);
    }
}

TEST_CASE("A field cannot write more lines in the request")
{
    CHECK(singleLine("Radio\r\nX-Other: 1") == "Radio X-Other: 1");
    CHECK(singleLine("  Niño y \xC3\xA9l \n") == "Niño y \xC3\xA9l");
    CHECK(singleLine("\n\t").empty());
}

TEST_CASE("Another format keeps the closest bitrate")
{
    CHECK(closestBitrate(AudioFormat::Mp3, 44100, 96) == 96);
    CHECK(closestBitrate(AudioFormat::Mp3, 44100, 100) == 96);
    CHECK(closestBitrate(AudioFormat::Mp3, 44100, 9999) == bitratesFor(AudioFormat::Mp3, 44100).back());
    CHECK(closestBitrate(AudioFormat::Mp3, 44100, -1) == bitratesFor(AudioFormat::Mp3, 44100).front());
    CHECK(closestBitrate(AudioFormat::Mp3, 12345, 96) == 0);
}