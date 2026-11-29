// Work run from the operating system's own event loop, on the main thread,
// outside any Illustrator plug-in message (win/MainLoopWin.cpp,
// mac/MainLoopMac.mm).
//
// Code run this way pushes an app context of its own, and the SDK groups
// everything done inside one such context into one undoable operation.
// That is what a deferred document edit needs: spike S6 found that edits
// made from Illustrator's idle timer get no undo step of their own, and so
// do menu commands invoked from it.
#pragma once

#include <functional>

namespace ipt::platform {

// At startup; false if the queue could not be set up (posting then fails).
bool StartMainLoopQueue();
// At shutdown: work still waiting is dropped.
void StopMainLoopQueue();

// Runs work at the event loop's next turn. False when the queue is not
// running, in which case the work is not run. Exceptions from work are
// swallowed.
bool PostToMainLoop(std::function<void()> work);
// The same after a delay: a timer of our own window's, which keeps time
// while Illustrator is in the background (its idle timer does not).
bool PostToMainLoopAfter(int milliseconds, std::function<void()> work);

// True while a modal dialog has Illustrator's main window (on Windows the
// window is disabled; on macOS the application has a modal window).
// appWindow is AIAppContextSuite::GetPlatformAppWindow's result.
bool HostIsModal(void* appWindow);

} // namespace ipt::platform
