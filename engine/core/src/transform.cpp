// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/transform.h>

#include <eclipse/core/assert.h>

namespace eclipse::core {

    glm::mat4 Transform::matrix() const
    {
        const glm::mat4 move = glm::translate(glm::mat4(1.0f), position);
        const glm::mat4 turn = glm::mat4_cast(rotation);
        const glm::mat4 resize = glm::scale(glm::mat4(1.0f), glm::vec3(scale));
        return move * turn * resize;
    }

    glm::vec3 Transform::toParent(const glm::vec3& point) const
    {
        return position + rotation * (scale * point);
    }

    glm::vec3 Transform::fromParent(const glm::vec3& point) const
    {
        ECLIPSE_ASSERT(scale > 0.0f, "The scale of a Transform is {}", scale);

        // The same steps as toParent(), but backward. With a length of 1, the conjugate of a
        // rotation is the opposite turn
        return glm::conjugate(rotation) * (point - position) / scale;
    }

    Transform Transform::inverse() const
    {
        ECLIPSE_ASSERT(scale > 0.0f, "The scale of a Transform is {}", scale);

        Transform result;
        result.rotation = glm::conjugate(rotation);
        result.scale = 1.0f / scale;

        // Where the center of the parent is in our own space
        result.position = fromParent(glm::vec3(0.0f));
        return result;
    }

    Transform operator*(const Transform& parent, const Transform& child)
    {
        Transform result;
        result.position = parent.toParent(child.position);

        // Every multiplication is a tiny bit off. Without normalize(), that adds up until
        // things change their shape
        result.rotation = glm::normalize(parent.rotation * child.rotation);
        result.scale = parent.scale * child.scale;
        return result;
    }
} // namespace eclipse::core
