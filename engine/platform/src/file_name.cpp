// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "file_name.h"

#include <algorithm>
#include <cstdint>
#include <string>

namespace eclipse::platform {

    namespace {

        // Windows allows 260 characters for a whole path. This leaves room for the game's
        // folders in front, and for the .tmp that is added while writing
        constexpr std::size_t kMaxPartLength = 100; // in bytes
        constexpr std::size_t kMaxNameLength = 180;

        // Only changes A to Z, which is enough for the names below
        std::string lowercase(std::string_view text)
        {
            std::string result(text);
            for (char& character : result) {
                if (character >= 'A' && character <= 'Z') {
                    character = static_cast<char>(character - 'A' + 'a');
                }
            }
            return result;
        }

        // Windows opens a device instead of a file for these, even with an extension
        bool isDeviceName(std::string_view part)
        {
            std::string name = lowercase(part.substr(0, part.find('.')));
            while (name.ends_with(' ')) {
                name.pop_back();
            }

            if (name == "con" || name == "prn" || name == "aux" || name == "nul"
                || name == "conin$" || name == "conout$") {
                return true;
            }
            if (!name.starts_with("com") && !name.starts_with("lpt")) {
                return false;
            }

            // Windows also counts the small raised digits 1, 2 and 3
            const std::string number = name.substr(3);
            return (number.size() == 1 && number[0] >= '1' && number[0] <= '9')
                || number == "\xC2\xB9" || number == "\xC2\xB2" || number == "\xC2\xB3";
        }

        // Windows has to convert names from UTF-8, so broken text could open another file there
        bool isUtf8(std::string_view text)
        {
            std::size_t position = 0;
            while (position < text.size()) {
                // The first byte tells how many bytes the character has
                const auto first = static_cast<unsigned char>(text[position]);
                std::size_t length = 1;
                std::uint32_t character = first;
                std::uint32_t smallest = 0; // a smaller character should use fewer bytes
                if (first >= 0xF0 && first < 0xF8) {
                    length = 4;
                    character = first & 0x07u;
                    smallest = 0x10000;
                } else if (first >= 0xE0 && first < 0xF0) {
                    length = 3;
                    character = first & 0x0Fu;
                    smallest = 0x800;
                } else if (first >= 0xC0 && first < 0xE0) {
                    length = 2;
                    character = first & 0x1Fu;
                    smallest = 0x80;
                } else if (first >= 0x80) {
                    return false;
                }

                if (length > text.size() - position) {
                    return false; // cut off
                }
                for (std::size_t i = 1; i < length; ++i) {
                    const auto next = static_cast<unsigned char>(text[position + i]);
                    if (next < 0x80 || next >= 0xC0) {
                        return false;
                    }
                    character = (character << 6) | (next & 0x3Fu);
                }

                // Unicode ends at 10FFFF, and D800 to DFFF are not characters
                if (character < smallest || character > 0x10FFFF
                    || (character >= 0xD800 && character <= 0xDFFF)) {
                    return false;
                }
                position += length;
            }
            return true;
        }

        bool isForbidden(char character)
        {
            // A plain char can be negative, and then letters such as ö would be below 32
            return static_cast<unsigned char>(character) < 32
                || std::string_view("\\:<>\"|?*").find(character) != std::string_view::npos;
        }

        // Checks the text between two slashes. Returns what is wrong, or nothing if it is fine
        std::string_view problemWith(std::string_view part)
        {
            if (part.empty()) {
                return "it has a / at the start or end, or two in a row";
            }
            if (part.size() > kMaxPartLength) {
                return "no part can be longer than 100 bytes";
            }
            if (part == "." || part == "..") {
                return "it cannot use . or .. as a folder";
            }
            if (std::any_of(part.begin(), part.end(), isForbidden)) {
                return "it cannot contain \\ : < > \" | ? * or control characters";
            }
            if (part.ends_with(' ') || part.ends_with('.')) {
                return "no part can end with a space or a dot";
            }
            if (isDeviceName(part)) {
                return "it uses a name that Windows keeps for devices";
            }
            return {};
        }
        
        const char* folderName(Folder folder)
        {
            switch (folder) {
                case Folder::Install:   return "install";
                case Folder::Saves:     return "saves";
                case Folder::Settings:  return "settings";
                case Folder::Logs:      return "logs";
                case Folder::Mods:      return "mods";
            }
            return "unknown";
        }

        Error invalidName(std::string_view name, std::string_view problem)
        {
            return Error{"Not a valid file name: " + std::string(name) + " ("
                + std::string(problem) + ")"};
        }

    } // namespace

    Result<void> checkFileName(std::string_view name)
    {
        if (name.empty()) {
            return {};
        }
        if (!isUtf8(name)) {
            // Leave the broken bytes out of the message, so it can be shown and logged
            std::string readable(name);
            std::replace_if(readable.begin(), readable.end(),
                [](char character) { return static_cast<unsigned char>(character) >= 0x80; }, '?');
            return invalidName(readable, "it is not valid UTF-8 text");
        }
        if (name.size() > kMaxNameLength) {
            return invalidName(name, "it cannot be longer than 180 bytes");
        }
        
        std::string_view rest = name;
        while (true) {
            const std::size_t slash = rest.find('/');
            const std::string_view problem = problemWith(rest.substr(0, slash));
            if (!problem.empty()) {
                return invalidName(name, problem);
            }
            if (slash == std::string_view::npos) {
                break;
            }
            rest.remove_prefix(slash + 1);
        }

        if (lowercase(name).ends_with(".tmp")) {
            return invalidName(name, "names ending in .tmp are for unfinished files");
        }
        return {};
    }

    std::string describe(const FilePath& path)
    {
        return std::string(folderName(path.folder)) + "/" + path.name;
    }
    
} // namespace eclipse::platform
