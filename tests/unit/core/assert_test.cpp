// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/assert.h>
#include <eclipse/core/log.h>

#include "assert_settings.h"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <vector>

using namespace eclipse::core;

namespace {

    class StoredMessages : public LogOutput {
    public:
        void write(const LogMessage& message) override { messages.push_back(message); }

        std::vector<LogMessage> messages;
    };

    // Lets the program go on after a failed assertion, like a release build, and keeps what
    // is logged until the end of the test
    class GoesOn {
    public:
        GoesOn()
        {
            forgetFailedAssertions();
            logger().addOutput(m_stored);
        }
        ~GoesOn()
        {
            logger().removeOutput(m_stored);
            setAssertionsStop(m_before);
        }
        GoesOn(const GoesOn&) = delete;
        GoesOn& operator=(const GoesOn&) = delete;

        const std::vector<LogMessage>& messages() const { return m_stored->messages; }

    private:
        bool m_before = setAssertionsStop(false);
        std::shared_ptr<StoredMessages> m_stored = std::make_shared<StoredMessages>();
    };
} // namespace

TEST_CASE("Assertions only stop development builds")
{
    const bool stops = setAssertionsStop(false);
    setAssertionsStop(stops);

#ifdef NDEBUG
    CHECK_FALSE(stops);
#else
    CHECK(stops);
#endif
}

TEST_CASE("A failed assertion logs the condition, message, file and line")
{
    const GoesOn log;
    const int health = -5;

    const int line = __LINE__ + 1;
    ECLIPSE_ASSERT(health >= 0, "Health is {}", health);

    REQUIRE(log.messages().size() == 1);
    CHECK(log.messages()[0].level == LogLevel::Error);
    const std::string& text = log.messages()[0].text;
    CAPTURE(text);
    CHECK(text.starts_with("Assertion failed: health >= 0\nHealth is -5\n"));
    CHECK(text.ends_with("assert_test.cpp:" + std::to_string(line)));
}

TEST_CASE("Each place is logged only once")
{
    const GoesOn log;

    for (int i = 0; i < 3; ++i) {
        ECLIPSE_ASSERT(i < 0, "First place, {}", i);
        ECLIPSE_ASSERT(i < 0, "Second place, {}", i);
    }

    REQUIRE(log.messages().size() == 2);
    CHECK(log.messages()[0].text.find("First place, 0") != std::string::npos);
    CHECK(log.messages()[1].text.find("Second place, 0") != std::string::npos);
}

TEST_CASE("A failure in one test doesn't hide the same failure in the next")
{
    for (int i = 0; i < 2; ++i) {
        const GoesOn log;
        ECLIPSE_ASSERT(i < 0, "Same place");
        CHECK(log.messages().size() == 1);
    }
}

TEST_CASE("The condition is checked exactly once, and the values only when needed")
{
    const GoesOn log;
    int checks = 0;
    int values = 0;

    ECLIPSE_ASSERT(++checks == 1, "Value {}", ++values);
    CHECK(checks == 1);
    CHECK(values == 0);
    CHECK(log.messages().empty());

    ECLIPSE_ASSERT(++checks == 1, "Value {}", ++values);
    CHECK(checks == 2);
    CHECK(values == 1);
    CHECK(log.messages().size() == 1);
}

TEST_CASE("Assertions work in an if without braces")
{
    const GoesOn log;
    bool usedElse = false;

    if (log.messages().empty())
        ECLIPSE_ASSERT(false, "In the if");
    else
        usedElse = true;

    CHECK_FALSE(usedElse);
    CHECK(log.messages().size() == 1);
}