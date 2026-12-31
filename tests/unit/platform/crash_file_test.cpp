// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "crash_file.h"

#include <doctest/doctest.h>

#include <chrono>
#include <string>
#include <vector>

using namespace eclipse::platform;

namespace {

#ifdef _WIN32
    const std::string kEnd = " crash.dmp";
#else
    const std::string kEnd = " crash.txt";
#endif

    const std::chrono::system_clock::time_point kTime =
        std::chrono::sys_days{std::chrono::January / 9 / 2027} + std::chrono::hours(18);

    std::vector<std::string> logNames(const FileSystem& files)
    {
        const auto listed = files.list({Folder::Logs, ""});
        std::vector<std::string> names;
        for (const FileInfo& info : listed.value()) {
            names.push_back(info.name);
        }
        return names;
    }
} // namespace

TEST_CASE("A crash file has the time in its name, and is only created by a crash")
{
    const auto files = createPlaceholderFileSystem();

    const Result<std::string> path = prepareCrashFile(*files, kTime);

    REQUIRE(path.hasValue());
    const std::string name = "2027-01-09 18-00-00" + kEnd;
    CHECK(path.value() == files->fullPath({Folder::Logs, name}).value());
    CHECK_FALSE(files->exists({Folder::Logs, name}));
}

TEST_CASE("Only the newest 5 crash files are kept")
{
    const auto files = createPlaceholderFileSystem();
    for (int day = 1; day <= 7; ++day) {
        files->addFile({Folder::Logs, "2027-01-0" + std::to_string(day) + " 10-00-00" + kEnd}, "x");
    }

    REQUIRE(prepareCrashFile(*files, kTime).hasValue());

    const std::vector<std::string> names = logNames(*files);
    REQUIRE(names.size() == 5);
    CHECK(names.front() == "2027-01-03 10-00-00" + kEnd);
    CHECK(names.back() == "2027-01-07 10-00-00" + kEnd);
}

TEST_CASE("Other files in the logs folder are never deleted with the old crash files")
{
    const auto files = createPlaceholderFileSystem();
    for (int day = 1; day <= 5; ++day) {
        files->addFile({Folder::Logs, "2027-01-0" + std::to_string(day) + " 10-00-00" + kEnd}, "x");
    }
    const std::vector<std::string> others = {
        "2026-01-01 10-00-00.log", "2026-01-01 10-00-00" + kEnd + ".zip", "2026-01-01" + kEnd,
        "2026-01-01 1x-00-00" + kEnd, "My 2026-01-01 10-00-00" + kEnd, "notes.txt"};
    for (const std::string& name : others) {
        files->addFile({Folder::Logs, name}, "x");
    }

    REQUIRE(prepareCrashFile(*files, kTime).hasValue());

    CHECK(logNames(*files).size() == 5 + others.size());
}

TEST_CASE("Old crash files that can't be deleted don't stop the crash handler")
{
    const auto files = createPlaceholderFileSystem();
    for (int day = 1; day <= 7; ++day) {
        files->addFile({Folder::Logs, "2027-01-0" + std::to_string(day) + " 10-00-00" + kEnd}, "x");
    }
    files->setWritesFail(true);

    CHECK(prepareCrashFile(*files, kTime).hasValue());
}
