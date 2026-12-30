#pragma once

#include <eclipse/platform/result.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace eclipse::platform {

    // The folders the game uses. The game can write to all of them except Install
    enum class Folder { Install, Saves, Settings, Logs, Mods };

    // A file or folder inside one of the game's folders.
    // The name is UTF-8 and uses / on every system, such as "FrostPeaks/manifest.json".
    // An empty name means the folder itself. Capital letters count, so always write a name
    // exactly as it is on the disk. Windows does not notice a mistake, but Linux does
    struct FilePath {
        Folder folder;
        std::string name;
    };

    // One file or folder in a list
    struct FileInfo {
        std::string name;   // without the folders before it
        bool isFolder = false;
        std::uint64_t size = 0; // in bytes, 0 for a folder
        std::chrono::system_clock::time_point modified; // only for files
    };

    /*
    * Finds, reads and writes the game's files, without the caller knowing where
    * the folders are on this computer.
    *
    * Every function can be called from any thread, but two threads must not
    * change the same file at the same time.
    *
    * Implements: NF-01, PF-43, TF-12
    */
    class FileSystem {
    public:
        virtual ~FileSystem() = default;

        // True for files and folders. Use this first when a missing file is normal,
        // because reading one is an error
        virtual bool exists(const FilePath& path) const = 0;

        // What is directly inside a folder, sorted by name.
        // Sorts byte by byte, so capital letters come first. Leaves out names that the other
        // functions refuse, such as unfinished .tmp files. Fails if the folder does not exist
        virtual Result<std::vector<FileInfo>> list(const FilePath& path) const = 0;

        // Reads a whole file. Fails if it is missing, is a folder or cannot be read
        virtual Result<std::vector<std::byte>> readFile(const FilePath& path) const = 0;

        // Like readFile(), for text that people may have edited by hand. Turns \r\n into \n,
        // and removes the mark (BOM) that some editors put at the start
        Result<std::string> readText(const FilePath& path) const;

        // Replaces the whole file, and creates the folders before it if needed.
        // Fails for Install, inside a linked folder in Mods, or if the disk is full.
        // The old file is then unchanged
        virtual Result<void> writeFile(const FilePath& path, std::span<const std::byte> data) = 0;
        Result<void> writeText(const FilePath& path, std::string_view text);

        // Deletes a file. Succeeds if it is already gone.
        // Fails for folders, Install, and inside a linked folder in Mods
        virtual Result<void> remove(const FilePath& path) = 0;

        // The real path on this computer, to show to the player or give to another
        // library. The file does not have to exist
        virtual Result<std::string> fullPath(const FilePath& path) const = 0;
    };

    /*
    * A pretend file system that tests control. The files are only in memory.
    * Use it from one thread only.
    */
    class PlaceholderFileSystem : public FileSystem {
    public:
        // Adds or replaces a file in any folder, even Install
        virtual void addFile(const FilePath& path, std::string_view text) = 0;

        // Makes writeFile() and writeText() fail, as if the disk is full
        virtual void setWritesFail(bool fail) = 0;
    };

    // Finds the game's folders, and creates the ones it writes to. Fails if that is not
    // possible, for example because the disk is full. Create it once, when the game starts
    Result<std::unique_ptr<FileSystem>> createFileSystem();

    // Creates a pretend file system that never touches the disk, for tests
    // and for work that starts before the real one is finished
    std::unique_ptr<PlaceholderFileSystem> createPlaceholderFileSystem();
} // namespace eclipse::platform
