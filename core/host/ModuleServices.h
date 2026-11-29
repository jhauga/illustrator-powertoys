// The services behind one module's ModuleContext, each bound to the module's
// id so the core can route, guard and clean up after it.
#pragma once

#include <ipt/ModuleContext.h>

#include <string>

namespace ipt::host {

class Plugin;

class ModuleServices {
public:
    ModuleServices(Plugin& plugin, const ModuleInfo& info);
    ModuleServices(const ModuleServices&) = delete;
    ModuleServices& operator=(const ModuleServices&) = delete;

    ModuleContext& Context() { return context_; }
    void SetSettings(const Json& values) { settings_ = Settings(values); }
    const Settings& CurrentSettings() const { return settings_; }

private:
    class StateImpl : public StateSlice {
    public:
        StateImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        Json Read(std::string_view key) const override;
        void Write(std::string_view key, Json value) override;
        void Erase(std::string_view key) override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class LogImpl : public ModuleLog {
    public:
        LogImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        void Write(LogLevel level, std::string_view message) override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class StatusImpl : public ModuleStatus {
    public:
        StatusImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        void Set(StatusLevel level, std::string message) override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class MenusImpl : public Menus {
    public:
        MenusImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        bool Add(MenuItemSpec item) override;
        bool RunItem(const std::string& id) override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class NotifiersImpl : public Notifiers {
    public:
        NotifiersImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        bool Subscribe(std::string_view name, std::function<void(const Notice&)> handler) override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class TasksImpl : public Tasks {
    public:
        TasksImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        TaskId Defer(std::function<void()> fn) override;
        TaskId After(int milliseconds, std::function<void()> fn) override;
        TaskId Debounce(std::string key, int milliseconds, std::function<void()> fn) override;
        TaskId Every(int milliseconds, std::function<void()> fn) override;
        void Soon(int milliseconds, std::function<void()> fn) override;
        void Cancel(TaskId id) override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class EditsImpl : public Edits {
    public:
        EditsImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        bool Run(std::string label, std::function<void()> fn, UndoMode mode) override;
        TaskId Defer(std::string label, std::function<void()> fn, UndoMode mode) override;
        bool RunDuringWrite(std::function<void()> fn) override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class DocsImpl : public Docs {
    public:
        DocsImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        bool HasActive() const override;
        DocId Active() const override;
        std::string ActiveName() const override;
        std::vector<DocInfo> All() const override;
        DocId IdOf(void* handle) override;
        void* HandleOf(DocId id) const override;
        std::any& Slot(DocId id) override;
        bool MarkDecorative(void* layer) override;
        bool IsDecorative(void* layer, std::string* owner) const override;
        bool ClearDecorative(void* layer) override;
        bool RecolorLayer(void* layer, std::uint16_t red, std::uint16_t green, std::uint16_t blue) override;
        bool RestoreLayerColor(void* layer) override;
        bool IsLayerRecolored(void* layer, std::string* owner) const override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class BridgeImpl : public Bridge {
    public:
        BridgeImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        bool Handle(std::string method, Handler handler, Json shape, MethodOptions options) override;
        void Emit(std::string topic, Json payload) override;
        bool OpenWindow(const std::string& window, std::string* error) override;
        bool OpenSettings(const std::string& page, std::string* error) override;
    private:
        Plugin& p_;
        const std::string& id_;
    };
    class HostImpl : public Host {
    public:
        explicit HostImpl(Plugin& p) : p_(p) {}
        const void* Suite(const char* name, int version) override;
        std::string Version() const override;
        int MajorVersion() const override;
        void* PluginRef() const override;
    private:
        Plugin& p_;
    };
    class PlatformImpl : public Platform {
    public:
        explicit PlatformImpl(Plugin& p) : p_(p) {}
        std::string FolderPath(Folder folder) const override;
        bool OpenFolder(const std::string& path) override;
        bool CreateFolder(const std::string& path) override;
        bool AppendText(const std::string& path, std::string_view text) override;
        bool SetClipboardText(const std::string& text) override;
        void Beep() override;
        std::vector<FileEntry> ListFolder(const std::string& path) const override;
        bool RemoveFile(const std::string& path) override;
        bool RenameFile(const std::string& from, const std::string& to) override;
        std::optional<std::uint64_t> FileSize(const std::string& path) const override;
        std::optional<std::uint64_t> FreeSpace(const std::string& path) const override;
        std::string ExpandPath(std::string_view value) const override;
        bool ShowOwnWindow(const std::string& title, bool show) override;
        bool OwnWindowOpen(const std::string& title) const override;
        bool OwnWindowVisible(const std::string& title) const override;
        std::string JoinPath(std::string_view folder, std::string_view name) const override;
    private:
        Plugin& p_;
    };

    class InputImpl : public Input {
    public:
        InputImpl(Plugin& p, const std::string& id) : p_(p), id_(id) {}
        bool OnWheel(WheelHandler handler) override;
        bool OnPointerDown(PointerHandler handler) override;
        bool Active() const override;
    private:
        Plugin& p_;
        const std::string& id_;
    };

    const ModuleInfo& info_;
    Settings settings_;
    StateImpl state_;
    LogImpl log_;
    StatusImpl status_;
    MenusImpl menus_;
    NotifiersImpl notifiers_;
    TasksImpl tasks_;
    EditsImpl edits_;
    DocsImpl docs_;
    BridgeImpl bridge_;
    HostImpl host_;
    PlatformImpl platform_;
    InputImpl input_;
    ModuleContext context_;
};

} // namespace ipt::host
