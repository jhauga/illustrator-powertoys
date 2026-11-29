// Open documents: session-stable ids for AIDocumentHandles, the active
// document, per-module, per-document storage cleared when a document
// closes, and the decorative-layer tags (ipt/Docs.h).
#pragma once

#include <ipt/Docs.h>

#include "AIArt.h"
#include "AIDictionary.h"
#include "AIDocument.h"
#include "AIDocumentList.h"
#include "AILayer.h"

#include <any>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace ipt::host {

class DocHost {
public:
    void Init(AIDocumentSuite* document, AIDocumentListSuite* list, AILayerSuite* layer, AIArtSuite* art,
              AIDictionarySuite* dictionary);

    // Re-reads the document list: new documents get ids, closed ones lose
    // theirs and their storage. Returns the ids that closed.
    std::vector<DocId> Refresh();

    DocId Active();
    std::string Name(DocId id) const;
    std::vector<DocInfo> All();
    DocId IdOf(void* handle);
    void* HandleOf(DocId id) const;
    std::any& Slot(const std::string& owner, DocId id);
    // A module stopped: its storage goes.
    void ClearOwner(const std::string& owner);

    bool MarkDecorative(AILayerHandle layer, const std::string& owner);
    bool IsDecorative(AILayerHandle layer, std::string* owner) const;
    bool ClearDecorative(AILayerHandle layer);
    bool RecolorLayer(AILayerHandle layer, const std::string& owner, AIRGBColor color);
    bool RestoreLayerColor(AILayerHandle layer);
    bool IsLayerRecolored(AILayerHandle layer, std::string* owner) const;

    struct Tidy {
        int removed = 0;   // empty decorative layers deleted
        int adopted = 0;   // decorative layers holding art, untagged
        int recolored = 0; // layer colors put back
    };
    // In the active document: every decorative layer and recolored layer
    // whose owner is not kept. Run it as a Silent deferred edit, which
    // keeps a clean document clean.
    Tidy RemoveDecorative(const std::function<bool(const std::string& owner)>& keep);
    // Whether RemoveDecorative would do anything; reads only.
    bool NeedsTidy(const std::function<bool(const std::string& owner)>& keep) const;

private:
    AIArtHandle LayerGroup(AILayerHandle layer) const;

    AIDocumentSuite* document_ = nullptr;
    AIDocumentListSuite* list_ = nullptr;
    AILayerSuite* layer_ = nullptr;
    AIArtSuite* art_ = nullptr;
    AIDictionarySuite* dictionary_ = nullptr;
    std::map<void*, DocId> ids_;
    std::map<DocId, void*> handles_;
    DocId next_ = 1;
    std::map<std::pair<std::string, DocId>, std::any> slots_;
};

} // namespace ipt::host
