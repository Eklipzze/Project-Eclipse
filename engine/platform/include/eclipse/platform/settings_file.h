// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/platform/file_system.h>
#include <eclipse/platform/input_bindings.h>
#include <eclipse/platform/result.h>

#include <string>
#include <string_view>
#include <vector>

namespace eclipse::platform {

    /*
    * The player's settings.txt, split into sections that start with a line such as
    * [Bindings]. It does not know what the lines in a section mean, so every part of
    * the game can have its own section. Whatever it does not know is kept as it is.
    *
    * Implements: PF-45
    */
    class SettingsFile {
    public:
        // A missing file gives settings without sections. A file that cannot be read is an
        // error. Do not save then, because that would replace the player's settings
        static Result<SettingsFile> load(const FileSystem& files);

        Result<void> save(FileSystem& files) const;

        // The lines of a section, without the [Name] line. Empty if it is not there.
        // Capital letters in the name do not matter, because players edit the file by hand.
        // If the file has a section twice, the first one counts
        std::string section(std::string_view name) const;

        // Replaces the lines of a section, or adds it at the end. Comments between its old
        // lines are lost. The text must not have a line such as [Name] itself
        void setSection(std::string_view name, std::string text);

    private:
        struct Section {
            std::string name;
            std::string title; // the whole line with the name, as the player wrote it
            std::string text;  // empty, or ends with \n
        };

        std::string m_start = "# Project Eclipse settings\n"; // before the first section
        std::vector<Section> m_sections;
    };

    // For when the player changed the bindings. Keeps every other section of settings.txt.
    // Fails without writing if the file is there but cannot be read
    // Implements: PF-45
    Result<void> saveBindings(FileSystem& files, const InputBindings& bindings);

    // For when the game starts. Uses the bindings in settings.txt, or creates the file if
    // there is none. Returns the problems to report. The game can go on after all of them
    // Implements: PF-45
    std::vector<std::string> loadBindings(FileSystem& files, InputBindings& bindings);
} // namespace eclipse::platform
