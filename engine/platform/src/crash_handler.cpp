// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/crash_handler.h>

#include "crash_file.h"

#include <cstddef>
#include <format>
#include <string_view>
#include <vector>

namespace eclipse::platform {

    namespace {

        constexpr std::size_t kCrashFilesToKeep = 5;

#ifdef _WIN32
        constexpr std::string_view kNamePattern = "0000-00-00 00-00-00 crash.dmp";
#else
        constexpr std::string_view kNamePattern = "0000-00-00 00-00-00 crash.txt";
#endif

        // The player may keep other files in the folder. A 0 in the pattern is any digit
        bool isCrashFileName(std::string_view name)
        {
            if (name.size() != kNamePattern.size()) {
                return false;
            }
            for (std::size_t i = 0; i < name.size(); ++i) {
                const bool isDigit = name[i] >= '0' && name[i] <= '9';
                if (kNamePattern[i] == '0' ? !isDigit : name[i] != kNamePattern[i]) {
                    return false;
                }
            }
            return true;
        }
    } // namespace

    Result<std::string> prepareCrashFile(FileSystem& files,
                                         std::chrono::system_clock::time_point time)
    {
        // Sorted by name, so the oldest comes first. Problems here are ignored, because an
        // old file that stays does no harm
        if (const auto listed = files.list({Folder::Logs, ""}); listed.hasValue()) {
            std::vector<std::string> oldFiles;
            for (const FileInfo& info : listed.value()) {
                if (!info.isFolder && isCrashFileName(info.name)) {
                    oldFiles.push_back(info.name);
                }
            }
            for (std::size_t i = 0; i + kCrashFilesToKeep < oldFiles.size(); ++i) {
                (void)files.remove({Folder::Logs, oldFiles[i]});
            }
        }

        const std::string_view end = kNamePattern.substr(kNamePattern.find(" crash"));
        return files.fullPath({Folder::Logs, std::format("{:%Y-%m-%d %H-%M-%S}{}",
            std::chrono::floor<std::chrono::seconds>(time), end)});
    }

    Result<void> installCrashHandler(FileSystem& files,
                                     std::chrono::system_clock::time_point startTime)
    {
        const Result<std::string> path = prepareCrashFile(files, startTime);
        if (!path.hasValue()) {
            return path.error();
        }
        return startCrashHandler(path.value());
    }
} // namespace eclipse::platform
