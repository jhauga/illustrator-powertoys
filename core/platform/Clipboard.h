// The system clipboard and the alert sound (win/ClipboardWin.cpp,
// mac/ClipboardMac.mm). Text is UTF-8 with "\n" line breaks; Windows gets
// "\r\n", as its clipboard expects.
#pragma once

#include <optional>
#include <string>

namespace ipt::platform {

// False when another program holds the clipboard; try again shortly.
bool SetClipboardText(const std::string& text);

// The clipboard's text, or nothing when it holds none or is busy.
std::optional<std::string> ClipboardText();

// The system's alert sound.
void Beep();

} // namespace ipt::platform
