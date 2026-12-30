#include <eclipse/core/log.h>

#include <doctest/doctest.h>

#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using namespace eclipse::core;

namespace {

    // Keeps the messages, so a test can look at them
    class StoredMessages : public LogOutput {
    public:
        void write(const LogMessage& message) override { messages.push_back(message); }

        std::vector<LogMessage> messages;
    };
} // namespace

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
