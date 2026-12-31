// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/thread_name.h>

#include <doctest/doctest.h>

#include <string>
#include <thread>

using namespace eclipse::platform;

namespace {

    // Names a new thread, and returns the name it then has. Never names the thread that
    // runs the tests, because that would rename the whole test program on Linux
    std::string nameAfterSetting(const std::string& name)
    {
        std::string result;
        std::thread thread([&] {
            setThreadName(name);
            result = threadName();
        });
        thread.join();
        return result;
    }
} // namespace

TEST_CASE("A thread has the name it was given")
{
    CHECK(nameAfterSetting("Worker 1") == "Worker 1");
    CHECK(nameAfterSetting("Exactly 15 long") == "Exactly 15 long");
}

TEST_CASE("Linux keeps the first 15 characters of a longer thread name")
{
#ifdef _WIN32
    CHECK(nameAfterSetting("Sixteen long now") == "Sixteen long now");
#else
    CHECK(nameAfterSetting("Sixteen long now") == "Sixteen long no");
#endif
}

TEST_CASE("Other characters in a thread name become question marks")
{
    CHECK(nameAfterSetting("Caf\xC3\xA9\n1") == "Caf???1"); // the first is two bytes in UTF-8
}

TEST_CASE("Naming a thread doesn't change the others")
{
    const std::string before = threadName();
    CHECK(nameAfterSetting("Worker 2") == "Worker 2");
    CHECK(threadName() == before);
}
