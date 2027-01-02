// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/memory.h>

#include <eclipse/core/log.h>

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <memory_resource>
#include <string>
#include <thread>
#include <vector>

using namespace eclipse::core;

namespace {

    class StoredMessages : public LogOutput {
    public:
        void write(const LogMessage& message) override { messages.push_back(message); }

        std::vector<LogMessage> messages;
    };

    // Keeps what is logged until the end of the test
    class WatchedLog {
    public:
        WatchedLog() { logger().addOutput(m_stored); }
        ~WatchedLog() { logger().removeOutput(m_stored); }
        WatchedLog(const WatchedLog&) = delete;
        WatchedLog& operator=(const WatchedLog&) = delete;

        const std::vector<LogMessage>& messages() const { return m_stored->messages; }

    private:
        std::shared_ptr<StoredMessages> m_stored = std::make_shared<StoredMessages>();
    };
} // namespace

TEST_CASE("Memory in use is counted, and the highest use is kept")
{
    CountedMemory counted("Test", 1000);
    CHECK(counted.current() == 0);
    CHECK(counted.highest() == 0);

    void* first = counted.allocate(100);
    void* second = counted.allocate(200);
    CHECK(counted.current() == 300);

    counted.deallocate(first, 100);
    CHECK(counted.current() == 200);
    CHECK(counted.highest() == 300);

    counted.deallocate(second, 200);
    CHECK(counted.current() == 0);
    CHECK(counted.highest() == 300);
}

TEST_CASE("Memory has the alignment that was asked for")
{
    CountedMemory counted("Test", 1000);
    void* place = counted.allocate(100, 64);

    CHECK(reinterpret_cast<std::uintptr_t>(place) % 64 == 0);
    counted.deallocate(place, 100, 64);
}

TEST_CASE("Containers can use counted memory")
{
    CountedMemory counted("Test", 1'000'000);
    {
        std::pmr::vector<int> numbers(&counted);
        numbers.resize(1000);
        CHECK(counted.current() >= 1000 * sizeof(int));

        // The container passes its memory on to what is inside it
        std::pmr::vector<std::pmr::string> names(&counted);
        const std::size_t before = counted.current();
        names.emplace_back("A name that is too long to fit into the string itself");
        CHECK(counted.current() > before);
        CHECK(names[0].get_allocator().resource() == &counted);
    }
    CHECK(counted.current() == 0);
}

TEST_CASE("Going over the budget is logged once, until the use was well below it")
{
    const WatchedLog log;
    constexpr std::size_t kMegabyte = 1024 * 1024;
    CountedMemory counted("Physics", 2 * kMegabyte);

    void* most = counted.allocate(2 * kMegabyte);
    CHECK(log.messages().empty()); // exactly the budget is allowed

    // Goes over and back under it, like something that only exists during a frame
    for (int i = 0; i < 3; ++i) {
        void* more = counted.allocate(kMegabyte);
        CHECK(more != nullptr);
        counted.deallocate(more, kMegabyte);
    }
    REQUIRE(log.messages().size() == 1);
    CHECK(log.messages()[0].level == LogLevel::Warning);
    CHECK(log.messages()[0].text
          == "Physics uses 3.0 MB of memory, but its budget is 2.0 MB");

    counted.deallocate(most, 2 * kMegabyte);
    void* again = counted.allocate(4 * kMegabyte);
    counted.deallocate(again, 4 * kMegabyte);
    CHECK(log.messages().size() == 2);
}

TEST_CASE("The count is right when several threads use the same memory")
{
    const WatchedLog log;
    constexpr int kThreads = 4;
    constexpr std::size_t kKept = 1000;
    CountedMemory counted("Test", kKept); // all threads go over it

    std::vector<std::thread> threads;
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&counted] {
            void* kept = counted.allocate(kKept);
            for (std::size_t size = 1; size <= 5'000; ++size) {
                void* place = counted.allocate(size);
                counted.deallocate(place, size);
            }
            counted.deallocate(kept, kKept);
        });
    }
    for (std::thread& thread : threads) {
        thread.join();
    }

    CHECK(counted.current() == 0);
    CHECK(counted.highest() >= kKept + 5'000);
    CHECK(counted.highest() <= kThreads * (kKept + 5'000));
    CHECK_FALSE(log.messages().empty());
}

TEST_CASE("Every category has its own memory, and the budgets fit into 4,000 MB")
{
    const std::vector<std::string> names = {"Meshes and textures", "Cells", "Engine", "Physics",
                                            "Audio", "Gameplay", "Navigation", "Scripting and UI"};
    REQUIRE(names.size() == kMemoryCategoryCount);

    std::size_t total = 0;
    for (std::size_t i = 0; i < kMemoryCategoryCount; ++i) {
        const CountedMemory& counted = memory(static_cast<MemoryCategory>(i));
        CHECK(counted.name() == names[i]);
        total += counted.budget();
    }
    CHECK(total == std::size_t{3500} * 1024 * 1024); // the last 500 are for surprises

    // The names of the enum fit too
    CHECK(memory(MemoryCategory::Physics).name() == "Physics");
    CHECK(memory(MemoryCategory::ScriptingAndUi).name() == "Scripting and UI");
}
