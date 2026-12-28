#include <eclipse/platform/file_system.h>
#include "file_name.h"

#include <map>
#include <utility>

namespace eclipse::platform {

    namespace {

        const char* folderName(Folder folder)
        {
            switch(folder) {
                case Folder::Install:   return "install";
                case Folder::Saves:     return "saves";
                case Folder::Settings:  return "settings";
                case Folder::Logs:      return "logs";
                case Folder::Mods:      return "mods";
            }
            return "unknown";
        }

        // For error messages, such as "saves/quick.sav"
        std::string describe(const FilePath& path)
        {
            return std::string(folderName(path.folder)) + "/" + path.name;
        }

        class PlaceholderFileSystemImpl final : public PlaceholderFileSystem {
        public:
            bool exists(const FilePath& path) const override
            {
                return checkFileName(path.name).hasValue() && (isFile(path) || isFolder(path));
            }

            Result<std::vector<FileInfo>> list(const FilePath& path) const override
            {
                if (const Result<void> valid = checkFileName(path.name); !valid.hasValue()) {
                    return valid.error();
                }

                if (!isFolder(path)) {
                    return Error{"There is no folder " + describe(path)};
                }

                // A map sorts by name, and keeps a folder with many files in it only once
                std::map<std::string, FileInfo> found;
                const std::string start = insideOf(path);
                for (const auto& [key, file] : m_files) {
                    if(key.first != path.folder || !key.second.starts_with(start)) {
                        continue;
                    }

                    const std::string rest = key.second.substr(start.size());
                    const std::size_t slash = rest.find('/');

                    FileInfo info;
                    info.name = rest.substr(0, slash);
                    info.isFolder = slash != std::string::npos;
                    if (!info.isFolder) {
                        info.size = file.data.size();
                        info.modified = file.modified;
                    }
                    found[info.name] = info;
                }

                std::vector<FileInfo> infos;
                for(const auto& [name, info] : found) {
                    infos.push_back(info);
                }
                return infos;
            }

            Result<std::vector<std::byte>> readFile(const FilePath& path) const override
            {
                if (const Result<void> valid = checkFileName(path.name); !valid.hasValue()) {
                    return valid.error();
                }

                const auto found = m_files.find({path.folder, path.name});
                if(found == m_files.end()) {
                    return Error{"There is no file " + describe(path)};
                }
                return found->second.data;
            }

            Result<void> writeFile(const FilePath& path, std::span<const std::byte> data) override
            {
                if (const Result<void> allowed = checkCanChange(path); !allowed.hasValue()) {
                    return allowed;
                }
                if (isInsideFile(path)) {
                    return Error{"Could not write " + describe(path) + ": it is inside a file"};
                }
                if (m_writesFail) {
                    return Error{"Could not write " + describe(path) + ": the disk is full"};
                }
                store(path, data);
                return {};
            }

            Result<void> remove(const FilePath& path) override
            {
                if (const Result<void> allowed = checkCanChange(path); !allowed.hasValue()) {
                    return allowed;
                }
                m_files.erase({path.folder, path.name});
                return {};
            }

            Result<std::string> fullPath(const FilePath& path) const override
            {
                if (const Result<void> valid = checkFileName(path.name); !valid.hasValue()) {
                    return valid.error();
                }
                return "placeholder/" + describe(path);
            }

            void addFile(const FilePath& path, std::string_view text) override
            {
                store(path, std::as_bytes(std::span(text)));
            }

            void setWritesFail(bool fail) override { m_writesFail = fail; }
        private:
            struct File {
                std::vector<std::byte> data;
                std::chrono::system_clock::time_point modified;
            };

            // What the name of every file inside this folder starts with
            static std::string insideOf(const FilePath& path)
            {
                return path.name.empty() ? "" : path.name + "/";
            }

            bool isFile(const FilePath& path) const
            {
                return m_files.contains({path.folder, path.name});
            }

            // The game's own folders always exist. Others exist while a file is inside
            bool isFolder(const FilePath& path) const
            {
                if (path.name.empty()) {
                    return true;
                }
                const std::string start = insideOf(path);
                const auto next = m_files.lower_bound({path.folder, start});
                return next != m_files.end() && next->first.first == path.folder
                    && next->first.second.starts_with(start);
            }

            // True for "a/b" if "a" is a file. A disk cannot have a file inside a file
            bool isInsideFile(const FilePath& path) const
            {
                std::size_t slash = path.name.find('/');
                while (slash != std::string::npos) {
                    if (isFile({path.folder, path.name.substr(0, slash)})) {
                        return true;
                    }
                    slash = path.name.find('/', slash + 1);
                }
                return false;
            }

            Result<void> checkCanChange(const FilePath& path) const
            {
                if (const Result<void> valid = checkFileName(path.name); !valid.hasValue()) {
                    return valid.error();
                }
                if (path.folder == Folder::Install) {
                    return Error{"The game cannot change its install folder: " + describe(path)};
                }
                if (isFolder(path)) {
                    return Error{describe(path) + " is a folder, not a file"};
                }
                return {};
            }

            void store(const FilePath& path, std::span<const std::byte> data)
            {
                m_files[{path.folder, path.name}] =
                    File{{data.begin(), data.end()}, std::chrono::system_clock::now()};
            }

            std::map<std::pair<Folder, std::string>, File> m_files;
            bool m_writesFail = false;
        };
    } // namespace

    std::unique_ptr<PlaceholderFileSystem> createPlaceholderFileSystem()
    {
        return std::make_unique<PlaceholderFileSystemImpl>();
    }

} // namespace eclipse::platform
