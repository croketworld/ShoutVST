#pragma once

namespace crkwshout {

/// Keeps libshout ready while at least one connection uses it. Several copies
/// of the plug-in share the library, and closing one must not cut the others.
class ShoutLibrary {
public:
    ShoutLibrary();
    ~ShoutLibrary();
    ShoutLibrary(const ShoutLibrary&) = delete;
    ShoutLibrary& operator=(const ShoutLibrary&) = delete;
};

} // namespace crkwshout
