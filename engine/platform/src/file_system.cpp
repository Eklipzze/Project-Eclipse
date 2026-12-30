// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/file_system.h>

namespace eclipse::platform {

    Result<std::string> FileSystem::readText(const FilePath& path) const
    {
        const Result<std::vector<std::byte>> data = readFile(path);
        if (!data.hasValue()) {
            return data.error();
        }

        std::string text;
        for (const std::byte byte : data.value()) {
            const char character = static_cast<char>(byte);

            // Turn \r\n into \n
            if (character == '\n' && !text.empty() && text.back() == '\r') {
                text.pop_back();
            }
            text.push_back(character);
        }

        // Some Windows editors put these three bytes at the start of UTF-8 text
        const std::string_view mark = "\xEF\xBB\xBF";
        if (text.starts_with(mark)) {
            text.erase(0, mark.size());
        }
        return text;
    }

    Result<void> FileSystem::writeText(const FilePath& path, std::string_view text)
    {
        return writeFile(path, std::as_bytes(std::span(text)));
    }

} // namespace eclipse::platform
