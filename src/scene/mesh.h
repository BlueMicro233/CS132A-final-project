#pragma once

#include <glm/vec3.hpp>

#include <vector>

struct Mesh {
    std::vector<glm::vec3> triangleVertices;
    glm::vec3 center{0.0F};
    float largestExtent = 0.0F;
};
