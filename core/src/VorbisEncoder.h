#pragma once

#include "shoutvst/IEncoder.h"
#include "shoutvst/Resampler.h"
#include "shoutvst/Settings.h"

#include <memory>
#include <optional>

namespace shoutvst {

/// Ogg Vorbis at the chosen sample rate. The artist and the title travel
/// inside the audio, as this format expects.
class VorbisEncoder final : public IEncoder {
public:
    explicit VorbisEncoder(const Settings& settings);
    ~VorbisEncoder() override;

    bool start(int inputRate, std::vector<std::uint8_t>& output) override;
    bool encode(std::span<const float> interleaved, std::vector<std::uint8_t>& output) override;
    void finish(std::vector<std::uint8_t>& output) override;

private:
    struct State;

    void analyse(std::span<const float> interleaved, std::vector<std::uint8_t>& output);
    void writeBlocks(std::vector<std::uint8_t>& output);

    int bitrate_;
    int outputRate_;
    std::string artist_;
    std::string title_;
    std::optional<Resampler> resampler_;
    std::vector<float> resampled_;
    std::unique_ptr<State> state_;
};

} // namespace shoutvst
