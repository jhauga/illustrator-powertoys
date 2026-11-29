// Document edits made for modules: an undo label and kind, a reentrancy
// guard, echo tagging, and deferral out of notifier callbacks.
//
// The rules come from spike S6 (.claude/spikes/S6-edits.md) and the check
// of them in scenarios/edit-context.jsx:
// - An undo kind takes effect only inside an undo context of the edit's
//   own. Illustrator's idle timer has none, and neither does a menu command
//   invoked from it, so a deferred edit is posted to the operating system's
//   event loop and runs there in an app context the core pushes, which the
//   SDK makes one undoable operation.
// - While a modal dialog is up, a deferred edit waits for the next idle
//   tick, which comes once the dialog has closed. So it does when the event
//   loop turns inside Illustrator's own work (a script call or a save pumps
//   messages), so it never runs in the middle of that work.
// - Nothing inside an edit turns the event loop (RedrawDocument does): a
//   script call would run in the middle of the edit.
// - When nothing can be posted, a deferred edit runs straight from idle
//   time and its undo kind is lost; modules keep deferred edits to repairs
//   that are safe to repeat for that reason.
// - Silent joins the step before and is lost to redo, so it suits only edits
//   nobody should undo (housekeeping on open).
#pragma once

#include <ipt/Edits.h>
#include <ipt/Json.h>
#include <ipt/Log.h>

#include "AIDocument.h"
#include "AIUndo.h"

#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace ipt::host {

class EditHost {
public:
    struct Hooks {
        std::function<void(const std::string& owner, const char* what, const std::function<void()>& call)> invoke;
        std::function<TaskId(const std::string& owner, std::function<void()> fn)> defer;
        // Runs work from the OS event loop inside a fresh app context; false
        // when it cannot. work is told when the loop turned inside
        // Illustrator's own work (a script call, a save), with a context of
        // Illustrator's already open: then it must not edit.
        std::function<bool(std::function<void(bool nested)> work)> post;
        // True while a modal dialog is up.
        std::function<bool()> modal;
        std::function<bool(const std::string& owner)> isActive;
        // Asks for an idle tick, which clears the echo flag.
        std::function<void()> wake;
        std::function<void(LogLevel level, const std::string& message)> log;
    };

    void Init(AIUndoSuite* undo, AIDocumentSuite* document, Hooks hooks);

    bool Run(const std::string& owner, const std::string& label, const std::function<void()>& fn, UndoMode mode);
    bool RunDuringWrite(const std::string& owner, const std::function<void()>& fn);
    TaskId Defer(const std::string& owner, std::string label, std::function<void()> fn, UndoMode mode);

    // Notices that arrive between an edit and the next idle tick are its
    // echoes; a deferred edit's end when its own context closes. They are
    // the echoes of the modules whose edits they were, and no other's.
    bool EchoActive() const { return !echoes_.empty(); }
    bool EchoOf(const std::string& owner) const { return echoes_.count(owner) > 0; }
    void EndIdleTick() { echoes_.clear(); }
    void SetDispatching(bool inside, bool writeNotifier) {
        inNotifier_ += inside ? 1 : -1;
        inWrite_ += writeNotifier ? (inside ? 1 : -1) : 0;
    }
    bool Busy() const { return depth_ > 0; }
    // From each idle tick: edits that met Illustrator busy are posted again.
    void Resume();
    // Whether the idle timer must keep ticking for edits on their way.
    bool InFlight() const { return inFlight_ > 0 || !waiting_.empty(); }
    // After a posted Silent edit's context has closed: true once, when the
    // document was clean before it, so the caller keeps it clean
    // (Illustrator marks it changed a moment after the edit).
    bool TakeKeepClean() {
        const bool keep = keepClean_;
        keepClean_ = false;
        return keep;
    }

    // route: "loop" once a deferred edit has run from the event loop, "idle"
    // once one ran without it, "none" before any.
    Json StatsJson() const;

private:
    struct Deferred {
        std::string owner;
        std::string label;
        std::function<void()> fn;
        UndoMode mode = UndoMode::Normal;
    };
    void RunDeferred(const Deferred& edit);
    void RunPosted(const Deferred& edit, bool nested);
    void SetUndoKind(UndoMode mode, const std::string& label);

    AIUndoSuite* undo_ = nullptr;
    AIDocumentSuite* document_ = nullptr;
    Hooks hooks_;
    bool warnedIdle_ = false;
    int depth_ = 0;
    int inNotifier_ = 0;
    int inWrite_ = 0;
    std::set<std::string> echoes_; // the owners of this tick's edits
    bool keepClean_ = false;
    int inFlight_ = 0;
    std::vector<Deferred> waiting_;
    std::uint64_t viaLoop_ = 0;
    std::uint64_t viaIdle_ = 0;
    std::uint64_t waitedForModal_ = 0;
    std::uint64_t waitedForNested_ = 0;
    std::string route_ = "none";
};

} // namespace ipt::host
