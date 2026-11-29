// The core's one input service: mouse wheel and pointer presses, seen inside
// Illustrator before Illustrator handles them, with the kind of window under
// the pointer. Unofficial (an OS message hook on Windows, a local event
// monitor on macOS), so it lives in one place with one switch: it is
// installed only while an enabled module asks for it and the core setting
// allowInputHooks is on.
//
// Handlers run on the main thread inside the hook, outside any Illustrator
// context: they must not call the SDK, allocate, log or block. Read state
// the module keeps current, decide, return.
#pragma once

#include <cstdint>
#include <functional>

namespace ipt {

// From core/platform/window-classes.json.
enum class WindowKind : std::uint8_t { Other, Canvas, Dialog, Menu, Toolbar, CepPanel, CepWindow, Panel, AppBar };
const char* WindowKindName(WindowKind kind);

// Modifier keys, as bits.
enum : unsigned { kModCtrl = 1, kModShift = 2, kModAlt = 4, kModCmd = 8 };

// macOS gesture phases; Windows events are None.
enum class WheelPhase : std::uint8_t { None, Began, Changed, Ended, Momentum, MomentumEnded };

struct WheelEvent {
    bool horizontal = false;
    // The delta in the system's own units: 120 a notch on Windows; lines or
    // points on macOS.
    double delta = 0;
    // The same in lines, for speed: three lines a Windows notch.
    double lines = 0;
    bool precise = false; // pixel-based: a touchpad or a high-resolution wheel
    unsigned modifiers = 0;
    WindowKind window = WindowKind::Other;
    double seconds = 0; // a steady clock, for speed
    WheelPhase phase = WheelPhase::None;
};

struct WheelResult {
    double factor = 1.0;      // the delta is multiplied by this
    unsigned removeModifiers = 0; // taken off the event Illustrator then sees
};

struct PointerEvent {
    int button = 0; // 0 left, 1 right, 2 middle
    int x = 0, y = 0; // screen pixels
    unsigned modifiers = 0;
    WindowKind window = WindowKind::Other;
    double seconds = 0;
    bool ours = false; // in one of PowerToys' own HTML panels, as the panel told the core
};

class Input {
public:
    using WheelHandler = std::function<WheelResult(const WheelEvent&)>;
    using PointerHandler = std::function<void(const PointerEvent&)>;
    virtual ~Input() = default;
    // During Register. Called only while the module is on. Several modules'
    // wheel factors multiply; their modifier removals add up.
    virtual bool OnWheel(WheelHandler handler) = 0;
    virtual bool OnPointerDown(PointerHandler handler) = 0;
    // Whether the hook is installed now (false when allowInputHooks is off
    // or the system refused it).
    virtual bool Active() const = 0;
};

} // namespace ipt
