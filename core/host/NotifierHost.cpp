#include "host/NotifierHost.h"

namespace ipt::host {

void NotifierHost::Init(SPPluginRef self, AINotifierSuite* suite, Hooks hooks) {
    self_ = self;
    suite_ = suite;
    hooks_ = std::move(hooks);
}

bool NotifierHost::Ensure(const std::string& name, const std::string& owner) {
    if (handles_.count(name)) return true;
    if (sealed_) {
        if (hooks_.log) hooks_.log(LogLevel::Error, owner, "notifier \"" + name + "\" not added: only while starting up");
        return false;
    }
    AINotifierHandle handle = nullptr;
    const std::string label = "IllustratorPowerToys " + name;
    const AIErr error = suite_->AddNotifier(self_, label.c_str(), name.c_str(), &handle);
    if (error || !handle) {
        if (hooks_.log) hooks_.log(LogLevel::Error, owner, "AddNotifier \"" + name + "\" failed (error " + std::to_string(error) + ")");
        return false;
    }
    handles_[name] = handle;
    names_[handle] = name;
    active_[name] = true; // a new notifier starts active
    return true;
}

bool NotifierHost::Subscribe(const std::string& owner, const std::string& name, NotifierRouter::Handler handler) {
    if (!handler || !Ensure(name, owner)) return false;
    router_.Subscribe(name, owner, std::move(handler));
    return true;
}

void NotifierHost::UpdateActive() {
    for (const auto& [name, handle] : handles_) {
        const bool wanted = router_.Wanted(name, hooks_.isActive);
        if (active_[name] != wanted) {
            suite_->SetNotifierActive(handle, wanted);
            active_[name] = wanted;
        }
    }
}

bool NotifierHost::Handle(const AINotifierMessage* message) {
    const auto it = names_.find(message->notifier);
    if (it == names_.end()) return false;
    const std::string& name = it->second;

    const bool beforeUndo = name == notifiers::BeforeUndo || name == notifiers::BeforeRedo;
    const bool afterUndo = name == notifiers::AfterUndo || name == notifiers::AfterRedo;
    if (beforeUndo) ++undoDepth_;

    Notice notice;
    notice.name = name;
    notice.data = message->notifyData;
    if (hooks_.describe) hooks_.describe(notice);
    notice.duringUndo = DuringUndo() || afterUndo;

    const bool write = name == notifiers::DocumentWritePreprocess || name == notifiers::DocumentWritePostprocess;
    if (hooks_.dispatching) hooks_.dispatching(true, write);
    router_.Dispatch(notice, hooks_.isActive, [&](const std::string& owner, const std::function<void()>& call) {
        if (hooks_.invoke) hooks_.invoke(owner, "notifier", call);
        else call();
    }, hooks_.personalize);
    if (hooks_.dispatching) hooks_.dispatching(false, write);

    if (afterUndo) {
        if (undoDepth_ > 0) --undoDepth_;
        // Changes from an undo can arrive after its After notice; they count
        // as undo until the next idle tick.
        undoSettling_ = true;
        if (hooks_.undoEnded) hooks_.undoEnded();
    }
    return true;
}

} // namespace ipt::host
