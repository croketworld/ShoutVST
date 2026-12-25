#include "Mp3Encoder.h"

#include <lame.h>

#include <algorithm>

namespace crkwshout {
namespace {

// LAME's own worst case for what one call can write, besides 1.25 bytes per frame.
constexpr std::size_t spareBytes = 7200;

} // namespace

void Mp3Encoder::Closer::operator()(lame_global_struct* lame) const
{
    lame_close(lame);
}

Mp3Encoder::Mp3Encoder(const Settings& settings)
    : bitrate_(settings.bitrate)
    , outputRate_(settings.sampleRate)
{
}

bool Mp3Encoder::start(int inputRate, std::vector<std::uint8_t>&)
{
    lame_.reset(lame_init());
    if (!lame_) return false;

    lame_set_in_samplerate(lame_.get(), inputRate);
    lame_set_out_samplerate(lame_.get(), outputRate_);
    lame_set_num_channels(lame_.get(), 2);
    lame_set_mode(lame_.get(), JOINT_STEREO);
    lame_set_VBR(lame_.get(), vbr_off);
    lame_set_brate(lame_.get(), bitrate_);
    lame_set_bWriteVbrTag(lame_.get(), 0);
    lame_set_error_protection(lame_.get(), 1);
    lame_set_original(lame_.get(), 0);
    if (lame_init_params(lame_.get()) < 0) {
        lame_.reset();
        return false;
    }
    growth_ = std::max(1.0, static_cast<double>(outputRate_) / inputRate);
    return true;
}

bool Mp3Encoder::encode(std::span<const float> interleaved, std::vector<std::uint8_t>& output)
{
    if (!lame_) return false;

    const auto frames = interleaved.size() / 2;
    const auto before = output.size();
    output.resize(before + static_cast<std::size_t>(1.25 * growth_ * static_cast<double>(frames)) + spareBytes);
    const int written = lame_encode_buffer_interleaved_ieee_float(lame_.get(), interleaved.data(), static_cast<int>(frames),
        output.data() + before, static_cast<int>(output.size() - before));
    output.resize(before + static_cast<std::size_t>(std::max(written, 0)));
    return written >= 0;
}

void Mp3Encoder::finish(std::vector<std::uint8_t>& output)
{
    if (!lame_) return;

    const auto before = output.size();
    output.resize(before + spareBytes);
    const int written = lame_encode_flush(lame_.get(), output.data() + before, static_cast<int>(spareBytes));
    output.resize(before + static_cast<std::size_t>(std::max(written, 0)));
    lame_.reset();
}

} // namespace crkwshout
