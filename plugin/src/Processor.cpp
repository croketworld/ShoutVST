#include "Processor.h"

#include "Messages.h"
#include "PluginIds.h"
#include "StateStream.h"
#include "crkwshout/SettingsCodec.h"

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Steinberg;

namespace crkwshout::plugin {
namespace {

constexpr int32 stereo = 2;

bool isStereo(const Vst::AudioBusBuffers* buses, int32 count)
{
    return count > 0 && buses && buses[0].numChannels >= stereo && buses[0].channelBuffers32 && buses[0].channelBuffers32[0]
        && buses[0].channelBuffers32[1];
}

void silence(Vst::AudioBusBuffers& bus, int32 frames)
{
    for (int32 channel = 0; channel < stereo; ++channel) std::fill_n(bus.channelBuffers32[channel], frames, 0.0F);
    bus.silenceFlags = 3;
}

void copy(const Vst::AudioBusBuffers& from, Vst::AudioBusBuffers& to, int32 frames)
{
    for (int32 channel = 0; channel < stereo; ++channel) {
        const auto* source = from.channelBuffers32[channel];
        auto* target = to.channelBuffers32[channel];
        if (source != target) std::copy_n(source, frames, target);
    }
    to.silenceFlags = from.silenceFlags;
}

} // namespace

Processor::Processor()
{
    setControllerClass(controllerId);
}

FUnknown* Processor::create(void*)
{
    return static_cast<Vst::IAudioProcessor*>(new Processor);
}

tresult PLUGIN_API Processor::initialize(FUnknown* context)
{
    const auto result = AudioEffect::initialize(context);
    if (result != kResultOk) return result;
    addAudioInput(STR16("Stereo In"), Vst::SpeakerArr::kStereo);
    addAudioOutput(STR16("Stereo Out"), Vst::SpeakerArr::kStereo);
    return kResultOk;
}

tresult PLUGIN_API Processor::terminate()
{
    streamer_.disconnect();
    return AudioEffect::terminate();
}

tresult PLUGIN_API Processor::setBusArrangements(Vst::SpeakerArrangement* inputs, int32 inputCount, Vst::SpeakerArrangement* outputs, int32 outputCount)
{
    if (inputCount != 1 || outputCount != 1 || !inputs || !outputs) return kResultFalse;
    if (inputs[0] != Vst::SpeakerArr::kStereo || outputs[0] != Vst::SpeakerArr::kStereo) return kResultFalse;
    return AudioEffect::setBusArrangements(inputs, inputCount, outputs, outputCount);
}

tresult PLUGIN_API Processor::setupProcessing(Vst::ProcessSetup& setup)
{
    streamer_.setInputRate(static_cast<int>(std::lround(setup.sampleRate)));
    return AudioEffect::setupProcessing(setup);
}

tresult PLUGIN_API Processor::process(Vst::ProcessData& data)
{
    if (data.numSamples <= 0 || !isStereo(data.outputs, data.numOutputs)) return kResultOk;
    if (!isStereo(data.inputs, data.numInputs)) {
        silence(data.outputs[0], data.numSamples);
        return kResultOk;
    }

    auto** input = data.inputs[0].channelBuffers32;
    streamer_.push(input[0], input[1], static_cast<std::size_t>(data.numSamples));
    copy(data.inputs[0], data.outputs[0], data.numSamples);
    return kResultOk;
}

tresult PLUGIN_API Processor::setState(IBStream* state)
{
    if (!state) return kInvalidArgument;
    const auto text = readAll(*state);
    auto settings = text ? decodeSettings(*text) : std::nullopt;
    if (!settings) return kResultFalse;
    keep(std::move(*settings));
    return kResultOk;
}

tresult PLUGIN_API Processor::getState(IBStream* state)
{
    if (!state) return kInvalidArgument;
    std::string text;
    {
        const std::scoped_lock lock(settingsMutex_);
        text = encodeSettings(settings_);
    }
    return writeAll(*state, text) ? kResultOk : kResultFalse;
}

tresult PLUGIN_API Processor::notify(Vst::IMessage* message)
{
    if (!message) return kInvalidArgument;
    if (is(*message, message::ask)) {
        answerStatus();
        return kResultOk;
    }
    if (is(*message, message::disconnect)) {
        streamer_.disconnect();
        return kResultOk;
    }
    if (is(*message, message::title)) {
        streamer_.updateTitle(readTitle(*message));
        return kResultOk;
    }

    const auto isConnect = is(*message, message::connect);
    if (!isConnect && !is(*message, message::change)) return AudioEffect::notify(message);
    const auto settings = readSettings(*message);
    if (!settings) return kResultFalse;
    keep(*settings);
    if (isConnect) streamer_.connect(*settings);
    return kResultOk;
}

/// The password is only for the broadcast that is about to start.
void Processor::keep(Settings settings)
{
    settings.password.clear();
    const std::scoped_lock lock(settingsMutex_);
    settings_ = std::move(settings);
}

void Processor::answerStatus()
{
    const auto answer = owned(allocateMessage());
    if (!answer) return;
    answer->setMessageID(message::status);
    writeStatus(*answer, streamer_.status());
    sendMessage(answer);
}

} // namespace crkwshout::plugin