// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "log_file.h"
#include "../platform/temporary_folder.h"

#include <eclipse/platform/os_info.h>

#include <doctest/doctest.h>

#include <chrono>
#include <format>
#include <memory>
#include <regex>
#include <string>
#include <utility>
#include <vector>

using namespace eclipse::core;
using namespace eclipse::platform;

namespace {

    // 2026-12-29 18:30:05.123
    std::chrono::system_clock::time_point someTime()
    {
        using namespace std::chrono;
        return sys_days(year(2026) / 12 / 29) + 18h + 30min + 5s + 123ms;
    }

    std::string lineFor(std::string text)
    {
        return toLine({LogLevel::Info, LogChannel::Core, someTime(), std::move(text)});
    }

    // Fails the test if the log reports a problem
    std::shared_ptr<LogOutput> openLog(FileSystem& files)
    {
        const auto log = createLogFileAt(files, someTime(),
            [](const std::string& problem) { FAIL(problem); });
        REQUIRE(log.hasValue());
        return log.value();
    }

    std::vector<std::string> namesOfLogs(const FileSystem& files)
    {
        const auto listed = files.list({Folder::Logs, ""});
        REQUIRE(listed.hasValue());
        std::vector<std::string> names;
        for (const FileInfo& info : listed.value()) {
            names.push_back(info.name);
        }
        return names;
    }
} // namespace

TEST_CASE("A log line has the time, level, channel and text below each other")
{
    CHECK(toLine({LogLevel::Info, LogChannel::Core, someTime(), "Hello"})
        == "2026-12-29 18:30:05.123 Info    Core          Hello");
    CHECK(toLine({LogLevel::Warning, LogChannel::Presentation, someTime(), "Hello"})
        == "2026-12-29 18:30:05.123 Warning Presentation  Hello");
}

TEST_CASE("Nothing in a message can look like another message")
{
    const std::string start = lineFor("");

    CHECK(lineFor("one\ntwo\n\nthree") == start + "one\n    two\n    \n    three");
    CHECK(lineFor("one\r\ntwo\rthree") == start + "one\n    two\n    three");
    CHECK(lineFor("one\n\r\n") == start + "one");

    // Such as the start of a color in a terminal. Tabs and other letters stay
    CHECK(lineFor("\x1B[31mred\x7F") == start + "?[31mred?");
    CHECK(lineFor("a\tSk\xC3\xB6ll") == start + "a\tSk\xC3\xB6ll");
}

TEST_CASE("A log file starts with the version and system, and gets every message")
{
    const auto files = createPlaceholderFileSystem();
    Logger log;
    log.addOutput(openLog(*files));
    log.write(LogLevel::Warning, LogChannel::Mods, "one\ntwo");
    log.write(LogLevel::Info, LogChannel::World, "three");

    const std::string time = "\\d{4}-\\d\\d-\\d\\d \\d\\d:\\d\\d:\\d\\d\\.\\d{3}";
    const std::regex expected(
        "2026-12-29 18:30:05\\.123 Info    Core          Project Eclipse \\d+\\.\\d+\\.\\d+ on "
        + std::string(osName()) + "\n"
        + time + " Warning Mods          one\n    two\n"
        + time + " Info    World         three\n");
    const auto text = files->readText({Folder::Logs, "2026-12-29 18-30-05.log"});
    REQUIRE(text.hasValue());
    CAPTURE(text.value());
    CHECK(std::regex_match(text.value(), expected));
}

TEST_CASE("Every start of the game has its own log, also within a second")
{
    const auto files = createPlaceholderFileSystem();
    const auto first = openLog(*files);
    const auto second = openLog(*files);
    const auto third = openLog(*files);

    CHECK(namesOfLogs(*files) == std::vector<std::string>{
        "2026-12-29 18-30-05 2.log", "2026-12-29 18-30-05 3.log", "2026-12-29 18-30-05.log"});
}

TEST_CASE("Only the newest 10 logs are kept")
{
    const auto files = createPlaceholderFileSystem();
    files->addFile({Folder::Logs, "2025-01-01 10-00-00 12.log"}, "old");
    for (int day = 10; day < 21; ++day) {
        files->addFile({Folder::Logs, std::format("2026-11-{} 10-00-00.log", day)}, "old");
    }
    const auto log = openLog(*files);

    const std::vector<std::string> names = namesOfLogs(*files);
    REQUIRE(names.size() == 10);
    CHECK(names.front() == "2026-11-12 10-00-00.log");
    CHECK(names.back() == "2026-12-29 18-30-05.log");

    // Nothing more to delete, so exactly the oldest one goes next time
    const auto next = openLog(*files);
    CHECK(namesOfLogs(*files).size() == 10);
    CHECK(namesOfLogs(*files).front() == "2026-11-13 10-00-00.log");
}

TEST_CASE("Other files in the logs folder are never deleted")
{
    const auto files = createPlaceholderFileSystem();
    const std::vector<std::string> others{
        "notes.txt", "2026-01-01 10-00-00.txt", "2026-01-01 10-00-00 .log",
        "2026-01-01 10-00-00 a.log", "2026-01-01 10-00-0022.log", "2026-01-01 10-00-0x.log",
        "2026-01-01_10-00-00.log", "copy of 2026-01-01 10-00-00.log", ".log",
        "2026-12-01 10-00-00.log/a.txt"}; // a folder
    for (const std::string& name : others) {
        files->addFile({Folder::Logs, name}, "mine");
    }
    for (int day = 10; day < 25; ++day) {
        files->addFile({Folder::Logs, std::format("2026-11-{} 10-00-00.log", day)}, "old");
    }
    const auto log = openLog(*files);

    for (const std::string& name : others) {
        CAPTURE(name);
        CHECK(files->exists({Folder::Logs, name}));
    }
    CHECK(namesOfLogs(*files).size() == others.size() + 10);
}

TEST_CASE("A logs folder that cannot be used is an error")
{
    const auto files = createPlaceholderFileSystem();
    files->addFile({Folder::Logs, "2026-01-01 10-00-00.log"}, "old");
    files->setWritesFail(true);

    const auto log = createLogFile(*files, std::chrono::system_clock::now());
    REQUIRE_FALSE(log.hasValue());
    CHECK(log.error().message.starts_with("Could not write logs/"));
    CHECK(namesOfLogs(*files).size() == 1);
}

TEST_CASE("A disk that fills up later is reported once")
{
    const auto files = createPlaceholderFileSystem();
    std::vector<std::string> problems;
    const auto created = createLogFileAt(*files, someTime(),
        [&problems](const std::string& problem) { problems.push_back(problem); });
    REQUIRE(created.hasValue());
    Logger log;
    log.addOutput(created.value());

    log.write(LogLevel::Info, LogChannel::Core, "one");
    CHECK(problems.empty());

    files->setWritesFail(true);
    log.write(LogLevel::Info, LogChannel::Core, "two");
    log.write(LogLevel::Info, LogChannel::Core, "three");
    REQUIRE(problems.size() == 1);
    CHECK(problems[0] == "The log stops here. Could not write logs/2026-12-29 18-30-05.log");

    const std::string text = files->readText({Folder::Logs, "2026-12-29 18-30-05.log"}).value();
    CHECK(text.ends_with("one\n"));
}

TEST_CASE("Log files work in a real folder, also when an old one is still in use")
{
    const TemporaryFolder temporary;
    const auto files = createSdlFileSystem(temporary.folders());
    REQUIRE(files.hasValue());

    // Windows does not delete files that are open, and that must not stop the new log
    const auto oldest = files.value()->createFile({Folder::Logs, "2020-01-01 10-00-00.log"});
    REQUIRE(oldest.hasValue());
    for (int day = 10; day < 20; ++day) {
        const std::string name = std::format("2026-11-{} 10-00-00.log", day);
        REQUIRE(files.value()->writeText({Folder::Logs, name}, "old").hasValue());
    }

    {
        const auto log = createLogFile(*files.value(), std::chrono::system_clock::now());
        REQUIRE(log.hasValue());
        log.value()->write({LogLevel::Error, LogChannel::Core, someTime(), "The last line"});
    } // closes it, because readText() needs that on Windows

    const std::vector<std::string> names = namesOfLogs(*files.value());
    CHECK_FALSE(files.value()->exists({Folder::Logs, "2026-11-10 10-00-00.log"}));
    const auto text = files.value()->readText({Folder::Logs, names.back()});
    REQUIRE(text.hasValue());
    CHECK(text.value().ends_with("Error   Core          The last line\n"));
}
