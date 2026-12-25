#pragma once

#include "crkwshout/Settings.h"
#include "crkwshout/Streamer.h"

#include <public.sdk/source/vst/vstaudioeffect.h>

#include <mutex>

namespace crkwshout::plugin {

/// The audio side: lets the sound through untouched and leaves a copy for the broadcast.
class Processor final : public Steinberg::Vst::AudioEffect {
public:
    Processor();

    /// Creates one for the audio program.
    static Steinberg::FUnknown* create(void*);

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) override;
    Steinberg::tresult PLUGIN_API terminate() override;
    Steinberg::tresult PLUGIN_API setBusArrangements(Steinberg::Vst::SpeakerArrangement* inputs, Steinberg::int32 inputCount,
        Steinberg::Vst::SpeakerArrangement* outputs, Steinberg::int32 outputCount) override;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) override;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) override;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API notify(Steinberg::Vst::IMessage* message) override;

private:
    void keep(Settings settings);
    void answerStatus();

    std::mutex settingsMutex_;
    Settings settings_;
    Streamer streamer_;
};

} // namespace crkwshout::plugin