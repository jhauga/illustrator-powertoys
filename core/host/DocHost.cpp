#include "host/DocHost.h"

#include "IAIUnicodeString.h"

#include <cstdlib>
#include <set>

namespace ipt::host {

namespace {
constexpr const char* kDecorativeKey = "ipt.decorative";
constexpr const char* kOwnerKey = "ipt.owner";
// A recolored layer: who recolored it, its own color, and the color set.
constexpr const char* kColorOwnerKey = "ipt.colorOwner";
constexpr const char* kColorOriginalKey = "ipt.colorOriginal";
constexpr const char* kColorAppliedKey = "ipt.colorApplied";

std::string ColorText(const AIRGBColor& c) {
    return std::to_string(c.red) + "," + std::to_string(c.green) + "," + std::to_string(c.blue);
}

// "r,g,b" as ColorText writes it.
bool ParseColor(const char* text, AIRGBColor& out) {
    if (!text) return false;
    unsigned long v[3] = { 0, 0, 0 };
    const char* p = text;
    for (int i = 0; i < 3; ++i) {
        char* end = nullptr;
        v[i] = std::strtoul(p, &end, 10);
        if (end == p || v[i] > 65535 || (i < 2 && *end != ',') || (i == 2 && *end != '\0')) return false;
        p = end + 1;
    }
    out.red = static_cast<ai::uint16>(v[0]);
    out.green = static_cast<ai::uint16>(v[1]);
    out.blue = static_cast<ai::uint16>(v[2]);
    return true;
}
} // namespace

void DocHost::Init(AIDocumentSuite* document, AIDocumentListSuite* list, AILayerSuite* layer, AIArtSuite* art,
                   AIDictionarySuite* dictionary) {
    document_ = document;
    list_ = list;
    layer_ = layer;
    art_ = art;
    dictionary_ = dictionary;
}

std::vector<DocId> DocHost::Refresh() {
    std::set<void*> open;
    ai::int32 count = 0;
    if (list_ && list_->Count(&count) == kNoErr) {
        for (ai::int32 i = 0; i < count; ++i) {
            AIDocumentHandle handle = nullptr;
            if (list_->GetNthDocument(&handle, i) == kNoErr && handle) {
                open.insert(handle);
                IdOf(handle);
            }
        }
    }
    std::vector<DocId> closed;
    for (auto it = ids_.begin(); it != ids_.end();) {
        if (open.count(it->first)) {
            ++it;
            continue;
        }
        const DocId id = it->second;
        closed.push_back(id);
        handles_.erase(id);
        for (auto s = slots_.begin(); s != slots_.end();) {
            if (s->first.second == id) s = slots_.erase(s);
            else ++s;
        }
        it = ids_.erase(it);
    }
    return closed;
}

DocId DocHost::Active() {
    if (!document_) return kNoDocument;
    AIDocumentHandle handle = nullptr;
    if (document_->GetDocument(&handle) != kNoErr || !handle) return kNoDocument;
    return IdOf(handle);
}

std::string DocHost::Name(DocId id) const {
    void* handle = HandleOf(id);
    if (!handle || !document_) return {};
    ai::UnicodeString name;
    if (document_->GetDocumentFileNameFromHandle(static_cast<AIDocumentHandle>(handle), name) != kNoErr) return {};
    return name.as_UTF8();
}

std::vector<DocInfo> DocHost::All() {
    Refresh();
    std::vector<DocInfo> out;
    for (const auto& [id, handle] : handles_) out.push_back({ id, Name(id), handle });
    return out;
}

DocId DocHost::IdOf(void* handle) {
    if (!handle) return kNoDocument;
    if (const auto it = ids_.find(handle); it != ids_.end()) return it->second;
    const DocId id = next_++;
    ids_[handle] = id;
    handles_[id] = handle;
    return id;
}

void* DocHost::HandleOf(DocId id) const {
    const auto it = handles_.find(id);
    return it != handles_.end() ? it->second : nullptr;
}

std::any& DocHost::Slot(const std::string& owner, DocId id) { return slots_[{ owner, id }]; }

void DocHost::ClearOwner(const std::string& owner) {
    for (auto it = slots_.begin(); it != slots_.end();) {
        if (it->first.first == owner) it = slots_.erase(it);
        else ++it;
    }
}

AIArtHandle DocHost::LayerGroup(AILayerHandle layer) const {
    AIArtHandle group = nullptr;
    if (!layer || !art_ || art_->GetFirstArtOfLayer(layer, &group) != kNoErr) return nullptr;
    return group;
}

bool DocHost::MarkDecorative(AILayerHandle layer, const std::string& owner) {
    AIArtHandle group = LayerGroup(layer);
    AIDictionaryRef dict = nullptr;
    if (!group || !dictionary_ || art_->GetDictionary(group, &dict) != kNoErr || !dict) return false;
    AIErr error = dictionary_->SetBooleanEntry(dict, dictionary_->Key(kDecorativeKey), true);
    if (!error) error = dictionary_->SetStringEntry(dict, dictionary_->Key(kOwnerKey), owner.c_str());
    dictionary_->Release(dict);
    return error == kNoErr;
}

bool DocHost::IsDecorative(AILayerHandle layer, std::string* owner) const {
    AIArtHandle group = LayerGroup(layer);
    if (!group || !dictionary_ || !art_->HasDictionary(group) || art_->IsDictionaryEmpty(group)) return false;
    AIDictionaryRef dict = nullptr;
    if (art_->GetDictionary(group, &dict) != kNoErr || !dict) return false;
    AIBoolean decorative = false;
    const AIDictKey key = dictionary_->Key(kDecorativeKey);
    if (dictionary_->IsKnown(dict, key)) dictionary_->GetBooleanEntry(dict, key, &decorative);
    if (decorative && owner) {
        owner->clear();
        const char* text = nullptr;
        const AIDictKey ownerKey = dictionary_->Key(kOwnerKey);
        if (dictionary_->IsKnown(dict, ownerKey) && dictionary_->GetStringEntry(dict, ownerKey, &text) == kNoErr && text) {
            *owner = text;
        }
    }
    dictionary_->Release(dict);
    return decorative;
}

bool DocHost::ClearDecorative(AILayerHandle layer) {
    AIArtHandle group = LayerGroup(layer);
    if (!group || !dictionary_ || !art_->HasDictionary(group)) return false;
    AIDictionaryRef dict = nullptr;
    if (art_->GetDictionary(group, &dict) != kNoErr || !dict) return false;
    for (const char* name : { kDecorativeKey, kOwnerKey }) {
        const AIDictKey key = dictionary_->Key(name);
        if (dictionary_->IsKnown(dict, key)) dictionary_->DeleteEntry(dict, key);
    }
    dictionary_->Release(dict);
    return true;
}

bool DocHost::IsLayerRecolored(AILayerHandle layer, std::string* owner) const {
    AIArtHandle group = LayerGroup(layer);
    if (!group || !dictionary_ || !art_->HasDictionary(group) || art_->IsDictionaryEmpty(group)) return false;
    AIDictionaryRef dict = nullptr;
    if (art_->GetDictionary(group, &dict) != kNoErr || !dict) return false;
    const AIDictKey key = dictionary_->Key(kColorOwnerKey);
    const char* text = nullptr;
    const bool recolored = dictionary_->IsKnown(dict, key) && dictionary_->GetStringEntry(dict, key, &text) == kNoErr && text;
    if (recolored && owner) *owner = text;
    dictionary_->Release(dict);
    return recolored;
}

bool DocHost::RecolorLayer(AILayerHandle layer, const std::string& owner, AIRGBColor color) {
    AIArtHandle group = LayerGroup(layer);
    AIDictionaryRef dict = nullptr;
    if (!group || !layer_ || !dictionary_ || art_->GetDictionary(group, &dict) != kNoErr || !dict) return false;
    AIRGBColor current;
    layer_->GetLayerColor(layer, &current);
    const AIDictKey ownerKey = dictionary_->Key(kColorOwnerKey);
    const AIDictKey originalKey = dictionary_->Key(kColorOriginalKey);
    const AIDictKey appliedKey = dictionary_->Key(kColorAppliedKey);
    AIRGBColor applied;
    const char* text = nullptr;
    const bool known = dictionary_->IsKnown(dict, ownerKey) && dictionary_->IsKnown(dict, appliedKey) &&
                       dictionary_->GetStringEntry(dict, appliedKey, &text) == kNoErr && ParseColor(text, applied);
    AIErr error = kNoErr;
    // First time, or the person picked a color since: that is the layer's own.
    if (!known || !(current == applied)) error = dictionary_->SetStringEntry(dict, originalKey, ColorText(current).c_str());
    if (!error) error = dictionary_->SetStringEntry(dict, ownerKey, owner.c_str());
    if (!error) error = dictionary_->SetStringEntry(dict, appliedKey, ColorText(color).c_str());
    dictionary_->Release(dict);
    if (!error) error = layer_->SetLayerColor(layer, color);
    return error == kNoErr;
}

bool DocHost::RestoreLayerColor(AILayerHandle layer) {
    AIArtHandle group = LayerGroup(layer);
    if (!group || !layer_ || !dictionary_ || !art_->HasDictionary(group)) return false;
    AIDictionaryRef dict = nullptr;
    if (art_->GetDictionary(group, &dict) != kNoErr || !dict) return false;
    const AIDictKey originalKey = dictionary_->Key(kColorOriginalKey);
    const char* text = nullptr;
    AIRGBColor original;
    const bool has = dictionary_->IsKnown(dict, originalKey) && dictionary_->GetStringEntry(dict, originalKey, &text) == kNoErr &&
                     ParseColor(text, original);
    for (const char* name : { kColorOwnerKey, kColorOriginalKey, kColorAppliedKey }) {
        const AIDictKey key = dictionary_->Key(name);
        if (dictionary_->IsKnown(dict, key)) dictionary_->DeleteEntry(dict, key);
    }
    dictionary_->Release(dict);
    if (has) layer_->SetLayerColor(layer, original);
    return has;
}

bool DocHost::NeedsTidy(const std::function<bool(const std::string& owner)>& keep) const {
    if (!layer_ || !art_ || !document_) return false;
    AIDocumentHandle doc = nullptr;
    if (document_->GetDocument(&doc) != kNoErr || !doc) return false;
    ai::int32 count = 0;
    layer_->CountLayers(&count);
    for (ai::int32 i = 0; i < count; ++i) {
        AILayerHandle layer = nullptr;
        std::string owner;
        if (layer_->GetNthLayer(i, &layer) != kNoErr || !layer) continue;
        if (IsDecorative(layer, &owner) && !keep(owner)) return true;
        owner.clear();
        if (IsLayerRecolored(layer, &owner) && !keep(owner)) return true;
    }
    return false;
}

DocHost::Tidy DocHost::RemoveDecorative(const std::function<bool(const std::string& owner)>& keep) {
    Tidy tidy;
    if (!layer_ || !art_ || !document_) return tidy;
    AIDocumentHandle doc = nullptr;
    if (document_->GetDocument(&doc) != kNoErr || !doc) return tidy;
    // Collected first: deleting while walking would shift the indexes.
    std::vector<AILayerHandle> drop;
    ai::int32 count = 0;
    layer_->CountLayers(&count);
    for (ai::int32 i = 0; i < count; ++i) {
        AILayerHandle layer = nullptr;
        std::string owner;
        if (layer_->GetNthLayer(i, &layer) != kNoErr || !layer) continue;
        if (IsLayerRecolored(layer, &owner) && !keep(owner) && RestoreLayerColor(layer)) ++tidy.recolored;
        owner.clear();
        if (IsDecorative(layer, &owner) && !keep(owner)) drop.push_back(layer);
    }
    for (AILayerHandle layer : drop) {
        AIArtHandle group = LayerGroup(layer);
        AIArtHandle child = nullptr;
        if (group) art_->GetArtFirstChild(group, &child);
        ai::int32 layers = 0;
        layer_->CountLayers(&layers);
        // A decorative layer is often locked and hidden: free it first.
        layer_->SetLayerEditable(layer, true);
        if (!child && layers > 1 && layer_->DeleteLayer(layer) == kNoErr) {
            ++tidy.removed;
        } else if (ClearDecorative(layer)) {
            // It holds art, or it is the only layer: it stays, as an ordinary layer.
            layer_->SetLayerVisible(layer, true);
            layer_->SetLayerPrinted(layer, true);
            ++tidy.adopted;
        }
    }
    return tidy;
}

} // namespace ipt::host
