#include "sdl_file_system.h"
#include "temporary_folder.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

using namespace eclipse::platform;

namespace {

    std::filesystem::path toPath(const std::string& text)
    {
        return std::u8string(text.begin(), text.end());
    }

} // namespace

TEST_CASE("The game's folders are found on this computer")
{
    const auto found = findFolders("ProjectEclipseTest");
    REQUIRE(found.hasValue());
    const FolderPaths& paths = found.value();

    CHECK(std::filesystem::is_directory(toPath(paths.install)));
    CHECK(std::filesystem::is_directory(toPath(paths.settings)));

    // The separator at the end counts as an empty last part
    const std::filesystem::path settings = toPath(paths.settings);
    CHECK(settings.is_absolute());
    CHECK(settings.parent_path().filename() == "ProjectEclipseTest");
    CHECK(toPath(paths.saves) == settings / "saves" / "");
    CHECK(toPath(paths.logs) == settings / "logs" / "");
    CHECK(toPath(paths.mods) == settings / "mods" / "");

#ifdef _WIN32
    // No folder for a company name in between
    CHECK(settings.parent_path().parent_path().filename() == "Roaming");
#endif

    std::filesystem::remove(settings); // only works while it is empty
}

TEST_CASE("The folders the game writes to are created")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();

    REQUIRE(createSdlFileSystem(paths).hasValue());

    CHECK(std::filesystem::is_directory(toPath(paths.settings)));
    CHECK(std::filesystem::is_directory(toPath(paths.saves)));
    CHECK(std::filesystem::is_directory(toPath(paths.logs)));
    CHECK(std::filesystem::is_directory(toPath(paths.mods)));
    CHECK_FALSE(std::filesystem::exists(toPath(paths.install)));
}

TEST_CASE("Files in folders that already exist are kept")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    REQUIRE(createSdlFileSystem(paths).hasValue());

    const std::filesystem::path save = toPath(paths.saves) / "quick.sav";
    std::ofstream(save) << "save";

    REQUIRE(createSdlFileSystem(paths).hasValue());
    CHECK(std::filesystem::file_size(save) == 4);
}

TEST_CASE("A folder that cannot be created is an error")
{
    const TemporaryFolder temporary;
    std::ofstream(temporary.path() / "user") << "a file is in the way";

    const auto files = createSdlFileSystem(temporary.folders());
    REQUIRE_FALSE(files.hasValue());
    CHECK(files.error().message.starts_with("Could not create the folder "));
}

TEST_CASE("Full paths lead to the right folder")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto created = createSdlFileSystem(paths);
    REQUIRE(created.hasValue());
    const FileSystem& files = *created.value();

    CHECK(files.fullPath({Folder::Install, "a.txt"}).value() == paths.install + "a.txt");
    CHECK(files.fullPath({Folder::Saves, "a.txt"}).value() == paths.saves + "a.txt");
    CHECK(files.fullPath({Folder::Settings, "a.txt"}).value() == paths.settings + "a.txt");
    CHECK(files.fullPath({Folder::Logs, "a.txt"}).value() == paths.logs + "a.txt");
    CHECK(files.fullPath({Folder::Mods, "a.txt"}).value() == paths.mods + "a.txt");
    CHECK(files.fullPath({Folder::Mods, ""}).value() == paths.mods);

    // Uses the separator of this system
    const std::filesystem::path manifest = toPath(paths.mods) / "Frost" / "manifest.json";
    const std::u8string expected = manifest.u8string();
    CHECK(files.fullPath({Folder::Mods, "Frost/manifest.json"}).value()
        == std::string(expected.begin(), expected.end()));
}

TEST_CASE("Full paths refuse names that are not allowed")
{
    const TemporaryFolder temporary;
    const auto created = createSdlFileSystem(temporary.folders());
    REQUIRE(created.hasValue());

    const auto path = created.value()->fullPath({Folder::Mods, "../../escape.txt"});
    REQUIRE_FALSE(path.hasValue());
    CHECK(path.error().message.starts_with("Not a valid file name"));
}
