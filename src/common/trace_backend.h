#pragma once

#include "../scene/triangle.h"

#include <glad/glad.h>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <vector>

struct TraceFrame {
    int width;
    int height;
    glm::mat4 inverseViewProjection;
    glm::vec3 cameraPosition;
    GLuint environmentTexture;
    GLuint outputTexture;
};

class TraceBackend {
public:
    virtual ~TraceBackend() = default;

    virtual bool initialize(const std::vector<Triangle>& triangles) = 0;
    virtual void dispatch(const TraceFrame& frame) = 0;
};
