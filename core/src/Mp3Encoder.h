#pragma once

#include "crkwshout/IEncoder.h"
#include "crkwshout/Settings.h"

#include <memory>

struct lame_global_struct;

namespace crkwshout {

/// MP3 with a constant bitrate, made by LAME.
class Mp3Encoder final : public IEncoder {
public:
    explicit Mp3Encoder(const Settings& settings);

    bool start(int inputRate, std::vector<std::uint8_t>& output) override;
    bool encode(std::span<const float> interleaved, std::vector<std::uint8_t>& output) override;
    void finish(std::vector<std::uint8_t>& output) override;

private:
    struct Closer {
        void operator()(lame_global_struct* lame) const;
    };

    int bitrate_;
    int outputRate_;
    double growth_ = 1.0;
    std::unique_ptr<lame_global_struct, Closer> lame_;
};

} // namespace crkwshout
