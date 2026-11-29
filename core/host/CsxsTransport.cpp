#include "host/CsxsTransport.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <CoreFoundation/CoreFoundation.h>
#endif

namespace ipt::host {
namespace {

#ifdef _WIN32
template <typename T>
T Lookup(HMODULE module, const char* name) {
    return reinterpret_cast<T>(reinterpret_cast<void*>(GetProcAddress(module, name)));
}
#else
template <typename T>
T Lookup(CFBundleRef bundle, const char* name) {
    CFStringRef key = CFStringCreateWithCString(kCFAllocatorDefault, name, kCFStringEncodingUTF8);
    void* fn = CFBundleGetFunctionPointerForName(bundle, key);
    CFRelease(key);
    return reinterpret_cast<T>(fn);
}
#endif

} // namespace

CsxsTransport::~CsxsTransport() { Stop(); }

bool CsxsTransport::Resolve() {
    if (addListener_ && removeListener_ && dispatch_ && loadExtension_) return true;
#ifdef _WIN32
    // Illustrator loads PlugPlugOwl.dll itself; take the loaded copy.
    HMODULE module = GetModuleHandleW(L"PlugPlugOwl.dll");
    if (!module) return false;
    addListener_ = Lookup<PlugPlugAddEventListenerFn>(module, "PlugPlugAddEventListener");
    removeListener_ = Lookup<PlugPlugRemoveEventListenerFn>(module, "PlugPlugRemoveEventListener");
    dispatch_ = Lookup<PlugPlugDispatchEventFn>(module, "PlugPlugDispatchEvent");
    loadExtension_ = Lookup<PlugPlugLoadExtensionFn>(module, "PlugPlugLoadExtension");
#else
    // Inside the application bundle: Contents/Frameworks/PlugPlugOwl.framework.
    CFURLRef frameworks = CFBundleCopyPrivateFrameworksURL(CFBundleGetMainBundle());
    if (!frameworks) return false;
    CFURLRef url = CFURLCreateCopyAppendingPathComponent(kCFAllocatorDefault, frameworks, CFSTR("PlugPlugOwl.framework"), true);
    CFRelease(frameworks);
    CFBundleRef bundle = url ? CFBundleCreate(kCFAllocatorDefault, url) : nullptr;
    if (url) CFRelease(url);
    if (!bundle) return false;
    addListener_ = Lookup<PlugPlugAddEventListenerFn>(bundle, "PlugPlugAddEventListener");
    removeListener_ = Lookup<PlugPlugRemoveEventListenerFn>(bundle, "PlugPlugRemoveEventListener");
    dispatch_ = Lookup<PlugPlugDispatchEventFn>(bundle, "PlugPlugDispatchEvent");
    loadExtension_ = Lookup<PlugPlugLoadExtensionFn>(bundle, "PlugPlugLoadExtension");
    // The bundle stays open for the life of the process, like Illustrator's own.
#endif
    return addListener_ && removeListener_ && dispatch_ && loadExtension_;
}

bool CsxsTransport::Start(Handler handler, ContextRunner inContext, Logger log) {
    if (listening_) return true;
    handler_ = std::move(handler);
    inContext_ = std::move(inContext);
    log_ = std::move(log);
    mainThread_ = std::this_thread::get_id();
    if (!Resolve()) return false;
    if (addListener_(kCsxsRequestEvent, &CsxsTransport::OnEvent, this) != csxs::event::kEventErrorCode_Success) {
        if (log_) log_(true, "CSXS: could not listen for bridge requests");
        return false;
    }
    listening_ = true;
    return true;
}

void CsxsTransport::Stop() {
    if (listening_ && removeListener_) removeListener_(kCsxsRequestEvent, &CsxsTransport::OnEvent, this);
    listening_ = false;
}

void CsxsTransport::OnEvent(const csxs::event::Event* const event, void* const context) {
    auto* self = static_cast<CsxsTransport*>(context);
    if (!self || !event || !event->data) return;
    // No exception may leave a PlugPlug callback.
    try {
        self->Receive(event->data, std::this_thread::get_id() == self->mainThread_);
    } catch (...) {
    }
}

void CsxsTransport::Receive(std::string data, bool mainThread) {
    {
        std::lock_guard lock(mutex_);
        ++stats_.requests;
        if (!mainThread) ++stats_.offThread;
        const Json request = Json::parse(data, nullptr, false);
        if (request.is_object()) {
            const std::string client = request.value("client", std::string());
            const std::string method = request.value("method", std::string());
            stats_.lastClient = client.substr(0, 64);
            stats_.lastMethod = method.substr(0, 128);
            ++stats_.byClient[stats_.lastClient];
            ++stats_.byMethod[stats_.lastMethod];
        }
        if (!mainThread) {
            // No SDK call is safe here: the idle timer drains the queue.
            offThread_ = true;
            queue_.push_back(std::move(data));
            return;
        }
    }
    HandleNow(data);
}

void CsxsTransport::HandleNow(const std::string& data) {
    std::string response;
    const auto run = [&] { response = handler_ ? handler_(data) : std::string(); };
    if (inContext_) inContext_(run);
    else run();
    if (!response.empty()) {
        Send(kCsxsResponseEvent, response);
        std::lock_guard lock(mutex_);
        ++stats_.responses;
    }
}

size_t CsxsTransport::Drain() {
    std::deque<std::string> pending;
    {
        std::lock_guard lock(mutex_);
        pending.swap(queue_);
    }
    for (const auto& data : pending) HandleNow(data);
    return pending.size();
}

bool CsxsTransport::HasQueued() const {
    std::lock_guard lock(mutex_);
    return !queue_.empty();
}

void CsxsTransport::Send(const char* type, const std::string& data) {
    if (!dispatch_) return;
    csxs::event::Event event{ type, csxs::event::kEventScope_Application, "ILST", nullptr, data.c_str() };
    if (dispatch_(&event) != csxs::event::kEventErrorCode_Success && log_) {
        log_(true, std::string("CSXS: could not send ") + type);
    }
    if (std::string_view(type) == kCsxsPushEvent) {
        std::lock_guard lock(mutex_);
        ++stats_.events;
    }
}

bool CsxsTransport::OpenExtension(const std::string& extensionId, std::string& error) {
    if (!Resolve()) {
        error = "CEP is not available in this Illustrator";
        return false;
    }
    const PlugPlugErrorCode code = loadExtension_(extensionId.c_str());
    if (code == PlugPlugErrorCode_success || code == PlugPlugErrorCode_cantInvokeAnOpenExtension) return true;
    switch (code) {
    case PlugPlugErrorCode_extensionNotFound:
    case PlugPlugErrorCode_noExtensionFound:
        error = "the extension " + extensionId + " is not installed";
        break;
    default:
        error = "PlugPlug error " + std::to_string(static_cast<int>(code));
        break;
    }
    return false;
}

Json CsxsTransport::StatsJson() const {
    std::lock_guard lock(mutex_);
    return Json{ { "listening", listening_ },
                 { "requests", stats_.requests },
                 { "offThread", stats_.offThread },
                 { "responses", stats_.responses },
                 { "events", stats_.events },
                 { "byClient", stats_.byClient },
                 { "byMethod", stats_.byMethod },
                 { "lastClient", stats_.lastClient },
                 { "lastMethod", stats_.lastMethod } };
}

} // namespace ipt::host
