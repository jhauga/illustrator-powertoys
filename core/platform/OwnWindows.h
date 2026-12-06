// PowerToys' own HTML windows, found by title among the windows CEP makes
// for this process. CEP has no call to hide a window and show it again
// (spike S2), so one kept loaded, such as the Command Palette, is hidden and
// shown here.
#pragma once

#include <string>

namespace ipt::platform {

// Hides the window with that title, giving the keyboard back to
// appWindow; or shows it in front, centered near the top of appWindow (the
// SDK's platform app window) when one is given, with the keyboard given to
// its page by a click on the page's top-left corner, so a page shown this
// way keeps that corner clear of controls. False when none is open.
bool ShowOwnWindow(const std::string& title, bool show, void* appWindow);

// Gives the keyboard to the HTML page at this place on the screen, in
// physical pixels as the page measures itself (screenX, screenY,
// innerWidth and innerHeight times devicePixelRatio), by a click on its
// top-left corner as ShowOwnWindow does. For a docked panel's page, which a
// menu choice leaves without it: keys still go to Illustrator. False when
// no page of this process of that size is shown.
bool FocusPageAt(int left, int top, int width, int height);

bool OwnWindowOpen(const std::string& title);
bool OwnWindowVisible(const std::string& title);

} // namespace ipt::platform
