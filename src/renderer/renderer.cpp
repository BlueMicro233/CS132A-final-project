#include "renderer.h"
#include "shader_utils.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>

GLuint loadHdrTexture(const std::string& path)
{
    stbi_set_flip_vertically_on_load(true);
    int width = 0;
    int height = 0;
    int channels = 0;
    float* pixels = stbi_loadf(path.c_str(), &width, &height, &channels, 3);
    if (pixels == nullptr) {
        std::fprintf(stderr, "Could not load HDR image %s: %s\n", path.c_str(), stbi_failure_reason());
        return 0;
    }

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    stbi_image_free(pixels);
    return texture;
}

Renderer::Renderer(std::unique_ptr<TraceBackend> traceBackend)
    : traceBackend_(std::move(traceBackend))
{
}

Renderer::~Renderer()
{
    glDeleteTextures(1, &outputTexture_);
    glDeleteTextures(1, &hdrTexture_);
    glDeleteVertexArrays(1, &presentVertexArray_);
    glDeleteProgram(presentProgram_);
}

bool Renderer::initialize(const std::vector<Mesh>& meshes, const std::string& hdrPath)
{
    std::array<glm::vec3, 3> colors = {
        glm::vec3(0.95F, 0.68F, 0.37F),
        glm::vec3(0.38F, 0.75F, 0.88F),
        glm::vec3(0.82F, 0.49F, 0.68F)
    };
    std::array<float, 3> positions = {-1.65F, 0.0F, 1.65F};
    sceneTriangles_.clear();

    int meshIndex = 0;
    for (const Mesh& mesh : meshes) {
        glm::mat4 model =
            glm::translate(glm::mat4(1.0F), glm::vec3(positions[meshIndex], 0.0F, 0.0F)) *
            glm::scale(glm::mat4(1.0F), glm::vec3(1.35F / mesh.largestExtent)) *
            glm::translate(glm::mat4(1.0F), -mesh.center);
        glm::vec4 albedo(colors[meshIndex], 1.0F);

        for (auto vertex = mesh.triangleVertices.begin();
             vertex != mesh.triangleVertices.end(); vertex += 3) {
            glm::vec4 a = model * glm::vec4(*vertex, 1.0F);
            glm::vec4 b = model * glm::vec4(*(vertex + 1), 1.0F);
            glm::vec4 c = model * glm::vec4(*(vertex + 2), 1.0F);
            sceneTriangles_.push_back({a, b, c, albedo});
        }
        ++meshIndex;
    }

    presentProgram_ = shaderUtils::createGraphicsProgram(shaderUtils::loadSource("present.vert"),
                                                         shaderUtils::loadSource("present.frag"));
    hdrTexture_ = loadHdrTexture(hdrPath);
    if (presentProgram_ == 0 || hdrTexture_ == 0) {
        return false;
    }

    glGenVertexArrays(1, &presentVertexArray_);
    glGenTextures(1, &outputTexture_);
    return traceBackend_->initialize(sceneTriangles_);
}

bool Renderer::setTraceBackend(std::unique_ptr<TraceBackend> traceBackend)
{
    if (!traceBackend->initialize(sceneTriangles_)) {
        return false;
    }

    traceBackend_ = std::move(traceBackend);
    return true;
}

void Renderer::resizeOutput(int width, int height)
{
    if (width == outputWidth_ && height == outputHeight_) {
        return;
    }

    outputWidth_ = width;
    outputHeight_ = height;
    glBindTexture(GL_TEXTURE_2D, outputTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void Renderer::draw(int framebufferWidth, int framebufferHeight)
{
    if (framebufferWidth == 0 || framebufferHeight == 0) {
        return;
    }

    glm::vec3 cameraPosition(0.0F, 1.0F, 5.2F);
    glm::mat4 view = glm::lookAt(cameraPosition, glm::vec3(0.0F, 0.45F, 0.0F),
                                       glm::vec3(0.0F, 1.0F, 0.0F));
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0F),
        static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight),
        0.1F, 100.0F);
    glm::mat4 inverseViewProjection = glm::inverse(projection * view);

    resizeOutput(framebufferWidth, framebufferHeight);

    TraceFrame frame{
        framebufferWidth,
        framebufferHeight,
        inverseViewProjection,
        cameraPosition,
        hdrTexture_,
        outputTexture_
    };

    traceBackend_->dispatch(frame);

    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(presentProgram_);
    glUniform1i(glGetUniformLocation(presentProgram_, "renderedImage"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, outputTexture_);
    glBindVertexArray(presentVertexArray_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
