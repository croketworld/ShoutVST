#include "Signals.h"
#include "crkwshout/EncoderFactory.h"
#include "crkwshout/SettingsValidator.h"

#include <doctest/doctest.h>
#include <ogg/ogg.h>
#include <vorbis/codec.h>

#include <cstring>
#include <string>

using namespace crkwshout;
using namespace crkwshout::test;

namespace {

Settings settingsFor(AudioFormat format, int bitrate, int sampleRate)
{
    Settings settings;
    settings.format = format;
    settings.bitrate = bitrate;
    settings.sampleRate = sampleRate;
    return settings;
}

std::vector<std::uint8_t> encodeAll(IEncoder& encoder, const std::vector<float>& audio, int inputRate)
{
    std::vector<std::uint8_t> bytes;
    REQUIRE(encoder.start(inputRate, bytes));
    REQUIRE(encoder.encode(audio, bytes));
    encoder.finish(bytes);
    return bytes;
}

struct Mp3Summary {
    int frames = 0;
    int bitrate = 0;
    int sampleRate = 0;
    bool whole = true;
};

// Goes from one MP3 frame to the next, reading what each header says.
Mp3Summary readMp3(const std::vector<std::uint8_t>& bytes)
{
    constexpr int mpeg1[] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320};
    constexpr int mpeg2[] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};
    constexpr int rates[] = {44100, 48000, 32000};
    Mp3Summary summary;
    std::size_t place = 0;
    while (place + 4 <= bytes.size()) {
        const int version = (bytes[place + 1] >> 3) & 3; // 3: MPEG 1, 2: MPEG 2, 0: MPEG 2.5
        const int bitrateIndex = bytes[place + 2] >> 4;
        const int rateIndex = (bytes[place + 2] >> 2) & 3;
        if (bytes[place] != 0xFF || (bytes[place + 1] & 0xE0) != 0xE0 || bitrateIndex == 15 || rateIndex == 3) {
            summary.whole = false;
            return summary;
        }
        const int divisor = version == 3 ? 1 : (version == 2 ? 2 : 4);
        summary.bitrate = version == 3 ? mpeg1[bitrateIndex] : mpeg2[bitrateIndex];
        summary.sampleRate = rates[rateIndex] / divisor;
        const int samplesPerFrame = version == 3 ? 144 : 72;
        const int padding = (bytes[place + 2] >> 1) & 1;
        place += static_cast<std::size_t>(samplesPerFrame * summary.bitrate * 1000 / summary.sampleRate + padding);
        ++summary.frames;
    }
    summary.whole = place == bytes.size();
    return summary;
}

struct OggSummary {
    int streams = 0;
    int ends = 0;
    long sampleRate = 0;
    std::int64_t frames = 0;
    std::string comments;
};

// Reads the pages and the three opening packets of each Ogg Vorbis stream.
class OggReader {
public:
    explicit OggReader(const std::vector<std::uint8_t>& bytes)
    {
        ogg_sync_init(&sync_);
        std::memcpy(ogg_sync_buffer(&sync_, static_cast<long>(bytes.size())), bytes.data(), bytes.size());
        ogg_sync_wrote(&sync_, static_cast<long>(bytes.size()));
        ogg_page page;
        while (ogg_sync_pageout(&sync_, &page) == 1) readPage(page);
    }
    ~OggReader()
    {
        endStream();
        ogg_sync_clear(&sync_);
    }
    OggReader(const OggReader&) = delete;
    OggReader& operator=(const OggReader&) = delete;

    [[nodiscard]] const OggSummary& summary() const { return summary_; }

private:
    void readPage(ogg_page& page)
    {
        if (ogg_page_bos(&page)) beginStream(ogg_page_serialno(&page));
        if (ogg_page_eos(&page)) ++summary_.ends;
        summary_.frames = ogg_page_granulepos(&page);
        ogg_stream_pagein(&stream_, &page);
        ogg_packet packet;
        while (packets_ < 3 && ogg_stream_packetout(&stream_, &packet) == 1) {
            REQUIRE(vorbis_synthesis_headerin(&info_, &comment_, &packet) == 0);
            if (++packets_ == 3) readHeaders();
        }
    }

    void readHeaders()
    {
        summary_.sampleRate = info_.rate;
        for (int i = 0; i < comment_.comments; ++i) summary_.comments.append(comment_.user_comments[i]).append("|");
    }

    void beginStream(int serial)
    {
        endStream();
        ++summary_.streams;
        packets_ = 0;
        open_ = true;
        ogg_stream_init(&stream_, serial);
        vorbis_info_init(&info_);
        vorbis_comment_init(&comment_);
    }

    void endStream()
    {
        if (!open_) return;
        ogg_stream_clear(&stream_);
        vorbis_comment_clear(&comment_);
        vorbis_info_clear(&info_);
        open_ = false;
    }

    ogg_sync_state sync_{};
    ogg_stream_state stream_{};
    vorbis_info info_{};
    vorbis_comment comment_{};
    OggSummary summary_;
    int packets_ = 0;
    bool open_ = false;
};

} // namespace

TEST_CASE("Every bitrate and sample rate on offer can be encoded as announced")
{
    for (const int sampleRate : acceptedSampleRates()) {
        for (const int bitrate : bitratesFor(AudioFormat::Mp3, sampleRate)) {
            CAPTURE(sampleRate);
            CAPTURE(bitrate);
            const auto encoder = createEncoder(settingsFor(AudioFormat::Mp3, bitrate, sampleRate));
            const auto summary = readMp3(encodeAll(*encoder, tone(440, 48000, 9600), 48000));
            CHECK(summary.whole);
            CHECK(summary.frames > 0);
            CHECK(summary.bitrate == bitrate);
            CHECK(summary.sampleRate == sampleRate);
        }
    }
    for (const int sampleRate : acceptedSampleRates()) {
        for (const int bitrate : bitratesFor(AudioFormat::OggVorbis, sampleRate)) {
            CAPTURE(sampleRate);
            CAPTURE(bitrate);
            const auto encoder = createEncoder(settingsFor(AudioFormat::OggVorbis, bitrate, sampleRate));
            const OggReader reader(encodeAll(*encoder, tone(440, 48000, 9600), 48000));
            CHECK(reader.summary().sampleRate == sampleRate);
        }
    }
}

TEST_CASE("MP3 keeps all the audio, also the end")
{
    const auto encoder = createEncoder(settingsFor(AudioFormat::Mp3, 128, 44100));
    const auto summary = readMp3(encodeAll(*encoder, tone(440, 44100, 44100), 44100));
    CHECK(summary.whole);
    CHECK(summary.frames * 1152 >= 44100);
    CHECK(summary.frames * 1152 <= 44100 + 4 * 1152);
}

TEST_CASE("Ogg is broadcast at the chosen sample rate, with its length, its end and its details")
{
    auto settings = settingsFor(AudioFormat::OggVorbis, 96, 44100);
    settings.artist = "Peña";
    settings.title = "Verbena";
    const auto encoder = createEncoder(settings);
    const OggReader reader(encodeAll(*encoder, tone(440, 48000, 48000), 48000));
    CHECK(reader.summary().streams == 1);
    CHECK(reader.summary().ends == 1);
    CHECK(reader.summary().sampleRate == 44100);
    CHECK(reader.summary().frames == doctest::Approx(44100).epsilon(0.0001));
    CHECK(reader.summary().comments == "ENCODER=CrkwShout|ARTIST=Peña|TITLE=Verbena|");
}

TEST_CASE("The opening of an Ogg broadcast is sent at once")
{
    const auto encoder = createEncoder(settingsFor(AudioFormat::OggVorbis, 96, 44100));
    std::vector<std::uint8_t> bytes;
    REQUIRE(encoder->start(44100, bytes));
    const OggReader reader(bytes);
    CHECK(reader.summary().sampleRate == 44100);
}

TEST_CASE("An encoder can be used again after finishing, and not in between")
{
    for (const auto format : {AudioFormat::Mp3, AudioFormat::OggVorbis}) {
        const auto encoder = createEncoder(settingsFor(format, 96, 44100));
        const auto audio = tone(440, 44100, 4410);
        std::vector<std::uint8_t> bytes;
        CHECK_FALSE(encoder->encode(audio, bytes));
        CHECK_FALSE(encodeAll(*encoder, audio, 44100).empty());
        CHECK_FALSE(encoder->encode(audio, bytes));
        encoder->finish(bytes);
        CHECK(bytes.empty());
        CHECK_FALSE(encodeAll(*encoder, audio, 48000).empty());
    }
}

TEST_CASE("An impossible combination is refused without failing")
{
    std::vector<std::uint8_t> bytes;
    CHECK_FALSE(createEncoder(settingsFor(AudioFormat::OggVorbis, 5, 44100))->start(44100, bytes));
}
