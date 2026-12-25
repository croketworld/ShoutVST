#include "ShoutLibrary.h"

#include <shout/shout.h>

#include <mutex>

namespace crkwshout {
namespace {

std::mutex usersMutex;
int users = 0;

} // namespace

ShoutLibrary::ShoutLibrary()
{
    const std::scoped_lock lock(usersMutex);
    if (users++ == 0) shout_init();
}

ShoutLibrary::~ShoutLibrary()
{
    const std::scoped_lock lock(usersMutex);
    if (--users == 0) shout_shutdown();
}

} // namespace crkwshout
