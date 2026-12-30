// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/settings_file.h>

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace eclipse::platform;

namespace {

    const FilePath kPath{Folder::Settings, "settings.txt"};

    std::unique_ptr<PlaceholderFileSystem> filesWith(const std::string& settings)
    {
        auto files = createPlaceholderFileSystem();
        files->addFile(kPath, settings);
        return files;
    }

    SettingsFile load(const FileSystem& files)
    {
        auto settings = SettingsFile::load(files);
        REQUIRE(settings.hasValue());
        return std::move(settings.value());
    }

    std::string savedText(const FileSystem& files)
    {
        const auto text = files.readText(kPath);
        REQUIRE(text.hasValue());
        return text.value();
    }

    std::optional<Binding> jumpKey(const InputBindings& bindings)
    {
        return bindings.find(InputContext::OnFoot, Action::Jump, Device::KeyboardMouse);
    }

} // namespace

TEST_CASE("Settings are split into sections")
{
    const auto files = filesWith("# at the top\n"
                                 "[Bindings]\n"
                                 "a = 1\n"
                                 "  [Audio]\t\r\n" // spaces around it do not matter
                                 "# loud\n"
                                 "b = [2]\n"
                                 "[c] = 3"); // no new line at the end
    const SettingsFile settings = load(*files);

    CHECK(settings.section("Bindings") == "a = 1\n");
    CHECK(settings.section("Audio") == "# loud\nb = [2]\n[c] = 3\n");
    CHECK(settings.section("Display").empty());
    CHECK(settings.section("").empty()); // the top belongs to no section
}

TEST_CASE("Settings without a file, or with an empty one, have no sections")
{
    const auto missing = createPlaceholderFileSystem();
    CHECK(load(*missing).section("Bindings").empty());

    const auto empty = filesWith("");
    SettingsFile settings = load(*empty);
    CHECK(settings.section("Bindings").empty());

    settings.setSection("Bindings", "a = 1\n");
    REQUIRE(settings.save(*empty).hasValue());
    CHECK(savedText(*empty) == "[Bindings]\na = 1\n");
}

TEST_CASE("Saving settings keeps everything that was not changed")
{
    const std::string start = "text before the first section\n\n";
    const std::string other = "[Future]\n# from a newer version\nx = 1\n"
                              "[Bindings]\nthe second one\n"
                              "[ odd name]\n\n\n[]\n  [Empty]\n";
    const auto files = filesWith(start + "[Bindings]\nold = 1\n\n" + other);

    SettingsFile settings = load(*files);
    REQUIRE(settings.save(*files).hasValue());
    CHECK(savedText(*files) == start + "[Bindings]\nold = 1\n\n" + other);

    settings.setSection("Bindings", "new = 2"); // changes only the first one
    REQUIRE(settings.save(*files).hasValue());
    CHECK(savedText(*files) == start + "[Bindings]\nnew = 2\n\n" + other);

    // Saving again and again does not add empty lines
    SettingsFile again = load(*files);
    again.setSection("Bindings", again.section("Bindings"));
    REQUIRE(again.save(*files).hasValue());
    CHECK(savedText(*files) == start + "[Bindings]\nnew = 2\n\n" + other);
}

TEST_CASE("A new section is added at the end")
{
    const auto files = filesWith("[Audio]\nvolume = 5");
    SettingsFile settings = load(*files);
    settings.setSection("Bindings", "a = 1\n");

    REQUIRE(settings.save(*files).hasValue());
    CHECK(savedText(*files) == "[Audio]\nvolume = 5\n\n[Bindings]\na = 1\n");
}

TEST_CASE("Bindings that are changed and saved are the same after loading")
{
    const auto files = createPlaceholderFileSystem();
    InputBindings changed;
    REQUIRE(changed.rebind(InputContext::OnFoot, Action::Jump, Key::G).hasValue());
    REQUIRE(saveBindings(*files, changed).hasValue());

    InputBindings loaded;
    CHECK(loadBindings(*files, loaded).empty());
    CHECK(loaded.toText() == changed.toText());
}

TEST_CASE("Starting without a settings file writes one with the default bindings")
{
    const auto files = createPlaceholderFileSystem();
    InputBindings bindings;
    CHECK(loadBindings(*files, bindings).empty());

    CHECK(bindings.toText() == InputBindings().toText());
    CHECK(savedText(*files)
          == "# Project Eclipse settings\n\n[Bindings]\n" + InputBindings().toText());
}

TEST_CASE("Starting reports wrong lines and does not change the settings file")
{
    const std::string text = "[Bindings]\n"
                             "OnFoot.Jump = Key:G\n"
                             "OnFoot.Sneak = Key:Oops\n"
                             "[Audio]\nvolume = 5\n"; // not a binding, but not a mistake
    const auto files = filesWith(text);
    InputBindings bindings;
    const std::vector<std::string> problems = loadBindings(*files, bindings);

    REQUIRE(problems.size() == 1);
    CHECK(problems[0].ends_with(": OnFoot.Sneak = Key:Oops"));
    CHECK(jumpKey(bindings) == Binding{Key::G});
    CHECK(bindings.find(InputContext::OnFoot, Action::Sneak, Device::KeyboardMouse)
          == Binding{Key::LeftCtrl});
    CHECK(savedText(*files) == text);
}

TEST_CASE("Starting with a settings file that cannot be read never writes to it")
{
    // Something with that name is there, but it is a folder
    const auto files = createPlaceholderFileSystem();
    files->addFile({Folder::Settings, "settings.txt/a.txt"}, "a");
    CHECK_FALSE(SettingsFile::load(*files).hasValue());

    InputBindings bindings;
    const std::vector<std::string> problems = loadBindings(*files, bindings);

    // Only one problem, so it did not try to save
    REQUIRE(problems.size() == 1);
    CHECK(problems[0] == files->readText(kPath).error().message);
    CHECK(bindings.toText() == InputBindings().toText());
}

TEST_CASE("Starting reports when the new settings file cannot be saved")
{
    const auto files = createPlaceholderFileSystem();
    files->setWritesFail(true);
    InputBindings bindings;
    const std::vector<std::string> problems = loadBindings(*files, bindings);

    REQUIRE(problems.size() == 1);
    CHECK(problems[0].starts_with("Could not write settings/settings.txt: "));
    CHECK(bindings.toText() == InputBindings().toText());
    CHECK_FALSE(files->exists(kPath));
}

TEST_CASE("Capital letters in a section name do not matter")
{
    const auto files = filesWith("[bindings]\nOnFoot.Jump = Key:G\n");
    InputBindings bindings;
    CHECK(loadBindings(*files, bindings).empty());
    CHECK(jumpKey(bindings) == Binding{Key::G});

    // Saving does not add a second section, and keeps the name as the player wrote it
    REQUIRE(saveBindings(*files, bindings).hasValue());
    CHECK(savedText(*files) == "[bindings]\n" + bindings.toText());
}

TEST_CASE("Saving the bindings keeps the other sections")
{
    const auto files = filesWith("[Bindings]\nOnFoot.Jump = Key:G\n\n[Audio]\nvolume = 5\n");
    REQUIRE(saveBindings(*files, InputBindings()).hasValue());
    CHECK(savedText(*files)
          == "[Bindings]\n" + InputBindings().toText() + "\n[Audio]\nvolume = 5\n");
}

TEST_CASE("Saving the bindings fails if the settings file cannot be read or written")
{
    const auto unreadable = createPlaceholderFileSystem();
    unreadable->addFile({Folder::Settings, "settings.txt/a.txt"}, "a");
    const auto notRead = saveBindings(*unreadable, InputBindings());
    REQUIRE_FALSE(notRead.hasValue());
    // The error comes from reading, so it did not try to write
    CHECK(notRead.error().message == unreadable->readText(kPath).error().message);

    const auto full = filesWith("[Audio]\nvolume = 5\n");
    full->setWritesFail(true);
    CHECK_FALSE(saveBindings(*full, InputBindings()).hasValue());
    CHECK(savedText(*full) == "[Audio]\nvolume = 5\n");
}
