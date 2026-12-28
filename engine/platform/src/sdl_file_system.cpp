#include "sdl_file_system.h"

#include "file_name.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

#include <algorithm>
#include <utility>

namespace eclipse::platform {

    namespace {

#ifdef _WIN32
        constexpr char kSeparator = '\\';
#else
        constexpr char kSeparator = '/';
#endif

        class SdlFileSystem final : public FileSystem {
        public:
            explicit SdlFileSystem(FolderPaths paths) : m_paths(std::move(paths)) {}

            // Still to do: #44
            bool exists(const FilePath&) const override { return false; }
            Result<std::vector<std::byte>> readFile(const FilePath&) const override
            {
                return Error{"Reading files is not implemented yet"};
            }

            // Still to do: #45
            Result<void> writeFile(const FilePath&, std::span<const std::byte>) override
            {
                return Error{"Writing files is not implemented yet"};
            }

            // Still to do: #46
            Result<std::vector<FileInfo>> list(const FilePath&) const override
            {
                return Error{"Listing files is not implemented yet"};
            }
            Result<void> remove(const FilePath&) override
            {
                return Error{"Deleting files is not implemented yet"};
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
