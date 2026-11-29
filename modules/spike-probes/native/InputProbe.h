// Spike S1: what window is under each wheel event and pointer press. A probe
// only: production input handling belongs to the core's input service, which
// Scroll Boost brings. Events are queued in the hook and written later, so
// the hook itself stays short.
#pragma once

#include <ipt/Json.h>

#include <string>
#include <vector>

namespace spike_input {

bool Start();
void Stop();
bool Running();
// Takes the queued events, oldest first.
std::vector<ipt::Json> Drain();
// The last n pointer events seen, newest last, kept after Drain (for S4).
std::vector<ipt::Json> Recent(size_t n);
// The modifier keys held now ("Cmd" on macOS, "Ctrl", "Alt", "Shift"): a menu
// item that runs while its shortcut's modifiers are held ran from the keys.
std::vector<std::string> HeldModifiers();

} // namespace spike_input
