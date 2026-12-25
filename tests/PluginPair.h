#pragma once

#include "Controller.h"
#include "Processor.h"

#include <doctest/doctest.h>
#include <public.sdk/source/common/memorystream.h>
#include <public.sdk/source/vst/hosting/hostclasses.h>

#include <chrono>
#include <string>
#include <thread>

namespace crkwshout::test {

/// Both sides of the plug-in, joined as an audio program does.
class PluginPair {
public:
    PluginPair()
    {
        REQUIRE(processor->initialize(host) == Steinberg::kResultOk);
        REQUIRE(controller->initialize(host) == Steinberg::kResultOk);
        REQUIRE(processor->connect(controller) == Steinberg::kResultOk);
        REQUIRE(controller->connect(static_cast<Steinberg::Vst::IConnectionPoint*>(processor)) == Steinberg::kResultOk);
    }

    ~PluginPair()
    {
        controller->disconnect(static_cast<Steinberg::Vst::IConnectionPoint*>(processor));
        processor->disconnect(controller);
        controller->terminate();
        processor->terminate();
    }

    /// What the audio program would keep in the project.
    std::string project()
    {
        Steinberg::MemoryStream stream;
        REQUIRE(processor->getState(&stream) == Steinberg::kResultOk);
        return {stream.getData(), static_cast<std::size_t>(stream.getSize())};
    }

    StreamStatus status()
    {
        controller->refreshStatus();
        return controller->status();
    }

    bool reaches(StreamState state)
    {
        for (const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(10); std::chrono::steady_clock::now() < end; std::this_thread::sleep_for(std::chrono::milliseconds(5))) {
            if (status().state == state) return true;
        }
        return false;
    }

    Steinberg::IPtr<Steinberg::Vst::HostApplication> host = Steinberg::owned(new Steinberg::Vst::HostApplication);
    Steinberg::IPtr<plugin::Processor> processor = Steinberg::owned(new plugin::Processor);
    Steinberg::IPtr<plugin::Controller> controller = Steinberg::owned(new plugin::Controller);
};

} // namespace crkwshout::test
