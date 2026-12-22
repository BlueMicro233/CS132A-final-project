#pragma once

#include "../scene/mesh.h"

#include <glad/glad.h>

#include <string>
#include <vector>

class Renderer {
public:
    ~Renderer();

    bool initialize(const std::vector<Mesh>& meshes, const std::string& hdrPath);
    void draw(int framebufferWidth, int framebufferHeight) const;

private:
    struct GpuMesh {
        GLuint vertexArray = 0;
        GLuint vertexBuffer = 0;
        GLsizei vertexCount = 0;
        glm::vec3 center{0.0F};
        float largestExtent = 0.0F;
    };

    GLuint objectProgram_ = 0;
    GLuint backgroundProgram_ = 0;
    GLuint backgroundVertexArray_ = 0;
    GLuint hdrTexture_ = 0;
    std::vector<GpuMesh> meshes_;
};
