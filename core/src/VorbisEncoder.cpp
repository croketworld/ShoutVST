#include "VorbisEncoder.h"

#include <vorbis/vorbisenc.h>

#include <algorithm>
#include <random>

namespace crkwshout {
namespace {

// libvorbis reserves memory for each piece, so long ones are divided.
constexpr std::size_t framesPerPiece = 1024;

void appendPage(const ogg_page& page, std::vector<std::uint8_t>& output)
{
    output.insert(output.end(), page.header, page.header + page.header_len);
    output.insert(output.end(), page.body, page.body + page.body_len);
}

int randomSerial()
{
    std::random_device random;
    return static_cast<int>(random() & 0x7FFFFFFFU);
}

} // namespace

/// The structures of libvorbis and libogg for one stream.
struct VorbisEncoder::State {
    vorbis_info info{};
    vorbis_comment comment{};
    vorbis_dsp_state dsp{};
    vorbis_block block{};
    ogg_stream_state stream{};

    State()
    {
        vorbis_info_init(&info);
        vorbis_comment_init(&comment);
    }

    State(const State&) = delete;
    State& operator=(const State&) = delete;

    ~State()
    {
        ogg_stream_clear(&stream);
        vorbis_block_clear(&block);
        vorbis_dsp_clear(&dsp);
        vorbis_comment_clear(&comment);
        vorbis_info_clear(&info);
    }

    void tag(const char* name, const std::string& value)
    {
        if (!value.empty()) vorbis_comment_add_tag(&comment, name, value.c_str());
    }
};

VorbisEncoder::VorbisEncoder(const Settings& settings)
    : bitrate_(settings.bitrate)
    , outputRate_(settings.sampleRate)
    , artist_(settings.artist)
    , title_(settings.title)
{
}

VorbisEncoder::~VorbisEncoder() = default;

bool VorbisEncoder::start(int inputRate, std::vector<std::uint8_t>& output)
{
    resampler_.reset();
    if (inputRate != outputRate_) resampler_.emplace(inputRate, outputRate_);

    state_ = std::make_unique<State>();
    const long bits = bitrate_ * 1000L;
    if (vorbis_encode_init(&state_->info, 2, outputRate_, bits, bits, bits) != 0) {
        state_.reset();
        return false;
    }
    state_->tag("ENCODER", "CrkwShout");
    state_->tag("ARTIST", artist_);
    state_->tag("TITLE", title_);
    vorbis_analysis_init(&state_->dsp, &state_->info);
    vorbis_block_init(&state_->dsp, &state_->block);
    ogg_stream_init(&state_->stream, randomSerial());

    ogg_packet identification;
    ogg_packet comments;
    ogg_packet codebooks;
    vorbis_analysis_headerout(&state_->dsp, &state_->comment, &identification, &comments, &codebooks);
    ogg_stream_packetin(&state_->stream, &identification);
    ogg_stream_packetin(&state_->stream, &comments);
    ogg_stream_packetin(&state_->stream, &codebooks);

    // The audio must begin on a page of its own.
    ogg_page page;
    while (ogg_stream_flush(&state_->stream, &page) != 0) appendPage(page, output);
    return true;
}

bool VorbisEncoder::encode(std::span<const float> interleaved, std::vector<std::uint8_t>& output)
{
    if (!state_) return false;

    if (!resampler_) {
        analyse(interleaved, output);
        return true;
    }
    resampled_.clear();
    resampler_->process(interleaved, resampled_);
    analyse(resampled_, output);
    return true;
}

void VorbisEncoder::finish(std::vector<std::uint8_t>& output)
{
    if (!state_) return;

    if (resampler_) {
        resampled_.clear();
        resampler_->finish(resampled_);
        analyse(resampled_, output);
    }
    vorbis_analysis_wrote(&state_->dsp, 0);
    writeBlocks(output);
    state_.reset();
}

void VorbisEncoder::analyse(std::span<const float> interleaved, std::vector<std::uint8_t>& output)
{
    while (!interleaved.empty()) {
        const auto frames = std::min(interleaved.size() / 2, framesPerPiece);
        float** channels = vorbis_analysis_buffer(&state_->dsp, static_cast<int>(frames));
        for (std::size_t i = 0; i < frames; ++i) {
            channels[0][i] = interleaved[i * 2];
            channels[1][i] = interleaved[i * 2 + 1];
        }
        vorbis_analysis_wrote(&state_->dsp, static_cast<int>(frames));
        writeBlocks(output);
        interleaved = interleaved.subspan(frames * 2);
    }
}

void VorbisEncoder::writeBlocks(std::vector<std::uint8_t>& output)
{
    while (vorbis_analysis_blockout(&state_->dsp, &state_->block) == 1) {
        vorbis_analysis(&state_->block, nullptr);
        vorbis_bitrate_addblock(&state_->block);

        ogg_packet packet;
        while (vorbis_bitrate_flushpacket(&state_->dsp, &packet) == 1) ogg_stream_packetin(&state_->stream, &packet);
    }
    ogg_page page;
    while (ogg_stream_pageout(&state_->stream, &page) != 0) appendPage(page, output);
}

} // namespace crkwshout
