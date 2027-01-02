// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/bounds.h>

#include <algorithm>
#include <initializer_list>

namespace eclipse::core {

    namespace {
    
        // In meters. More than 0 is on the inside of the plane
        float distanceTo(const glm::vec4& plane, const glm::vec3& point)
        {
            return glm::dot(glm::vec3(plane), point) + plane.w;
        }
    } // namespace

    bool Box::isEmpty() const
    {
        return glm::any(glm::greaterThan(lowest, highest));
    }

    bool Box::contains(const glm::vec3& point) const
    {
        return glm::all(glm::lessThanEqual(lowest, point))
            && glm::all(glm::lessThanEqual(point, highest));
    }

    void Box::include(const glm::vec3& point)
    {
        lowest = glm::min(lowest, point);
        highest = glm::max(highest, point);
    }

    Box Box::toParent(const Transform& transform) const
    {
        Box result;
        if (isEmpty()) {
            return result;
        }

        // A box is as far out as its corners, also after a turn
        for (const float x : {lowest.x, highest.x}) {
            for (const float y : {lowest.y, highest.y}) {
                for (const float z : {lowest.z, highest.z}) {
                    result.include(transform.toParent(glm::vec3(x, y, z)));
                }
            }
        }
        return result;
    }

    bool Sphere::isEmpty() const
    {
        return radius < 0.0f;
    }

    bool Sphere::contains(const glm::vec3& point) const
    {
        return glm::distance(center, point) <= radius;
    }

    void Sphere::include(const glm::vec3& point)
    {
        if (isEmpty()) {
            center = point;
        }
        radius = std::max(radius, glm::distance(center, point));
    }

    Sphere Sphere::toParent(const Transform& transform) const
    {
        if (isEmpty()) {
            return *this;
        }
        return {transform.toParent(center), radius * transform.scale};
    }

    bool overlap(const Box& a, const Box& b)
    {
        return !a.isEmpty() && !b.isEmpty()
            && glm::all(glm::lessThanEqual(a.lowest, b.highest))
            && glm::all(glm::lessThanEqual(b.lowest, a.highest));
    }

    bool overlap(const Sphere& a, const Sphere& b)
    {
        return !a.isEmpty() && !b.isEmpty()
            && glm::distance(a.center, b.center) <= a.radius + b.radius;
    }

    bool overlap(const Box& box, const Sphere& sphere)
    {
        if (box.isEmpty()) {
            return false;
        }
        const glm::vec3 nearestInBox = glm::clamp(sphere.center, box.lowest, box.highest);
        return sphere.contains(nearestInBox);
    }

    Frustum::Frustum(const glm::mat4& viewProjection)
    {
        // The matrix turns a point into x, y, z and w. The camera sees the point if x, y and z
        // are all between -w and w. So for the left side, x + w must be at least 0, and x + w
        // comes from adding two rows of the matrix. GLM stores columns, so turn it first
        const glm::mat4 rows = glm::transpose(viewProjection);
        m_planes = {
            rows[3] + rows[0], rows[3] - rows[0], // left and right
            rows[3] + rows[1], rows[3] - rows[1], // bottom and top
            rows[3] + rows[2], rows[3] - rows[2], // near and far, for a depth from -1 to 1
        };

        // Otherwise distanceTo() would not be in meters
        for (glm::vec4& plane : m_planes) {
            const float length = glm::length(glm::vec3(plane));

            // A camera that sees forever has no far side. Everything is then inside of it
            plane = length > 0.0f ? plane / length : glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        }
    }

    bool Frustum::canSee(const Box& box) const
    {
        if (box.isEmpty()) {
            return false;
        }

        for (const glm::vec4& plane : m_planes) {
            // The corner that is the furthest inside. If even this one is outside, all are
            const glm::vec3 corner = glm::mix(box.lowest, box.highest,
                glm::greaterThan(glm::vec3(plane), glm::vec3(0.0f)));
            if (distanceTo(plane, corner) < 0.0f) {
                return false;
            }
        }
        return true;
    }

    bool Frustum::canSee(const Sphere& sphere) const
    {
        if (sphere.isEmpty()) {
            return false;
        }

        for (const glm::vec4& plane : m_planes) {
            if (distanceTo(plane, sphere.center) < -sphere.radius) {
                return false;
            }
        }
        return true;
    }
} // namespace eclipse::core
