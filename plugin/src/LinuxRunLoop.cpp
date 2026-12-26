#include "LinuxRunLoop.h"

#include <base/source/fobject.h>

#include <algorithm>
#include <utility>

using namespace Steinberg;

namespace crkwshout::plugin {

class LinuxRunLoop::EventLink final : public FObject, public Linux::IEventHandler {
public:
    explicit EventLink(VSTGUI::IEventHandler* target) : target(target) {}
    void PLUGIN_API onFDIsSet(Linux::FileDescriptor) override
    {
        if (target) target->onEvent();
    }

    VSTGUI::IEventHandler* target;

    DELEGATE_REFCOUNT(FObject)
    DEFINE_INTERFACES
    DEF_INTERFACE(Linux::IEventHandler)
    END_DEFINE_INTERFACES(FObject)
};

class LinuxRunLoop::TimerLink final : public FObject, public Linux::ITimerHandler {
public:
    explicit TimerLink(VSTGUI::ITimerHandler* target) : target(target) {}
    void PLUGIN_API onTimer() override
    {
        if (target) target->onTimer();
    }

    VSTGUI::ITimerHandler* target;

    DELEGATE_REFCOUNT(FObject)
    DEFINE_INTERFACES
    DEF_INTERFACE(Linux::ITimerHandler)
    END_DEFINE_INTERFACES(FObject)
};

namespace {

/// Takes a link out of the list. The audio program may still hold it: it must not call the window again.
template <typename Link, typename Target>
IPtr<Link> takeOut(std::vector<IPtr<Link>>& links, const Target* target)
{
    const auto place = std::ranges::find_if(links, [target](const auto& link) { return link->target == target; });
    if (place == links.end()) return nullptr;
    auto link = *place;
    links.erase(place);
    link->target = nullptr;
    return link;
}

} // namespace

VSTGUI::SharedPointer<LinuxRunLoop> LinuxRunLoop::from(IPlugFrame* host)
{
    const FUnknownPtr<Linux::IRunLoop> loop(host);
    return loop ? VSTGUI::makeOwned<LinuxRunLoop>(IPtr<Linux::IRunLoop>(loop)) : nullptr;
}

LinuxRunLoop::LinuxRunLoop(IPtr<Linux::IRunLoop> host) : host_(std::move(host)) {}

LinuxRunLoop::~LinuxRunLoop() noexcept
{
    while (!events_.empty()) unregisterEventHandler(events_.back()->target);
    while (!timers_.empty()) unregisterTimer(timers_.back()->target);
}

bool LinuxRunLoop::registerEventHandler(int fd, VSTGUI::IEventHandler* handler)
{
    const auto link = owned(new EventLink(handler));
    if (host_->registerEventHandler(link, fd) != kResultTrue) return false;
    events_.push_back(link);
    return true;
}

bool LinuxRunLoop::unregisterEventHandler(VSTGUI::IEventHandler* handler)
{
    const auto link = takeOut(events_, handler);
    return link && host_->unregisterEventHandler(link) == kResultTrue;
}

bool LinuxRunLoop::registerTimer(uint64_t interval, VSTGUI::ITimerHandler* handler)
{
    const auto link = owned(new TimerLink(handler));
    if (host_->registerTimer(link, interval) != kResultTrue) return false;
    timers_.push_back(link);
    return true;
}

bool LinuxRunLoop::unregisterTimer(VSTGUI::ITimerHandler* handler)
{
    const auto link = takeOut(timers_, handler);
    return link && host_->unregisterTimer(link) == kResultTrue;
}

} // namespace crkwshout::plugin
