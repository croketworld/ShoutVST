#pragma once

#include "crkwshout/AudioFormat.h"
#include "crkwshout/Protocol.h"

#include <string>

namespace crkwshout {

/// Everything the user can fill in before going live. Texts are UTF-8.
struct Settings {
    std::string host = "localhost";
    int port = 8000;
    std::string user = "source";
    std::string password;
    std::string mount = "/live";
    Protocol protocol = Protocol::Icecast;
    bool reconnect = false; ///< Connects again by itself if a broadcast is cut.

    AudioFormat format = AudioFormat::Mp3;
    int bitrate = 96;
    int sampleRate = 44100;

    std::string name = "CrkwShout Stream";
    std::string url = "https://github.com/croketworld/CrkwShout";
    std::string genre;
    std::string artist;
    std::string title;
    std::string description;

    bool operator==(const Settings&) const = default;
};

} // namespace crkwshout
