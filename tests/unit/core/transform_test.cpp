// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/transform.h>

#include <doctest/doctest.h>

using namespace eclipse::core;

namespace {

    // Calculations with float are never exact, so == would fail
    constexpr float kTolerance = 0.0001f;

    bool isClose(const glm::vec3& a, const glm::vec3& b)
    {
        return glm::distance(a, b) < kTolerance;
    }

    bool isClose(const glm::mat4& a, const glm::mat4& b)
    {
        for (int column = 0; column < 4; ++column) {
            if (glm::distance(a[column], b[column]) >= kTolerance) {
                return false;
            }
        }
        return true;
    }

    // Two with different values everywhere, so a mistake in any of them is noticed
    Transform exampleParent()
    {
        return {glm::vec3(3.0f, -2.0f, 5.0f),
                glm::angleAxis(glm::radians(50.0f), glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f))),
                2.0f};
    }

    Transform exampleChild()
    {
        return {glm::vec3(-1.0f, 4.0f, 0.5f), glm::angleAxis(glm::radians(-110.0f), kRight), 0.5f};
    }

    const glm::vec3 kPoint(0.7f, -1.5f, 2.5f);
} // namespace

TEST_CASE("A new Transform changes nothing")
{
    const Transform transform;

    CHECK(transform.matrix() == glm::mat4(1.0f));
    CHECK(transform.toParent(kPoint) == kPoint);
    CHECK(transform.fromParent(kPoint) == kPoint);
}

TEST_CASE("A Transform resizes first, then turns, then moves")
{
    Transform transform;
    transform.position = glm::vec3(10.0f, 0.0f, 0.0f);
    transform.rotation = glm::angleAxis(glm::radians(90.0f), kUp);
    transform.scale = 3.0f;

    // 1 m ahead becomes 3 m ahead, then 3 m to the left, then 10 m more to the right
    CHECK(isClose(transform.toParent(kForward), glm::vec3(7.0f, 0.0f, 0.0f)));
}

TEST_CASE("The matrix moves a point to the same place as the Transform")
{
    const Transform transform = exampleParent();

    const glm::vec3 withMatrix = transform.matrix() * glm::vec4(kPoint, 1.0f);
    CHECK(isClose(transform.toParent(kPoint), withMatrix));
}

TEST_CASE("A point that goes to the parent and back is where it started")
{
    const Transform transform = exampleParent();

    CHECK(isClose(transform.fromParent(transform.toParent(kPoint)), kPoint));
    CHECK(isClose(transform.toParent(transform.fromParent(kPoint)), kPoint));
}

TEST_CASE("Combining a parent and a child is the same as multiplying their matrices")
{
    const Transform parent = exampleParent();
    const Transform child = exampleChild();

    CHECK(isClose((parent * child).matrix(), parent.matrix() * child.matrix()));
}

TEST_CASE("The inverse undoes a Transform, in both orders")
{
    const Transform transform = exampleParent();

    CHECK(isClose((transform.inverse() * transform).matrix(), glm::mat4(1.0f)));
    CHECK(isClose((transform * transform.inverse()).matrix(), glm::mat4(1.0f)));
}

TEST_CASE("The inverse of a camera gives its view matrix")
{
    Transform camera;
    camera.position = glm::vec3(2.0f, 1.7f, -4.0f);
    camera.rotation = glm::angleAxis(glm::radians(90.0f), kUp); // looks to the left

    const glm::mat4 view = glm::lookAt(camera.position, camera.position - kRight, kUp);
    CHECK(isClose(camera.inverse().matrix(), view));
}

TEST_CASE("A rotation keeps its length after many combinations")
{
    Transform step;
    step.rotation = exampleParent().rotation;

    Transform transform;
    for (int i = 0; i < 100'000; ++i) {
        transform = transform * step;
    }
    CHECK(glm::length(transform.rotation) == doctest::Approx(1.0f));
}
