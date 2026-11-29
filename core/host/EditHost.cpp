#include "host/EditHost.h"

#include "IAIUnicodeString.h"

namespace ipt::host {

void EditHost::Init(AIUndoSuite* undo, AIDocumentSuite* document, Hooks hooks) {
    undo_ = undo;
    document_ = document;
    hooks_ = std::move(hooks);
}

void EditHost::SetUndoKind(UndoMode mode, const std::string& label) {
    if (!undo_) return;
    switch (mode) {
    case UndoMode::Normal:
        undo_->SetKind(kAIStandardUndoContext);
        if (!label.empty()) {
            undo_->SetUndoTextUS(ai::UnicodeString::FromUTF8("Undo " + label), ai::UnicodeString::FromUTF8("Redo " + label));
        }
        break;
    case UndoMode::MergeWithUser: undo_->SetKind(kAIAppendUndoContext); break;
    case UndoMode::Silent: undo_->SetKind(kAISilentUndoContext); break;
    }
}

bool EditHost::Run(const std::string& owner, const std::string& label, const std::function<void()>& fn, UndoMode mode) {
    // Rule: no document edits inside a notifier callback; they wait for idle.
    if (inNotifier_ > 0) {
        Defer(owner, label, fn, mode);
        return false;
    }
    const bool outermost = depth_ == 0;
    ++depth_;
    if (outermost) SetUndoKind(mode, label);
    echoes_.insert(owner);
    if (hooks_.wake) hooks_.wake();
    if (hooks_.invoke) hooks_.invoke(owner, "edit", fn);
    else fn();
    --depth_;
    // No RedrawDocument here: Illustrator redraws once we return, and a
    // forced redraw turns the message loop, which lets a script call run in
    // the middle of the edit.
    return true;
}

bool EditHost::RunDuringWrite(const std::string& owner, const std::function<void()>& fn) {
    if (inWrite_ <= 0) {
        Defer(owner, {}, fn, UndoMode::MergeWithUser);
        return false;
    }
    ++depth_;
    if (depth_ == 1 && undo_) undo_->SetKind(kAISilentUndoContext);
    echoes_.insert(owner);
    if (hooks_.wake) hooks_.wake();
    if (hooks_.invoke) hooks_.invoke(owner, "edit", fn);
    else fn();
    --depth_;
    return true;
}

TaskId EditHost::Defer(const std::string& owner, std::string label, std::function<void()> fn, UndoMode mode) {
    if (!hooks_.defer) return 0;
    Deferred edit{ owner, std::move(label), std::move(fn), mode };
    return hooks_.defer(owner, [this, edit = std::move(edit)] { RunDeferred(edit); });
}

void EditHost::RunDeferred(const Deferred& edit) {
    if (hooks_.post && hooks_.post([this, edit](bool nested) { RunPosted(edit, nested); })) {
        ++inFlight_;
        return;
    }
    // No context of its own: the undo kind is lost (S6), so this is only
    // safe for edits that can be repeated.
    if (!warnedIdle_ && hooks_.log) {
        warnedIdle_ = true;
        hooks_.log(LogLevel::Warn, "a deferred edit ran from idle time, without an undo step of its own");
    }
    ++viaIdle_;
    if (route_ != "loop") route_ = "idle";
    Run(edit.owner, edit.label, edit.fn, edit.mode);
}

void EditHost::RunPosted(const Deferred& edit, bool nested) {
    if (inFlight_ > 0) --inFlight_;
    if (nested) {
        // Inside Illustrator's own work, with no context of ours: no SDK call
        // at all here. The next idle tick posts it again (Resume).
        ++waitedForNested_;
        waiting_.push_back(edit);
        return;
    }
    if (hooks_.isActive && !hooks_.isActive(edit.owner)) return; // switched off on the way
    if (hooks_.modal && hooks_.modal()) {
        // A dialog opened in between: the edit waits for the next idle tick,
        // which Illustrator sends once the dialog has closed.
        ++waitedForModal_;
        Defer(edit.owner, edit.label, edit.fn, edit.mode);
        return;
    }
    ++viaLoop_;
    route_ = "loop";
    AIBoolean modified = true;
    AIDocumentHandle doc = nullptr;
    if (edit.mode == UndoMode::Silent && document_ && document_->GetDocument(&doc) == kNoErr && doc &&
        document_->GetDocumentModified(&modified) == kNoErr) {
        keepClean_ = !modified;
    }
    Run(edit.owner, edit.label, edit.fn, edit.mode);
}

void EditHost::Resume() {
    if (waiting_.empty()) return;
    std::vector<Deferred> again;
    again.swap(waiting_);
    for (const Deferred& edit : again) {
        if (!hooks_.isActive || hooks_.isActive(edit.owner)) RunDeferred(edit);
    }
}

Json EditHost::StatsJson() const {
    return Json{ { "route", route_ }, { "viaLoop", viaLoop_ }, { "viaIdle", viaIdle_ }, { "waitedForModal", waitedForModal_ },
                 { "waitedForNested", waitedForNested_ } };
}

} // namespace ipt::host
