#include "crkwshout/EncoderFactory.h"

#include "Mp3Encoder.h"
#include "VorbisEncoder.h"

namespace crkwshout {

std::unique_ptr<IEncoder> createEncoder(const Settings& settings)
{
    if (settings.format == AudioFormat::OggVorbis) return std::make_unique<VorbisEncoder>(settings);
    return std::make_unique<Mp3Encoder>(settings);
}

} // namespace crkwshout
