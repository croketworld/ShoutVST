#pragma once

#include "crkwshout/Settings.h"
#include "crkwshout/StreamStatus.h"

#include <public.sdk/source/vst/vsteditcontroller.h>

#include <functional>
#include <string>

namespace crkwshout::plugin {

/// The window side: keeps what the user writes and passes it on to the audio side.
class Controller final : public Steinberg::Vst::EditController {
public:
    /// Creates one for the audio program.
    static Steinberg::FUnknown* create(void*);

    Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state) override;
    Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) override;
    Steinberg::tresult PLUGIN_API notify(Steinberg::Vst::IMessage* message) override;

    /// Gets what the user has written, with the password.
    [[nodiscard]] const Settings& settings() const { return settings_; }

    /// Gets a number that changes when the audio program loads other settings.
    [[nodiscard]] int loads() const { return loads_; }

    /// Gets the last known state of the broadcast.
    [[nodiscard]] const StreamStatus& status() const { return status_; }

    /// Keeps what the user has just written.
    void change(Settings settings);

    /// Goes live with the current settings.
    void goLive();

    /// Stops the broadcast.
    void endLive();

    /// Sends another title during the broadcast.
    void sendTitle(const std::string& title);

    /// Asks the audio side how the broadcast is going.
    void refreshStatus();

    /// Opens a web page. The tests change it.
    std::function<void(const std::string&)> openPage;

private:
    using Fill = std::function<void(Steinberg::Vst::IMessage&)>;

    void send(const char* kind, const Fill& fill = {});

    Settings settings_;
    StreamStatus status_;
    int loads_ = 0;
};

} // namespace crkwshout::plugin