// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/settings_file.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <sstream>
#include <utility>

namespace eclipse::platform {

    namespace {

        const FilePath kSettingsPath{Folder::Settings, "settings.txt"};
        constexpr std::string_view kBindings = "Bindings";

        // "Bindings" for the line "[Bindings]". Empty if the line does not start a section
        std::optional<std::string> sectionName(const std::string& line)
        {
            const char* spaces = " \t\r";
            const std::size_t first = line.find_first_not_of(spaces);
            const std::size_t last = line.find_last_not_of(spaces);
            if (first == std::string::npos || line[first] != '[' || line[last] != ']') {
                return std::nullopt;
            }
            return line.substr(first + 1, last - first - 1);
        }

        // Only changes A to Z, which is enough for the names of our sections
        char lowercase(char character)
        {
            return character >= 'A' && character <= 'Z'
                ? static_cast<char>(character - 'A' + 'a') : character;
        }

        // True for "Bindings" and "bindings"
        bool isSameName(std::string_view a, std::string_view b)
        {
            return std::equal(a.begin(), a.end(), b.begin(), b.end(),
                [](char x, char y) { return lowercase(x) == lowercase(y); });
        }

        // Keeps the next section apart, so the file is easy to read
        void endWithEmptyLine(std::string& text)
        {
            if (!text.empty() && !text.ends_with("\n\n")) {
                text += "\n";
            }
        }

    } // namespace

    Result<SettingsFile> SettingsFile::load(const FileSystem& files)
    {
        SettingsFile settings;
        if (!files.exists(kSettingsPath)) {
            return settings;
        }
        const Result<std::string> text = files.readText(kSettingsPath);
        if (!text.hasValue()) {
            return text.error();
        }

        settings.m_start.clear();
        std::istringstream stream(text.value());
        std::string line;
        while (std::getline(stream, line)) {
            if (const std::optional<std::string> name = sectionName(line)) {
                settings.m_sections.push_back({*name, line, ""});
            } else if (settings.m_sections.empty()) {
                settings.m_start += line + "\n";
            } else {
                settings.m_sections.back().text += line + "\n";
            }
        }
        return settings;
    }

    Result<void> SettingsFile::save(FileSystem& files) const
    {
        std::string text = m_start;
        for (const Section& section : m_sections) {
            text += section.title + "\n" + section.text;
        }
        return files.writeText(kSettingsPath, text);
    }

    std::string SettingsFile::section(std::string_view name) const
    {
        for (const Section& section : m_sections) {
            if (isSameName(section.name, name)) {
                return section.text;
            }
        }
        return "";
    }

    void SettingsFile::setSection(std::string_view name, std::string text)
    {
        if (!text.empty() && !text.ends_with('\n')) {
            text += "\n";
        }

        const auto found = std::find_if(m_sections.begin(), m_sections.end(),
            [&](const Section& section) { return isSameName(section.name, name); });
        if (found == m_sections.end()) {
            endWithEmptyLine(m_sections.empty() ? m_start : m_sections.back().text);
            m_sections.push_back(
                {std::string(name), "[" + std::string(name) + "]", std::move(text)});
            return;
        }

        if (found + 1 != m_sections.end()) {
            endWithEmptyLine(text);
        }
        found->text = std::move(text);
    }

    std::vector<std::string> loadBindings(FileSystem& files, InputBindings& bindings)
    {
        std::vector<std::string> problems;
        if (!files.exists(kSettingsPath)) {
            const Result<void> saved = saveBindings(files, bindings);
            if (!saved.hasValue()) {
                problems.push_back(saved.error().message);
            }
            return problems;
        }

        const Result<SettingsFile> settings = SettingsFile::load(files);
        if (!settings.hasValue()) {
            return {settings.error().message}; // and do not save, so nothing is lost
        }
        for (const std::string& line : bindings.fromText(settings.value().section(kBindings))) {
            problems.push_back("This line in settings.txt has a mistake, or uses an input that "
                               "another action already has: " + line);
        }
        return problems;
    }

    Result<void> saveBindings(FileSystem& files, const InputBindings& bindings)
    {
        Result<SettingsFile> settings = SettingsFile::load(files);
        if (!settings.hasValue()) {
            return settings.error(); // saving now would lose the player's other settings
        }
        settings.value().setSection(kBindings, bindings.toText());
        return settings.value().save(files);
    }

} // namespace eclipse::platform
