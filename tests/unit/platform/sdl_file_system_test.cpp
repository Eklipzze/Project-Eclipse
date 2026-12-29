#include "sdl_file_system.h"
#include "temporary_folder.h"

#include <doctest/doctest.h>

#include <cstdio>
#include <utility>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <cstddef>
#include <vector>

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
