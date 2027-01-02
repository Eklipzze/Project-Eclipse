// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <eclipse/core/math.h>

namespace eclipse::core {

    /*
    * Where something is, which way it is turned and how big it is. All three are compared to
    * its parent, such as a sword in a hand, or to the world if it has no parent.
    *
    * A new Transform changes nothing.
    */
    struct Transform {
        glm::vec3 position{0.0f};
        glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f}; // w comes first. The length must stay 1

        // One number for all directions, and always more than 0. With a number for each
        // direction, a turned child would lean over, which a Transform can't hold
        float scale = 1.0f;

        // Does the same as this Transform. For the graphics card, and for libraries
        glm::mat4 matrix() const;

        // Turns a point in our own space into the same point in the space of the parent,
        // such as from "1 m in front of me" to a place in the world. And the other way around
        glm::vec3 toParent(const glm::vec3& point) const;
        glm::vec3 fromParent(const glm::vec3& point) const;

        // The Transform that undoes this one. A camera needs it, because its view matrix is
        // cameraInWorld.inverse().matrix()
        Transform inverse() const;
    };

    // Combines the two, so the result goes from the space of the child directly to the space
    // that the parent is in. Like with matrices, the right side happens first:
    //
    //   const Transform swordInWorld = handInWorld * swordInHand;
    Transform operator*(const Transform& parent, const Transform& child);
} // namespace eclipse::core
