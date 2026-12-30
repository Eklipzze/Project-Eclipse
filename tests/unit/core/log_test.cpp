// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/log.h>

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <format>
#include <functional>
#include <stdexcept>
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

using namespace eclipse::core;

namespace {

    // Keeps the messages, so a test can look at them
    class StoredMessages : public LogOutput {
    public:
        void write(const LogMessage& message) override { messages.push_back(message); }

        std::vector<LogMessage> messages;
    };

    // Does something every time it gets a message
    class CallsFunction : public LogOutput {
    public:
        void write(const LogMessage&) override { function(); }

        std::function<void()> function;
    };

    // Counts how often it is turned into text
    struct CountsFormatting {
        int* count;
    };
} // namespace

template <>
struct std::formatter<CountsFormatting> : std::formatter<int> {
    auto format(const CountsFormatting& value, std::format_context& context) const
    {
        ++*value.count;
        return std::formatter<int>::format(*value.count, context);
    }
};

TEST_CASE("Every log level has a name")
{
    CHECK(levelName(LogLevel::Debug) == "Debug");
    CHECK(levelName(LogLevel::Info) == "Info");
    CHECK(levelName(LogLevel::Warning) == "Warning");
    CHECK(levelName(LogLevel::Error) == "Error");
}

TEST_CASE("Every log channel has its own name")
{
    std::set<std::string_view> names;
    for (std::size_t i = 0; i < kLogChannelCount; ++i) {
        names.insert(channelName(static_cast<LogChannel>(i)));
    }

    CHECK(names.size() == kLogChannelCount);
    CHECK_FALSE(names.contains("Unknown"));
    CHECK(channelName(LogChannel::Platform) == "Platform");
    CHECK(channelName(LogChannel::Mods) == "Mods");

    // Fails when a channel was added without changing kLogChannelCount
    CHECK(channelName(static_cast<LogChannel>(kLogChannelCount)) == "Unknown");
}

TEST_CASE("Logger puts the values into the text")
{
    Logger log;
    const auto stored = std::make_shared<StoredMessages>();
    log.addOutput(stored);

    const std::string name = "FrostPeaks";
    log.log(LogLevel::Warning, LogChannel::Mods, "{} needs version {}", name, 2);

    REQUIRE(stored->messages.size() == 1);
    CHECK(stored->messages[0].level == LogLevel::Warning);
    CHECK(stored->messages[0].channel == LogChannel::Mods);
    CHECK(stored->messages[0].text == "FrostPeaks needs version 2");
}

TEST_CASE("Logger does not change text that is only a value")
{
    Logger log;
    const auto stored = std::make_shared<StoredMessages>();
    log.addOutput(stored);

    const std::string fromMod = "{} {0} }{";
    log.log(LogLevel::Info, LogChannel::Mods, "{}", fromMod);
    log.write(LogLevel::Info, LogChannel::Mods, fromMod);

    REQUIRE(stored->messages.size() == 2);
    CHECK(stored->messages[0].text == fromMod);
    CHECK(stored->messages[1].text == fromMod);
}

TEST_CASE("The log functions use the game's logger and their own level")
{
    const auto stored = std::make_shared<StoredMessages>();
    logger().addOutput(stored);
    logger().setLevel(LogLevel::Debug);

    logDebug(LogChannel::Core, "debug {}", 1);
    logInfo(LogChannel::World, "info {}", 2);
    logWarning(LogChannel::Mods, "warning {}", 3);
    logError(LogChannel::Tools, "error {}", 4);
    logger().removeOutput(stored);
    logInfo(LogChannel::Core, "after removing the output");

    REQUIRE(stored->messages.size() == 4);
    CHECK(stored->messages[0].level == LogLevel::Debug);
    CHECK(stored->messages[0].channel == LogChannel::Core);
    CHECK(stored->messages[0].text == "debug 1");
    CHECK(stored->messages[1].level == LogLevel::Info);
    CHECK(stored->messages[1].channel == LogChannel::World);
    CHECK(stored->messages[1].text == "info 2");
    CHECK(stored->messages[2].level == LogLevel::Warning);
    CHECK(stored->messages[2].channel == LogChannel::Mods);
    CHECK(stored->messages[2].text == "warning 3");
    CHECK(stored->messages[3].level == LogLevel::Error);
    CHECK(stored->messages[3].channel == LogChannel::Tools);
    CHECK(stored->messages[3].text == "error 4");
}

TEST_CASE("Logger gives a message to every output once, with the time")
{
    Logger log;
    const auto first = std::make_shared<StoredMessages>();
    const auto second = std::make_shared<StoredMessages>();
    log.addOutput(first);
    log.addOutput(second);
    log.addOutput(first); // already there

    const auto before = std::chrono::system_clock::now();
    log.write(LogLevel::Error, LogChannel::World, "The cell is missing");
    const auto after = std::chrono::system_clock::now();

    for (const auto& output : {first, second}) {
        REQUIRE(output->messages.size() == 1);
        CHECK(output->messages[0].level == LogLevel::Error);
        CHECK(output->messages[0].channel == LogChannel::World);
        CHECK(output->messages[0].text == "The cell is missing");
        CHECK(output->messages[0].time >= before);
        CHECK(output->messages[0].time <= after);
    }
}

TEST_CASE("Logger works without outputs and ignores an empty one")
{
    Logger log;
    log.write(LogLevel::Error, LogChannel::Core, "nobody sees this");
    log.addOutput(nullptr);
    log.write(LogLevel::Error, LogChannel::Core, "nobody sees this either");
    log.removeOutput(nullptr);
}

TEST_CASE("Logger stops writing to an output that was removed")
{
    Logger log;
    const auto removed = std::make_shared<StoredMessages>();
    const auto kept = std::make_shared<StoredMessages>();
    log.addOutput(removed);
    log.addOutput(kept);

    log.write(LogLevel::Info, LogChannel::Core, "one");
    log.removeOutput(removed);
    log.write(LogLevel::Info, LogChannel::Core, "two");

    CHECK(removed->messages.size() == 1);
    CHECK(kept->messages.size() == 2);
}

TEST_CASE("Logger starts with the level for this kind of build")
{
    const Logger log;

#ifdef NDEBUG
    CHECK_FALSE(log.isEnabled(LogLevel::Debug, LogChannel::Core));
#else
    CHECK(log.isEnabled(LogLevel::Debug, LogChannel::Core));
#endif
    CHECK(log.isEnabled(LogLevel::Info, LogChannel::Core));
}

TEST_CASE("Logger leaves out messages below the level in every channel")
{
    Logger log;
    const auto stored = std::make_shared<StoredMessages>();
    log.addOutput(stored);
    log.setLevel(LogLevel::Warning);

    for (std::size_t i = 0; i < kLogChannelCount; ++i) {
        const auto channel = static_cast<LogChannel>(i);
        stored->messages.clear();

        log.write(LogLevel::Debug, channel, "debug");
        log.write(LogLevel::Info, channel, "info");
        log.write(LogLevel::Warning, channel, "warning");
        log.write(LogLevel::Error, channel, "error");

        REQUIRE(stored->messages.size() == 2);
        CHECK(stored->messages[0].text == "warning");
        CHECK(stored->messages[1].text == "error");
    }
}

TEST_CASE("Logger can have a different level in one channel")
{
    Logger log;
    log.setLevel(LogLevel::Warning);
    log.setLevel(LogChannel::Mods, LogLevel::Debug);

    CHECK(log.isEnabled(LogLevel::Debug, LogChannel::Mods));
    CHECK_FALSE(log.isEnabled(LogLevel::Info, LogChannel::Presentation));
    CHECK_FALSE(log.isEnabled(LogLevel::Info, LogChannel::Tools));

    // The level for every channel replaces it again
    log.setLevel(LogLevel::Error);
    CHECK_FALSE(log.isEnabled(LogLevel::Warning, LogChannel::Mods));
}

TEST_CASE("Logger does not format messages that are left out")
{
    Logger log;
    log.setLevel(LogLevel::Info);
    int count = 0;

    log.log(LogLevel::Debug, LogChannel::Core, "{}", CountsFormatting{&count});
    CHECK(count == 0);

    log.log(LogLevel::Info, LogChannel::Core, "{}", CountsFormatting{&count});
    CHECK(count == 1);
}

TEST_CASE("Logger keeps every message from several threads, and their order")
{
    constexpr int kThreads = 4;
    constexpr int kMessages = 2000;

    Logger log;
    log.setLevel(LogLevel::Info);
    const auto stored = std::make_shared<StoredMessages>();
    log.addOutput(stored);

    // Each thread uses its own channel, so the messages can be told apart
    std::vector<std::thread> threads;
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&log, i] {
            for (int number = 0; number < kMessages; ++number) {
                log.log(LogLevel::Info, static_cast<LogChannel>(i), "{}", number);
            }
        });
    }

    // Outputs and levels can change at the same time
    std::atomic<bool> done = false;
    std::thread changes([&log, &done] {
        const auto other = std::make_shared<StoredMessages>();
        while (!done) {
            log.addOutput(other);
            log.setLevel(LogChannel::Tools, LogLevel::Error);
            log.removeOutput(other);
        }
    });

    for (std::thread& thread : threads) {
        thread.join();
    }
    done = true;
    changes.join();

    REQUIRE(stored->messages.size() == kThreads * kMessages);
    std::vector<int> next(kThreads, 0);
    bool inOrder = true;
    for (const LogMessage& message : stored->messages) {
        int& expected = next[static_cast<std::size_t>(message.channel)];
        inOrder = inOrder && message.text == std::to_string(expected);
        ++expected;
    }
    CHECK(inOrder);
}

TEST_CASE("Logger drops what an output logs, and goes on")
{
    Logger log;
    const auto logsItself = std::make_shared<CallsFunction>();
    logsItself->function = [&log] { log.write(LogLevel::Error, LogChannel::Core, "dropped"); };
    const auto stored = std::make_shared<StoredMessages>();
    log.addOutput(logsItself);
    log.addOutput(stored);

    log.write(LogLevel::Info, LogChannel::Core, "one");
    log.write(LogLevel::Info, LogChannel::Core, "two");

    REQUIRE(stored->messages.size() == 2);
    CHECK(stored->messages[0].text == "one");
    CHECK(stored->messages[1].text == "two");
}

TEST_CASE("An output can remove itself and add another while it gets a message")
{
    Logger log;
    int calls = 0;
    const auto added = std::make_shared<StoredMessages>();
    const auto kept = std::make_shared<StoredMessages>();
    const auto changes = std::make_shared<CallsFunction>();
    changes->function = [&] {
        ++calls;
        log.removeOutput(changes);
        log.addOutput(added);
    };
    log.addOutput(changes);
    log.addOutput(kept);

    log.write(LogLevel::Info, LogChannel::Core, "one");
    log.write(LogLevel::Info, LogChannel::Core, "two");

    CHECK(calls == 1);
    CHECK(kept->messages.size() == 2);
    REQUIRE(added->messages.size() == 1);
    CHECK(added->messages[0].text == "two");
}

TEST_CASE("Logger still works after an output throws")
{
    Logger log;
    const auto throws = std::make_shared<CallsFunction>();
    throws->function = [] { throw std::runtime_error("The disk is full"); };
    const auto stored = std::make_shared<StoredMessages>();
    log.addOutput(throws);
    log.addOutput(stored);

    CHECK_THROWS_AS(log.write(LogLevel::Info, LogChannel::Core, "one"), std::runtime_error);
    log.removeOutput(throws);
    log.write(LogLevel::Info, LogChannel::Core, "two");

    REQUIRE(stored->messages.size() == 1);
    CHECK(stored->messages[0].text == "two");
}
