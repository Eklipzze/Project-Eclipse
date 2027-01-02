// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

// Spike for #99: does Jolt work for our physics and for walking characters? Never merged

#include <eclipse/core/math.h>
#include <eclipse/core/memory.h>
#include <eclipse/core/random.h>

#include <Jolt/Jolt.h> // always before the other files of Jolt

#include <Jolt/ConfigurationString.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayerInterfaceTable.h>
#include <Jolt/Physics/Collision/BroadPhase/ObjectVsBroadPhaseLayerFilterTable.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/ObjectLayerPairFilterTable.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>

using namespace eclipse::core;

namespace {

    constexpr float kStepSeconds = 1.0f / 60.0f;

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

    // --- Memory ---------------------------------------------------------------------------
    // Jolt frees memory without telling its size, so the size is stored in front of each piece

    struct Header {
        std::size_t size; // of everything, with the space for this header
        std::size_t alignment;
    };

    void* takeAligned(std::size_t size, std::size_t alignment)
    {
        alignment = std::max(alignment, sizeof(Header));
        const Header header{size + alignment, alignment};
        auto* start = static_cast<std::byte*>(
            memory(MemoryCategory::Physics).allocate(header.size, alignment));
        std::memcpy(start + alignment - sizeof(Header), &header, sizeof(Header));
        return start + alignment;
    }

    void* take(std::size_t size)
    {
        return takeAligned(size, sizeof(Header));
    }

    void giveBack(void* place)
    {
        if (place == nullptr) {
            return;
        }
        Header header{};
        std::memcpy(&header, static_cast<std::byte*>(place) - sizeof(Header), sizeof(Header));
        memory(MemoryCategory::Physics).deallocate(
            static_cast<std::byte*>(place) - header.alignment, header.size, header.alignment);
    }

    void* resize(void* place, std::size_t oldSize, std::size_t newSize)
    {
        void* result = take(newSize);
        if (place != nullptr) {
            std::memcpy(result, place, std::min(oldSize, newSize));
            giveBack(place);
        }
        return result;
    }

    // --- Layers ---------------------------------------------------------------------------
    // Which things can touch each other. The real game has more of them (Design Document, 8)

    namespace layers {
        constexpr JPH::ObjectLayer kStatic = 0;
        constexpr JPH::ObjectLayer kDynamic = 1;
        constexpr JPH::uint kCount = 2;
    } // namespace layers

    // Jolt also keeps things that move apart from things that don't, to find them faster
    struct LayerGroups : JPH::BroadPhaseLayerInterfaceTable {
        LayerGroups() : BroadPhaseLayerInterfaceTable(layers::kCount, 2)
        {
            MapObjectToBroadPhaseLayer(layers::kStatic, JPH::BroadPhaseLayer(0));
            MapObjectToBroadPhaseLayer(layers::kDynamic, JPH::BroadPhaseLayer(1));
        }
    };

    struct LayerPairs : JPH::ObjectLayerPairFilterTable {
        LayerPairs() : ObjectLayerPairFilterTable(layers::kCount)
        {
            EnableCollision(layers::kStatic, layers::kDynamic);
            EnableCollision(layers::kDynamic, layers::kDynamic);
        }
    };

    JPH::Vec3 toJolt(const glm::vec3& vector)
    {
        return {vector.x, vector.y, vector.z};
    }

    JPH::Quat toJolt(const glm::quat& rotation)
    {
        return {rotation.x, rotation.y, rotation.z, rotation.w}; // w comes last here
    }

    // Jolt calls this from its worker threads
    class CountContacts final : public JPH::ContactListener {
    public:
        void OnContactAdded(const JPH::Body&, const JPH::Body&, const JPH::ContactManifold&,
                            JPH::ContactSettings&) override
        {
            ++count;
        }

        std::atomic<int> count = 0;
    };

    class World {
    public:
        World()
            : m_temporary(16 * 1024 * 1024),
              m_jobs(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers,
                     std::max(1, static_cast<int>(std::thread::hardware_concurrency()) - 1)),
              m_groupFilter(m_groups, 2, m_pairs, layers::kCount)
        {
            constexpr JPH::uint kMaxBodies = 10'240;
            m_physics.Init(kMaxBodies, 0, kMaxBodies, kMaxBodies, m_groups, m_groupFilter,
                           m_pairs);
            m_physics.SetContactListener(&m_contacts);
        }

        JPH::BodyID addBox(const glm::vec3& position, const glm::vec3& halfSize,
                           JPH::EMotionType motion, const glm::quat& rotation = {})
        {
            return add(new JPH::BoxShape(toJolt(halfSize)), position, motion, rotation);
        }

        JPH::BodyID addBall(const glm::vec3& position, float radius)
        {
            return add(new JPH::SphereShape(radius), position, JPH::EMotionType::Dynamic, {});
        }

        void step()
        {
            const JPH::EPhysicsUpdateError error =
                m_physics.Update(kStepSeconds, 1, &m_temporary, &m_jobs);
            if (error != JPH::EPhysicsUpdateError::None) {
                check(false, "a physics step without an error");
            }
        }

        // One step of a character that tries to walk with this speed
        void walk(JPH::CharacterVirtual& character, const glm::vec3& speed)
        {
            const bool onGround =
                character.GetGroundState() == JPH::CharacterVirtual::EGroundState::OnGround;
            JPH::Vec3 velocity = toJolt(speed);
            if (!onGround) {
                velocity.SetY(character.GetLinearVelocity().GetY());
            }
            velocity += m_physics.GetGravity() * kStepSeconds;
            character.SetLinearVelocity(velocity);

            character.ExtendedUpdate(kStepSeconds, m_physics.GetGravity(), {},
                                     m_physics.GetDefaultBroadPhaseLayerFilter(layers::kDynamic),
                                     m_physics.GetDefaultLayerFilter(layers::kDynamic), {}, {},
                                     m_temporary);
        }

        JPH::Ref<JPH::CharacterVirtual> createCharacter(const glm::vec3& feet)
        {
            // 1.8 m tall and 0.6 m wide. Moved up, so the position is at the feet
            constexpr float kRadius = 0.3f;
            constexpr float kHalfCylinder = 0.6f;
            JPH::Ref<JPH::CharacterVirtualSettings> settings = new JPH::CharacterVirtualSettings();
            settings->mShape = JPH::RotatedTranslatedShapeSettings(
                JPH::Vec3(0.0f, kHalfCylinder + kRadius, 0.0f), JPH::Quat::sIdentity(),
                new JPH::CapsuleShape(kHalfCylinder, kRadius)).Create().Get();
            return new JPH::CharacterVirtual(settings, toJolt(feet), JPH::Quat::sIdentity(),
                                             &m_physics);
        }

        JPH::BodyInterface& bodies() { return m_physics.GetBodyInterface(); }
        void finishAdding() { m_physics.OptimizeBroadPhase(); }
        int contacts() const { return m_contacts.count; }

    private:
        JPH::BodyID add(const JPH::Shape* shape, const glm::vec3& position, JPH::EMotionType motion,
                        const glm::quat& rotation)
        {
            const bool isStatic = motion == JPH::EMotionType::Static;
            return bodies().CreateAndAddBody(
                JPH::BodyCreationSettings(shape, toJolt(position), toJolt(rotation), motion,
                                          isStatic ? layers::kStatic : layers::kDynamic),
                isStatic ? JPH::EActivation::DontActivate : JPH::EActivation::Activate);
        }

        JPH::TempAllocatorImpl m_temporary;
        JPH::JobSystemThreadPool m_jobs;
        LayerGroups m_groups;
        LayerPairs m_pairs;
        JPH::ObjectVsBroadPhaseLayerFilterTable m_groupFilter; // reads the two above it
        CountContacts m_contacts;
        JPH::PhysicsSystem m_physics;
    };

    // --- Checks ---------------------------------------------------------------------------

    void addFloor(World& world)
    {
        world.addBox({0.0f, -1.0f, 0.0f}, {100.0f, 1.0f, 100.0f}, JPH::EMotionType::Static);
    }

    void checkBall()
    {
        World world;
        addFloor(world);
        const JPH::BodyID ball = world.addBall({0.0f, 5.0f, 0.0f}, 0.5f);
        world.finishAdding();

        int steps = 0;
        while (world.bodies().IsActive(ball) && steps < 600) {
            world.step();
            ++steps;
        }

        const float height = world.bodies().GetPosition(ball).GetY();
        std::printf("the ball lies still after %.1f s, at %.3f m\n", steps * kStepSeconds, height);
        check(steps < 600, "a ball falls on the floor and stops");
        check(height > 0.47f && height < 0.51f, "it lies on the floor");
        check(world.contacts() > 0, "and we were told that it touched the floor");
    }

    // Walks forward for two seconds at 3 m/s, and returns how high the feet are then
    float climb(World& world, float x)
    {
        const JPH::Ref<JPH::CharacterVirtual> character = world.createCharacter({x, 0.0f, 0.0f});
        for (int i = 0; i < 120; ++i) {
            world.walk(*character, kForward * 3.0f);
        }
        return character->GetPosition().GetY();
    }

    void checkCharacter()
    {
        World world;
        addFloor(world);

        // Long boxes that are turned, and lowered so that they come out of the floor
        for (const float degrees : {30.0f, 60.0f}) {
            world.addBox({degrees, 0.0f, -2.0f}, {2.0f, 0.5f, 10.0f}, JPH::EMotionType::Static,
                         glm::angleAxis(glm::radians(degrees), kRight));
        }
        world.addBox({-10.0f, 0.15f, -7.0f}, {2.0f, 0.15f, 5.0f}, JPH::EMotionType::Static);
        world.addBox({-20.0f, 0.3f, -7.0f}, {2.0f, 0.3f, 5.0f}, JPH::EMotionType::Static);
        world.finishAdding();

        const float gentle = climb(world, 30.0f);
        const float steep = climb(world, 60.0f);
        const float low = climb(world, -10.0f);
        const float high = climb(world, -20.0f);
        std::printf("height after walking: slope 30 deg %.2f m, slope 60 deg %.2f m, "
                    "step 0.3 m %.2f m, step 0.6 m %.2f m\n", gentle, steep, low, high);

        check(gentle > 0.5f, "a character walks up a slope of 30 degrees");
        check(steep < 0.3f, "but not up one of 60 degrees");
        check(low > 0.28f && low < 0.35f, "it walks up a step of 30 cm");
        check(high < 0.1f, "but not up one of 60 cm");
    }

    void measure()
    {
        constexpr int kBoxes = 500;
        constexpr int kCharacters = 100;

        World world;
        addFloor(world);
        Random random(1);
        for (int i = 0; i < kBoxes; ++i) {
            // Into a pile, so that many of them touch each other
            const float x = random.fraction() * 6.0f;
            const float y = random.fraction() * 40.0f + 1.0f;
            const float z = random.fraction() * 6.0f;
            world.addBox({x, y, z}, glm::vec3(0.5f), JPH::EMotionType::Dynamic);
        }
        world.finishAdding();

        std::vector<JPH::Ref<JPH::CharacterVirtual>> characters;
        for (int i = 0; i < kCharacters; ++i) {
            characters.push_back(world.createCharacter(
                {-50.0f + static_cast<float>(i % 10) * 2.0f, 0.0f,
                 static_cast<float>(i / 10) * 2.0f}));
        }

        std::vector<double> steps;
        std::vector<double> walks;
        for (int i = 0; i < 300; ++i) {
            steps.push_back(milliseconds([&] { world.step(); }));
            walks.push_back(milliseconds([&] {
                for (const auto& character : characters) {
                    world.walk(*character, kForward * 1.5f);
                }
            }));
        }
        std::sort(steps.begin(), steps.end());
        std::sort(walks.begin(), walks.end());

        std::printf("one step with %d falling boxes: %.2f ms (slowest %.2f ms)\n", kBoxes,
                    steps[steps.size() / 2], steps.back());
        std::printf("%d walking characters: %.2f ms (slowest %.2f ms)\n", kCharacters,
                    walks[walks.size() / 2], walks.back());
        std::printf("memory: %zu KB\n", memory(MemoryCategory::Physics).current() / 1024);
    }
} // namespace

int main()
{
    // Before anything else of Jolt
    JPH::Allocate = take;
    JPH::Reallocate = resize;
    JPH::Free = giveBack;
    JPH::AlignedAllocate = takeAligned;
    JPH::AlignedFree = giveBack;

    std::printf("Jolt %d.%d.%d, %s\n", JPH_VERSION_MAJOR, JPH_VERSION_MINOR, JPH_VERSION_PATCH,
                JPH::GetConfigurationString());
    check(JPH::VerifyJoltVersionID(), "Jolt was built with the same settings as this program");

    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();

    checkBall();
    checkCharacter();
    measure();

    JPH::UnregisterTypes();
    delete JPH::Factory::sInstance;
    JPH::Factory::sInstance = nullptr;

    check(memory(MemoryCategory::Physics).highest() > 0, "its memory is counted in our category");
    check(memory(MemoryCategory::Physics).current() == 0, "and all of it is freed");
    return g_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
