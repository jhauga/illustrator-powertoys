// Open documents: the active one, session-stable ids, per-document storage
// that is cleared when the document closes, and decorative layers.
#pragma once

#include <any>
#include <cstdint>
#include <string>
#include <vector>

namespace ipt {

using DocId = std::uint64_t;
inline constexpr DocId kNoDocument = 0;

struct DocInfo {
    DocId id = kNoDocument;
    std::string name;       // "Untitled-1" or the file name, UTF-8
    void* handle = nullptr; // the SDK's AIDocumentHandle
};

class Docs {
public:
    virtual ~Docs() = default;
    virtual bool HasActive() const = 0;
    virtual DocId Active() const = 0;
    virtual std::string ActiveName() const = 0;
    virtual std::vector<DocInfo> All() const = 0;
    // The id for an AIDocumentHandle, assigned on first sight.
    virtual DocId IdOf(void* handle) = 0;
    virtual void* HandleOf(DocId id) const = 0;
    // This module's storage for one document; empty until first used.
    virtual std::any& Slot(DocId id) = 0;

    // Decorative layers: top-level layers a module adds that the person did
    // not make (an end marker, say). The core tags them in the layer's art
    // dictionary with ipt.decorative and the module's id, the Custom Layers
    // Panel hides them, and when a document opens while their module is off,
    // the core removes them (an empty one) or untags them (one holding art).
    // layer is the SDK's AILayerHandle, in the active document.
    virtual bool MarkDecorative(void* layer) = 0;
    // True for a tagged layer; owner gets the id of the module that tagged it.
    virtual bool IsDecorative(void* layer, std::string* owner = nullptr) const = 0;
    // Removes the tags, as when a decorative layer receives art and becomes
    // the person's own.
    virtual bool ClearDecorative(void* layer) = 0;

    // Layer colors a module sets for a purpose of its own (a highlight),
    // in 16-bit channels as Illustrator keeps them. The layer's own color is
    // kept in its dictionary: when the person has changed the color since
    // the module last set it, their color becomes the one kept. The core
    // puts the kept color back when a document opens or comes forward while
    // the module is off.
    virtual bool RecolorLayer(void* layer, std::uint16_t red, std::uint16_t green, std::uint16_t blue) = 0;
    // Puts the layer's own color back and forgets it.
    virtual bool RestoreLayerColor(void* layer) = 0;
    virtual bool IsLayerRecolored(void* layer, std::string* owner = nullptr) const = 0;

    // Per-document state of type T, created with T{} on first use.
    template <typename T>
    T& State(DocId id) {
        std::any& slot = Slot(id);
        if (!std::any_cast<T>(&slot)) slot = T{};
        return *std::any_cast<T>(&slot);
    }
};

} // namespace ipt
