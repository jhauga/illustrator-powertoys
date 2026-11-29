// What differs between Windows and macOS, for modules.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ipt {

enum class Folder { Settings, Logs, Documents, Snapshots };

struct FileEntry {
    std::string name; // UTF-8, without the folder
    bool folder = false;
    std::uint64_t size = 0;
    std::int64_t modified = 0; // file time: compare, do not read as a date
};

class Platform {
public:
    virtual ~Platform() = default;
    virtual std::string FolderPath(Folder folder) const = 0; // UTF-8
    // Shows a folder in Explorer or Finder.
    virtual bool OpenFolder(const std::string& path) = 0;
    // Creates a folder and any missing parents.
    virtual bool CreateFolder(const std::string& path) = 0;
    // Appends UTF-8 text to a file, creating it if needed.
    virtual bool AppendText(const std::string& path, std::string_view text) = 0;
    // Puts UTF-8 text on the system clipboard ("\n" for line breaks). False
    // when another program holds the clipboard: try again a moment later.
    virtual bool SetClipboardText(const std::string& text) = 0;
    // The system's alert sound, for a command that had nothing to act on.
    virtual void Beep() = 0;

    // Files. Paths are UTF-8; long Windows paths are handled.
    virtual std::vector<FileEntry> ListFolder(const std::string& path) const = 0;
    // Deletes a file, never a folder.
    virtual bool RemoveFile(const std::string& path) = 0;
    virtual bool RenameFile(const std::string& from, const std::string& to) = 0;
    virtual std::optional<std::uint64_t> FileSize(const std::string& path) const = 0;
    // Bytes free on the volume that holds path, or nothing when unknown.
    virtual std::optional<std::uint64_t> FreeSpace(const std::string& path) const = 0;
    // A path setting's value with {documents} filled in and the system's
    // separators.
    virtual std::string ExpandPath(std::string_view value) const = 0;
    // One of PowerToys' own HTML windows, by its title (the Menu text of
    // its ui.extensions entry), kept loaded: hidden, giving the keyboard back
    // to Illustrator, or shown in front near the top of Illustrator's
    // window. False when no such window is open.
    virtual bool ShowOwnWindow(const std::string& title, bool show) = 0;
    virtual bool OwnWindowOpen(const std::string& title) const = 0;
    virtual bool OwnWindowVisible(const std::string& title) const = 0;
    // folder + separator + name.
    virtual std::string JoinPath(std::string_view folder, std::string_view name) const = 0;
};

} // namespace ipt
