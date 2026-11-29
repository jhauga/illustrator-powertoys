// The bridge over CSXS events, and the launcher for our CEP windows.
//
// Requests arrive as com.illustratorpowertoys.bridge.request; responses go
// back as ...bridge.response and push events as ...bridge.event. CSXS events
// are application-wide, so every one of our windows hears every response and
// keeps only its own (by id and client).
//
// PlugPlug is Illustrator's own CEP library, already loaded in the process;
// its functions are looked up, not linked.
#pragma once

#include <ipt/Json.h>

#include "SDKPlugPlug.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>

namespace ipt::host {

inline constexpr const char* kCsxsRequestEvent = "com.illustratorpowertoys.bridge.request";
inline constexpr const char* kCsxsResponseEvent = "com.illustratorpowertoys.bridge.response";
inline constexpr const char* kCsxsPushEvent = "com.illustratorpowertoys.bridge.event";

class CsxsTransport {
public:
    // Runs a request on the main thread and returns the response text.
    using Handler = std::function<std::string(std::string_view request)>;
    // Wraps work that needs an app context (an AppContextGuard).
    using ContextRunner = std::function<void(const std::function<void()>&)>;
    using Logger = std::function<void(bool error, const std::string& message)>;

    ~CsxsTransport();

    // Finds PlugPlug and listens for requests. Safe to call again if PlugPlug
    // was not ready at the first try.
    bool Start(Handler handler, ContextRunner inContext, Logger log);
    void Stop();
    bool Running() const { return listening_; }

    void Send(const char* type, const std::string& data);
    void SendEvent(const Json& envelope) { Send(kCsxsPushEvent, envelope.dump()); }

    // Opens or brings forward one of our extensions; false with a reason.
    bool OpenExtension(const std::string& extensionId, std::string& error);

    // Handles requests that arrived on another thread. Main thread only.
    size_t Drain();
    bool HasQueued() const;
    // True once a request has arrived off the main thread: then the idle
    // timer must keep draining.
    bool SeenOffThread() const { return offThread_.load(); }

    struct Stats {
        std::uint64_t requests = 0;
        std::uint64_t offThread = 0;
        std::uint64_t responses = 0;
        std::uint64_t events = 0;
        std::map<std::string, std::uint64_t> byClient;
        std::map<std::string, std::uint64_t> byMethod;
        std::string lastClient;
        std::string lastMethod;
    };
    Json StatsJson() const;

private:
    static void OnEvent(const csxs::event::Event* const event, void* const context);
    void Receive(std::string data, bool mainThread);
    void HandleNow(const std::string& data);
    bool Resolve();

    PlugPlugAddEventListenerFn addListener_ = nullptr;
    PlugPlugRemoveEventListenerFn removeListener_ = nullptr;
    PlugPlugDispatchEventFn dispatch_ = nullptr;
    PlugPlugLoadExtensionFn loadExtension_ = nullptr;

    Handler handler_;
    ContextRunner inContext_;
    Logger log_;
    bool listening_ = false;
    std::thread::id mainThread_;
    std::atomic<bool> offThread_{ false };
    mutable std::mutex mutex_;
    std::deque<std::string> queue_;
    Stats stats_;
};

} // namespace ipt::host
