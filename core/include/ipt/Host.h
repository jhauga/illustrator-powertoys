// Illustrator itself: SDK suites by name and version, and the host version.
#pragma once

#include <string>

namespace ipt {

class Host {
public:
    virtual ~Host() = default;
    // Acquired on first use and released at shutdown; null when the host
    // refuses that suite or version.
    virtual const void* Suite(const char* name, int version) = 0;
    virtual std::string Version() const = 0; // "30.8.2"
    virtual int MajorVersion() const = 0;
    virtual void* PluginRef() const = 0;     // SPPluginRef

    template <typename T>
    T* Get(const char* name, int version) {
        return static_cast<T*>(const_cast<void*>(Suite(name, version)));
    }
};

} // namespace ipt
