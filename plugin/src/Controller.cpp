#include "Controller.h"

#include "Editor.h"
#include "Messages.h"
#include "OpenPage.h"
#include "StateStream.h"
#include "crkwshout/SettingsCodec.h"

#include <cstring>
#include <utility>

using namespace Steinberg;

namespace crkwshout::plugin {
namespace {

bool isSameAccount(const Settings& one, const Settings& other)
{
    return one.host == other.host && one.port == other.port && one.user == other.user;
}

} // namespace

FUnknown* Controller::create(void*)
{
    auto* controller = new Controller;
    controller->openPage = plugin::openPage;
    return static_cast<Vst::IEditController*>(controller);
}

tresult PLUGIN_API Controller::setComponentState(IBStream* state)
{
    if (!state) return kInvalidArgument;
    const auto text = readAll(*state);
    auto settings = text ? decodeSettings(*text) : std::nullopt;
    if (!settings) return kResultFalse;

    // The project never has the password. The one already written only stays for the same account.
    if (isSameAccount(*settings, settings_)) settings->password = settings_.password;
    settings_ = std::move(*settings);
    ++loads_;
    return kResultOk;
}

IPlugView* PLUGIN_API Controller::createView(FIDString name)
{
    if (!name || std::strcmp(name, Vst::ViewType::kEditor) != 0) return nullptr;
    return new Editor(*this);
}

tresult PLUGIN_API Controller::notify(Vst::IMessage* message)
{
    if (!message) return kInvalidArgument;
    if (!is(*message, message::status)) return EditController::notify(message);
    const auto status = readStatus(*message);
    if (!status) return kResultFalse;
    status_ = *status;
    return kResultOk;
}

void Controller::change(Settings settings)
{
    if (settings == settings_) return;
    const auto isKept = encodeSettings(settings) != encodeSettings(settings_);
    settings_ = std::move(settings);
    if (!isKept) return;
    send(message::change, [this](auto& message) { writeSettings(message, settings_, false); });
    setDirty(true);
}

void Controller::goLive()
{
    send(message::connect, [this](auto& message) { writeSettings(message, settings_, true); });
    refreshStatus();
}

void Controller::endLive()
{
    send(message::disconnect);
    refreshStatus();
}

void Controller::sendTitle(const std::string& title)
{
    send(message::title, [&title](auto& message) { writeTitle(message, title); });
}

void Controller::refreshStatus()
{
    send(message::ask);
}

void Controller::send(const char* kind, const Fill& fill)
{
    const auto message = owned(allocateMessage());
    if (!message) return;
    message->setMessageID(kind);
    if (fill) fill(*message);
    sendMessage(message);
}

} // namespace crkwshout::plugin