// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "sdl_file_system.h"
#include "temporary_folder.h"

#include <doctest/doctest.h>

#include <cstdio>
#include <cstdlib>
#include <chrono>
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
    CHECK_FALSE(files->createFile({Folder::Mods, "Linked/a.txt"}).hasValue());
    CHECK_FALSE(files->createFile({Folder::Mods, "Linked/New/a.txt"}).hasValue());
    CHECK_FALSE(files->writeText({Folder::Mods, "Linked/a.txt"}, "new").hasValue());
    CHECK_FALSE(files->writeText({Folder::Mods, "Linked/New/a.txt"}, "new").hasValue());
    CHECK_FALSE(files->remove({Folder::Mods, "Linked/a.txt"}).hasValue());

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
    CHECK_FALSE(files->createFile({Folder::Mods, "Linked/a.txt"}).hasValue());
    CHECK_FALSE(files->createFile({Folder::Mods, "Linked/New/a.txt"}).hasValue());
    CHECK_FALSE(files->writeText({Folder::Mods, "Linked/a.txt"}, "new").hasValue());
    CHECK_FALSE(files->writeText({Folder::Mods, "Linked/New/a.txt"}, "new").hasValue());
    CHECK_FALSE(files->remove({Folder::Mods, "Linked/a.txt"}).hasValue());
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

TEST_CASE("Listing shows the files and folders directly inside")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.mods + "Frost/Sk\xC3\xB6ll.txt", "12345");
    putFile(paths.mods + "Frost/Peaks/deeper.txt", "a");

    // Yesterday, so the date must really come from the disk
    const std::filesystem::path file = toPath(paths.mods + "Frost/Sk\xC3\xB6ll.txt");
    const auto yesterday = std::chrono::system_clock::now() - std::chrono::hours(24);
    std::filesystem::last_write_time(
        file, std::filesystem::last_write_time(file) - std::chrono::hours(24));

    const auto mods = files->list({Folder::Mods, ""});
    REQUIRE(mods.hasValue());
    REQUIRE(mods.value().size() == 1);
    CHECK(mods.value()[0].name == "Frost");
    CHECK(mods.value()[0].isFolder);

    const auto listed = files->list({Folder::Mods, "Frost"});
    REQUIRE(listed.hasValue());
    REQUIRE(listed.value().size() == 2);

    const FileInfo& folder = listed.value()[0];
    CHECK(folder.name == "Peaks");
    CHECK(folder.isFolder);
    CHECK(folder.size == 0);
    CHECK(folder.modified == std::chrono::system_clock::time_point{});

    const FileInfo& text = listed.value()[1];
    CHECK(text.name == "Sk\xC3\xB6ll.txt");
    CHECK_FALSE(text.isFolder);
    CHECK(text.size == 5);
    CHECK(text.modified > yesterday - std::chrono::minutes(1));
    CHECK(text.modified < yesterday + std::chrono::minutes(1));
}

TEST_CASE("Listing has the same order on every system, and in the placeholder")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    const auto placeholder = createPlaceholderFileSystem();

    for (const char* name : {"\xC3\xB6l.txt", "a.txt", "_c.txt", "B.txt", "a b.txt", "Z/a.txt"}) {
        putFile(paths.mods + name, "a");
        placeholder->addFile({Folder::Mods, name}, "a");
    }

    const auto namesIn = [](const FileSystem& system) {
        std::vector<std::string> names;
        const auto listed = system.list({Folder::Mods, ""});
        REQUIRE(listed.hasValue());
        for (const FileInfo& info : listed.value()) {
            names.push_back(info.name);
        }
        return names;
    };
    const std::vector<std::string> expected{"B.txt", "Z", "_c.txt", "a b.txt", "a.txt", "\xC3\xB6l.txt"};
    CHECK(namesIn(*files) == expected);
    CHECK(namesIn(*placeholder) == expected);
}

TEST_CASE("Listing leaves out unfinished files and names that cannot be opened")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.saves + "quick.sav", "save");
    putFile(paths.saves + "quick.sav.tmp", "unfinished");
    putFile(paths.saves + "OLD.TMP", "unfinished");
    putFile(paths.saves + std::string(101, 'a'), "the name is too long");

    const auto listed = files->list({Folder::Saves, ""});
    REQUIRE(listed.hasValue());
    REQUIRE(listed.value().size() == 1);
    CHECK(listed.value()[0].name == "quick.sav");
}

TEST_CASE("Listing an empty folder gives nothing, and a missing one is an error")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.mods + "a.txt", "a");

    const auto empty = files->list({Folder::Saves, ""});
    REQUIRE(empty.hasValue());
    CHECK(empty.value().empty());

    const auto errorFor = [&](const std::string& name) {
        const auto listed = files->list({Folder::Mods, name});
        REQUIRE_FALSE(listed.hasValue());
        return listed.error().message;
    };
    CHECK(errorFor("missing").starts_with("Could not list mods/missing: "));
    CHECK(errorFor("a.txt").starts_with("Could not list mods/a.txt: "));
    CHECK(errorFor("..").starts_with("Not a valid file name: .."));
}

TEST_CASE("Deleting removes only that file, and is fine if it is already gone")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.saves + "Sk\xC3\xB6ll.sav", "a");
    putFile(paths.saves + "other.sav", "b");

    const FilePath path{Folder::Saves, "Sk\xC3\xB6ll.sav"};
    CHECK(files->remove(path).hasValue());
    CHECK_FALSE(isOnDisk(paths.saves + path.name));
    CHECK(isOnDisk(paths.saves + "other.sav"));

    CHECK(files->remove(path).hasValue());
    CHECK(files->remove({Folder::Saves, "missing/a.sav"}).hasValue());
}

TEST_CASE("Deleting is refused for folders and where the game may not write")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.install + "a.txt", "install");
    std::filesystem::create_directories(toPath(paths.mods + "Empty"));

    const auto errorFor = [&](const FilePath& path) {
        const auto removed = files->remove(path);
        REQUIRE_FALSE(removed.hasValue());
        return removed.error().message;
    };
    CHECK(errorFor({Folder::Install, "a.txt"})
        == "The game cannot change its install folder: install/a.txt");
    CHECK(errorFor({Folder::Mods, "Empty"}) == "mods/Empty is a folder, not a file");
    CHECK(errorFor({Folder::Saves, ""}) == "saves/ is a folder, not a file");
    CHECK(errorFor({Folder::Mods, "../a.txt"}).starts_with("Not a valid file name: ../a.txt"));

    CHECK(isOnDisk(paths.install + "a.txt"));
    CHECK(isOnDisk(paths.mods + "Empty"));
    CHECK(isOnDisk(paths.saves));
}

#ifdef _WIN32
TEST_CASE("Deleting a file that is read-only or in use is an error")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.saves + "quick.sav", "save");
    const std::filesystem::path save = toPath(paths.saves + "quick.sav");

    std::filesystem::permissions(save, std::filesystem::perms::owner_read);
    const auto readOnly = files->remove({Folder::Saves, "quick.sav"});
    std::filesystem::permissions(save, std::filesystem::perms::all); // so it can be deleted

    std::FILE* other = _wfsopen(save.c_str(), L"rb", _SH_DENYNO);
    REQUIRE(other);
    const auto inUse = files->remove({Folder::Saves, "quick.sav"});
    std::fclose(other); // before the checks, so the folder can always be deleted

    REQUIRE_FALSE(readOnly.hasValue());
    CHECK(readOnly.error().message.starts_with("Could not delete saves/quick.sav: "));
    REQUIRE_FALSE(inUse.hasValue());
    CHECK(inUse.error().message.starts_with("Could not delete saves/quick.sav: "));
    CHECK(contentsOf(paths.saves + "quick.sav") == "save");
}
#endif

TEST_CASE("A growing file has every text in order, and can be read while it is open")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);

    const auto writer = files->createFile({Folder::Logs, "game.log"});
    REQUIRE(writer.hasValue());
    CHECK(contentsOf(paths.logs + "game.log").empty());

    REQUIRE(writer.value()->write("one\n").hasValue());
    CHECK(contentsOf(paths.logs + "game.log") == "one\n");
    REQUIRE(writer.value()->write("").hasValue());
    REQUIRE(writer.value()->write("two\r\n").hasValue());
    CHECK(contentsOf(paths.logs + "game.log") == "one\ntwo\r\n");
}

TEST_CASE("A growing file replaces the old one, and creates the folders before it")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    const std::string name = "Sk\xC3\xB6ll/\xE9\xBE\x8D.log"; // an o with dots, and a dragon

    for (const std::string text : {"a long old log", "new"}) {
        const auto writer = files->createFile({Folder::Logs, name});
        REQUIRE(writer.hasValue());
        REQUIRE(writer.value()->write(text).hasValue());
        CHECK(contentsOf(paths.logs + name) == text);
    }
}

TEST_CASE("A growing file is refused where the game may not write")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.install + "a.txt", "install");
    putFile(paths.mods + "Frost/a.txt", "a");

    const auto errorFor = [&](const FilePath& path) {
        const auto created = files->createFile(path);
        REQUIRE_FALSE(created.hasValue());
        return created.error().message;
    };
    CHECK(errorFor({Folder::Install, "a.txt"})
        == "The game cannot change its install folder: install/a.txt");
    CHECK(errorFor({Folder::Logs, ""}) == "logs/ is a folder, not a file");
    CHECK(errorFor({Folder::Mods, "Frost"}) == "mods/Frost is a folder, not a file");
    CHECK(errorFor({Folder::Mods, "Frost/a.txt/b.txt"}).starts_with(
        "Could not change mods/Frost/a.txt/b.txt: "));
    CHECK(errorFor({Folder::Mods, "../a.txt"}).starts_with("Not a valid file name: ../a.txt"));

    CHECK(contentsOf(paths.install + "a.txt") == "install");
    CHECK(contentsOf(paths.mods + "Frost/a.txt") == "a");
}

TEST_CASE("A growing file replaces a link instead of writing through it")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    putFile(paths.saves + "quick.sav", "save");

    // Two names for one file. Unlike other links, every Windows user may create these
    std::filesystem::create_hard_link(toPath(paths.saves + "quick.sav"),
                                      toPath(paths.logs + "game.log"));

    const auto writer = files->createFile({Folder::Logs, "game.log"});
    REQUIRE(writer.hasValue());
    REQUIRE(writer.value()->write("log").hasValue());
    CHECK(contentsOf(paths.logs + "game.log") == "log");
    CHECK(contentsOf(paths.saves + "quick.sav") == "save");
}

#ifdef _WIN32
TEST_CASE("A growing file that cannot be written is an error, and stays one")
{
    const TemporaryFolder temporary;
    const FolderPaths paths = temporary.folders();
    const auto files = openFiles(paths);
    auto created = files->createFile({Folder::Logs, "game.log"});
    REQUIRE(created.hasValue());
    std::unique_ptr<FileWriter> writer = std::move(created.value());

    // Acts like another program that has locked the start of the file
    std::FILE* other = _wfsopen(toPath(paths.logs + "game.log").c_str(), L"rb", _SH_DENYNO);
    REQUIRE(other);
    REQUIRE(_locking(_fileno(other), _LK_NBLCK, 100) == 0);
    const auto locked = writer->write("one");
    std::fclose(other); // before the checks, so the folder can always be deleted

    const auto later = writer->write("two");
    writer.reset();
    REQUIRE_FALSE(locked.hasValue());
    CHECK(locked.error().message.starts_with("Could not write logs/game.log: ")); // and why
    REQUIRE_FALSE(later.hasValue());
    CHECK(later.error().message == "Could not write logs/game.log");
}
#endif
