#pragma once

#include "crkwshout/Settings.h"
#include "crkwshout/StreamError.h"

#include <span>
#include <string_view>

namespace crkwshout {

/// Returns the first thing that prevents going live with these settings, or None.
StreamError validate(const Settings& settings);

/// Returns the bitrates, in kbit/s, that a format accepts at a sample rate.
/// It is empty when the format does not accept that sample rate.
std::span<const int> bitratesFor(AudioFormat format, int sampleRate);

/// Returns the accepted bitrate that is closest to the wanted one, or 0 if none is accepted.
int closestBitrate(AudioFormat format, int sampleRate, int wanted);

/// Returns the sample rates, in hertz, that both formats accept.
std::span<const int> acceptedSampleRates();

/// Reads a whole number typed by the user. Returns -1 if it is not one.
int parseNumber(std::string_view text);

/// Returns the text on a single line: line breaks and other control
/// characters would let one field write into the request sent to the server.
std::string singleLine(std::string_view text);

} // namespace crkwshout
