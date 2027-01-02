// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/core/math.h>
#include <eclipse/core/transform.h>

#include <array>
#include <limits>

/*
* Simple shapes that say roughly where something is. Checking them is much faster than checking
* every triangle of a model. In all of them, touching the edge counts as inside.
*/
namespace eclipse::core {

    // A box whose sides always follow X, Y and Z. It can't be turned.
    // A new one is empty. Nothing is inside it, until it includes something
    struct Box {
        // The wrong way around, so the first point that is included replaces both
        glm::vec3 lowest{std::numeric_limits<float>::max()};
        glm::vec3 highest{std::numeric_limits<float>::lowest()};

        bool isEmpty() const;
        bool contains(const glm::vec3& point) const;

        // Makes the box just big enough for the point
        void include(const glm::vec3& point);

        // The box around this one after the Transform, such as from the space of a model to
        // the world. Usually a bit too big, because a turned box needs a larger one around it
        Box toParent(const Transform& transform) const;
    };

    // A new one is empty, like a Box
    struct Sphere {
        glm::vec3 center{0.0f};
        float radius = -1.0f; // less than 0 is empty, and 0 is a single point

        bool isEmpty() const;
        bool contains(const glm::vec3& point) const;

        // Makes the sphere just big enough for the point. The center stays where it is, except
        // that an empty sphere moves to the point
        void include(const glm::vec3& point);

        // The same sphere after the Transform, like Box::toParent(). Always fits exactly
        Sphere toParent(const Transform& transform) const;
    };

    /*
    * The part of the world that a camera can see. It looks like a pyramid without its top.
    *
    *   const Frustum frustum(projection * cameraInWorld.inverse().matrix());
    *   if (frustum.canSee(box)) { ... }
    */
    class Frustum {
    public:
        explicit Frustum(const glm::mat4& viewProjection);

        // Can also be true for something just outside, near a corner, which only costs a bit of
        // time. It is never false for something in view, because that would disappear
        bool canSee(const Box& box) const;
        bool canSee(const Sphere& sphere) const;

    private:
        // x, y and z are the direction to the inside, and w moves the plane away from the
        // center of the world
        std::array<glm::vec4, 6> m_planes;
    };

    // True if the two share at least one point
    bool overlap(const Box& a, const Box& b);
    bool overlap(const Sphere& a, const Sphere& b);
    bool overlap(const Box& box, const Sphere& sphere);
} // namespace eclipse::core
