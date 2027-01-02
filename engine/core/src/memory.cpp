// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/memory.h>

#include <eclipse/core/log.h>

#include <array>
#include <utility>

namespace eclipse::core {
    
    namespace {

        constexpr std::size_t kMegabyte = 1024 * 1024;

        double inMegabytes(std::size_t bytes)
        {
            return static_cast<double>(bytes) / static_cast<double>(kMegabyte);
        }
    } // namespace

    CountedMemory::CountedMemory(std::string name, std::size_t budget)
        : m_name(std::move(name)), m_budget(budget) {}
    
    const std::string& CountedMemory::name() const
    {
        return m_name;
    }

    std::size_t CountedMemory::budget() const
    {
        return m_budget;
    }

    std::size_t CountedMemory::current() const
    {
        return m_current;
    }

    std::size_t CountedMemory::highest() const
    {
        return m_highest;
    }

    void* CountedMemory::do_allocate(std::size_t size, std::size_t alignment)
    {
        // First, because it throws if the computer has no memory left. Nothing is counted then
        void* place = std::pmr::new_delete_resource()->allocate(size, alignment);

        // fetch_add() returns the value from before, and no other thread can get in between
        const std::size_t now = m_current.fetch_add(size) + size;

        // Another thread may store a higher one at the same time. Then this fails, reads the
        // new value into highest, and the loop compares again
        std::size_t highest = m_highest;
        while (now > highest && !m_highest.compare_exchange_weak(highest, now)) {
        }

        // The log uses normal memory, so this can't cause another warning
        if (now > m_budget && !m_warned.exchange(true)) {
            logWarning(LogChannel::Core, "{} uses {:.1f} MB of memory, but its budget is {:.1f} MB",
                       m_name, inMegabytes(now), inMegabytes(m_budget));
        }
        return place;
    }

    void CountedMemory::do_deallocate(void* place, std::size_t size, std::size_t alignment)
    {
        std::pmr::new_delete_resource()->deallocate(place, size, alignment);
        const std::size_t now = m_current.fetch_sub(size) - size;

        // Well below the budget, because something that goes over and under it in every frame
        // would otherwise log a warning each time
        if (now < m_budget / 10 * 9) {
            m_warned = false;
        }
    }

    bool CountedMemory::do_is_equal(const std::pmr::memory_resource& other) const noexcept
    {
        // Memory from one category must not be given back to another
        return this == &other;
    }

    CountedMemory& memory(MemoryCategory category)
    {
        // In the order of MemoryCategory. Never destroyed, so code that runs during shutdown can
        // still use it. This is why it uses new without delete
        static auto* all = new std::array<CountedMemory, kMemoryCategoryCount>{
            CountedMemory("Meshes and textures", 1200 * kMegabyte),
            CountedMemory("Cells", 600 * kMegabyte),
            CountedMemory("Engine", 450 * kMegabyte),
            CountedMemory("Physics", 300 * kMegabyte),
            CountedMemory("Audio", 300 * kMegabyte),
            CountedMemory("Gameplay", 300 * kMegabyte),
            CountedMemory("Navigation", 150 * kMegabyte),
            CountedMemory("Scripting and UI", 200 * kMegabyte),
        };
        return (*all)[static_cast<std::size_t>(category)];
    }
} // namespace eclipse::core
