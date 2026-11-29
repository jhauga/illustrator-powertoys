// The input service behind ctx.Input(): modules' wheel and pointer handlers,
// the one OS hook (platform/InputHook.h) installed only while an enabled
// module asks and the allowInputHooks setting is on, and the window rules.
#pragma once

#include <ipt/Input.h>
#include <ipt/Json.h>
#include <ipt/Log.h>

#include "lib/WindowRules.h"

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ipt::host {

class InputHost {
public:
    struct Hooks {
        std::function<bool(const std::string& owner)> isActive;
        std::function<void(LogLevel level, const std::string& owner, const std::string& message)> log;
    };

    // rulesJson: the embedded window-classes.json; a copy in the settings
    // folder replaces it, so rules can be fixed without a new build.
    void Init(Hooks hooks, const char* rulesJson, const std::string& overrideFile);

    bool AddWheel(const std::string& owner, Input::WheelHandler handler);
    bool AddPointer(const std::string& owner, Input::PointerHandler handler);
    void Seal() { sealed_ = true; }

    // Installs or removes the hook to match who is on now.
    void Update(bool allowed);
    void Shutdown();
    bool Active() const { return running_; }
    // For test.pointer: a pointer-down handed to the handlers as if the hook
    // had seen it, only while the hook runs. No real input is sent.
    bool InjectPointer(const PointerEvent& e);

    // Handler failures noticed in the hook, logged from the main loop.
    void ReportFailures();

    Json StatsJson() const;

private:
    template <typename Handler>
    struct Subscriber {
        std::string owner;
        Handler handler;
        bool failed = false;
    };
    struct Record {
        WindowKind window = WindowKind::Other;
        bool horizontal = false;
        double delta = 0;
        double applied = 0;
        double factor = 1;
        unsigned modifiers = 0;
        unsigned removed = 0;
    };

    static WheelResult OnWheel(void* self, const WheelEvent& e);
    static void OnApplied(void* self, const WheelEvent& e, const WheelResult& r, double delta);
    static void OnPointer(void* self, const PointerEvent& e);
    bool Wanted() const;

    Hooks hooks_;
    WindowRules rules_;
    std::string rulesSource_;
    std::vector<Subscriber<Input::WheelHandler>> wheel_;
    std::vector<Subscriber<Input::PointerHandler>> pointer_;
    bool sealed_ = false;
    bool running_ = false;
    bool refused_ = false;
    std::array<Record, 32> records_{};
    std::size_t next_ = 0;
    std::uint64_t wheels_ = 0;
    std::uint64_t pointers_ = 0;
    std::uint64_t failures_ = 0;
    std::uint64_t reported_ = 0;
};

} // namespace ipt::host
