// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/file_system.h>

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <chrono>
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

TEST_CASE("File system cleans up text that was edited by hand")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Settings, "settings.txt"};

    files->addFile(path, "\xEF\xBB\xBF" "one\r\ntwo\nthree\r\n");
    CHECK(files->readText(path).value() == "one\ntwo\nthree\n");

    // Only a pair counts, and the mark only counts at the start
    files->addFile(path, "a\rb\xEF\xBB\xBF");
    CHECK(files->readText(path).value() == "a\rb\xEF\xBB\xBF");

    files->addFile(path, "\xEF\xBB\xBF");
    CHECK(files->readText(path).value().empty());
}

TEST_CASE("File system does not change the bytes of a file")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Saves, "quick.sav"};

    REQUIRE(files->writeText(path, "\xEF\xBB\xBF" "a\r\n").hasValue());
    CHECK(files->readFile(path).value().size() == 6);
}

TEST_CASE("Placeholder file system does not write inside a file")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    REQUIRE(files->writeText({Folder::Saves, "a"}, "text").hasValue());

    CHECK_FALSE(files->writeText({Folder::Saves, "a/b"}, "text").hasValue());
    CHECK_FALSE(files->writeText({Folder::Saves, "a/b/c"}, "text").hasValue());
    CHECK(files->readText({Folder::Saves, "a"}).value() == "text");

    // Neither a similar name nor a file in another folder is in the way
    CHECK(files->writeText({Folder::Saves, "ab/c"}, "text").hasValue());
    CHECK(files->writeText({Folder::Logs, "a/b"}, "text").hasValue());
}

TEST_CASE("Placeholder file system treats capital letters as different and sorts them first")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    files->addFile({Folder::Mods, "sword.png"}, "lower");
    files->addFile({Folder::Mods, "Sword.png"}, "upper");
    files->addFile({Folder::Mods, "armor.png"}, "armor");

    CHECK(files->readText({Folder::Mods, "sword.png"}).value() == "lower");
    CHECK(files->readText({Folder::Mods, "Sword.png"}).value() == "upper");

    const auto listed = files->list({Folder::Mods, ""});
    REQUIRE(listed.hasValue());
    REQUIRE(listed.value().size() == 3);
    CHECK(listed.value()[0].name == "Sword.png");
    CHECK(listed.value()[1].name == "armor.png");
    CHECK(listed.value()[2].name == "sword.png");
}

TEST_CASE("Placeholder file system only gives files a time")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    files->addFile({Folder::Mods, "Frost/manifest.json"}, "{}");
    files->addFile({Folder::Mods, "readme.txt"}, "hello");

    const auto listed = files->list({Folder::Mods, ""});
    REQUIRE(listed.hasValue());
    REQUIRE(listed.value().size() == 2);
    CHECK(listed.value()[0].modified == std::chrono::system_clock::time_point{});
    CHECK(listed.value()[1].modified != std::chrono::system_clock::time_point{});
}

TEST_CASE("Placeholder file system refuses names that are not allowed")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Mods, "../../escape.txt"};
    const std::string expected = "Not a valid file name: ../../escape.txt";

    CHECK_FALSE(files->exists(path));
    CHECK(files->list(path).error().message.starts_with(expected));
    CHECK(files->readFile(path).error().message.starts_with(expected));
    CHECK(files->readText(path).error().message.starts_with(expected));
    CHECK(files->writeText(path, "text").error().message.starts_with(expected));
    CHECK(files->remove(path).error().message.starts_with(expected));
    CHECK(files->fullPath(path).error().message.starts_with(expected));

    CHECK(files->list({Folder::Mods, ""}).value().empty());
}

TEST_CASE("Placeholder file system lets a file grow")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Logs, "game.log"};
    files->addFile(path, "a long old log");

    const auto writer = files->createFile(path);
    REQUIRE(writer.hasValue());
    CHECK(files->readText(path).value().empty());

    REQUIRE(writer.value()->write("one\n").hasValue());
    CHECK(files->readText(path).value() == "one\n");
    REQUIRE(writer.value()->write("two\n").hasValue());
    CHECK(files->readText(path).value() == "one\ntwo\n");
}

TEST_CASE("Placeholder file system creates growing files only where it can write")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    files->addFile({Folder::Install, "game.txt"}, "original");
    files->addFile({Folder::Mods, "Frost/a.txt"}, "a");

    CHECK_FALSE(files->createFile({Folder::Install, "game.txt"}).hasValue());
    CHECK_FALSE(files->createFile({Folder::Logs, ""}).hasValue());
    CHECK_FALSE(files->createFile({Folder::Mods, "Frost"}).hasValue());
    CHECK_FALSE(files->createFile({Folder::Mods, "Frost/a.txt/b.txt"}).hasValue());
    CHECK_FALSE(files->createFile({Folder::Mods, "../a.txt"}).hasValue());

    CHECK(files->readText({Folder::Install, "game.txt"}).value() == "original");
    CHECK(files->readText({Folder::Mods, "Frost/a.txt"}).value() == "a");
}

TEST_CASE("Placeholder file system can fail while a file grows")
{
    const std::unique_ptr<PlaceholderFileSystem> files = createPlaceholderFileSystem();
    const FilePath path{Folder::Logs, "game.log"};
    const auto writer = files->createFile(path);
    REQUIRE(writer.hasValue());
    REQUIRE(writer.value()->write("one\n").hasValue());

    files->setWritesFail(true);
    CHECK_FALSE(writer.value()->write("two\n").hasValue());
    CHECK_FALSE(files->createFile(path).hasValue());
    CHECK(files->readText(path).value() == "one\n");

    // This writer stays broken, but a new one works
    files->setWritesFail(false);
    CHECK_FALSE(writer.value()->write("three\n").hasValue());
    CHECK(files->readText(path).value() == "one\n");
    CHECK(files->createFile(path).hasValue());
}
