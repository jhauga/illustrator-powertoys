// What a notifier subscriber receives, and the notifier names modules use.
#pragma once

#include <ipt/Docs.h>

#include <functional>
#include <string_view>

namespace ipt {

struct Notice {
    // One of the names in ipt::notifiers.
    std::string_view name;
    // The active document when the notice arrived, or kNoDocument.
    DocId document = kNoDocument;
    // True for notices caused by this module's own edits through
    // ctx.Edits(), so it can ignore its own echoes. Another module's edits
    // are changes like the person's.
    bool selfInflicted = false;
    // True while Illustrator is undoing or redoing.
    bool duringUndo = false;
    // The SDK's notifyData for this notifier, when it has any.
    const void* data = nullptr;
};

// The SDK's notifier strings, so module code needs no SDK header to name them.
namespace notifiers {
inline constexpr const char* ArtSelectionChanged = "AI Art Selection Changed Notifier";
inline constexpr const char* ArtPropertiesChanged = "AI Art Properties Changed Notifier";
inline constexpr const char* DocumentChanged = "AI Document Changed Notifier";
inline constexpr const char* DocumentOpened = "AI Document Opened Notifier";
inline constexpr const char* DocumentNew = "AI Document New Notifier";
inline constexpr const char* DocumentAboutToClose = "AI Document About To Close Notifier";
inline constexpr const char* DocumentClosed = "AI Document Closed Notifier";
inline constexpr const char* DocumentSaved = "AI Document Saved Notifier";
inline constexpr const char* DocumentWritePreprocess = "AI Document Write Preprocess Notifier";
inline constexpr const char* DocumentWritePostprocess = "AI Document Write Postprocess Notifier";
inline constexpr const char* LayerSet = "AI Layer Set Notifier";
inline constexpr const char* LayerDeletion = "AI Layer Deletion Notifier";
inline constexpr const char* LayerOptions = "AI Layer Options Notifier";
inline constexpr const char* LayerListChanged = "AI Edit Layer List Changed Notifier";
inline constexpr const char* SwatchListChanged = "AI Swatch List Changed Notifier";
inline constexpr const char* ApplicationStarted = "AI Application Started Notifier";
inline constexpr const char* ApplicationActivated = "AI Application Activated Notifier";
inline constexpr const char* ApplicationShutdown = "AI Application Shutdown Notifier";
inline constexpr const char* BeforeUndo = "AI Command Notifier: Before Undo";
inline constexpr const char* AfterUndo = "AI Command Notifier: After Undo";
inline constexpr const char* BeforeRedo = "AI Command Notifier: Before Redo";
inline constexpr const char* AfterRedo = "AI Command Notifier: After Redo";
} // namespace notifiers

class Notifiers {
public:
    virtual ~Notifiers() = default;
    // Only during Register: the SDK accepts new notifiers only at startup.
    // The handler runs only while the module is enabled. It notes what
    // happened and schedules the rest (ctx.Tasks().Debounce): it never
    // reads or edits the document. Document notifiers also come while
    // Illustrator is still making a new document, and reading its layers
    // then made a fault in Illustrator's scripting far more likely.
    virtual bool Subscribe(std::string_view name, std::function<void(const Notice&)> handler) = 0;
};

} // namespace ipt
