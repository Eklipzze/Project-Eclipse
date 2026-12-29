#include "sdl_file_system.h"
#include "temporary_folder.h"

#include <doctest/doctest.h>

#include <cstdio>
#include <cstdlib>
#include <utility>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <cstddef>
#include <vector>
#include <iterator>
#include <span>
#include <system_error>

#ifdef _WIN32
#include <io.h>
#include <share.h>
#include <sys/locking.h>
#endif

using namespace eclipse::platform;

namespace {

    std::filesystem::path toPath(const std::string& text)
    {
        return std::u8string(text.begin(), text.end());
    }

    
    // Puts a file on the disk without the file system under test
    void putFile(const std::string& path, const std::string& contents)
    {
        std::filesystem::create_directories(toPath(path).parent_path());
        std::ofstream file(toPath(path), std::ios::binary);
        file << contents;
        REQUIRE(file.good());
    }

    std::unique_ptr<FileSystem> openFiles(const FolderPaths& paths)
    {
        auto files = createSdlFileSystem(paths);
        REQUIRE(files.hasValue());
        return std::move(files.value());
    }

    std::string toString(const std::vector<std::byte>& data)
    {
        return {reinterpret_cast<const char*>(data.data()), data.size()};
    }

    // Reads a file without the file system under test
    std::string contentsOf(const std::string& path)
    {
        std::ifstream file(toPath(path), std::ios::binary);
        REQUIRE(file.good());
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

    bool isOnDisk(const std::string& path)
    {
        return std::filesystem::exists(std::filesystem::symlink_status(toPath(path)));
    }

} // namespace

TEST_CASE("The game's folders are found on this computer")
{
    const auto found = findFolders("ProjectEclipseTest");
    REQUIRE(found.hasValue());
    const FolderPaths& paths = found.value();

    CHECK(std::filesystem::is_directory(toPath(paths.install)));

    // The separator at the end counts as an empty last part, so go up twice
    const std::filesystem::path user = toPath(paths.settings).parent_path().parent_path();
    CHECK(user.is_absolute());
    CHECK(user.filename() == "ProjectEclipseTest");
    CHECK(std::filesystem::is_directory(user));
    CHECK(toPath(paths.settings) == user / "settings" / "");
    CHECK(toPath(paths.saves) == user / "saves" / "");
    CHECK(toPath(paths.logs) == user / "logs" / "");
    CHECK(toPath(paths.mods) == user / "mods" / "");

#ifdef _WIN32
    // No folder for a company name in between
    CHECK(user.parent_path().filename() == "Roaming");
#endif

    std::filesystem::remove(user); // only works while it is empty
}

TEST_CASE("No game folder is inside another one")
{
    const auto found = findFolders("ProjectEclipseTest");
    REQUIRE(found.hasValue());
    const FolderPaths& paths = found.value();

    const std::vector<std::string> folders{paths.install, paths.settings, paths.saves,
                                           paths.logs, paths.mods};
    for (std::size_t i = 0; i < folders.size(); ++i) {
        for (std::size_t j = 0; j < folders.size(); ++j) {
            if (i != j) {
                CAPTURE(folders[i]);
                CAPTURE(folders[j]);
                CHECK_FALSE(folders[i].starts_with(folders[j]));
            }
        }
    }

    std::filesystem::remove(toPath(paths.settings).parent_path().parent_path());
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


TEST_CASE("Reading a file gives exactly its bytes")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);

    // A zero byte, a Windows line ending, and 1A, which ends a text file on Windows
    const std::string contents("a\0b\r\n\x1A\xFF", 7);
    putFile(paths.saves + "quick.sav", contents);

    const auto data = files->readFile({Folder::Saves, "quick.sav"});
    REQUIRE(data.hasValue());
    CHECK(toString(data.value()) == contents);
}

TEST_CASE("Reading text cleans up a real file")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.settings + "settings.txt", "\xEF\xBB\xBFone\r\ntwo\r\n");

    const auto text = files->readText({Folder::Settings, "settings.txt"});
    REQUIRE(text.hasValue());
    CHECK(text.value() == "one\ntwo\n");
}

TEST_CASE("Reading an empty file gives nothing, without an error")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.logs + "empty.log", "");

    const auto data = files->readFile({Folder::Logs, "empty.log"});
    REQUIRE(data.hasValue());
    CHECK(data.value().empty());
}

TEST_CASE("Reading works in every folder, and in folders inside it")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);

    putFile(paths.install + "a.txt", "install");
    putFile(paths.saves + "a.txt", "saves");
    putFile(paths.settings + "a.txt", "settings");
    putFile(paths.logs + "a.txt", "logs");
    putFile(paths.mods + "a.txt", "mods");
    putFile(paths.mods + "Frost/Peaks/a.txt", "inside");

    CHECK(files->readText({Folder::Install, "a.txt"}).value() == "install");
    CHECK(files->readText({Folder::Saves, "a.txt"}).value() == "saves");
    CHECK(files->readText({Folder::Settings, "a.txt"}).value() == "settings");
    CHECK(files->readText({Folder::Logs, "a.txt"}).value() == "logs");
    CHECK(files->readText({Folder::Mods, "a.txt"}).value() == "mods");
    CHECK(files->readText({Folder::Mods, "Frost/Peaks/a.txt"}).value() == "inside");
}

TEST_CASE("Reading works for large files and names with other letters")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);

    std::string contents;
    for (int i = 0; i < 3'000'000; ++i) {
        contents.push_back(static_cast<char>(i % 251)); // so a missing part is noticed
    }
    const std::string name = "Sk\xC3\xB6ll \xE9\xBE\x8D.dat"; // an o with dots, and a dragon
    putFile(paths.mods + name, contents);

    CHECK(files->exists({Folder::Mods, name}));
    const auto data = files->readFile({Folder::Mods, name});
    REQUIRE(data.hasValue());
    CHECK((toString(data.value()) == contents)); // extra brackets, so a failure is not printed
}

TEST_CASE("Reading something that is not a file is an error with its name")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.mods + "Frost/a.txt", "a");

    const auto errorFor = [&](const std::string& name) {
        const auto data = files->readFile({Folder::Mods, name});
        REQUIRE_FALSE(data.hasValue());
        return data.error().message;
    };
    CHECK(errorFor("missing.txt").starts_with("Could not find mods/missing.txt: "));
    CHECK(errorFor("Frost") == "mods/Frost is a folder, not a file");
    CHECK(errorFor("") == "mods/ is a folder, not a file");
    CHECK(errorFor("../a.txt").starts_with("Not a valid file name: ../a.txt"));
}

#ifdef _WIN32
TEST_CASE("Writing never changes files outside the game's folders through a Windows junction")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    const std::filesystem::path outside = temporary.path() / "outside";
    std::filesystem::create_directories(outside);
    std::ofstream(outside / "a.txt") << "outside";

    // Every user may create this kind of folder link, but only Windows itself has a command for it
    const std::wstring command = L"mklink /J \"" + toPath(paths.mods + "Linked").wstring()
        + L"\" \"" + outside.wstring() + L"\" >nul";
    REQUIRE(_wsystem(command.c_str()) == 0);

    CHECK(files->readText({Folder::Mods, "Linked/a.txt"}).value() == "outside");
    CHECK_FALSE(files->writeText({Folder::Mods, "Linked/a.txt"}, "new").hasValue());
    CHECK_FALSE(files->writeText({Folder::Mods, "Linked/New/a.txt"}, "new").hasValue());

    CHECK(files->readText({Folder::Mods, "Linked/a.txt"}).value() == "outside");
    CHECK_FALSE(std::filesystem::exists(outside / "New"));
}

TEST_CASE("A file that cannot be read completely is an error")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.saves + "quick.sav", "save");

    // Acts like another program that has locked the first byte
    std::FILE* other = _wfsopen(toPath(paths.saves + "quick.sav").c_str(), L"rb", _SH_DENYNO);
    REQUIRE(other);
    REQUIRE(_locking(_fileno(other), _LK_NBLCK, 1) == 0);

    const auto data = files->readFile({Folder::Saves, "quick.sav"});
    std::fclose(other); // before the checks, so the folder can always be deleted

    REQUIRE_FALSE(data.hasValue());
    CHECK(data.error().message.starts_with("Could not read saves/quick.sav: "));
}
#endif

TEST_CASE("Files and folders exist, and missing or forbidden names do not")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.mods + "Frost/a.txt", "a");

    CHECK(files->exists({Folder::Mods, "Frost/a.txt"}));
    CHECK(files->exists({Folder::Mods, "Frost"}));
    CHECK(files->exists({Folder::Mods, ""}));

    CHECK_FALSE(files->exists({Folder::Mods, "missing.txt"}));
    CHECK_FALSE(files->exists({Folder::Saves, "Frost/a.txt"}));
    CHECK_FALSE(files->exists({Folder::Mods, "../mods/Frost/a.txt"})); // it is there
}

TEST_CASE("Writing a file puts exactly its bytes on the disk")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);

    std::string contents("a\0b\r\n\x1A\xFF", 7);
    SUBCASE("Small") {}
    SUBCASE("Empty") { contents.clear(); }
    SUBCASE("Large")
    {
        for (int i = 0; i < 3'000'000; ++i) {
            contents.push_back(static_cast<char>(i % 251));
        }
    }

    const FilePath path{Folder::Saves, "quick.sav"};
    REQUIRE(files->writeFile(path, std::as_bytes(std::span(contents))).hasValue());

    CHECK((contentsOf(paths.saves + "quick.sav") == contents));
    CHECK((toString(files->readFile(path).value()) == contents));
    CHECK_FALSE(isOnDisk(paths.saves + "quick.sav.tmp"));
}

TEST_CASE("Writing replaces the whole old file")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.settings + "settings.txt", "a long old text");

    REQUIRE(files->writeText({Folder::Settings, "settings.txt"}, "new\n").hasValue());
    CHECK(contentsOf(paths.settings + "settings.txt") == "new\n");

    REQUIRE(files->writeText({Folder::Settings, "settings.txt"}, "").hasValue());
    CHECK(contentsOf(paths.settings + "settings.txt").empty());
}

TEST_CASE("Writing creates the folders before the file")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);

    REQUIRE(files->writeText({Folder::Mods, "Frost/Sk\xC3\xB6ll/a.txt"}, "a").hasValue());
    CHECK(contentsOf(paths.mods + "Frost/Sk\xC3\xB6ll/a.txt") == "a");

    // The player deleted the folder while the game runs
    std::filesystem::remove_all(toPath(paths.saves));
    REQUIRE(files->writeText({Folder::Saves, "quick.sav"}, "save").hasValue());
    CHECK(contentsOf(paths.saves + "quick.sav") == "save");
}

TEST_CASE("An unfinished file from a crash does not stop the next write")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.saves + "quick.sav", "old");
    putFile(paths.saves + "quick.sav.tmp", "a long unfinished save");

    REQUIRE(files->writeText({Folder::Saves, "quick.sav"}, "new").hasValue());
    CHECK(contentsOf(paths.saves + "quick.sav") == "new");
    CHECK_FALSE(isOnDisk(paths.saves + "quick.sav.tmp"));
}

TEST_CASE("The old file is unchanged when writing fails")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.saves + "quick.sav", "old");

    // A folder with a file in it cannot be deleted or written to, so it is in the way
    putFile(paths.saves + "quick.sav.tmp/a.txt", "a");

    const auto written = files->writeText({Folder::Saves, "quick.sav"}, "new");
    REQUIRE_FALSE(written.hasValue());
    CHECK(written.error().message.find("saves/quick.sav: ") != std::string::npos);
    CHECK(contentsOf(paths.saves + "quick.sav") == "old");
}

TEST_CASE("Writing is refused where the game may not write")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.install + "a.txt", "install");
    putFile(paths.mods + "Frost/a.txt", "a");

    const auto errorFor = [&](const FilePath& path) {
        const auto written = files->writeText(path, "new");
        REQUIRE_FALSE(written.hasValue());
        return written.error().message;
    };
    CHECK(errorFor({Folder::Install, "a.txt"})
        == "The game cannot change its install folder: install/a.txt");
    CHECK(errorFor({Folder::Saves, ""}) == "saves/ is a folder, not a file");
    CHECK(errorFor({Folder::Mods, "Frost"}) == "mods/Frost is a folder, not a file");
    CHECK(errorFor({Folder::Mods, "Frost/a.txt/b.txt"}).starts_with(
        "Could not change mods/Frost/a.txt/b.txt: "));
    CHECK(errorFor({Folder::Mods, "../a.txt"}).starts_with("Not a valid file name: ../a.txt"));

    CHECK(contentsOf(paths.install + "a.txt") == "install");
    CHECK(contentsOf(paths.mods + "Frost/a.txt") == "a");
    CHECK_FALSE(isOnDisk(paths.saves + ".tmp"));
}

TEST_CASE("Writing never changes files outside the game's folders through a link in a mod")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    const std::filesystem::path outside = temporary.path() / "outside";
    std::filesystem::create_directories(outside);
    std::ofstream(outside / "a.txt") << "outside";

    std::error_code error;
    std::filesystem::create_directory_symlink(outside, toPath(paths.mods + "Linked"), error);
    if (error) {
        MESSAGE("Skipped, because this Windows user may not create links");
        return;
    }
    std::filesystem::create_symlink(outside / "a.txt", toPath(paths.mods + "b.txt.tmp"));

    CHECK(files->readText({Folder::Mods, "Linked/a.txt"}).value() == "outside");
    CHECK_FALSE(files->writeText({Folder::Mods, "Linked/a.txt"}, "new").hasValue());
    CHECK_FALSE(files->writeText({Folder::Mods, "Linked/New/a.txt"}, "new").hasValue());
    CHECK_FALSE(std::filesystem::exists(outside / "New"));

    // The temporary file is a link here
    CHECK(files->writeText({Folder::Mods, "b.txt"}, "new").hasValue());
    CHECK(contentsOf(paths.mods + "b.txt") == "new");
    CHECK(files->readText({Folder::Mods, "Linked/a.txt"}).value() == "outside");
}

#ifdef _WIN32
TEST_CASE("The old file is unchanged when another program keeps it open")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.saves + "quick.sav", "old");

    std::FILE* other = _wfsopen(toPath(paths.saves + "quick.sav").c_str(), L"rb", _SH_DENYNO);
    REQUIRE(other);
    const auto written = files->writeText({Folder::Saves, "quick.sav"}, "new");
    std::fclose(other); // before the checks, so the folder can always be deleted

    REQUIRE_FALSE(written.hasValue());
    CHECK(written.error().message.starts_with("Could not write saves/quick.sav: "));
    CHECK(contentsOf(paths.saves + "quick.sav") == "old");
    CHECK_FALSE(isOnDisk(paths.saves + "quick.sav.tmp"));

    // It works again as soon as the other program is done
    CHECK(files->writeText({Folder::Saves, "quick.sav"}, "new").hasValue());
}
#endif
