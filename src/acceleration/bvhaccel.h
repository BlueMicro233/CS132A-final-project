#pragma once

#include "../common/trace_backend.h"

#include <glm/vec4.hpp>

struct BvhNode {
    glm::vec4 boundsMinimum;
    glm::vec4 boundsMaximum;
    glm::ivec4 metadata;
};

class BvhAccel : public TraceBackend {
public:
    void build(std::vector<Triangle> triangles);
    const std::vector<Triangle>& triangles() const;
    const std::vector<BvhNode>& nodes() const;

    bool initialize(const std::vector<Triangle>& triangles) override;
    void dispatch(const TraceFrame& frame) override;
private:
    std::vector<BvhNode> nodes_;
    std::vector<triangle> triangles_;
    GLuint nodeBuffer_ = 0;
    GLuint triangleBuffer_ 0;
    GLuint computeProgram_ = 0;
};
