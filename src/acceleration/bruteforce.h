#pragma once

#include "../common/trace_backend.h"

class BruteForce : public TraceBackend {
public:
    ~BruteForce() override;

    bool initialize(const std::vector<Triangle>& triangles) override;
    void dispatch(const TraceFrame& frame) override;

private:
    GLuint computeProgram_ = 0;
    GLuint triangleBuffer_ = 0;
};
