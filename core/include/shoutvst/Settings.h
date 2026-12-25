#pragma once

#include "shoutvst/AudioFormat.h"
#include "shoutvst/Protocol.h"

#include <string>

namespace shoutvst {

/// Everything the user can fill in before going live. Texts are UTF-8.
struct Settings {
    std::string host = "localhost";
    int port = 8000;
    std::string user = "source";
    std::string password;
    std::string mount = "/live";
    Protocol protocol = Protocol::Icecast;

    AudioFormat format = AudioFormat::Mp3;
    int bitrate = 96;
    int sampleRate = 44100;

    std::string name = "ShoutVST Stream";
    std::string url = "https://github.com/croketworld/ShoutVST";
    std::string genre;
    std::string artist;
    std::string title;
    std::string description;

    bool operator==(const Settings&) const = default;
};

} // namespace shoutvst
