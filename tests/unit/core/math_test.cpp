// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/math.h>

#include <doctest/doctest.h>

#include <initializer_list>

using namespace eclipse::core;

namespace {

    // calculations with float are never exact, so == would fail
    bool isClose(const glm::vec3& a, const glm::vec3& b)
    {
        return glm::distance(a, b) < 0.0001f;
    }
} // namespace

TEST_CASE("A positive turn around Y goes from forward to the left")
{
    constexpr float angle = glm::radians(90.0f);

    const glm::quat rotation = glm::angleAxis(angle, kUp);
    CHECK(isClose(rotation * kForward, -kRight));

    const glm::mat4 matrix = glm::rotate(glm::mat4(1.0f), angle, kUp);
    CHECK(isClose(glm::vec3(matrix * glm::vec4(kForward, 0.0f)), -kRight));
}

TEST_CASE("A camera without a rotation looks forward, with up at the top")
{
    const glm::mat4 view = glm::lookAt(glm::vec3(0.0f), kForward, kUp);

    // So these directions are the same for the camera as for the world
    for (const glm::vec3& direction : {kRight, kUp, kForward}) {
        CHECK(isClose(glm::vec3(view * glm::vec4(direction, 0.0f)), direction));
    }
}

TEST_CASE("In a multiplication, the right side happens first")
{
    const glm::mat4 move = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -5.0f));
    const glm::mat4 turn = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), kUp);
    const glm::vec4 point(kForward, 1.0f); // the 1 means that moving changes it

    CHECK(isClose(glm::vec3(move * turn * point), glm::vec3(-1.0f, 0.0f, -5.0f)));
    CHECK(isClose(glm::vec3(turn * move * point), glm::vec3(-6.0f, 0.0f, 0.0f)));
}

TEST_CASE("New vectors are zero, and new matrices and rotations change nothing")
{
    const glm::vec3 vector;
    const glm::mat4 matrix;
    const glm::quat rotation;

    CHECK(vector == glm::vec3(0.0f, 0.0f, 0.0f));
    CHECK(matrix == glm::mat4(1.0f));
    CHECK(rotation == glm::quat(1.0f, 0.0f, 0.0f, 0.0f)); // the first number is w
}
