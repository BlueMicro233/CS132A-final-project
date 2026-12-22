#pragma once

#include "../common/trace_backend.h"
#include "../scene/mesh.h"
#include "../scene/triangle.h"

#include <glad/glad.h>

#include <memory>
#include <string>
#include <vector>

class Renderer {
public:
    Renderer(std::unique_ptr<TraceBackend> traceBackend);
    ~Renderer();

    bool initialize(const std::vector<Mesh>& meshes, const std::string& hdrPath);
    void draw(int framebufferWidth, int framebufferHeight);
    bool setTraceBackend(std::unique_ptr<TraceBackend> traceBackend);

private:
    void resizeOutput(int width, int height);

    std::unique_ptr<TraceBackend> traceBackend_;
    std::vector<Triangle> sceneTriangles_;
    GLuint presentProgram_ = 0;
    GLuint presentVertexArray_ = 0;
    GLuint hdrTexture_ = 0;
    GLuint outputTexture_ = 0;
    int outputWidth_ = 0;
    int outputHeight_ = 0;
};
