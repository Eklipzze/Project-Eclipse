// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "sdl_file_system.h"

#include "file_name.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cerrno>
#include <utility>
#include <filesystem>
#include <fstream>
#include <ios>
#include <system_error>

namespace eclipse::platform {

    namespace {

#ifdef _WIN32
        constexpr char kSeparator = '\\';
#else
        constexpr char kSeparator = '/';
#endif

        // Adds SDL's own explanation to an error message
        Error sdlError(const std::string& message)
        {
            return Error{message + ": " + SDL_GetError()};
        }

        // The same for the standard library, which only leaves the reason in errno.
        // Set errno to 0 before the call, so an older error is never blamed
        Error streamError(const std::string& message, int reason)
        {
            if (reason == 0) {
                return Error{message};
            }
            return Error{message + ": " + std::generic_category().message(reason)};
        }

        // Creates the file, and returns only when everything is really on the disk
        bool writeNewFile(const std::string& path, std::span<const std::byte> data)
        {
            // The b keeps Windows from changing line endings
            SDL_IOStream* file = SDL_IOFromFile(path.c_str(), "wb");
            if (!file) {
                return false;
            }

            // SDL can write a part at a time, for example when a disk is almost full
            bool written = true;
            while (written && !data.empty()) {
                const std::size_t size = SDL_WriteIO(file, data.data(), data.size());
                written = size > 0;
                data = data.subspan(size);
            }
            written = written && SDL_FlushIO(file);

            // Close it even after an error. This also frees it, so do it only once
            const bool closed = SDL_CloseIO(file);
            return written && closed;
        }

        // Gives the new file the name of the old one, which replaces it in one step.
        // Virus scanners can keep a file open for a moment on Windows, so try a few times
        bool replaceFile(const std::string& newFile, const std::string& oldFile)
        {
            constexpr int kTries = 5;
            for (int i = 1; !SDL_RenamePath(newFile.c_str(), oldFile.c_str()); ++i) {
                if (i == kTries) {
                    return false;
                }
                SDL_Delay(20); // in milliseconds
            }
            return true;
        }

        // For the standard library. A plain std::string would break names with letters
        // outside English on Windows
        std::filesystem::path toStdPath(const std::string& path)
        {
            return std::u8string(path.begin(), path.end());
        }

        // What is at this path. A link counts as a link, not as what it leads to
        // SDL cannot tell them apart
        std::filesystem::file_type typeOnDisk(const std::string& path)
        {
            std::error_code ignored;    // the type is then "none"
            return std::filesystem::symlink_status(toStdPath(path), ignored).type();
        }

        // SDL calls this for everything in a folder. It is a C function,
        // so it gets our list as a plain pointer
        SDL_EnumerationResult SDLCALL addName(void* names, const char*, const char* name) noexcept
        {
            static_cast<std::vector<std::string>*>(names)->emplace_back(name);
            return SDL_ENUM_CONTINUE;
        }

        // Uses the standard library, because SDL waits for the disk after every line, and keeps
        // other programs from reading the file on Windows
        class StreamFileWriter final : public FileWriter {
        public:
            // The description is only for error messages
            StreamFileWriter(std::ofstream file, std::string description)
                : m_file(std::move(file)), m_description(std::move(description)) {}

            Result<void> write(std::string_view text) override
            {
                // flush() gives the text to the system, which keeps it if the game crashes.
                // A stream that failed once stays failed
                errno = 0;
                m_file.write(text.data(), static_cast<std::streamsize>(text.size())).flush();
                if (!m_file) {
                    const int reason = errno; // before anything else can change it
                    return streamError("Could not write " + m_description, reason);
                }
                return {};
            }

        private:
            std::ofstream m_file;
            std::string m_description;
        };

        class SdlFileSystem final : public FileSystem {
        public:
            explicit SdlFileSystem(FolderPaths paths) : m_paths(std::move(paths)) {}

            bool exists(const FilePath& path) const override
            {
                const Result<std::string> realPath = fullPath(path);
                return realPath.hasValue() && SDL_GetPathInfo(realPath.value().c_str(), nullptr);
            }

            Result<std::vector<std::byte>> readFile(const FilePath& path) const override
            {
                const Result<std::string> realPath = fullPath(path);
                if (!realPath.hasValue()) {
                    return realPath.error();
                }

                SDL_PathInfo info;
                if (!SDL_GetPathInfo(realPath.value().c_str(), &info)) {
                    return sdlError("Could not find " + describe(path));
                }
                if (info.type == SDL_PATHTYPE_DIRECTORY) {
                    return Error{describe(path) + " is a folder, not a file"};
                }
                if (info.type != SDL_PATHTYPE_FILE) {
                    return Error{describe(path) + " is not a normal file, or is not downloaded"};
                }

                // The b keeps Windows from changing the line endings
                const std::unique_ptr<SDL_IOStream, decltype(&SDL_CloseIO)> file(
                    SDL_IOFromFile(realPath.value().c_str(), "rb"), SDL_CloseIO);
                if (!file) {
                    return sdlError("Could not open " + describe(path));
                }

                // If reading stops halfway, SDL still returns the first part. Only the status
                // tells that something went wrong
                std::size_t size = 0;
                const std::unique_ptr<void, decltype(&SDL_free)> data(
                    SDL_LoadFile_IO(file.get(), &size, false), SDL_free);
                if (!data || SDL_GetIOStatus(file.get()) == SDL_IO_STATUS_ERROR) {
                    return sdlError("Could not read " + describe(path));
                }

                const auto* bytes = static_cast<const std::byte*>(data.get());
                return std::vector<std::byte>(bytes, bytes + size);
            }

            Result<void> writeFile(const FilePath& path, std::span<const std::byte> data) override
            {
                const Result<std::string> realPath = pathToChange(path);
                if (!realPath.hasValue()) {
                    return realPath.error();
                }
                const std::string& target = realPath.value();

                if (const Result<void> created = createFolderFor(path, target); !created.hasValue()) {
                    return created;
                }

                // A crash can leave an old one behind. Delete it instead of writing over it,
                // because it could be a link to a file somewhere else
                const std::string temporary = target + ".tmp";
                if (!SDL_RemovePath(temporary.c_str())) {
                    return sdlError("Could not delete the old temporary file of " + describe(path));
                }

                if (!writeNewFile(temporary, data) || !replaceFile(temporary, target)) {
                    // Make the message first, because deleting can change SDL's explanation
                    const Error error = sdlError("Could not write " + describe(path));
                    SDL_RemovePath(temporary.c_str());
                    return error;
                }
                return {};
            }

            Result<std::unique_ptr<FileWriter>> createFile(const FilePath& path) override
            {
                const Result<std::string> realPath = pathToChange(path);
                if (!realPath.hasValue()) {
                    return realPath.error();
                }
                const std::string& target = realPath.value();

                if (const Result<void> created = createFolderFor(path, target); !created.hasValue()) {
                    return created.error();
                }

                // Delete the old file instead of writing over it, because it could be a link
                // to a file somewhere else
                if (!SDL_RemovePath(target.c_str())) {
                    return sdlError("Could not delete the old " + describe(path));
                }

                // Binary keeps Windows from changing the line endings
                errno = 0;
                std::ofstream file(toStdPath(target), std::ios::binary);
                if (!file) {
                    const int reason = errno;
                    return streamError("Could not create " + describe(path), reason);
                }
                return std::unique_ptr<FileWriter>(
                    std::make_unique<StreamFileWriter>(std::move(file), describe(path)));
            }

            Result<std::vector<FileInfo>> list(const FilePath& path) const override
            {
                const Result<std::string> realPath = fullPath(path);
                if(!realPath.hasValue()) {
                    return realPath.error();
                }

                std::vector<std::string> names;
                if(!SDL_EnumerateDirectory(realPath.value().c_str(), addName, &names)) {
                    return sdlError("Could not list " + describe(path));
                }

                // Every system has its own order. This one compares the plain bytes
                std::sort(names.begin(), names.end());

                std::vector<FileInfo> infos;
                for(const std::string& name : names) {
                    // Leave out .tmp files, and names that could not be opened later
                    const Result<std::string> entry = fullPath(
                        {path.folder, path.name.empty() ? name : path.name + "/" + name}
                    );
                    SDL_PathInfo found;

                    if(!entry.hasValue() || !SDL_GetPathInfo(entry.value().c_str(), &found)) {
                        continue;   // or it was deleted a moment ago
                    }

                    FileInfo info;
                    info.name = name;
                    info.isFolder = found.type == SDL_PATHTYPE_DIRECTORY;
                    if(!info.isFolder) {
                        info.size = found.size;
                        info.modified = std::chrono::system_clock::time_point(
                            std::chrono::duration_cast<std::chrono::system_clock::duration>(
                                std::chrono::nanoseconds(found.modify_time)));
                    }
                    infos.push_back(std::move(info));
                }
                return infos;
            }

            Result<void> remove(const FilePath& path) override
            {
                const Result<std::string> realPath = pathToChange(path);
                if(!realPath.hasValue()) {
                    return realPath.error();
                }

                if(!SDL_RemovePath(realPath.value().c_str())) {
                    const Error error = sdlError("Could not delete " + describe(path));

                    // On Windows, SDL also fails when the folder before the file is missing
                    // The file is gone then, which is what the caller wanted

                    if(typeOnDisk(realPath.value()) != std::filesystem::file_type::not_found) {
                        return error;
                    }
                }
                return {};
            }

            Result<std::string> fullPath(const FilePath& path) const override
            {
                if (const Result<void> valid = checkFileName(path.name); !valid.hasValue()) {
                    return valid.error();
                }

                std::string name = path.name;
                std::replace(name.begin(), name.end(), '/', kSeparator);
                return folderPath(path.folder) + name;
            }

        private:

            // Creates the folders before a file. The path must come from pathToChange()
            static Result<void> createFolderFor(const FilePath& path, const std::string& realPath)
            {
                const std::string folder = realPath.substr(0, realPath.rfind(kSeparator));
                if (!SDL_CreateDirectory(folder.c_str())) {
                    return sdlError("Could not create the folder for " + describe(path));
                }
                return {};
            }

            // The real path of a file the game wants to write or delete, or why it may not
            Result<std::string> pathToChange(const FilePath& path) const
            {
                const Result<std::string> realPath = fullPath(path);
                if (!realPath.hasValue()) {
                    return realPath;
                }
                if (path.folder == Folder::Install) {
                    return Error{"The game cannot change its install folder: " + describe(path)};
                }

                SDL_PathInfo info;
                if (path.name.empty() || (SDL_GetPathInfo(realPath.value().c_str(), &info)
                                          && info.type == SDL_PATHTYPE_DIRECTORY)) {
                    return Error{describe(path) + " is a folder, not a file"};
                }
                if (path.folder == Folder::Mods && !hasOnlyRealFolders(realPath.value())) {
                    return Error{"Could not change " + describe(path)
                        + ": a folder in its name is a link or a file"};
                }
                return realPath;
            }

            // A mod could contain a link to any folder on the computer. Reading through one is
            // fine, but changing files through it is not.
            bool hasOnlyRealFolders(const std::string& realPath) const
            {
                std::size_t end = realPath.find(kSeparator, m_paths.mods.size());
                while (end != std::string::npos) {
                    const auto type = typeOnDisk(realPath.substr(0, end));
                    if (type == std::filesystem::file_type::not_found) {
                        return true; // it will be created, and so will the ones after it
                    }
                    if (type != std::filesystem::file_type::directory) {
                        return false;
                    }
                    end = realPath.find(kSeparator, end + 1);
                }
                return true;
            }

            const std::string& folderPath(Folder folder) const
            {
                switch (folder) {
                case Folder::Install:  return m_paths.install;
                case Folder::Saves:    return m_paths.saves;
                case Folder::Settings: return m_paths.settings;
                case Folder::Logs:     return m_paths.logs;
                case Folder::Mods:     return m_paths.mods;
                }
                return m_paths.settings;
            }

            const FolderPaths m_paths; // never changes, so any thread can read it
        };

    } // namespace

    Result<FolderPaths> findFolders(const char* appName)
    {
        // SDL keeps this text itself, so it must not be freed
        const char* install = SDL_GetBasePath();
        if (!install) {
            return Error{std::string("Could not find the install folder: ") + SDL_GetError()};
        }

        // This text is ours to free. The first argument is a company name, which would
        // add another folder on Windows
        const std::unique_ptr<char, decltype(&SDL_free)> user(
            SDL_GetPrefPath(nullptr, appName), SDL_free);
        if (!user) {
            return Error{std::string("Could not find the user's folder: ") + SDL_GetError()};
        }

        const std::string base = user.get();
        FolderPaths paths;
        paths.install = install;
        paths.settings = base + "settings" + kSeparator;
        paths.saves = base + "saves" + kSeparator;
        paths.logs = base + "logs" + kSeparator;
        paths.mods = base + "mods" + kSeparator;
        return paths;
    }

    Result<std::unique_ptr<FileSystem>> createSdlFileSystem(FolderPaths paths)
    {
        for (const std::string& folder : {paths.settings, paths.saves, paths.logs, paths.mods}) {
            if (!SDL_CreateDirectory(folder.c_str())) {
                return Error{"Could not create the folder " + folder + ": " + SDL_GetError()};
            }
        }
        return std::unique_ptr<FileSystem>(std::make_unique<SdlFileSystem>(std::move(paths)));
    }

    Result<std::unique_ptr<FileSystem>> createFileSystem()
    {
        Result<FolderPaths> paths = findFolders("ProjectEclipse");
        if (!paths.hasValue()) {
            return paths.error();
        }
        return createSdlFileSystem(std::move(paths.value()));
    }

} // namespace eclipse::platform
