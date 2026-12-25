#include "OpenPage.h"

#ifdef _WIN32
#include <windows.h>

#include <shellapi.h>
#else
#include <spawn.h>
#include <sys/wait.h>

#include <thread>

extern char** environ;
#endif

namespace crkwshout::plugin {

#ifdef _WIN32

void openPage(const std::string& address)
{
    ShellExecuteA(nullptr, "open", address.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

#else

void openPage(const std::string& address)
{
    std::string program = "xdg-open";
    std::string page = address;
    char* arguments[] = {program.data(), page.data(), nullptr};
    pid_t child = 0;
    if (posix_spawnp(&child, program.c_str(), nullptr, nullptr, arguments, environ) != 0) return;
    // Someone has to wait for it, and it cannot be the window.
    std::thread([child] { waitpid(child, nullptr, 0); }).detach();
}

#endif

} // namespace crkwshout::plugin