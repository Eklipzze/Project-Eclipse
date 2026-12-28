#include <eclipse/platform/file_system.h>

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

using namespace eclipse::platform;

TEST_CASE("Placeholder file system starts with empty folders")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();

    for (const Folder folder : {Folder::Install, Folder::Saves,
        Folder::Settings, Folder::Logs, Folder::Mods}) {
            CHECK(files->exists({folder, ""}));

            const auto listed = files->list({folder, ""});
            REQUIRE(listed.hasValue());
            CHECK(listed.value().empty());
        }
}

TEST_CASE("Placeholder file system reads back what was written")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Saves, "quick.sav"};

    // Includes a zero byte, which must not end the file early
    const std::array data{std::byte{1}, std::byte{0}, std::byte{255}};
    REQUIRE(files->writeFile(path, data).hasValue());

    CHECK(files->exists(path));
    const auto read = files->readFile(path);
    REQUIRE(read.hasValue());
    CHECK(read.value() == std::vector<std::byte>(data.begin(), data.end()));

    // The same name in another folder is another file
    CHECK_FALSE(files->exists({Folder::Logs, "quick.sav"}));
}

TEST_CASE("Placeholder file system replaces the whole file")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Settings, "settings.txt"};

    REQUIRE(files->writeText(path, "a long first text").hasValue());
    REQUIRE(files->writeText(path, "short").hasValue());
    CHECK(files->readText(path).value() == "short");

    REQUIRE(files->writeText(path, "").hasValue());
    CHECK(files->exists(path));
    CHECK(files->readText(path).value().empty());
}

TEST_CASE("Placeholder file system reports a missing file by name")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Settings, "settings.txt"};

    CHECK_FALSE(files->exists(path));
    CHECK_FALSE(files->readFile(path).hasValue());
    CHECK_FALSE(files->list({Folder::Mods, "missing"}).hasValue());

    const auto text = files->readText(path);
    REQUIRE_FALSE(text.hasValue());
    CHECK(text.error().message.find("settings.txt") != std::string::npos);
}

TEST_CASE("Placeholder file system lists what is directly in a folder, sorted by name")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    files->addFile({Folder::Mods, "readme.txt"}, "hello");
    files->addFile({Folder::Mods, "Frost/manifest.json"}, "{}");
    files->addFile({Folder::Mods, "Frost/records/blade.json"}, "{}");
    files->addFile({Folder::Mods, "Frost-Extra/manifest.json"}, "{}");
    files->addFile({Folder::Saves, "quick.sav"}, "save");

    const auto listed = files->list({Folder::Mods, ""});
    REQUIRE(listed.hasValue());
    REQUIRE(listed.value().size() == 3);

    CHECK(listed.value()[0].name == "Frost");
    CHECK(listed.value()[0].isFolder);
    CHECK(listed.value()[0].size == 0);
    CHECK(listed.value()[1].name == "Frost-Extra");
    CHECK(listed.value()[2].name == "readme.txt");
    CHECK_FALSE(listed.value()[2].isFolder);
    CHECK(listed.value()[2].size == 5);

    const auto inside = files->list({Folder::Mods, "Frost"});
    REQUIRE(inside.hasValue());
    REQUIRE(inside.value().size() == 2);
    CHECK(inside.value()[0].name == "manifest.json");
    CHECK(inside.value()[1].name == "records");
}

TEST_CASE("Placeholder file system deletes files but not folders")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Mods, "Frost/manifest.json"};
    files->addFile(path, "{}");

    CHECK_FALSE(files->remove({Folder::Mods, "Frost"}).hasValue());
    CHECK_FALSE(files->remove({Folder::Mods, ""}).hasValue());
    CHECK(files->exists(path));

    CHECK(files->remove(path).hasValue());
    CHECK_FALSE(files->exists(path));
    CHECK(files->remove(path).hasValue()); // already gone
}

TEST_CASE("Placeholder file system keeps the old file when writing fails")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Saves, "quick.sav"};
    REQUIRE(files->writeText(path, "old").hasValue());

    files->setWritesFail(true);
    CHECK_FALSE(files->writeText(path, "new").hasValue());
    CHECK(files->readText(path).value() == "old");

    files->setWritesFail(false);
    CHECK(files->writeText(path, "new").hasValue());
    CHECK(files->readText(path).value() == "new");
}

TEST_CASE("Placeholder file system cannot change the install folder")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Install, "content/game.txt"};
    files->addFile(path, "original");

    CHECK_FALSE(files->writeText(path, "changed").hasValue());
    CHECK_FALSE(files->remove(path).hasValue());
    CHECK(files->readText(path).value() == "original");
}

TEST_CASE("Placeholder file system does not write a file over a folder")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    files->addFile({Folder::Mods, "Frost/manifest.json"}, "{}");

    CHECK_FALSE(files->writeText({Folder::Mods, "Frost"}, "text").hasValue());
    CHECK_FALSE(files->writeText({Folder::Mods, ""}, "text").hasValue());
}

TEST_CASE("Placeholder file system gives every file a different full path")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();

    const auto save = files->fullPath({Folder::Saves, "a.txt"});
    const auto log = files->fullPath({Folder::Logs, "a.txt"});
    REQUIRE(save.hasValue());
    REQUIRE(log.hasValue());
    CHECK(save.value() != log.value());
}
