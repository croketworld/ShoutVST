#include "Controller.h"
#include "FakeServer.h"
#include "Messages.h"
#include "Processor.h"
#include "StateStream.h"

#include <doctest/doctest.h>
#include <pluginterfaces/gui/iplugview.h>
#include <pluginterfaces/gui/iplugviewcontentscalesupport.h>
#include <public.sdk/source/common/memorystream.h>
#include <public.sdk/source/vst/hosting/hostclasses.h>

#include <array>
#include <chrono>
#include <cmath>
#include <string>
#include <thread>
#include <vector>

using namespace shoutvst;
using namespace shoutvst::plugin;
using namespace shoutvst::test;
using namespace Steinberg;
using namespace std::chrono_literals;

#ifdef _WIN32
/// The SDK expects it from the library that the audio program loads. The tests are not one.
void* moduleHandle = nullptr;
#endif

namespace {

constexpr int32 blockFrames = 512;

/// Both sides of the plug-in, joined as an audio program does.
class Plugin {
public:
    Plugin()
    {
        REQUIRE(processor->initialize(host) == kResultOk);
        REQUIRE(controller->initialize(host) == kResultOk);
        REQUIRE(processor->connect(controller) == kResultOk);
        REQUIRE(controller->connect(static_cast<Vst::IConnectionPoint*>(processor)) == kResultOk);
    }

    ~Plugin()
    {
        controller->disconnect(static_cast<Vst::IConnectionPoint*>(processor));
        processor->disconnect(controller);
        controller->terminate();
        processor->terminate();
    }

    /// What the audio program would keep in the project.
    std::string project()
    {
        MemoryStream stream;
        REQUIRE(processor->getState(&stream) == kResultOk);
        return {stream.getData(), static_cast<std::size_t>(stream.getSize())};
    }

    StreamStatus status()
    {
        controller->refreshStatus();
        return controller->status();
    }

    bool reaches(StreamState state)
    {
        for (const auto end = std::chrono::steady_clock::now() + 10s; std::chrono::steady_clock::now() < end; std::this_thread::sleep_for(5ms)) {
            if (status().state == state) return true;
        }
        return false;
    }

    IPtr<Vst::HostApplication> host = owned(new Vst::HostApplication);
    IPtr<Processor> processor = owned(new Processor);
    IPtr<Controller> controller = owned(new Controller);
};

/// One stereo block, with the pointers that the plug-in expects.
struct Block {
    std::array<std::vector<float>, 2> in{std::vector<float>(blockFrames), std::vector<float>(blockFrames)};
    std::array<std::vector<float>, 2> out{std::vector<float>(blockFrames, 9.0F), std::vector<float>(blockFrames, 9.0F)};
    std::array<float*, 2> inputs{in[0].data(), in[1].data()};
    std::array<float*, 2> outputs{out[0].data(), out[1].data()};
    Vst::AudioBusBuffers inputBus;
    Vst::AudioBusBuffers outputBus;
    Vst::ProcessData data;

    Block()
    {
        for (int32 i = 0; i < blockFrames; ++i) {
            in[0][static_cast<std::size_t>(i)] = std::sin(static_cast<float>(i) * 0.06F);
            in[1][static_cast<std::size_t>(i)] = -in[0][static_cast<std::size_t>(i)];
        }
        inputBus.numChannels = outputBus.numChannels = 2;
        inputBus.channelBuffers32 = inputs.data();
        outputBus.channelBuffers32 = outputs.data();
        data.symbolicSampleSize = Vst::kSample32;
        data.numSamples = blockFrames;
        data.numInputs = data.numOutputs = 1;
        data.inputs = &inputBus;
        data.outputs = &outputBus;
    }
};

Settings settingsFor(const FakeServer& server)
{
    Settings settings;
    settings.host = "127.0.0.1";
    settings.port = server.port();
    settings.password = "secreta";
    return settings;
}

} // namespace

TEST_CASE("The sound goes through untouched")
{
    Plugin plugin;
    Block block;
    SUBCASE("with other buffers")
    {
        CHECK(plugin.processor->process(block.data) == kResultOk);
        CHECK(block.out == block.in);
    }
    SUBCASE("in the same buffers")
    {
        const auto before = block.in;
        block.outputs = block.inputs;
        CHECK(plugin.processor->process(block.data) == kResultOk);
        CHECK(block.in == before);
    }
    SUBCASE("and a silent block says so")
    {
        block.inputBus.silenceFlags = 3;
        CHECK(plugin.processor->process(block.data) == kResultOk);
        CHECK(block.outputBus.silenceFlags == 3);
    }
}

TEST_CASE("A block without sound does no harm")
{
    Plugin plugin;
    Block block;
    SUBCASE("no input")
    {
        block.data.numInputs = 0;
        CHECK(plugin.processor->process(block.data) == kResultOk);
        CHECK(block.out[0] == std::vector<float>(blockFrames, 0.0F));
    }
    SUBCASE("no output")
    {
        block.data.numOutputs = 0;
        CHECK(plugin.processor->process(block.data) == kResultOk);
    }
    SUBCASE("no frames")
    {
        block.data.numSamples = 0;
        CHECK(plugin.processor->process(block.data) == kResultOk);
        CHECK(block.out[0].front() == 9.0F);
    }
}

TEST_CASE("Only stereo is accepted")
{
    Plugin plugin;
    auto stereo = Vst::SpeakerArr::kStereo;
    auto mono = Vst::SpeakerArr::kMono;
    CHECK(plugin.processor->setBusArrangements(&stereo, 1, &stereo, 1) == kResultTrue);
    CHECK(plugin.processor->setBusArrangements(&mono, 1, &stereo, 1) != kResultTrue);
    CHECK(plugin.processor->setBusArrangements(nullptr, 0, &stereo, 1) != kResultTrue);
}

TEST_CASE("What the user writes is kept in the project, but not the password")
{
    Plugin plugin;
    auto settings = plugin.controller->settings();
    settings.host = "radio.example";
    settings.name = "Emisión de Ñu";
    settings.password = "muy-secreta";
    plugin.controller->change(settings);

    const auto project = plugin.project();
    CHECK(project.find("radio.example") != std::string::npos);
    CHECK(project.find("muy-secreta") == std::string::npos);

    Plugin other;
    MemoryStream stream(const_cast<char*>(project.data()), static_cast<TSize>(project.size()));
    CHECK(other.processor->setState(&stream) == kResultOk);
    stream.seek(0, IBStream::kIBSeekSet, nullptr);
    CHECK(other.controller->setComponentState(&stream) == kResultOk);
    CHECK(other.controller->loads() == 1);
    CHECK(other.controller->settings().name == "Emisión de Ñu");
    CHECK(other.controller->settings().password.empty());
    CHECK(other.project() == project);
}

TEST_CASE("A state that is not ours changes nothing")
{
    Plugin plugin;
    const auto before = plugin.project();
    std::string text = "otra cosa";
    MemoryStream stream(text.data(), static_cast<TSize>(text.size()));
    CHECK(plugin.processor->setState(&stream) == kResultFalse);
    CHECK(plugin.processor->setState(nullptr) == kInvalidArgument);
    MemoryStream empty;
    CHECK(plugin.processor->setState(&empty) == kResultFalse);
    CHECK(plugin.controller->setComponentState(&empty) == kResultFalse);
    CHECK(plugin.project() == before);
}

TEST_CASE("The password written only stays for the same account")
{
    Plugin plugin;
    auto settings = plugin.controller->settings();
    settings.password = "secreta";
    plugin.controller->change(settings);
    auto project = plugin.project();
    MemoryStream same(project.data(), static_cast<TSize>(project.size()));
    CHECK(plugin.controller->setComponentState(&same) == kResultOk);
    CHECK(plugin.controller->settings().password == "secreta");

    Plugin other;
    settings.host = "otro.example";
    other.controller->change(settings);
    project = other.project();
    MemoryStream different(project.data(), static_cast<TSize>(project.size()));
    CHECK(plugin.controller->setComponentState(&different) == kResultOk);
    CHECK(plugin.controller->settings().password.empty());
}

TEST_CASE("It goes live from the window")
{
    const FakeServer server(ServerKind::Icecast);
    Plugin plugin;
    plugin.controller->change(settingsFor(server));
    plugin.controller->goLive();
    REQUIRE(plugin.reaches(StreamState::Live));

    Block block;
    for (int i = 0; i < 200; ++i) CHECK(plugin.processor->process(block.data) == kResultOk);
    plugin.controller->sendTitle("Otra canción");
    for (int i = 0; i < 1000 && server.titles().empty(); ++i) std::this_thread::sleep_for(5ms);
    CHECK(server.titles().size() == 1);

    plugin.controller->endLive();
    REQUIRE(plugin.reaches(StreamState::Stopped));
    CHECK(plugin.status().error == StreamError::None);
    CHECK(server.audio().size() > 1000);
    CHECK(plugin.project().find("secreta") == std::string::npos);
}

TEST_CASE("The window knows why it cannot go live")
{
    Plugin plugin;
    SUBCASE("without password")
    {
        plugin.controller->goLive();
        CHECK(plugin.controller->status() == StreamStatus{StreamState::Stopped, StreamError::PasswordMissing, 0, false});
    }
    SUBCASE("with a wrong password")
    {
        const FakeServer server(ServerKind::Icecast);
        auto settings = settingsFor(server);
        settings.password = "mala";
        plugin.controller->change(settings);
        plugin.controller->goLive();
        REQUIRE(plugin.reaches(StreamState::Stopped));
        CHECK(plugin.status().error == StreamError::LoginRejected);
    }
}

TEST_CASE("Closing the project during a broadcast ends it")
{
    const FakeServer server(ServerKind::Icecast);
    {
        Plugin plugin;
        plugin.controller->change(settingsFor(server));
        plugin.controller->goLive();
        REQUIRE(plugin.reaches(StreamState::Live));
    }
    for (int i = 0; i < 1000 && !server.ended(); ++i) std::this_thread::sleep_for(5ms);
    CHECK(server.ended());
}

TEST_CASE("A state of the broadcast that is not valid is not shown")
{
    Plugin plugin;
    const auto message = owned(plugin.processor->allocateMessage());
    REQUIRE(message);
    message->setMessageID(message::status);
    CHECK(plugin.controller->notify(message) == kResultFalse);
    writeStatus(*message, {static_cast<StreamState>(99), StreamError::None, 0, false});
    CHECK(plugin.controller->notify(message) == kResultFalse);
    CHECK(plugin.controller->status() == StreamStatus{});
}

TEST_CASE("The window has its size before it opens")
{
    Plugin plugin;
    CHECK(plugin.controller->createView("otra") == nullptr);
    const auto view = owned(plugin.controller->createView(Vst::ViewType::kEditor));
    REQUIRE(view);
    ViewRect size;
    CHECK(view->getSize(&size) == kResultTrue);
    CHECK(size.getWidth() == 700);
    CHECK(size.getHeight() == 520);

    FUnknownPtr<IPlugViewContentScaleSupport> scale(view);
    REQUIRE(scale);
    CHECK(scale->setContentScaleFactor(1.5F) == kResultOk);
    CHECK(view->getSize(&size) == kResultTrue);
    CHECK(size.getWidth() == 1050);
    CHECK(scale->setContentScaleFactor(0) == kResultFalse);
}