// One SDK notifier per name, added at startup when the first subscriber asks
// for it, fanned out to subscribers whose module is on, and switched off
// while nobody who is on listens.
#pragma once

#include <ipt/Log.h>
#include <ipt/Notice.h>

#include "lib/Notifiers.h"

#include "AINotifier.h"

#include <functional>
#include <map>
#include <string>

namespace ipt::host {

class NotifierHost {
public:
    struct Hooks {
        std::function<bool(const std::string& owner)> isActive; // "core" is always active
        std::function<void(const std::string& owner, const char* what, const std::function<void()>& call)> invoke;
        std::function<void(LogLevel level, const std::string& owner, const std::string& message)> log;
        // Fills in the document and the echo flag for a notice.
        std::function<void(Notice& notice)> describe;
        // Fills in what differs by subscriber: selfInflicted.
        NotifierRouter::Personalize personalize;
        // Called before and after each dispatch, with whether the notifier
        // is one of the document write ones.
        std::function<void(bool inside, bool write)> dispatching;
        // An undo or redo window closed; cleared at the next idle tick.
        std::function<void()> undoEnded;
    };

    void Init(SPPluginRef self, AINotifierSuite* suite, Hooks hooks);
    bool Subscribe(const std::string& owner, const std::string& name, NotifierRouter::Handler handler);
    void Seal() { sealed_ = true; }
    // Switches each SDK notifier on or off by whether anyone on listens.
    void UpdateActive();
    // False when the notifier is not ours.
    bool Handle(const AINotifierMessage* message);

    bool DuringUndo() const { return undoDepth_ > 0 || undoSettling_; }
    void EndIdleTick() { undoSettling_ = false; }
    size_t Count() const { return handles_.size(); }

private:
    bool Ensure(const std::string& name, const std::string& owner);

    SPPluginRef self_ = nullptr;
    AINotifierSuite* suite_ = nullptr;
    Hooks hooks_;
    bool sealed_ = false;
    NotifierRouter router_;
    std::map<std::string, AINotifierHandle> handles_;
    std::map<AINotifierHandle, std::string> names_;
    std::map<std::string, bool> active_;
    int undoDepth_ = 0;
    bool undoSettling_ = false;
};

} // namespace ipt::host
