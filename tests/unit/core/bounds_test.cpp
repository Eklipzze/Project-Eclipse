// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/bounds.h>

#include <doctest/doctest.h>

#include <initializer_list>

using namespace eclipse::core;

namespace {

    // A box with the same size in every direction
    Box boxAt(const glm::vec3& center, float halfSize)
    {
        return {center - halfSize, center + halfSize};
    }

    const glm::mat4 kProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 100.0f);

    // A camera in the center of the world that looks forward. It sees as far to each side as
    // it looks ahead, so at 10 m ahead it sees from -10 to 10
    const Frustum kFrustum(kProjection);
} // namespace

TEST_CASE("A new box is empty, and becomes as big as what it includes")
{
    Box box;
    CHECK(box.isEmpty());
    CHECK_FALSE(box.contains(glm::vec3(0.0f)));

    box.include(glm::vec3(1.0f, -2.0f, 3.0f));
    CHECK_FALSE(box.isEmpty());
    CHECK(box.lowest == box.highest); // a single point

    box.include(glm::vec3(-1.0f, 2.0f, 5.0f));
    CHECK(box.lowest == glm::vec3(-1.0f, -2.0f, 3.0f));
    CHECK(box.highest == glm::vec3(1.0f, 2.0f, 5.0f));
}

TEST_CASE("A box contains the points inside it and on its edge")
{
    const Box box = boxAt(glm::vec3(0.0f), 1.0f);

    CHECK(box.contains(glm::vec3(0.5f, -0.5f, 0.0f)));
    CHECK(box.contains(glm::vec3(1.0f, 1.0f, 1.0f)));

    // Outside in only one direction is enough
    for (const glm::vec3& direction : {kRight, kUp, kForward}) {
        CHECK_FALSE(box.contains(direction * 1.1f));
        CHECK_FALSE(box.contains(direction * -1.1f));
    }
}

TEST_CASE("A new sphere is empty, and grows to include points")
{
    Sphere sphere;
    CHECK(sphere.isEmpty());
    CHECK_FALSE(sphere.contains(sphere.center));

    const glm::vec3 first(1.0f, 2.0f, 3.0f);
    sphere.include(first);
    CHECK(sphere.center == first);
    CHECK(sphere.radius == 0.0f);
    CHECK(sphere.contains(first));

    const glm::vec3 second(1.0f, 2.0f, -1.0f);
    sphere.include(second);
    CHECK(sphere.radius == 4.0f);
    CHECK(sphere.contains(second));
    CHECK_FALSE(sphere.contains(glm::vec3(1.0f, 2.0f, -1.1f)));

    sphere.include(glm::vec3(1.0f, 2.0f, 2.0f)); // already inside, so nothing changes
    CHECK(sphere.radius == 4.0f);
}

TEST_CASE("Boxes and spheres overlap if they share a point")
{
    const Box box = boxAt(glm::vec3(0.0f), 1.0f);
    CHECK(overlap(box, boxAt(glm::vec3(1.5f, 0.0f, 0.0f), 1.0f)));
    CHECK(overlap(box, boxAt(glm::vec3(2.0f, 0.0f, 0.0f), 1.0f))); // only touches
    CHECK(overlap(box, boxAt(glm::vec3(0.0f), 0.1f)));             // completely inside
    CHECK_FALSE(overlap(box, boxAt(glm::vec3(0.0f, 2.1f, 0.0f), 1.0f)));

    const Sphere sphere{glm::vec3(0.0f), 1.0f};
    CHECK(overlap(sphere, Sphere{glm::vec3(0.0f, 2.0f, 0.0f), 1.0f}));
    CHECK_FALSE(overlap(sphere, Sphere{glm::vec3(0.0f, 2.1f, 0.0f), 1.0f}));

    CHECK(overlap(box, Sphere{glm::vec3(0.0f), 0.1f}));
    CHECK(overlap(box, Sphere{glm::vec3(1.9f, 0.0f, 0.0f), 1.0f}));

    // Close to the corner, but the corner is still 1.2 m away
    CHECK_FALSE(overlap(box, Sphere{glm::vec3(1.7f), 1.0f}));
}

TEST_CASE("Nothing overlaps an empty box or sphere")
{
    const Box box = boxAt(glm::vec3(0.0f), 1000.0f);
    const Sphere sphere{glm::vec3(0.0f), 1000.0f};

    CHECK_FALSE(overlap(box, Box{}));
    CHECK_FALSE(overlap(Box{}, box));
    CHECK_FALSE(overlap(sphere, Sphere{}));
    CHECK_FALSE(overlap(box, Sphere{}));
    CHECK_FALSE(overlap(Box{}, sphere));
}

TEST_CASE("A box that is moved and turned still contains everything that was inside")
{
    const Box box{glm::vec3(-1.0f, 0.0f, -3.0f), glm::vec3(2.0f, 1.0f, 4.0f)};
    const Transform transform{
        glm::vec3(10.0f, -5.0f, 3.0f),
        glm::angleAxis(glm::radians(50.0f), glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f))), 2.0f};

    Box moved = box.toParent(transform);

    // Calculations with float are never exact, so leave a tenth of a millimeter
    moved.lowest -= 0.0001f;
    moved.highest += 0.0001f;

    for (const float x : {0.0f, 0.3f, 1.0f}) {
        for (const float y : {0.0f, 0.6f, 1.0f}) {
            for (const float z : {0.0f, 0.5f, 1.0f}) {
                const glm::vec3 inside = glm::mix(box.lowest, box.highest, glm::vec3(x, y, z));
                CHECK(moved.contains(transform.toParent(inside)));
            }
        }
    }

    CHECK(Box{}.toParent(transform).isEmpty());
}

TEST_CASE("A sphere moves, turns and grows with a Transform")
{
    Transform transform;
    transform.position = glm::vec3(10.0f, 0.0f, 0.0f);
    transform.rotation = glm::angleAxis(glm::radians(90.0f), kUp);
    transform.scale = 2.0f;

    // 3 m ahead becomes 6 m ahead, then 6 m to the left, then 10 m more to the right
    const Sphere moved = Sphere{kForward * 3.0f, 1.5f}.toParent(transform);
    CHECK(glm::distance(moved.center, glm::vec3(4.0f, 0.0f, 0.0f)) < 0.0001f);
    CHECK(moved.radius == 3.0f);

    CHECK(Sphere{}.toParent(transform).isEmpty());
}

TEST_CASE("The camera sees what is in view or partly in view")
{
    const glm::vec3 inView(0.0f, 0.0f, -10.0f);
    CHECK(kFrustum.canSee(boxAt(inView, 1.0f)));
    CHECK(kFrustum.canSee(Sphere{inView, 1.0f}));

    // The middle is out of view, but a part is not
    const glm::vec3 atTheEdge(10.5f, 0.0f, -10.0f);
    CHECK(kFrustum.canSee(boxAt(atTheEdge, 1.0f)));
    CHECK(kFrustum.canSee(Sphere{atTheEdge, 1.0f}));
}

TEST_CASE("The camera doesn't see what is behind it, too far away or next to the view")
{
    for (const glm::vec3& center : {
             glm::vec3(0.0f, 0.0f, 10.0f),    // behind
             glm::vec3(0.0f, 0.0f, -110.0f),  // too far away
             glm::vec3(-15.0f, 0.0f, -10.0f), // left
             glm::vec3(15.0f, 0.0f, -10.0f),  // right
             glm::vec3(0.0f, -15.0f, -10.0f), // below
             glm::vec3(0.0f, 15.0f, -10.0f),  // above
         }) {
        CAPTURE(center.x);
        CAPTURE(center.y);
        CAPTURE(center.z);
        CHECK_FALSE(kFrustum.canSee(boxAt(center, 1.0f)));
        CHECK_FALSE(kFrustum.canSee(Sphere{center, 1.0f}));
    }
}

TEST_CASE("The camera sees something that is all around it")
{
    // Such as the room it is in. All corners are out of view
    CHECK(kFrustum.canSee(boxAt(glm::vec3(0.0f), 500.0f)));
    CHECK(kFrustum.canSee(Sphere{glm::vec3(0.0f), 500.0f}));
}

TEST_CASE("A camera without a far side sees things at any distance")
{
    Transform camera;
    camera.position = glm::vec3(2000.0f, 50.0f, -3000.0f);
    camera.rotation = glm::angleAxis(glm::radians(30.0f), kUp);
    const Frustum frustum(glm::infinitePerspective(glm::radians(90.0f), 1.0f, 0.1f)
                          * camera.inverse().matrix());

    const glm::vec3 farAhead = camera.toParent(kForward * 100'000.0f);
    CHECK(frustum.canSee(boxAt(farAhead, 1.0f)));
    CHECK(frustum.canSee(Sphere{farAhead, 1.0f}));

    const glm::vec3 behind = camera.toParent(kForward * -10.0f);
    CHECK_FALSE(frustum.canSee(boxAt(behind, 1.0f)));
    CHECK_FALSE(frustum.canSee(Sphere{behind, 1.0f}));
}

TEST_CASE("The camera never sees an empty box or sphere")
{
    CHECK_FALSE(kFrustum.canSee(Box{}));
    CHECK_FALSE(kFrustum.canSee(Sphere{}));
}

TEST_CASE("The view moves and turns with the camera")
{
    Transform camera;
    camera.position = glm::vec3(100.0f, 0.0f, 0.0f);
    camera.rotation = glm::angleAxis(glm::radians(90.0f), kUp); // looks to the left
    const Frustum frustum(kProjection * camera.inverse().matrix());

    CHECK(frustum.canSee(boxAt(glm::vec3(90.0f, 0.0f, 0.0f), 1.0f)));
    CHECK_FALSE(frustum.canSee(boxAt(glm::vec3(110.0f, 0.0f, 0.0f), 1.0f)));
    CHECK_FALSE(frustum.canSee(boxAt(glm::vec3(100.0f, 0.0f, -10.0f), 1.0f)));
}
