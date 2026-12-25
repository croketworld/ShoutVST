#include "crkwshout/Streamer.h"

#include "crkwshout/EncoderFactory.h"
#include "crkwshout/SettingsValidator.h"
#include "crkwshout/ShoutConnection.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <utility>

namespace crkwshout {
namespace {

using Clock = std::chrono::steady_clock;

// Almost three seconds at 192 kHz, and more than ten at the usual rates.
constexpr std::size_t queueFrames = 1 << 19;
constexpr std::size_t framesPerTurn = 4096;

// One wrong value from another plug-in would spoil the encoder for good.
void removeInvalid(std::span<float> audio)
{
    std::ranges::replace_if(audio, [](float value) { return !std::isfinite(value); }, 0.0F);
}

} // namespace

Streamer::Streamer()
    : Streamer([] { return std::make_unique<ShoutConnection>(); }, StreamerTimes{})
{
}

Streamer::Streamer(ConnectionMaker makeConnection, StreamerTimes times)
    : makeConnection_(std::move(makeConnection))
    , times_(times)
    , ring_(queueFrames)
    , audio_(framesPerTurn * 2)
{
}

Streamer::~Streamer()
{
    disconnect();
    if (thread_.joinable()) thread_.join();
}

StreamError Streamer::connect(const Settings& settings)
{
    if (state_.load() != StreamState::Stopped) return StreamError::None;
    const auto problem = validate(settings);
    if (problem != StreamError::None) {
        error_.store(problem);
        return problem;
    }

    if (thread_.joinable()) thread_.join();
    takeTitle();
    stopping_.store(false);
    lostFrames_.store(0);
    titleRejected_.store(false);
    error_.store(StreamError::None);
    state_.store(StreamState::Connecting);
    thread_ = std::thread(&Streamer::run, this, settings);
    return StreamError::None;
}

void Streamer::disconnect() noexcept
{
    stopping_.store(true);
    auto expected = StreamState::Live;
    if (state_.compare_exchange_strong(expected, StreamState::Stopping)) return;
    expected = StreamState::Connecting;
    state_.compare_exchange_strong(expected, StreamState::Stopping);
}

void Streamer::updateTitle(const std::string& title)
{
    if (state_.load() != StreamState::Live) return;
    const std::scoped_lock lock(titleMutex_);
    nextTitle_ = title;
}

std::optional<std::string> Streamer::takeTitle()
{
    const std::scoped_lock lock(titleMutex_);
    return std::exchange(nextTitle_, std::nullopt);
}

void Streamer::push(const float* left, const float* right, std::size_t frames) noexcept
{
    if (!accepting_.load(std::memory_order_acquire)) return;
    if (!ring_.write(left, right, frames)) lostFrames_.fetch_add(frames, std::memory_order_relaxed);
}

StreamStatus Streamer::status() const
{
    return {state_.load(), error_.load(), lostFrames_.load(), titleRejected_.load()};
}

void Streamer::run(Settings settings)
{
    StreamError result = StreamError::EncoderFailed;
    try {
        const auto connection = makeConnection_();
        connection->open(settings);
        result = broadcast(*connection, settings);
        connection->close();
    } catch (const std::exception&) {
        // Out of memory, most likely: the audio program must go on.
        result = StreamError::EncoderFailed;
    }
    accepting_.store(false, std::memory_order_release);
    error_.store(result);
    state_.store(StreamState::Stopped);
}

StreamError Streamer::broadcast(IConnection& connection, Settings& settings)
{
    const auto problem = waitForConnection(connection);
    if (problem != StreamError::None || stopping_.load()) return problem;

    auto expected = StreamState::Connecting;
    state_.compare_exchange_strong(expected, StreamState::Live);

    auto encoder = createEncoder(settings);
    encoded_.clear();
    int inputRate = inputRate_.load();
    if (!encoder->start(inputRate, encoded_)) return StreamError::EncoderFailed;

    ring_.clear();
    accepting_.store(true, std::memory_order_release);
    while (!stopping_.load()) {
        applyTitle(connection, encoder, settings);
        if (inputRate != inputRate_.load()) {
            inputRate = inputRate_.load();
            if (!restart(*encoder, inputRate)) return StreamError::EncoderFailed;
        }
        const auto failure = sendAudio(connection, *encoder, settings);
        if (failure != StreamError::None) return failure;
    }
    accepting_.store(false, std::memory_order_release);
    sendTheEnd(connection, *encoder);
    return StreamError::None;
}

StreamError Streamer::waitForConnection(IConnection& connection)
{
    const auto limit = Clock::now() + times_.connect;
    while (!stopping_.load()) {
        const auto state = connection.poll();
        if (state == ConnectionState::Connected) return StreamError::None;
        if (state == ConnectionState::Failed) return connection.error();
        if (Clock::now() >= limit) return StreamError::ConnectionTimeout;
        std::this_thread::sleep_for(times_.pause);
    }
    return StreamError::None;
}

StreamError Streamer::sendAudio(IConnection& connection, IEncoder& encoder, Settings& settings)
{
    const bool anything = encodeWaiting(encoder);
    if (!anything && encoded_.empty()) std::this_thread::sleep_for(times_.pause);

    const bool sent = connection.send(encoded_);
    encoded_.clear();
    if (!sent) return StreamError::ConnectionLost;

    const auto bytesPerSecond = static_cast<std::size_t>(settings.bitrate) * 1000 / 8;
    const auto limit = bytesPerSecond * static_cast<std::size_t>(times_.backlog.count()) / 1000;
    return connection.flush() > limit ? StreamError::NetworkTooSlow : StreamError::None;
}

bool Streamer::encodeWaiting(IEncoder& encoder)
{
    const auto frames = ring_.read(audio_);
    if (frames == 0) return false;

    const std::span<float> audio(audio_.data(), frames * 2);
    removeInvalid(audio);
    encoder.encode(audio, encoded_);
    return true;
}

bool Streamer::restart(IEncoder& encoder, int inputRate)
{
    encoder.finish(encoded_);
    return encoder.start(inputRate, encoded_);
}

void Streamer::applyTitle(IConnection& connection, std::unique_ptr<IEncoder>& encoder, Settings& settings)
{
    const auto title = takeTitle();
    if (!title) return;

    settings.title = singleLine(*title);
    if (settings.format == AudioFormat::Mp3) {
        titleRejected_.store(!connection.updateTitle(settings.title));
        return;
    }
    // In Ogg the title goes inside the audio: a new stream follows the old one.
    encoder->finish(encoded_);
    encoder = createEncoder(settings);
    encoder->start(inputRate_.load(), encoded_);
    titleRejected_.store(false);
}

void Streamer::sendTheEnd(IConnection& connection, IEncoder& encoder)
{
    while (encodeWaiting(encoder)) {
        // Everything received before stopping is broadcast.
    }
    encoder.finish(encoded_);
    if (!connection.send(encoded_)) return;

    const auto limit = Clock::now() + times_.finish;
    while (connection.flush() > 0 && Clock::now() < limit) std::this_thread::sleep_for(times_.pause);
}

} // namespace crkwshout
