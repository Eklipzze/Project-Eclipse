// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

// Spike for #98: does EnTT work for our entity component system? Never merged

#include <eclipse/core/memory.h>
#include <eclipse/core/transform.h>

#include <entt/entity/registry.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>

using namespace eclipse::core;

namespace {

    struct Velocity {
        glm::vec3 metersPerSecond{0.0f};
    };

    // Gives EnTT memory that is counted as Gameplay. std::pmr::polymorphic_allocator would be the
    // normal way, but EnTT 3.16 doesn't compile with it
    template <typename T>
    struct GameplayAllocator {
        using value_type = T;

        GameplayAllocator() = default;

        // EnTT turns the allocator for one type into one for another
        template <typename Other>
        GameplayAllocator(const GameplayAllocator<Other>&) {}

        T* allocate(std::size_t count)
        {
            return static_cast<T*>(
                memory(MemoryCategory::Gameplay).allocate(count * sizeof(T), alignof(T)));
        }

        void deallocate(T* place, std::size_t count)
        {
            memory(MemoryCategory::Gameplay).deallocate(place, count * sizeof(T), alignof(T));
        }

        template <typename Other>
        bool operator==(const GameplayAllocator<Other>&) const
        {
            return true; // they all use the same memory
        }
    };

    using Registry = entt::basic_registry<entt::entity, GameplayAllocator<entt::entity>>;

    constexpr int kEntities = 100'000;

    bool g_failed = false;

    void check(bool condition, const char* text)
    {
        std::printf("%s  %s\n", condition ? "ok    " : "FAILED", text);
        g_failed = g_failed || !condition;
    }

    template <typename Function>
    double milliseconds(Function function)
    {
        const auto start = std::chrono::steady_clock::now();
        function();
        return std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();
    }

    void measure(Registry& registry)
    {
        const double create = milliseconds([&] {
            for (int i = 0; i < kEntities; ++i) {
                const entt::entity entity = registry.create();
                registry.emplace<Transform>(entity);
                registry.emplace<Velocity>(entity, kForward);
            }
        });

        // The middle of many passes, because other programs can slow down a single one
        std::array<double, 101> passes = {};
        for (double& pass : passes) {
            pass = milliseconds([&] {
                const auto view = registry.view<Transform, Velocity>();
                for (auto [entity, transform, velocity] : view.each()) {
                    transform.position += velocity.metersPerSecond * (1.0f / 60.0f);
                }
            });
        }
        std::sort(passes.begin(), passes.end());

        std::printf("create %d entities with two components: %.2f ms\n", kEntities, create);
        std::printf("one pass over all of them: %.3f ms (slowest %.3f ms)\n",
                    passes[passes.size() / 2], passes.back());

        // All 101 passes have to reach every entity
        bool allMoved = true;
        for (auto [entity, transform] : registry.view<Transform>().each()) {
            allMoved = allMoved && transform.position.z < -1.68f && transform.position.z > -1.69f;
        }
        check(allMoved, "every pass moves every entity");
    }

    void checkOldIds(Registry& registry)
    {
        const entt::entity old = registry.create();
        registry.destroy(old);
        const entt::entity reused = registry.create();

        check(entt::to_entity(old) == entt::to_entity(reused), "a new entity reuses the old place");
        check(old != reused, "but it has another ID");
        check(!registry.valid(old), "and the old ID is not valid anymore");

        // The ID counts how often a place was reused, but only up to a limit
        entt::entity latest = reused;
        int reuses = 1;
        while (latest != old && reuses < 10'000) {
            registry.destroy(latest);
            latest = registry.create();
            ++reuses;
        }
        std::printf("the same ID comes back after %d reuses\n", reuses);
        registry.destroy(latest);
    }

    void checkDestroy(Registry& registry)
    {
        const double destroy = milliseconds([&] {
            int i = 0;
            for (const entt::entity entity : registry.view<Transform>()) {
                if (i++ % 2 == 0) {
                    registry.destroy(entity); // only allowed for the entity of this step
                }
            }
        });
        std::printf("destroy half of them in a loop: %.2f ms\n", destroy);
        check(registry.storage<Transform>().size() == kEntities / 2, "half of them are left");
    }
} // namespace

int main()
{
    CountedMemory& counted = memory(MemoryCategory::Gameplay);
    std::printf("EnTT %s\n", ENTT_VERSION);
    {
        Registry registry;
        measure(registry);
        std::printf("memory: %zu KB\n", counted.current() / 1024);
        checkOldIds(registry);
        checkDestroy(registry);
    }
    check(counted.highest() > 0, "its memory is counted in our category");

    // A static object in EnTT keeps 32 bytes until the program ends, only in MSVC debug builds
    check(counted.current() <= 32, "and all of it is freed");

    return g_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
