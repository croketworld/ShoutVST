#include "crkwshout/ShoutConnection.h"

#include "ShoutLibrary.h"
#include "crkwshout/SettingsValidator.h"

#include <shout/shout.h>

#include <initializer_list>

namespace crkwshout {
namespace {

unsigned int protocolCode(Protocol protocol)
{
    switch (protocol) {
    case Protocol::Icecast1: return SHOUT_PROTOCOL_XAUDIOCAST;
    case Protocol::Shoutcast: return SHOUT_PROTOCOL_ICY;
    case Protocol::RoarAudio: return SHOUT_PROTOCOL_ROARAUDIO;
    default: return SHOUT_PROTOCOL_HTTP;
    }
}

unsigned int formatCode(AudioFormat format)
{
    return format == AudioFormat::OggVorbis ? SHOUT_FORMAT_OGG : SHOUT_FORMAT_MP3;
}

StreamError meaningOf(int code)
{
    return code == SHOUTERR_NOLOGIN ? StreamError::LoginRejected : StreamError::CannotConnect;
}

void setIfPresent(shout_t* shout, int (*setter)(shout_t*, const char*, const char*), const char* name, const std::string& value)
{
    const auto line = singleLine(value);
    if (!line.empty()) setter(shout, name, line.c_str());
}

// Returns the first error of a series, or success.
int firstError(std::initializer_list<int> results)
{
    for (const int result : results) {
        if (result != SHOUTERR_SUCCESS) return result;
    }
    return SHOUTERR_SUCCESS;
}

int configure(shout_t* shout, const Settings& settings)
{
    setIfPresent(shout, shout_set_meta, SHOUT_META_NAME, settings.name);
    setIfPresent(shout, shout_set_meta, SHOUT_META_URL, settings.url);
    setIfPresent(shout, shout_set_meta, SHOUT_META_GENRE, settings.genre);
    setIfPresent(shout, shout_set_meta, SHOUT_META_DESCRIPTION, settings.description);
    setIfPresent(shout, shout_set_audio_info, "artist", settings.artist);
    setIfPresent(shout, shout_set_audio_info, "title", settings.title);
    setIfPresent(shout, shout_set_audio_info, SHOUT_AI_BITRATE, std::to_string(settings.bitrate));
    setIfPresent(shout, shout_set_audio_info, SHOUT_AI_SAMPLERATE, std::to_string(settings.sampleRate));

    return firstError({
        shout_set_host(shout, singleLine(settings.host).c_str()),
        shout_set_port(shout, static_cast<unsigned short>(settings.port)),
        shout_set_protocol(shout, protocolCode(settings.protocol)),
        shout_set_user(shout, settings.user.c_str()),
        shout_set_password(shout, settings.password.c_str()),
        shout_set_mount(shout, singleLine(settings.mount).c_str()),
        shout_set_agent(shout, "CrkwShout"),
        shout_set_public(shout, 1),
        shout_set_content_format(shout, formatCode(settings.format), SHOUT_USAGE_AUDIO, nullptr),
        shout_set_nonblocking(shout, 1)});
}

struct MetadataCloser {
    void operator()(shout_metadata_t* metadata) const { shout_metadata_free(metadata); }
};

} // namespace

/// libshout and the connection it is keeping.
struct ShoutConnection::Handle {
    ShoutLibrary library;
    shout_t* shout = shout_new();

    Handle() = default;
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    ~Handle() { shout_free(shout); }
};

ShoutConnection::ShoutConnection() = default;
ShoutConnection::~ShoutConnection() = default;

void ShoutConnection::open(const Settings& settings)
{
    error_ = StreamError::None;
    handle_ = std::make_unique<Handle>();
    int result = handle_->shout ? configure(handle_->shout, settings) : SHOUTERR_MALLOC;
    if (result == SHOUTERR_SUCCESS) result = shout_open(handle_->shout);
    if (result != SHOUTERR_SUCCESS && result != SHOUTERR_BUSY) fail(result);
}

ConnectionState ShoutConnection::poll()
{
    if (!handle_) return ConnectionState::Failed;

    const int result = shout_get_connected(handle_->shout);
    if (result == SHOUTERR_CONNECTED) return ConnectionState::Connected;
    if (result == SHOUTERR_BUSY || result == SHOUTERR_RETRY) return ConnectionState::Connecting;
    return fail(result);
}

ConnectionState ShoutConnection::fail(int code)
{
    error_ = meaningOf(code);
    handle_.reset();
    return ConnectionState::Failed;
}

bool ShoutConnection::send(std::span<const std::uint8_t> data)
{
    if (!handle_) return false;
    if (data.empty()) return true;

    const int result = shout_send(handle_->shout, data.data(), data.size());
    return result == SHOUTERR_SUCCESS || result == SHOUTERR_BUSY || result == SHOUTERR_RETRY;
}

std::size_t ShoutConnection::flush()
{
    if (!handle_) return 0;

    // Sending nothing makes libshout go on with what is waiting.
    const int result = shout_send(handle_->shout, nullptr, 0);
    if (result != SHOUTERR_SUCCESS && result != SHOUTERR_BUSY) return 0;
    const auto waiting = shout_queuelen(handle_->shout);
    return waiting > 0 ? static_cast<std::size_t>(waiting) : 0;
}

bool ShoutConnection::updateTitle(const std::string& title)
{
    if (!handle_) return false;

    const std::unique_ptr<shout_metadata_t, MetadataCloser> metadata(shout_metadata_new());
    if (!metadata) return false;
    if (shout_metadata_add(metadata.get(), "song", singleLine(title).c_str()) != SHOUTERR_SUCCESS) return false;
    return shout_set_metadata_utf8(handle_->shout, metadata.get()) == SHOUTERR_SUCCESS;
}

void ShoutConnection::close()
{
    handle_.reset();
}

} // namespace crkwshout
