// Snapshot Saver: timestamped copies of changed documents in a folder, on an
// interval, written so the document keeps its path, title, saved state,
// links and undo history (spike S5). Only the active document can be
// written; a background document waits until it is active again.

#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

#include "logic/Snapshots.h"

#include "AIActionManager.h"
#include "AIDocument.h"
#include "AIDocumentAction.h"
#include "AIFileFormat.h"
#include "AINativeAction.h"
#include "IAIFilePath.hpp"
#include "IAIUnicodeString.h"

#include <chrono>
#include <cstdint>
#include <ctime>
#include <optional>
#include <string>

namespace {

namespace snap = ipt::snapshot_saver;
using Clock = std::chrono::steady_clock;

constexpr const char* kUndoNewTransaction = "AI Undo New Transaction Notifier";
constexpr const char* kWritingName = ".ipt-writing.ai";
constexpr int kTickMs = 1000;

// The S5 write: a full copy, no dialog, kept out of Recent Files.
constexpr ai::int32 kCopyOptions = kFileFormatWrite | kFileFormatSaveCopyOption | kFileFormatSuppressUI | kFileFormatBatchExport;

struct DocState {
    bool changed = false;        // a new undo step since the last snapshot
    bool hasBase = false;
    Clock::time_point base{};    // the last snapshot, or the first change
    Clock::time_point lastEdit{};
    std::optional<std::uint64_t> lastSize;
    snap::Decision lastDecision = snap::Decision::NotChanged;
};

// The active document as Snapshot Saver files it.
struct Target {
    std::string name;     // "Logo.ai", "Untitled-1"
    std::string fullPath; // empty for an untitled document
    std::string stem;
    std::string folder;   // its folder in the snapshot folder
};

snap::Stamp Now() {
    const std::time_t t = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    return snap::Stamp{ local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec };
}

bool StartsWithFolder(std::string path, std::string folder) {
    const auto fold = [](std::string& s) {
        for (char& c : s) {
            if (c == '\\') c = '/';
            else if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        }
        while (!s.empty() && s.back() == '/') s.pop_back();
    };
    fold(path);
    fold(folder);
    return !folder.empty() && path.size() > folder.size() && path.compare(0, folder.size(), folder) == 0 &&
           path[folder.size()] == '/';
}

class SnapshotSaverModule final : public ipt::IModule {
public:
    void Register(ipt::ModuleContext& ctx) override {
        document_ = static_cast<AIDocumentSuite*>(const_cast<void*>(ctx.Host().Suite(kAIDocumentSuite, kAIDocumentSuiteVersion)));
        actions_ = static_cast<AIActionManagerSuite*>(
            const_cast<void*>(ctx.Host().Suite(kAIActionManagerSuite, kAIActionManagerSuiteVersion)));
        session_ = snap::SessionKey(static_cast<std::uint64_t>(std::time(nullptr)) ^
                                    static_cast<std::uint64_t>(Clock::now().time_since_epoch().count()) ^
                                    reinterpret_cast<std::uintptr_t>(this));

        // Every undoable change is a change worth a snapshot; undo and redo
        // change the document too.
        for (const char* name : { kUndoNewTransaction, ipt::notifiers::AfterUndo, ipt::notifiers::AfterRedo }) {
            ctx.Notifiers().Subscribe(name, [this, &ctx](const ipt::Notice& n) { OnChange(ctx, n); });
        }

        const auto hasDocument = [&ctx](ipt::MenuState& state) { state.enabled = ctx.Docs().HasActive(); };
        ctx.Menus().Add({ .id = "snapshot-saver.now", .anchor = ipt::MenuAnchor::PowerToysSubmenu, .label = "Snapshot Now",
                          .submenu = "Snapshots",
                          .run = [this, &ctx] { Write(ctx, true); },
                          .update = hasDocument });
        ctx.Menus().Add({ .id = "snapshot-saver.open-folder", .anchor = ipt::MenuAnchor::PowerToysSubmenu,
                          .label = "Open Snapshot Folder", .submenu = "Snapshots",
                          .run = [this, &ctx] {
                              const std::string root = Root(ctx);
                              ctx.Platform().CreateFolder(root);
                              ctx.Platform().OpenFolder(root);
                          } });
        ctx.Menus().Add({ .id = "snapshot-saver.open-document", .anchor = ipt::MenuAnchor::PowerToysSubmenu,
                          .label = "Open This Document's Snapshots", .submenu = "Snapshots",
                          .run = [this, &ctx] {
                              const auto target = Current(ctx);
                              const std::string root = Root(ctx);
                              const bool has = target && !ctx.Platform().ListFolder(target->folder).empty();
                              ctx.Platform().CreateFolder(root);
                              ctx.Platform().OpenFolder(has ? target->folder : root);
                          },
                          .update = hasDocument });

        ctx.Bridge().Handle("snapshot-saver.writeNow", [this, &ctx](const nlohmann::json&) { return Write(ctx, true); });
        ctx.Bridge().Handle("snapshot-saver.state", [this, &ctx](const nlohmann::json&) { return StateJson(ctx); });
    }

    void Enable(ipt::ModuleContext& ctx) override {
        if (!document_) {
            ctx.Status().Error("Illustrator did not hand over the document suite; no snapshots can be written.");
            return;
        }
        // A copy that never finished (Illustrator stopped mid-write).
        ctx.Platform().RemoveFile(ctx.Platform().JoinPath(Root(ctx), kWritingName));
        ctx.Tasks().Every(kTickMs, [this, &ctx] { Tick(ctx); });
        ctx.Status().Ok();
    }

    void Disable(ipt::ModuleContext&) override {
        // The tick is a task and per-document state is core storage: the core
        // drops both. Nothing is left in documents.
    }

private:
    std::string Root(ipt::ModuleContext& ctx) const {
        return ctx.Platform().ExpandPath(ctx.Settings().Get<std::string>("folder", "{documents}/Illustrator PowerToys/Snapshots"));
    }

    std::optional<Target> Current(ipt::ModuleContext& ctx) const {
        if (!document_ || !ctx.Docs().HasActive()) return std::nullopt;
        Target t;
        t.name = ctx.Docs().ActiveName();
        ai::FilePath file;
        if (document_->GetDocumentFileSpecification(file) == kNoErr && !file.IsEmpty() && file.Exists(false)) {
            t.fullPath = file.GetFullPath().as_UTF8();
        }
        t.stem = snap::SanitizeStem(snap::StemOf(t.name));
        const std::string key = t.fullPath.empty() ? session_ : snap::PathKey(t.fullPath);
        t.folder = ctx.Platform().JoinPath(Root(ctx), snap::FolderName(t.stem, key));
        return t;
    }

    void OnChange(ipt::ModuleContext& ctx, const ipt::Notice& notice) {
        if (writing_ || notice.document == ipt::kNoDocument) return;
        DocState& st = ctx.Docs().State<DocState>(notice.document);
        const auto now = Clock::now();
        if (!st.changed && !st.hasBase) {
            st.base = now; // the interval starts with the first change
            st.hasBase = true;
        }
        st.changed = true;
        st.lastEdit = now;
    }

    bool Modified() const {
        AIBoolean modified = false;
        return document_ && document_->GetDocumentModified(&modified) == kNoErr && modified;
    }

    void Tick(ipt::ModuleContext& ctx) {
        const ipt::DocId id = ctx.Docs().Active();
        if (id == ipt::kNoDocument) return;
        DocState& st = ctx.Docs().State<DocState>(id);
        if (!st.changed) return; // the common case, decided without touching the disk
        const auto target = Current(ctx);
        if (!target) return;
        const auto& s = ctx.Settings();
        const auto now = Clock::now();
        snap::Inputs in;
        in.changed = st.changed;
        in.modified = Modified();
        in.untitled = target->fullPath.empty();
        in.includeUnsaved = s.Get<bool>("includeUnsaved", true);
        in.insideSnapshotFolder = !target->fullPath.empty() && StartsWithFolder(target->fullPath, Root(ctx));
        in.secondsSinceBase = st.hasBase ? std::chrono::duration<double>(now - st.base).count() : 0.0;
        in.secondsSinceEdit = std::chrono::duration<double>(now - st.lastEdit).count();
        in.intervalMinutes = s.Get<int>("intervalMinutes", 10);
        in.idleSeconds = s.Get<int>("idleSeconds", 5);
        in.lastSizeBytes = st.lastSize;
        in.skipLargerThanMB = s.Get<int>("skipLargerThanMB", 500);
        in.minFreeDiskMB = s.Get<int>("minFreeDiskMB", 1024);
        in.freeBytes = ctx.Platform().FreeSpace(Root(ctx));
        const snap::Decision decision = snap::Decide(in);

        if (decision != st.lastDecision) {
            st.lastDecision = decision;
            if (decision == snap::Decision::TooLarge || decision == snap::Decision::DiskFull ||
                decision == snap::Decision::InSnapshotFolder) {
                ctx.Log().Warn("not snapshotting " + target->name + ": " + snap::Describe(decision));
            }
            if (decision == snap::Decision::DiskFull) ctx.Status().Warning("Snapshots are paused: the disk is nearly full.");
        }
        if (decision == snap::Decision::NotModified) {
            st.changed = false; // saved: the file itself is the backup now
            st.hasBase = false;
        }
        if (decision == snap::Decision::Write) Write(ctx, false);
    }

    nlohmann::json Write(ipt::ModuleContext& ctx, bool manual) {
        auto target = Current(ctx);
        if (!target) {
            if (manual) ctx.Platform().Beep();
            return { { "written", false }, { "reason", "no document is open" } };
        }
        const std::string root = Root(ctx);
        if (!ctx.Platform().CreateFolder(target->folder)) {
            RetryLater(ctx);
            ctx.Log().Error("the snapshot folder cannot be made: " + target->folder);
            ctx.Status().Warning("Snapshots cannot be saved: the folder cannot be made. Check the Snapshot folder setting.");
            return { { "written", false }, { "reason", "the folder cannot be made" }, { "folder", target->folder } };
        }

        const snap::Stamp stamp = Now();
        std::string name = snap::FileName(target->stem, stamp);
        std::string path = ctx.Platform().JoinPath(target->folder, name);
        for (int n = 2; ctx.Platform().FileSize(path) && n < 100; ++n) {
            name = snap::FileName(target->stem, stamp, n);
            path = ctx.Platform().JoinPath(target->folder, name);
        }

        // Written under a short temporary name, then renamed: a half-written
        // file never carries a snapshot's name, and the SDK never sees a long
        // path.
        const std::string temp = ctx.Platform().JoinPath(root, kWritingName);
        ctx.Platform().RemoveFile(temp);
        const auto start = Clock::now();
        const bool wasModified = Modified();
        writing_ = true;
        const AIErr error = target->fullPath.empty() ? WriteUntitled(temp)
                                                     : document_->WriteDocumentWithOptions(
                                                           ai::FilePath(ai::UnicodeString::FromUTF8(temp)), kAINativeFileFormat,
                                                           kCopyOptions, nullptr, false, nullptr);
        // The export route marks an untitled document saved; it is not, and
        // closing it must still ask.
        const bool clearedByWrite = wasModified && !Modified();
        if (clearedByWrite) document_->SetDocumentModified(true);
        writing_ = false;
        if (target->fullPath.empty() && wasModified) KeepUnsaved(ctx, ctx.Docs().Active());
        const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        if (error || !ctx.Platform().FileSize(temp)) {
            RetryLater(ctx);
            ctx.Platform().RemoveFile(temp);
            ctx.Log().Error("the snapshot of " + target->name + " was not written (error " + std::to_string(error) + ")");
            ctx.Status().Warning("The last snapshot could not be written; the log has the details.");
            return { { "written", false }, { "reason", "the write failed" }, { "error", error } };
        }
        if (!ctx.Platform().RenameFile(temp, path)) {
            RetryLater(ctx);
            ctx.Platform().RemoveFile(temp);
            ctx.Log().Error("the snapshot could not be moved into place: " + path);
            return { { "written", false }, { "reason", "the snapshot could not be moved into place" } };
        }

        const auto size = ctx.Platform().FileSize(path);
        DocState& st = ctx.Docs().State<DocState>(ctx.Docs().Active());
        st.changed = false;
        st.hasBase = true;
        st.base = Clock::now();
        st.lastSize = size;
        st.lastDecision = snap::Decision::NotChanged;
        const auto pruned = Prune(ctx, *target);
        ctx.Log().Info("snapshot of " + target->name + (manual ? " (asked for)" : "") + " in " + std::to_string(static_cast<int>(ms)) +
                       " ms, " + std::to_string(size ? *size / 1024 : 0) + " KB: " + path +
                       (pruned ? ", " + std::to_string(pruned) + " old one(s) removed" : ""));
        ctx.Status().Ok();
        return { { "written", true }, { "path", path }, { "ms", ms }, { "bytes", size ? *size : 0 }, { "pruned", pruned },
                 { "modifiedBefore", wasModified }, { "restoredModified", clearedByWrite }, { "modifiedAfter", Modified() } };
    }

    // A write that failed (a folder on a drive that went away, a full disk) is
    // tried again an interval later, not at every tick.
    void RetryLater(ipt::ModuleContext& ctx) {
        DocState& st = ctx.Docs().State<DocState>(ctx.Docs().Active());
        st.base = Clock::now();
        st.hasBase = true;
    }

    // The export route can mark an untitled document saved a moment after it
    // returns; check again on the next idle ticks. The document has no file,
    // so nothing but this write could have saved it.
    void KeepUnsaved(ipt::ModuleContext& ctx, ipt::DocId id) {
        for (int ms : { 100, 500, 1500 }) {
            ctx.Tasks().After(ms, [this, &ctx, id] {
                if (ctx.Docs().Active() != id || Modified()) return;
                const auto target = Current(ctx);
                if (target && target->fullPath.empty()) document_->SetDocumentModified(true);
            });
        }
    }

    // A document never saved has no native format options yet, so the S5
    // write would ask for them in a dialog. The export action takes them as
    // parameters instead, with every dialog off.
    AIErr WriteUntitled(const std::string& path) {
        if (!actions_) return kBadParameterErr;
        AIActionParamValueRef params = nullptr;
        AIErr error = actions_->AINewActionParamValue(&params);
        if (error || !params) return error ? error : kBadParameterErr;
        error = actions_->AIActionSetStringUS(params, kAIExportDocumentNameKey, ai::UnicodeString::FromUTF8(path));
        if (!error) error = actions_->AIActionSetStringUS(params, kAIExportDocumentFormatKey, ai::UnicodeString(kAINativeFileFormat));
        if (!error) error = actions_->AIActionSetStringUS(params, kAIExportDocumentExtensionKey, ai::UnicodeString(kAINativeFileFormatExtension));
        if (!error) error = actions_->AIActionSetInteger(params, kAINativeVersionKey, kAIVersionLatest);
        if (!error) error = actions_->AIActionSetBoolean(params, kAINativePDFCompatibilityKey, true);
        if (!error) error = actions_->AIActionSetBoolean(params, kAINativeCompressionKey, true);
        if (!error) error = actions_->AIActionSetInteger(params, kAINativeEmbedProfileKey, 1);
        if (!error) error = actions_->AIActionSetInteger(params, kAINativeIncludeImagesKey, 0);
        if (!error) error = actions_->AIActionSetInteger(params, kAINativeEmbedAllFontsKey, 0);
        if (!error) error = actions_->AIActionSetBoolean(params, kAINativeSubsetFontsBelowKey, true);
        if (!error) error = actions_->AIActionSetInteger(params, kAINativeSubsetFontsRatioKey, 100);
        if (!error) error = actions_->PlayActionEvent(kAIExportDocumentAction, kDialogOff, params);
        actions_->AIDeleteActionParamValue(params);
        return error;
    }

    int Prune(ipt::ModuleContext& ctx, const Target& target) {
        std::vector<snap::FileInfo> files;
        for (const auto& e : ctx.Platform().ListFolder(target.folder)) {
            if (!e.folder) files.push_back({ e.name, e.modified });
        }
        int removed = 0;
        for (const auto& name : snap::ToPrune(std::move(files), target.stem, ctx.Settings().Get<int>("maxPerDocument", 20))) {
            if (ctx.Platform().RemoveFile(ctx.Platform().JoinPath(target.folder, name))) ++removed;
        }
        return removed;
    }

    nlohmann::json StateJson(ipt::ModuleContext& ctx) {
        nlohmann::json out{ { "folder", Root(ctx) }, { "session", session_ } };
        const auto target = Current(ctx);
        if (!target) return out;
        const DocState& st = ctx.Docs().State<DocState>(ctx.Docs().Active());
        nlohmann::json names = nlohmann::json::array();
        for (const auto& e : ctx.Platform().ListFolder(target->folder)) {
            if (!e.folder && snap::IsSnapshotOf(e.name, target->stem)) names.push_back(e.name);
        }
        out["document"] = target->name;
        out["untitled"] = target->fullPath.empty();
        out["documentFolder"] = target->folder;
        out["snapshots"] = names;
        out["changed"] = st.changed;
        out["modified"] = Modified();
        out["decision"] = snap::Describe(st.lastDecision);
        return out;
    }

    AIDocumentSuite* document_ = nullptr;
    AIActionManagerSuite* actions_ = nullptr;
    std::string session_;
    bool writing_ = false;
};

} // namespace

IPT_REGISTER_MODULE(SnapshotSaverModule, "snapshot-saver")
