#include "obj_loader.h"

#include <tiny_obj_loader.h>

#include <glm/common.hpp>

#include <algorithm>
#include <cstdio>
#include <limits>

bool loadObj(const std::string& path, Mesh& mesh)
{
    tinyobj::attrib_t attributes;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warning;
    std::string error;

    if (!tinyobj::LoadObj(&attributes, &shapes, &materials, &warning, &error,
                          path.c_str(), nullptr, true)) {
        std::fprintf(stderr, "Could not load %s: %s\n", path.c_str(), error.c_str());
        return false;
    }

    glm::vec3 minimum(std::numeric_limits<float>::max());
    glm::vec3 maximum(std::numeric_limits<float>::lowest());

    for (const tinyobj::shape_t& shape : shapes) {
        for (const tinyobj::index_t& index : shape.mesh.indices) {
            const std::size_t vertexOffset = static_cast<std::size_t>(index.vertex_index) * 3;
            const glm::vec3 position(
                attributes.vertices[vertexOffset],
                attributes.vertices[vertexOffset + 1],
                attributes.vertices[vertexOffset + 2]);

            mesh.triangleVertices.push_back(position);
            minimum = glm::min(minimum, position);
            maximum = glm::max(maximum, position);
        }
    }

    mesh.center = (minimum + maximum) * 0.5F;
    const glm::vec3 extent = maximum - minimum;
    mesh.largestExtent = std::max({extent.x, extent.y, extent.z});
    return true;
}
