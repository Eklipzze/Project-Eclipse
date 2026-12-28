#include "file_name.h"

#include <algorithm>
#include <string>

namespace eclipse::platform {

    namespace {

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

            if (name == "con" || name == "prn" || name == "aux" || name == "nul") {
                return true;
            }
            return name.size() == 4 && (name.starts_with("com") || name.starts_with("lpt"))
                && name[3] >= '1' && name[3] <= '9';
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

} // namespace eclipse::platform
