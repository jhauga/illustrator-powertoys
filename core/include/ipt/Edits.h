// The only way a module changes a document: inside an app context, with an
// undo label, guarded against reentry, and with its notifier echoes tagged.
#pragma once

#include <ipt/Tasks.h>

#include <functional>
#include <string>

namespace ipt {

enum class UndoMode {
    Normal,        // its own undo step, named by the label
    Silent,        // skipped by undo and redo; deferred, it keeps a clean document clean
    MergeWithUser, // joined to the step before it
};

class Edits {
public:
    virtual ~Edits() = default;
    // Runs now and returns true; inside a notifier callback it defers to the
    // next idle tick instead and returns false.
    virtual bool Run(std::string label, std::function<void()> fn, UndoMode mode = UndoMode::Normal) = 0;
    // Runs at the next idle tick.
    virtual TaskId Defer(std::string label, std::function<void()> fn, UndoMode mode = UndoMode::Normal) = 0;
    // For the document write preprocess and postprocess notifiers only:
    // runs at once and silently, since what changes there lands in the file
    // and the document keeps its saved state (spike S6). Anywhere else it
    // defers, as Run does, and returns false.
    virtual bool RunDuringWrite(std::function<void()> fn) = 0;
};

} // namespace ipt
