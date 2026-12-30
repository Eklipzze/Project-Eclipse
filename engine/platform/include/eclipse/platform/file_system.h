// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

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
    * A file that stays open and grows, such as a log. Closes when it is destroyed
    * If the game crashes, everything written so far is still in the file. Use it from
    * one thread at a time.
    *
    * Implements: NF-09
    */
    class FileWriter {
    public:
        virtual ~FileWriter() = default;

        // Adds the text at the end, without changing it. After an error, a part of the text
        // can be in the file, and every later write fails too
        virtual Result<void> write(std::string_view text) = 0;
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

        // Starts an empty file that can grow. An old file with this name is deleted first.
        // Creates folders, and fails, like writeFile(). For saves and settings use
        // writeFile(), which keeps the old file until the new one is complete.
        // Other programs can read it while it is open, but on Windows readFile() cannot
        virtual Result<std::unique_ptr<FileWriter>> createFile(const FilePath& path) = 0;

        // Deletes a file. Succeeds if it is already gone.
        // Fails for folders, Install, and inside a linked folder in Mods
        virtual Result<void> remove(const FilePath& path) = 0;

        // The real path on this computer, to show to the player or give to another
        // library. The file does not have to exist
        virtual Result<std::string> fullPath(const FilePath& path) const = 0;
    };

    /*
    * A pretend file system that tests control. The files are only in memory.
    * Use it from one thread only, and destroy its FileWriters first.
    */
    class PlaceholderFileSystem : public FileSystem {
    public:
        // Adds or replaces a file in any folder, even Install
        virtual void addFile(const FilePath& path, std::string_view text) = 0;

        // Makes everything that writes fail, also an open FileWriter, as if the disk is full
        virtual void setWritesFail(bool fail) = 0;
    };

    // Finds the game's folders, and creates the ones it writes to. Fails if that is not
    // possible, for example because the disk is full. Create it once, when the game starts
    Result<std::unique_ptr<FileSystem>> createFileSystem();

    // Creates a pretend file system that never touches the disk, for tests
    // and for work that starts before the real one is finished
    std::unique_ptr<PlaceholderFileSystem> createPlaceholderFileSystem();
} // namespace eclipse::platform
