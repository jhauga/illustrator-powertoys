// Rules that do not need the Illustrator SDK live in native/logic/, so they
// build into the ipt_logic library and run in CI with the unit tests.
#pragma once

#include <string>
#include <string_view>

namespace ipt::template_module {

// Builds the line the template's menu item writes to the log, for example
// "Hello, Untitled-1.ai (run 3)". An empty greeting falls back to "Hello",
// and an empty document name to "no document".
std::string BuildGreeting(std::string_view greeting, std::string_view documentName,
                          int runCount, bool showCount);

} // namespace ipt::template_module
