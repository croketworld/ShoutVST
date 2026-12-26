#include "crkwshout/SettingsCodec.h"

#include <doctest/doctest.h>

using namespace crkwshout;

TEST_CASE("The settings come back as they were saved, without the password")
{
    Settings settings;
    settings.host = "radio.example";
    settings.port = 8443;
    settings.user = "a=b";
    settings.password = "secreta";
    settings.protocol = Protocol::RoarAudio;
    settings.format = AudioFormat::OggVorbis;
    settings.reconnect = true;
    settings.bitrate = 128;
    settings.sampleRate = 48000;
    settings.artist = "Peña \\ Cía";
    settings.description = "Una línea\r\ny \\n otra";

    const auto text = encodeSettings(settings);
    CHECK(text.find("secreta") == std::string::npos);

    settings.password.clear();
    const auto read = decodeSettings(text);
    REQUIRE(read);
    CHECK(*read == settings);
}

TEST_CASE("A text that is not ours is not read")
{
    CHECK_FALSE(decodeSettings(""));
    CHECK_FALSE(decodeSettings("host=radio.example\n"));
    CHECK_FALSE(decodeSettings(std::string(1000, '\0')));
}

TEST_CASE("What is missing, unknown or damaged does not prevent reading the rest")
{
    const auto read = decodeSettings("CrkwShout settings 1\nhost=radio.example\nnew=1\nport=abc\nprotocol=other\nrubbish\ngenre=Jazz");
    REQUIRE(read);
    CHECK(read->host == "radio.example");
    CHECK(read->genre == "Jazz");
    CHECK(read->port == -1);
    CHECK(read->protocol == Protocol::Icecast);
    CHECK(read->mount == "/live");
    CHECK_FALSE(read->reconnect);
}
