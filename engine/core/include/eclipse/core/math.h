// Copyright (c) 2027 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

// Without this, a new glm::vec3 holds random numbers. With it, vectors start at zero, and
// matrices and rotations start as "no change"
#define GLM_FORCE_CTOR_INIT

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

/*
* Vectors, matrices and rotations for the whole game. They come from the GLM library, so they
* are called glm::vec3, glm::mat4 and glm::quat. Always include this file, never GLM itself.
*
* Our rules:
*   - 1 unit is 1 meter.
*   - Angles are in radians. Write glm::radians(90.0f) for 90 degrees.
*   - X is right, Y is up, and -Z is forward.
*   - A positive turn around Y goes from forward to the left.
*   - In a * b, b happens first. So move * turn first turns, and then moves.
*/

namespace eclipse::core {

    inline constexpr glm::vec3 kRight{1.0f, 0.0f, 0.0f};
    inline constexpr glm::vec3 kUp{0.0f, 1.0f, 0.0f};
    inline constexpr glm::vec3 kForward{0.0f, 0.0f, -1.0f};
} // namespace eclipse::core
