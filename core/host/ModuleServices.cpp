#include "host/ModuleServices.h"

#include "host/Plugin.h"

#include "lib/Files.h"

#include "platform/Clipboard.h"
#include "platform/OwnWindows.h"
#include "platform/Paths.h"

namespace ipt::host {

ModuleServices::ModuleServices(Plugin& plugin, const ModuleInfo& info)
    : info_(info),
      state_(plugin, info.id),
      log_(plugin, info.id),
      status_(plugin, info.id),
      menus_(plugin, info.id),
      notifiers_(plugin, info.id),
      tasks_(plugin, info.id),
      edits_(plugin, info.id),
      docs_(plugin, info.id),
      bridge_(plugin, info.id),
      host_(plugin),
      platform_(plugin),
      input_(plugin, info.id),
      context_(ModuleContext::Services{ &info_, &settings_, &state_, &log_, &status_, &menus_, &notifiers_, &tasks_,
                                        &edits_, &docs_, &bridge_, &host_, &platform_, &input_ }) {}

bool ModuleServices::InputImpl::OnWheel(WheelHandler handler) { return p_.Inputs().AddWheel(id_, std::move(handler)); }
bool ModuleServices::InputImpl::OnPointerDown(PointerHandler handler) { return p_.Inputs().AddPointer(id_, std::move(handler)); }
bool ModuleServices::InputImpl::Active() const { return p_.Inputs().Active(); }

Json ModuleServices::StateImpl::Read(std::string_view key) const { return p_.StateGet(id_, key); }
void ModuleServices::StateImpl::Write(std::string_view key, Json value) { p_.StateSet(id_, key, std::move(value)); }
void ModuleServices::StateImpl::Erase(std::string_view key) { p_.StateErase(id_, key); }

void ModuleServices::LogImpl::Write(LogLevel level, std::string_view message) { p_.Log(level, id_, message); }

void ModuleServices::StatusImpl::Set(StatusLevel level, std::string message) { p_.SetStatus(id_, level, std::move(message)); }

bool ModuleServices::MenusImpl::Add(MenuItemSpec item) { return p_.AddMenu(id_, item); }
bool ModuleServices::MenusImpl::RunItem(const std::string& id) { return p_.RunMenuItem(id); }

bool ModuleServices::NotifiersImpl::Subscribe(std::string_view name, std::function<void(const Notice&)> handler) {
    return p_.Subscribe(id_, name, std::move(handler));
}

TaskId ModuleServices::TasksImpl::Defer(std::function<void()> fn) { return p_.Defer(id_, std::move(fn)); }
TaskId ModuleServices::TasksImpl::After(int ms, std::function<void()> fn) { return p_.After(id_, ms, std::move(fn)); }
TaskId ModuleServices::TasksImpl::Debounce(std::string key, int ms, std::function<void()> fn) {
    return p_.Debounce(id_, std::move(key), ms, std::move(fn));
}
TaskId ModuleServices::TasksImpl::Every(int ms, std::function<void()> fn) { return p_.Every(id_, ms, std::move(fn)); }
void ModuleServices::TasksImpl::Soon(int ms, std::function<void()> fn) { p_.Soon(id_, ms, std::move(fn)); }
void ModuleServices::TasksImpl::Cancel(TaskId id) { p_.Cancel(id); }

bool ModuleServices::EditsImpl::Run(std::string label, std::function<void()> fn, UndoMode mode) {
    return p_.Edits().Run(id_, label, fn, mode);
}
TaskId ModuleServices::EditsImpl::Defer(std::string label, std::function<void()> fn, UndoMode mode) {
    return p_.Edits().Defer(id_, std::move(label), std::move(fn), mode);
}
bool ModuleServices::EditsImpl::RunDuringWrite(std::function<void()> fn) { return p_.Edits().RunDuringWrite(id_, fn); }

bool ModuleServices::DocsImpl::HasActive() const { return p_.Docs().Active() != kNoDocument; }
DocId ModuleServices::DocsImpl::Active() const { return p_.Docs().Active(); }
std::string ModuleServices::DocsImpl::ActiveName() const { return p_.Docs().Name(p_.Docs().Active()); }
std::vector<DocInfo> ModuleServices::DocsImpl::All() const { return p_.Docs().All(); }
DocId ModuleServices::DocsImpl::IdOf(void* handle) { return p_.Docs().IdOf(handle); }
void* ModuleServices::DocsImpl::HandleOf(DocId id) const { return p_.Docs().HandleOf(id); }
std::any& ModuleServices::DocsImpl::Slot(DocId id) { return p_.Docs().Slot(id_, id); }
bool ModuleServices::DocsImpl::MarkDecorative(void* layer) {
    return p_.Docs().MarkDecorative(static_cast<AILayerHandle>(layer), id_);
}
bool ModuleServices::DocsImpl::IsDecorative(void* layer, std::string* owner) const {
    return p_.Docs().IsDecorative(static_cast<AILayerHandle>(layer), owner);
}
bool ModuleServices::DocsImpl::ClearDecorative(void* layer) {
    return p_.Docs().ClearDecorative(static_cast<AILayerHandle>(layer));
}
bool ModuleServices::DocsImpl::RecolorLayer(void* layer, std::uint16_t red, std::uint16_t green, std::uint16_t blue) {
    AIRGBColor color;
    color.red = red;
    color.green = green;
    color.blue = blue;
    return p_.Docs().RecolorLayer(static_cast<AILayerHandle>(layer), id_, color);
}
bool ModuleServices::DocsImpl::RestoreLayerColor(void* layer) {
    return p_.Docs().RestoreLayerColor(static_cast<AILayerHandle>(layer));
}
bool ModuleServices::DocsImpl::IsLayerRecolored(void* layer, std::string* owner) const {
    return p_.Docs().IsLayerRecolored(static_cast<AILayerHandle>(layer), owner);
}

bool ModuleServices::BridgeImpl::Handle(std::string method, Handler handler, Json shape, MethodOptions options) {
    return p_.AddMethod(id_, std::move(method), std::move(handler), std::move(shape), options);
}
void ModuleServices::BridgeImpl::Emit(std::string topic, Json payload) { p_.Emit(id_, topic, std::move(payload)); }
bool ModuleServices::BridgeImpl::OpenWindow(const std::string& window, std::string* error) {
    std::string why;
    const bool ok = p_.OpenWindow(window, why);
    if (!ok && error) *error = why;
    return ok;
}

bool ModuleServices::BridgeImpl::OpenSettings(const std::string& page, std::string* error) {
    std::string why;
    const bool ok = p_.OpenSettings(page, why);
    if (!ok && error) *error = why;
    return ok;
}

const void* ModuleServices::HostImpl::Suite(const char* name, int version) { return p_.Suite(name, version); }
std::string ModuleServices::HostImpl::Version() const { return p_.HostVersionString(); }
int ModuleServices::HostImpl::MajorVersion() const { return p_.HostMajor(); }
void* ModuleServices::HostImpl::PluginRef() const { return p_.Self(); }

std::string ModuleServices::PlatformImpl::FolderPath(Folder folder) const { return p_.FolderPath(folder); }
bool ModuleServices::PlatformImpl::OpenFolder(const std::string& path) { return platform::OpenFolder(path); }
bool ModuleServices::PlatformImpl::CreateFolder(const std::string& path) { return files::CreateDirectories(path); }
bool ModuleServices::PlatformImpl::AppendText(const std::string& path, std::string_view text) {
    return files::Append(path, text);
}
bool ModuleServices::PlatformImpl::SetClipboardText(const std::string& text) { return platform::SetClipboardText(text); }
void ModuleServices::PlatformImpl::Beep() { platform::Beep(); }
std::vector<FileEntry> ModuleServices::PlatformImpl::ListFolder(const std::string& path) const {
    std::vector<FileEntry> out;
    for (auto& e : files::ListEntries(path)) {
        out.push_back(FileEntry{ std::move(e.name), e.directory, static_cast<std::uint64_t>(e.size), e.modified });
    }
    return out;
}
bool ModuleServices::PlatformImpl::RemoveFile(const std::string& path) {
    return !files::IsDirectory(path) && files::Remove(path);
}
bool ModuleServices::PlatformImpl::RenameFile(const std::string& from, const std::string& to) { return files::Rename(from, to); }
std::optional<std::uint64_t> ModuleServices::PlatformImpl::FileSize(const std::string& path) const {
    const auto size = files::Size(path);
    return size ? std::optional<std::uint64_t>(static_cast<std::uint64_t>(*size)) : std::nullopt;
}
std::optional<std::uint64_t> ModuleServices::PlatformImpl::FreeSpace(const std::string& path) const {
    const auto free = files::FreeSpace(path);
    return free ? std::optional<std::uint64_t>(static_cast<std::uint64_t>(*free)) : std::nullopt;
}
std::string ModuleServices::PlatformImpl::ExpandPath(std::string_view value) const { return p_.ExpandPath(value); }
bool ModuleServices::PlatformImpl::ShowOwnWindow(const std::string& title, bool show) {
    return platform::ShowOwnWindow(title, show, p_.AppWindow());
}
bool ModuleServices::PlatformImpl::OwnWindowOpen(const std::string& title) const { return platform::OwnWindowOpen(title); }
bool ModuleServices::PlatformImpl::OwnWindowVisible(const std::string& title) const { return platform::OwnWindowVisible(title); }
std::string ModuleServices::PlatformImpl::JoinPath(std::string_view folder, std::string_view name) const {
    return files::Join(folder, name);
}

} // namespace ipt::host
