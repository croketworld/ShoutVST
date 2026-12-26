#pragma once

#include <pluginterfaces/gui/iplugview.h>
#include <vstgui/lib/platform/platform_x11.h>

#include <vector>

namespace crkwshout::plugin {

/// Lets the window use the event loop of the audio program. On Linux, VSTGUI has none of its own.
class LinuxRunLoop final : public VSTGUI::IRunLoop, public VSTGUI::AtomicReferenceCounted {
public:
    /// Nothing if the audio program does not offer its event loop.
    static VSTGUI::SharedPointer<LinuxRunLoop> from(Steinberg::IPlugFrame* host);

    explicit LinuxRunLoop(Steinberg::IPtr<Steinberg::Linux::IRunLoop> host);
    ~LinuxRunLoop() noexcept override;

    bool registerEventHandler(int fd, VSTGUI::IEventHandler* handler) override;
    bool unregisterEventHandler(VSTGUI::IEventHandler* handler) override;
    bool registerTimer(uint64_t interval, VSTGUI::ITimerHandler* handler) override;
    bool unregisterTimer(VSTGUI::ITimerHandler* handler) override;

private:
    class EventLink;
    class TimerLink;

    Steinberg::IPtr<Steinberg::Linux::IRunLoop> host_;
    std::vector<Steinberg::IPtr<EventLink>> events_;
    std::vector<Steinberg::IPtr<TimerLink>> timers_;
};

} // namespace crkwshout::plugin
