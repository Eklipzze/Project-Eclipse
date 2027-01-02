// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <atomic>
#include <cstddef>
#include <memory_resource>
#include <string>

namespace eclipse::core {
    // What the memory is used for. Each one has a budget, from Section 12.7 of the Design
    // Document. When adding one, also add it in memory(). Forgetting that does not compile
    enum class MemoryCategory {
        MeshesAndTextures, // only what is in normal memory, not on the graphics card
        Cells,             // the loaded part of the world
        Engine,            // for parts that fit nowhere else. Memory that isn't counted is not here
        Physics,
        Audio,
        Gameplay,          // also the ECS
        Navigation,
        ScriptingAndUi,
        Count              // not a category. Always the last one, so it is how many there are
    };
    inline constexpr auto kMemoryCategoryCount = static_cast<std::size_t>(MemoryCategory::Count);

    /*
    * Normal memory that counts how much of it is in use. Going over the budget logs a warning,
    * and the game goes on.
    *
    * Containers from std::pmr can use it. They work like the ones we already know:
    *
    *   std::pmr::vector<Body> bodies(&memory(MemoryCategory::Physics));
    *
    * Every function can be called from any thread. It must exist longer than everything that
    * uses it.
    *
    * Implements: NF-05
    */
    class CountedMemory : public std::pmr::memory_resource {
    public:
        
        // The name is for the warning, and the budget is in bytes
        CountedMemory(std::string name, std::size_t budget);
        CountedMemory(const CountedMemory&) = delete;
        CountedMemory& operator=(const CountedMemory&) = delete;

        const std::string& name() const;

        // All in bytes. The highest is the most that was ever in use at the same time
        std::size_t budget() const;
        std::size_t current() const;
        std::size_t highest() const;

    private:
        // The containers call these three through the functions of memory_resource
        void* do_allocate(std::size_t size, std::size_t alignment) override;
        void do_deallocate(void* place, std::size_t size, std::size_t alignment) override;
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override;

        const std::string m_name;
        const std::size_t m_budget;
        std::atomic<std::size_t> m_current = 0;
        std::atomic<std::size_t> m_highest = 0;
        std::atomic<bool> m_warned = false; // so the log doesn't fill up with warnings
    };

    // The memory of a category. The whole game uses the same ones, and tests can create their own
    CountedMemory& memory(MemoryCategory category);
} // namespace eclipse::core