// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include "sdl_file_system.h"

#include <filesystem>
#include <random>
#include <string>
#include <system_error>

// A new folder for one test, which is deleted at the end of the test.
// The name has a space and other letters, because Windows user names can have them
class TemporaryFolder {
public:
    TemporaryFolder()
    {
        const std::string number = std::to_string(std::random_device{}());
        m_path = std::filesystem::temp_directory_path()
            / (u8"eclipse t\u00EBst " + std::u8string(number.begin(), number.end()));
        std::filesystem::create_directories(m_path);
    }

    ~TemporaryFolder()
    {
        std::error_code ignored; // a destructor must not throw
        std::filesystem::remove_all(m_path, ignored);
    }

    TemporaryFolder(const TemporaryFolder&) = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;

    const std::filesystem::path& path() const { return m_path; }

    // The game's folders, all inside this one. None of them exist yet
    eclipse::platform::FolderPaths folders() const
    {
        return {folder("install"), folder("user/settings"), folder("user/saves"),
                folder("user/logs"), folder("user/mods")};
    }

private:
    // UTF-8 with a separator at the end, like the paths from SDL
    std::string folder(const char* name) const
    {
        const std::u8string text = (m_path / name / "").make_preferred().u8string();
        return {text.begin(), text.end()};
    }

    std::filesystem::path m_path;
};
