#include "host/InputHost.h"

#include <algorithm>

#include "lib/Files.h"

#include "platform/InputHook.h"

namespace ipt::host {
namespace {
#ifdef _WIN32
constexpr const char* kSystem = "windows";
#else
constexpr const char* kSystem = "mac";
#endif
} // namespace

void InputHost::Init(Hooks hooks, const char* rulesJson, const std::string& overrideFile) {
    hooks_ = std::move(hooks);
    std::string text = rulesJson ? rulesJson : "";
    rulesSource_ = "built in";
    if (!overrideFile.empty()) {
        if (auto local = files::Read(overrideFile)) {
            text = *local;
            rulesSource_ = overrideFile;
        }
    }
    std::vector<std::string> problems;
    const Json parsed = Json::parse(text, nullptr, false);
    if (parsed.is_discarded()) problems.push_back("the file is not JSON");
    else rules_ = WindowRules::Parse(parsed, kSystem, &problems);
    for (const auto& p : problems) {
        if (hooks_.log) hooks_.log(LogLevel::Warn, "core", "window rules (" + rulesSource_ + "): " + p);
    }
}

bool InputHost::AddWheel(const std::string& owner, Input::WheelHandler handler) {
    if (sealed_ || !handler) return false;
    wheel_.push_back({ owner, std::move(handler) });
    return true;
}

bool InputHost::AddPointer(const std::string& owner, Input::PointerHandler handler) {
    if (sealed_ || !handler) return false;
    pointer_.push_back({ owner, std::move(handler) });
    return true;
}

bool InputHost::Wanted() const {
    for (const auto& s : wheel_) {
        if (!s.failed && hooks_.isActive && hooks_.isActive(s.owner)) return true;
    }
    for (const auto& s : pointer_) {
        if (!s.failed && hooks_.isActive && hooks_.isActive(s.owner)) return true;
    }
    return false;
}

void InputHost::Update(bool allowed) {
    const bool want = allowed && Wanted();
    if (want && !running_) {
        platform::InputSink sink;
        sink.context = this;
        sink.wheel = &InputHost::OnWheel;
        sink.applied = &InputHost::OnApplied;
        sink.pointer = &InputHost::OnPointer;
        running_ = platform::StartInputHook(sink, &rules_);
        refused_ = !running_;
        if (hooks_.log) {
            hooks_.log(running_ ? LogLevel::Info : LogLevel::Error, "core",
                       running_ ? "input hook installed (window rules: " + rulesSource_ + ", " + std::to_string(rules_.Count()) + ")"
                                : "the system refused the input hook");
        }
    } else if (!want && running_) {
        platform::StopInputHook();
        running_ = false;
        if (hooks_.log) hooks_.log(LogLevel::Info, "core", "input hook removed");
    }
}

void InputHost::Shutdown() {
    if (running_) platform::StopInputHook();
    running_ = false;
}

WheelResult InputHost::OnWheel(void* context, const WheelEvent& e) {
    auto* self = static_cast<InputHost*>(context);
    WheelResult total;
    ++self->wheels_;
    for (auto& s : self->wheel_) {
        if (s.failed || !self->hooks_.isActive(s.owner)) continue;
        try {
            const WheelResult r = s.handler(e);
            if (r.factor > 0 && r.factor == r.factor) total.factor *= r.factor;
            total.removeModifiers |= r.removeModifiers;
        } catch (...) {
            s.failed = true; // logged from the main loop; never from inside the hook
            ++self->failures_;
        }
    }
    return total;
}

void InputHost::OnApplied(void* context, const WheelEvent& e, const WheelResult& r, double delta) {
    auto* self = static_cast<InputHost*>(context);
    Record& rec = self->records_[self->next_ % self->records_.size()];
    rec = Record{ e.window, e.horizontal, e.delta, delta, r.factor, e.modifiers, r.removeModifiers };
    ++self->next_;
}

void InputHost::OnPointer(void* context, const PointerEvent& e) {
    auto* self = static_cast<InputHost*>(context);
    ++self->pointers_;
    for (auto& s : self->pointer_) {
        if (s.failed || !self->hooks_.isActive(s.owner)) continue;
        try {
            s.handler(e);
        } catch (...) {
            s.failed = true;
            ++self->failures_;
        }
    }
}

bool InputHost::InjectPointer(const PointerEvent& e) {
    if (!running_) return false;
    OnPointer(this, e);
    return true;
}

void InputHost::ReportFailures() {
    if (failures_ == reported_ || !hooks_.log) return;
    reported_ = failures_;
    for (const auto& s : wheel_) {
        if (s.failed) hooks_.log(LogLevel::Error, s.owner, "its wheel handler failed and is off for this session");
    }
    for (const auto& s : pointer_) {
        if (s.failed) hooks_.log(LogLevel::Error, s.owner, "its pointer handler failed and is off for this session");
    }
}

Json InputHost::StatsJson() const {
    Json recent = Json::array();
    const std::size_t n = std::min(next_, records_.size());
    for (std::size_t i = 0; i < n; ++i) {
        const Record& r = records_[(next_ - n + i) % records_.size()];
        recent.push_back({ { "window", WindowKindName(r.window) }, { "horizontal", r.horizontal }, { "delta", r.delta },
                           { "applied", r.applied }, { "factor", r.factor }, { "modifiers", r.modifiers },
                           { "removed", r.removed } });
    }
    const platform::HookCost& cost = platform::WheelCost();
    const Json wheelCost{ { "events", cost.events }, { "lastUs", cost.lastUs }, { "maxUs", cost.maxUs },
                          { "meanUs", cost.events ? cost.totalUs / static_cast<double>(cost.events) : 0.0 } };
    return { { "running", running_ }, { "refused", refused_ }, { "rules", rules_.Count() }, { "rulesSource", rulesSource_ },
             { "wheels", wheels_ }, { "pointers", pointers_ }, { "failures", failures_ }, { "wheelCost", wheelCost },
             { "recent", recent } };
}

} // namespace ipt::host
